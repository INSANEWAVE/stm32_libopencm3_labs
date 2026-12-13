#include "tcp_server.hpp"
#include <libopencm3/ethernet/ethernet.h>


void server_init(void) {
 tcp_new();
 tcp_bind(ETHERNET_NETIF, 5000);
 tcp_listen(ETHERNET_NETIF);
 tcp_accept(ETHERNET_NETIF, tcp_accept_callback);
}

void send_to_buffer(const char *data, uint16_t lenght) {
    // Здесь вы можете реализовать логику добавления данных в буфер
    // Например, вы можете использовать std::vector или std::string для хранения данных
}

void send_buffer_to_client(void) {
    // Здесь вы можете реализовать логику отправки данных из буфера клиенту
    // Например, вы можете использовать tcp_write() для отправки данных через TCP
}