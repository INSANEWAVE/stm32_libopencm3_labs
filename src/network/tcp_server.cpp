
#include "tcp_server.hpp"

#include <lwip/tcp.h>
#include <lwip/pbuf.h>

#include <board/led.hpp>

#include <cstdio>
#include <cstdlib>
#include <cstring>

// -------------------------------------------------
// TCP configuration
// -------------------------------------------------

static constexpr uint16_t SERVER_PORT = 5000;

static constexpr uint16_t COMMAND_BUFFER_SIZE = 96;
static constexpr uint16_t TX_BUFFER_SIZE = 2048;

// -------------------------------------------------
// TCP PCB
// -------------------------------------------------

static struct tcp_pcb *server_pcb = nullptr;
static struct tcp_pcb *client_pcb = nullptr;

// -------------------------------------------------
// Buffers
// -------------------------------------------------

static char command_buffer[COMMAND_BUFFER_SIZE];
static uint16_t command_length = 0;

static char tx_buffer[TX_BUFFER_SIZE];

static void send_text(const char *text)
{
    if (text == nullptr) {
        return;
    }

    send_to_buffer(
        text,
        static_cast<uint16_t>(strlen(text))
    );
}

static uint16_t tx_head = 0;
static uint16_t tx_tail = 0;
static uint16_t tx_used = 0;

// -------------------------------------------------
// Forward declarations
// -------------------------------------------------

static err_t tcp_receive_callback(
    void *arg,
    struct tcp_pcb *tpcb,
    struct pbuf *p,
    err_t err
);

static err_t tcp_accept_callback(
    void *arg,
    struct tcp_pcb *newpcb,
    err_t err
);

static err_t tcp_sent_callback(
    void *arg,
    struct tcp_pcb *tpcb,
    uint16_t len
);

static void tcp_error_callback(
    void *arg,
    err_t err
);

// -------------------------------------------------
// TX queue
// -------------------------------------------------

void send_to_buffer(
    const char *data,
    uint16_t length
)
{
    if (data == nullptr || client_pcb == nullptr) {
        return;
    }

    for (uint16_t i = 0; i < length; i++) {

        // Не переполняем очередь.
        if (tx_used >= TX_BUFFER_SIZE) {
            break;
        }

        tx_buffer[tx_head] = data[i];

        tx_head++;

        if (tx_head >= TX_BUFFER_SIZE) {
            tx_head = 0;
        }

        tx_used++;
    }
}

// -------------------------------------------------
// Send queued data
// -------------------------------------------------

void send_buffer_to_client(void)
{
    if (client_pcb == nullptr) {
        return;
    }

    while (tx_used > 0) {

        uint16_t available = tcp_sndbuf(client_pcb);

        if (available == 0) {
            break;
        }

        uint16_t contiguous =
            TX_BUFFER_SIZE - tx_tail;

        uint16_t length = tx_used;

        if (length > available) {
            length = available;
        }

        if (length > contiguous) {
            length = contiguous;
        }

        err_t err = tcp_write(
            client_pcb,
            &tx_buffer[tx_tail],
            length,
            TCP_WRITE_FLAG_COPY
        );

        if (err == ERR_MEM) {
            break;
        }

        if (err != ERR_OK) {
            break;
        }

        tx_tail += length;

        if (tx_tail >= TX_BUFFER_SIZE) {
            tx_tail = 0;
        }

        tx_used -= length;
    }

    tcp_output(client_pcb);
}

// -------------------------------------------------
// Command processing
// -------------------------------------------------

static void execute_command(char *command)
{
    char response[128];

    // HELP
    if (strcmp(command, "help") == 0) {

        const char *help =
            "\r\nAvailable commands:\r\n"
            "help\r\n"
            "status\r\n"
            "led on\r\n"
            "led off\r\n"
            "led pwm 0..250\r\n"
            "led auto on\r\n"
            "led auto off\r\n";

        send_to_buffer(help, strlen(help));
    }

    // STATUS
    else if (strcmp(command, "status") == 0) {

        int len = snprintf(
            response,
            sizeof(response),
            "\r\nLED PWM: %u/250\r\nLED AUTO: %s\r\n",
            led_get_pwm(),
            led_get_auto() ? "ON" : "OFF"
        );

        if (len > 0) {
            send_to_buffer(response, static_cast<uint16_t>(len));
        }
    }

    // LED ON
    else if (strcmp(command, "led on") == 0) {

        led_set_auto(false);
        led_set_pwm(250);

        send_to_buffer("\r\nLED ON\r\n", 10);
    }

    // LED OFF
    else if (strcmp(command, "led off") == 0) {

        led_set_auto(false);
        led_set_pwm(0);

        send_to_buffer("\r\nLED OFF\r\n", 11);
    }

    // LED PWM
    else if (strncmp(command, "led pwm ", 8) == 0) {

        char *end = nullptr;

        unsigned long value = strtoul(
            command + 8,
            &end,
            10
        );

        if (end == command + 8 ||
            *end != '\0' ||
            value > 250)
        {
            send_to_buffer(
                "\r\nInvalid PWM value. Use 0..250\r\n",
                34
            );
        }
        else {

            led_set_auto(false);

            led_set_pwm(
                static_cast<uint16_t>(value)
            );

            int len = snprintf(
                response,
                sizeof(response),
                "\r\nPWM set to %lu\r\n",
                value
            );

            if (len > 0) {
                send_to_buffer(
                    response,
                    static_cast<uint16_t>(len)
                );
            }
        }
    }

    // AUTOMATIC MODE
    else if (strcmp(command, "led auto on") == 0) {

        led_set_auto(true);

        send_to_buffer(
            "\r\nLED automatic mode enabled\r\n",
            31
        );
    }

    else if (strcmp(command, "led auto off") == 0) {

        led_set_auto(false);

        send_to_buffer(
            "\r\nLED automatic mode disabled\r\n",
            32
        );
    }

    // UNKNOWN COMMAND
    else {

        send_to_buffer(
            "\r\nUnknown command. Type help.\r\n",
            31
        );
    }
}

