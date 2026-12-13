
#include "ethernet.hpp"

#include <cstring>

#include <libopencm3/ethernet/mac_stm32fxx7.h>

#include <lwip/init.h>
#include <lwip/netif.h>
#include <lwip/pbuf.h>
#include <lwip/etharp.h>
#include <lwip/ip4_addr.h>
#include <lwip/prot/ethernet.h>
#include <netif/ethernet.h>

// -------------------------------------------------
// Ethernet configuration
// -------------------------------------------------

static constexpr uint32_t ETH_FRAME_SIZE = 1524U;

static constexpr uint32_t ETH_TX_DESC_COUNT = 4U;
static constexpr uint32_t ETH_RX_DESC_COUNT = 4U;

// Стандартный DMA descriptor STM32 Ethernet: 16 байт.
static constexpr uint32_t ETH_DESC_SIZE = 16U;

// Размер памяти для дескрипторов и буферов DMA.
static constexpr uint32_t ETH_DMA_MEMORY_SIZE =
    ETH_TX_DESC_COUNT * (ETH_FRAME_SIZE + ETH_DESC_SIZE) +
    ETH_RX_DESC_COUNT * (ETH_FRAME_SIZE + ETH_DESC_SIZE);

// MAC address: locally administered address.
static const uint8_t mac_address[6] = {
    0x02, 0x12, 0x34, 0x56, 0x78, 0x9A
};

// Важно: DMA должен иметь доступ к этой памяти.
// Обычная SRAM STM32F407 подходит.
// Не размещать этот массив в CCM RAM.

alignas(4) static uint8_t dma_memory[ETH_DMA_MEMORY_SIZE];

alignas(4) static uint8_t rx_frame[ETH_FRAME_SIZE];
alignas(4) static uint8_t tx_frame[ETH_FRAME_SIZE];

static struct netif ethernet_netif;

static bool ethernet_ready = false;

// -------------------------------------------------
// Low-level Ethernet output
// -------------------------------------------------

static err_t low_level_output(
    struct netif *netif,
    struct pbuf *p
)
{
    (void)netif;

    if (p == nullptr) {
        return ERR_ARG;
    }

    if (p->tot_len > ETH_FRAME_SIZE) {
        return ERR_BUF;
    }

    // Копируем всю цепочку pbuf в непрерывный буфер.
    uint16_t copied = pbuf_copy_partial(
        p,
        tx_frame,
        p->tot_len,
        0
    );

    if (copied != p->tot_len) {
        return ERR_BUF;
    }

    // Передаём кадр через Ethernet DMA.
    if (!eth_tx(tx_frame, copied)) {
        return ERR_IF;
    }

    return ERR_OK;
}

// -------------------------------------------------
// lwIP network interface initialization
// -------------------------------------------------

static err_t ethernet_netif_init(struct netif *netif)
{
    netif->hwaddr_len = 6;

    std::memcpy(
        netif->hwaddr,
        mac_address,
        sizeof(mac_address)
    );

    netif->mtu = 1500;

    netif->flags =
        NETIF_FLAG_BROADCAST |
        NETIF_FLAG_ETHARP;

    netif->name[0] = 's';
    netif->name[1] = 't';

    // IPv4 output через ARP.
    netif->output = etharp_output;

    // Физическая передача через Ethernet DMA.
    netif->linkoutput = low_level_output;

    return ERR_OK;
}

// -------------------------------------------------
// Ethernet initialization
// -------------------------------------------------

bool ethernet_init(void)
{
    // 1. Инициализация lwIP.
    lwip_init();

    // 2. Установка MAC address.
    eth_set_mac(mac_address);

    // 3. Инициализация DMA descriptors и буферов.
    eth_desc_init(
        dma_memory,
        ETH_TX_DESC_COUNT,
        ETH_RX_DESC_COUNT,
        ETH_FRAME_SIZE,
        ETH_FRAME_SIZE,
        false
    );

    // 4. Статические сетевые параметры.
    ip4_addr_t ipaddr;
    ip4_addr_t netmask;
    ip4_addr_t gateway;

    IP4_ADDR(&ipaddr, 192, 168, 10, 2);
    IP4_ADDR(&netmask, 255, 255, 255, 0);
    IP4_ADDR(&gateway, 192, 168, 10, 1);

    // 5. Добавление сетевого интерфейса в lwIP.
    if (netif_add(
            &ethernet_netif,
            &ipaddr,
            &netmask,
            &gateway,
            nullptr,
            ethernet_netif_init,
            ethernet_input
        ) == nullptr)
    {
        return false;
    }

    // 6. Выбираем интерфейс основным.
    netif_set_default(&ethernet_netif);

    // 7. Включаем сетевой интерфейс.
    netif_set_up(&ethernet_netif);

    // 8. Сообщаем lwIP о наличии физического соединения.
    netif_set_link_up(&ethernet_netif);

    // 9. Запуск Ethernet MAC/DMA.
    eth_start();

    ethernet_ready = true;

    return true;
}

// -------------------------------------------------
// Ethernet receive processing
// -------------------------------------------------

void ethernet_poll(void)
{
    if (!ethernet_ready) {
        return;
    }

    uint32_t frame_length = 0;

    // Обрабатываем все доступные принятые кадры.
    while (eth_rx(
        rx_frame,
        &frame_length,
        sizeof(rx_frame)
    ))
    {
        if (frame_length == 0 ||
            frame_length > sizeof(rx_frame) ||
            frame_length > UINT16_MAX)
        {
            continue;
        }

        // Выделяем pbuf для принятого Ethernet-кадра.
        struct pbuf *p = pbuf_alloc(
            PBUF_RAW,
            static_cast<uint16_t>(frame_length),
            PBUF_POOL
        );

        if (p == nullptr) {
            continue;
        }

        // Копируем кадр в pbuf.
        if (pbuf_take(
                p,
                rx_frame,
                static_cast<uint16_t>(frame_length)
            ) != ERR_OK)
        {
            pbuf_free(p);
            continue;
        }

        // Передаём кадр в lwIP.
        // Далее lwIP самостоятельно обрабатывает Ethernet,
        // ARP, IPv4, TCP и другие включённые протоколы.

        if (ethernet_netif.input(p, &ethernet_netif) != ERR_OK) {
            pbuf_free(p);
        }
    }
}
