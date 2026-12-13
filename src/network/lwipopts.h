#ifndef LWIPOPTS_H
#define LWIPOPTS_H
#define LWIP_TIMERS 1

/* Работа без RTOS */
#define NO_SYS                      1
#define SYS_LIGHTWEIGHT_PROT        0

/* Используем Raw API, без сокетов и Netconn */
#define LWIP_SOCKET                 0
#define LWIP_NETCONN                0
#define LWIP_NETIF_API              0

/* Сетевые протоколы */
#define LWIP_IPV4                   1
#define LWIP_IPV6                   0

#define LWIP_ARP                    1
#define LWIP_ETHERNET               1
#define LWIP_ICMP                   1
#define LWIP_TCP                    1

#define LWIP_UDP                    0
#define LWIP_RAW                    0

/* IP-адрес будет задаваться статически */
#define LWIP_DHCP                   0
#define LWIP_DNS                    0

/* Уведомления о состоянии Ethernet */
#define LWIP_NETIF_LINK_CALLBACK    1

/* Память */
#define MEM_ALIGNMENT               4
#define MEM_SIZE                    (16 * 1024)

#define MEMP_NUM_PBUF               16
#define MEMP_NUM_TCP_PCB            2
#define MEMP_NUM_TCP_PCB_LISTEN     1
#define MEMP_NUM_TCP_SEG            16
#define MEMP_NUM_SYS_TIMEOUT        8

/* Ethernet-буферы */
#define PBUF_POOL_SIZE              8
#define PBUF_POOL_BUFSIZE           1524
#define ETH_PAD_SIZE                0

/* TCP */
#define TCP_MSS                     1460
#define TCP_WND                     (2 * TCP_MSS)
#define TCP_SND_BUF                 (2 * TCP_MSS)
#define TCP_SND_QUEUELEN             (4 * TCP_SND_BUF / TCP_MSS)

#define TCP_QUEUE_OOSEQ             0

/* ARP */
#define ARP_TABLE_SIZE              8
#define ARP_QUEUEING                1
#define MEMP_NUM_ARP_QUEUE          4

/* Отладочная статистика */
#define LWIP_STATS                  0
#define LWIP_DEBUG                  0

#endif