// -------------------------------------------------
// Character input
// -------------------------------------------------

static void process_input_char(char c)
{
    // Ignore CR.
    if (c == '\r') {
        return;
    }

    // Enter.
    if (c == '\n') {

        send_to_buffer("\r\n", 2);

        command_buffer[command_length] = '\0';

        if (command_length > 0) {
            execute_command(command_buffer);
        }

        command_length = 0;

        send_to_buffer("STM32> ", 7);

        return;
    }

    // Backspace.
    if (c == '\b' || c == 127) {

        if (command_length > 0) {

            command_length--;

            send_to_buffer("\b \b", 3);
        }

        return;
    }

    // Accept printable characters.
    if (c >= 32 && c <= 126) {

        if (command_length < COMMAND_BUFFER_SIZE - 1) {

            command_buffer[command_length++] = c;

            // Echo character to terminal.
            send_to_buffer(&c, 1);
        }
    }
}

// -------------------------------------------------
// TCP receive callback
// -------------------------------------------------

static err_t tcp_receive_callback(
    void *arg,
    struct tcp_pcb *tpcb,
    struct pbuf *p,
    err_t err
)
{
    (void)arg;

    if (err != ERR_OK) {

        if (p != nullptr) {
            pbuf_free(p);
        }

        return err;
    }

    // Client disconnected.
    if (p == nullptr) {

        if (client_pcb == tpcb) {
            client_pcb = nullptr;
        }

        tcp_arg(tpcb, nullptr);
        tcp_recv(tpcb, nullptr);
        tcp_sent(tpcb, nullptr);
        tcp_err(tpcb, nullptr);

        if (tcp_close(tpcb) != ERR_OK) {
            tcp_abort(tpcb);
            return ERR_ABRT;
        }

        return ERR_OK;
    }

    // Process all pbuf fragments.
    for (struct pbuf *q = p; q != nullptr; q = q->next) {

        const char *data =
            static_cast<const char *>(q->payload);

        for (uint16_t i = 0; i < q->len; i++) {
            process_input_char(data[i]);
        }
    }

    // Tell lwIP that the received data was processed.
    tcp_recved(tpcb, p->tot_len);

    pbuf_free(p);

    send_buffer_to_client();

    return ERR_OK;
}

// -------------------------------------------------
// TCP sent callback
// -------------------------------------------------

static err_t tcp_sent_callback(
    void *arg,
    struct tcp_pcb *tpcb,
    uint16_t len
)
{
    (void)arg;
    (void)len;

    if (tpcb == client_pcb) {
        send_buffer_to_client();
    }

    return ERR_OK;
}

// -------------------------------------------------
// TCP error callback
// -------------------------------------------------

static void tcp_error_callback(
    void *arg,
    err_t err
)
{
    (void)arg;
    (void)err;

    // PCB is already freed by lwIP.
    client_pcb = nullptr;
}

// -------------------------------------------------
// Accept callback
// -------------------------------------------------

static err_t tcp_accept_callback(
    void *arg,
    struct tcp_pcb *newpcb,
    err_t err
)
{
    (void)arg;

    if (err != ERR_OK || newpcb == nullptr) {
        return ERR_VAL;
    }

    // Only one client in the first implementation.
    if (client_pcb != nullptr) {

        tcp_abort(newpcb);

        return ERR_ABRT;
    }

    client_pcb = newpcb;

    tcp_recv(client_pcb, tcp_receive_callback);
    tcp_sent(client_pcb, tcp_sent_callback);
    tcp_err(client_pcb, tcp_error_callback);

    send_to_buffer(
        "\r\nConnected to STM32\r\n"
        "Type help for commands.\r\n"
        "STM32> ",
        60
    );

    return ERR_OK;
}

// -------------------------------------------------
// Server initialization
// -------------------------------------------------

bool server_init(void)
{
    struct tcp_pcb *pcb = tcp_new();

    if (pcb == nullptr) {
        return false;
    }

    err_t err = tcp_bind(
        pcb,
        IP_ADDR_ANY,
        SERVER_PORT
    );

    if (err != ERR_OK) {

        tcp_close(pcb);

        return false;
    }

    struct tcp_pcb *listen_pcb = tcp_listen(pcb);

    if (listen_pcb == nullptr) {

        tcp_close(pcb);

        return false;
    }

    server_pcb = listen_pcb;

    tcp_accept(server_pcb, tcp_accept_callback);

    return true;
}

// -------------------------------------------------
// Connection state
// -------------------------------------------------

bool server_is_connected(void)
{
    return client_pcb != nullptr;
}
