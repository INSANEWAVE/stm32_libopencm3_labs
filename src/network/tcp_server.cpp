#include "tcp_server.hpp"
#include <lwip/tcp.h>

static struct tcp_pcb *server_pcb = nullptr;// храним информацию о сервере ожидающем подключения
static struct tcp_pcb *client_pcb = nullptr;// Хранит информацию о клиенте который подключается к нему
// Звёздочки - указатели, значит мы храним адреса структуры, а не саму структуру
// Вызываем LwIP

static err_t tcp_receive_callback(
    void *arg,
    struct tcp_pcb *tpcb,
    struct pbuf *p,
    err_t err
);

static err_t tcp_accept_callback(void *arg, struct tcp_pcb *newpcb, err_t err) {

(void)arg; // arg пока не используем

 if (err != ERR_OK) {
    return err;
}

if (newpcb == nullptr) {
    return ERR_VAL;
}

    client_pcb = newpcb;

    // Устанавливаем обработчик получения данных
    tcp_recv(client_pcb, tcp_receive_callback);

    return ERR_OK;
}

void server_init(void)
{
    // 1. Создаём TCP PCB
    struct tcp_pcb *pcb = tcp_new();

    if (pcb == nullptr) {
        return;
    }

    // 2. Привязываем сервер ко всем IP-адресам STM32
    //    и порту 5000
    err_t err = tcp_bind(pcb, IP_ADDR_ANY, 5000);

    if (err != ERR_OK) {
        tcp_close(pcb);
        return;
    }

    // 3. Переводим PCB в состояние прослушивания
    struct tcp_pcb *listen_pcb = tcp_listen(pcb);

    if (listen_pcb == nullptr) {
        tcp_close(pcb);
        return;
    }

    server_pcb = listen_pcb;

    // 4. Назначаем функцию обработки подключения
    tcp_accept(server_pcb, tcp_accept_callback);
}

void send_to_buffer(const char *data, uint16_t lenght) {
    // Здесь вы можете реализовать логику добавления данных в буфер
    // Например, вы можете использовать std::vector или std::string для хранения данных
}

void send_buffer_to_client(void) {
    // Здесь вы можете реализовать логику отправки данных из буфера клиенту
    // Например, вы можете использовать tcp_write() для отправки данных через TCP
}
