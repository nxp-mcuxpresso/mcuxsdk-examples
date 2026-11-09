/*
 * Copyright 2025-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*******************************************************************************
 * Includes
 ******************************************************************************/

#include "lwip/opt.h"
#include "modbus_tcp_stream.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <ctype.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "pin_mux.h"
#include "clock_config.h"
#include "board.h"
#include "app.h"

#include "lwip/tcp.h"
#include "lwip/dhcp.h"
#include "lwip/ip_addr.h"
#include "lwip/netifapi.h"
#include "lwip/prot/dhcp.h"
#include "lwip/tcpip.h"
#include "lwip/sys.h"
#include "ethernetif.h"

#include "fsl_phy.h"
#include "fsl_adapter_gpio.h"

/* Must be after include of app.h */
#ifndef configMAC_ADDR
#include "fsl_silicon_id.h"
#endif

/* ------------------------ FreeModbus includes --------------------------- */
// #include "mb.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/

#define INIT_THREAD_STACKSIZE 1024

#define MB_FUNC_WRITE_REGISTER                (  6 )
#define MB_FUNC_WRITE_LED_STATUS              ( 65 )

#ifndef EXAMPLE_NETIF_INIT_FN
/*! @brief Network interface initialization function. */
#define EXAMPLE_NETIF_INIT_FN ethernetif0_init
#endif /* EXAMPLE_NETIF_INIT_FN */

/* ------------------------- MODBUS -----------------------------------------*/
#define MODBUS_TCP_CLIENT_PORT 0
#define MODBUS_TCP_SERVER_PORT 502
#define MB_TCP_BUF_SIZE     ( 256 + 7 ) /* Must hold a complete Modbus TCP frame. */

/* ----------------------- MBAP Header --------------------------------------*/
#define MB_TCP_TRANSACTION_HIGH         0
#define MB_TCP_TRANSACTION_LOW          1
#define MB_TCP_PROTOCOL_HIGH            2
#define MB_TCP_PROTOCOL_LOW             3
#define MB_TCP_LENGTH_HIGH              4
#define MB_TCP_LENGTH_LOW               5
#define MB_TCP_UID                      6

/* ----------------------- Modbus PDU --------------------------------------*/
#define MB_TCP_FUNCTION_CODE            7
#define MB_TCP_START_ADDR_HIGH          8
#define MB_TCP_START_ADDR_LOW           9
#define MB_TCP_LED_DATA_HIGH            10
#define MB_TCP_LED_DATA_LOW             11

/* ----------------------- Defines  -----------------------------------------*/
/*! @brief Selection of GPIO perihperal and its pin for the reception of PHY interrupts. */
#if ETH_LINK_POLLING_INTERVAL_MS == 0
#ifndef EXAMPLE_PHY_INT_PORT
#if (!defined(BOARD_NETWORK_USE_100M_ENET_PORT) || !BOARD_NETWORK_USE_100M_ENET_PORT) && \
    defined(BOARD_INITENET1GPINS_PHY_INTR_PERIPHERAL)
#define EXAMPLE_PHY_INT_PORT BOARD_INITENET1GPINS_PHY_INTR_PERIPHERAL
#elif defined(BOARD_INITENETPINS_PHY_INTR_PERIPHERAL)
#define EXAMPLE_PHY_INT_PORT BOARD_INITENETPINS_PHY_INTR_PERIPHERAL
#elif defined(BOARD_INITPINS_PHY_INTR_PERIPHERAL)
#define EXAMPLE_PHY_INT_PORT BOARD_INITPINS_PHY_INTR_PERIPHERAL
#else
#error "Interrupt-based link-state detection was enabled on an unsupported board."
#endif
#endif // #ifndef EXAMPLE_PHY_INT_PORT

#ifndef EXAMPLE_PHY_INT_PIN
#if (!defined(BOARD_NETWORK_USE_100M_ENET_PORT) || !BOARD_NETWORK_USE_100M_ENET_PORT) && \
    defined(BOARD_INITENET1GPINS_PHY_INTR_CHANNEL)
#define EXAMPLE_PHY_INT_PIN BOARD_INITENET1GPINS_PHY_INTR_CHANNEL
#elif defined(BOARD_INITENETPINS_PHY_INTR_CHANNEL)
#define EXAMPLE_PHY_INT_PIN BOARD_INITENETPINS_PHY_INTR_CHANNEL
#elif defined(BOARD_INITPINS_PHY_INTR_CHANNEL)
#define EXAMPLE_PHY_INT_PIN BOARD_INITPINS_PHY_INTR_CHANNEL
#else
#error "Interrupt-based link-state detection was enabled on an unsupported board."
#endif
#endif // #ifndef EXAMPLE_PHY_INT_PIN
#endif // #if ETH_LINK_POLLING_INTERVAL_MS == 0

#define TASK_PRIORITY DEFAULT_THREAD_PRIO

static netif_ext_callback_t linkStatusCallbackInfo;

static StackType_t IdleTaskStack[configMINIMAL_STACK_SIZE];

static StaticTask_t IdleTaskTCB;

static StackType_t TimerTaskStack[configMINIMAL_STACK_SIZE];

static StaticTask_t TimerTaskTCB;

static uint8_t    sendTCPBuf[MB_TCP_BUF_SIZE];

static modbus_tcp_stream_t receiveStream;

struct tcp_pcb *tcpPcb;

uint16_t mbTCPWriteLen = 0;

char input_ip[16];

int ip_addr[4];

typedef enum {
    TCP_CLIENT_DISCONNECTED,
    TCP_CLIENT_CONNECTING,
    TCP_CLIENT_CONNECTED
} tcp_client_state_t;

static tcp_client_state_t clientState;
static bool requestPending;
static uint16_t transactionId;
static uint32_t connectionStarted;
static uint32_t requestStarted;
static uint32_t lastAttempt;
static uint32_t lastCommand;
static uint8_t nextCommand;

#define TCP_CONNECT_TIMEOUT_MS 5000U
#define MODBUS_RESPONSE_TIMEOUT_MS 3000U
#define MODBUS_COMMAND_INTERVAL_MS 1000U
/*******************************************************************************
 * Variables
 ******************************************************************************/
/* PHY operation. */

static phy_handle_t phyHandle;

/*******************************************************************************
 * Code
 ******************************************************************************/

void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
                                   StackType_t **ppxIdleTaskStackBuffer,
                                   uint32_t *pulIdleTaskStackSize)
{
    *ppxIdleTaskTCBBuffer   = &IdleTaskTCB;
    *ppxIdleTaskStackBuffer = &IdleTaskStack[0];
    *pulIdleTaskStackSize   = configMINIMAL_STACK_SIZE;
}

void vApplicationGetTimerTaskMemory(StaticTask_t **ppxTimerTaskTCBBuffer,
                                    StackType_t **ppxTimerTaskStackBuffer,
                                    uint32_t *pulTimerTaskStackSize)
{
    *ppxTimerTaskTCBBuffer   = &TimerTaskTCB;
    *ppxTimerTaskStackBuffer = &TimerTaskStack[0];
    *pulTimerTaskStackSize   = configMINIMAL_STACK_SIZE;
}

/*!
 * @brief Link status callback - prints link status events.
 */
static void linkStatusCallback(struct netif *netif_, netif_nsc_reason_t reason, const netif_ext_callback_args_t *args)
{
    if (reason != LWIP_NSC_LINK_CHANGED)
        return;

    PRINTF("[LINK STATE] netif=%d, state=%s", netif_->num, args->link_changed.state ? "up" : "down");

    if (args->link_changed.state)
    {
        char *speedStr;
        switch (ethernetif_get_link_speed(netif_))
        {
            case kPHY_Speed10M:
                speedStr = "10M";
                break;
            case kPHY_Speed100M:
                speedStr = "100M";
                break;
            case kPHY_Speed1000M:
                speedStr = "1000M";
                break;
            default:
                speedStr = "N/A";
                break;
        }

        char *duplexStr;
        switch (ethernetif_get_link_duplex(netif_))
        {
            case kPHY_HalfDuplex:
                duplexStr = "half";
                break;
            case kPHY_FullDuplex:
                duplexStr = "full";
                break;
            default:
                duplexStr = "N/A";
                break;
        }

        PRINTF(", speed=%s_%s", speedStr, duplexStr);
    }

    PRINTF("\r\n");
}

int check_ip_addr(char *ip)
{
    ip4_addr_t parsed;
    unsigned int dots = 0;
    size_t length;

    if (ip == NULL || (length = strlen(ip)) == 0 || length >= sizeof(input_ip))
    {
        return -1;
    }
    for (size_t index = 0; index < length; ++index)
    {
        if (ip[index] == '.')
        {
            ++dots;
        }
        else if (ip[index] < '0' || ip[index] > '9')
        {
            return -1;
        }
        else if ((index == 0 || ip[index - 1] == '.') && ip[index] == '0' &&
                 index + 1 < length && ip[index + 1] != '.')
        {
            return -1;
        }
    }
    if (dots != 3 || !ip4addr_aton(ip, &parsed) || ip4_addr_isany_val(parsed))
    {
        return -1;
    }
    ip_addr[0] = ip4_addr1(&parsed);
    ip_addr[1] = ip4_addr2(&parsed);
    ip_addr[2] = ip4_addr3(&parsed);
    ip_addr[3] = ip4_addr4(&parsed);
    return 0;
}

/**
 * Modbus Client write holding register function.	
 * @param addr holding register addr	
 * @param data write holding register data					
 * @return result
 */
err_t eMBMasterRegHoldingCB(uint16_t addr, uint16_t data)
{
    ++transactionId;
    sendTCPBuf[MB_TCP_TRANSACTION_HIGH] = transactionId >> 8;
    sendTCPBuf[MB_TCP_TRANSACTION_LOW] = transactionId & 0xFF;
    sendTCPBuf[MB_TCP_PROTOCOL_HIGH] = 0x0;
    sendTCPBuf[MB_TCP_PROTOCOL_LOW] = 0x0;
    sendTCPBuf[MB_TCP_LENGTH_HIGH] = 6 >> 8;
    sendTCPBuf[MB_TCP_LENGTH_LOW] = 6 & 0xFF;
    sendTCPBuf[MB_TCP_UID] = 0x1;
    sendTCPBuf[MB_TCP_FUNCTION_CODE] = MB_FUNC_WRITE_REGISTER;
    sendTCPBuf[MB_TCP_START_ADDR_HIGH] = ( uint8_t )( addr >> 8 );
    sendTCPBuf[MB_TCP_START_ADDR_LOW] = ( uint8_t )( addr & 0xFF );
    sendTCPBuf[MB_TCP_LED_DATA_HIGH] = ( uint8_t )( data >> 8 );
    sendTCPBuf[MB_TCP_LED_DATA_LOW] = ( uint8_t )( data & 0xFF );
    mbTCPWriteLen = 12;

    return ERR_OK;
}

/**
 * Modbus Client write LED status function.	
 * @param addr LED addr	
 * @param data write LED status data					
 * @return result
 */
err_t eMBMasterWriteLEDCB(uint16_t addr, uint16_t data)
{
    ++transactionId;
    sendTCPBuf[MB_TCP_TRANSACTION_HIGH] = transactionId >> 8;
    sendTCPBuf[MB_TCP_TRANSACTION_LOW] = transactionId & 0xFF;
    sendTCPBuf[MB_TCP_PROTOCOL_HIGH] = 0x0;
    sendTCPBuf[MB_TCP_PROTOCOL_LOW] = 0x0;
    sendTCPBuf[MB_TCP_LENGTH_HIGH] = 6 >> 8;
    sendTCPBuf[MB_TCP_LENGTH_LOW] = 6 & 0xFF;
    sendTCPBuf[MB_TCP_UID] = 0x1;
    sendTCPBuf[MB_TCP_FUNCTION_CODE] = MB_FUNC_WRITE_LED_STATUS;
    sendTCPBuf[MB_TCP_START_ADDR_HIGH] = ( uint8_t )( addr >> 8 );
    sendTCPBuf[MB_TCP_START_ADDR_LOW] = ( uint8_t )( addr & 0xFF );
    sendTCPBuf[MB_TCP_LED_DATA_HIGH] = ( uint8_t )( data >> 8 );
    sendTCPBuf[MB_TCP_LED_DATA_LOW] = ( uint8_t )( data & 0xFF );
    mbTCPWriteLen = 12;

    return ERR_OK;
}

static err_t tcp_client_close(void)
{
    struct tcp_pcb *pcb = tcpPcb;
    tcpPcb = NULL;
    clientState = TCP_CLIENT_DISCONNECTED;
    requestPending = false;
    modbus_tcp_stream_reset(&receiveStream);
    if (pcb != NULL)
    {
        tcp_recv(pcb, NULL);
        tcp_err(pcb, NULL);
        tcp_arg(pcb, NULL);
        if (tcp_close(pcb) != ERR_OK)
        {
            tcp_abort(pcb);
            return ERR_ABRT;
        }
    }
    return ERR_OK;
}

static void tcp_client_error(void *arg, err_t err)
{
    if (arg == tcpPcb)
    {
        tcpPcb = NULL;
        clientState = TCP_CLIENT_DISCONNECTED;
        requestPending = false;
        modbus_tcp_stream_reset(&receiveStream);
    }
}

static err_t tcp_recv_callback( void *pvArg, struct tcp_pcb *pxPCB, struct pbuf *p, err_t xErr)
{
    uint16_t frameLen;
    uint16_t i;

    if (xErr != ERR_OK)
    {
        return xErr;
    }
    if (p == NULL)
    {
        return tcp_client_close();
    }
    tcp_recved(pxPCB, p->tot_len);
    for (const struct pbuf *part = p; part != NULL; part = part->next)
    {
        const uint8_t *payload = part->payload;
        for (uint16_t index = 0; index < part->len; ++index)
        {
            int complete = modbus_tcp_stream_push(&receiveStream, payload[index]);
            if (complete < 0)
            {
                modbus_tcp_stream_reset(&receiveStream);
                pbuf_free(p);
                return tcp_client_close();
            }
            if (complete)
            {
                frameLen = receiveStream.used;
                const uint8_t *frame = receiveStream.data;
                bool matches = requestPending && frame[0] == sendTCPBuf[0] &&
                               frame[1] == sendTCPBuf[1] && frame[6] == sendTCPBuf[6];
                if (matches && frameLen == 9U && frame[7] == (sendTCPBuf[7] | 0x80U))
                {
                    PRINTF("Modbus exception: %u\r\n", frame[8]);
                    requestPending = false;
                    nextCommand = (nextCommand + 1U) % 4U;
                }
                else if (matches && frameLen == mbTCPWriteLen &&
                         memcmp(frame + 7, sendTCPBuf + 7, mbTCPWriteLen - 7U) == 0)
                {
                    for (i = 0; i < frameLen; ++i)
                    {
                        PRINTF("%d ", frame[i]);
                    }
                    PRINTF("\r\n");
                    requestPending = false;
                    nextCommand = (nextCommand + 1U) % 4U;
                }
                modbus_tcp_stream_reset(&receiveStream);
            }
        }
    }

    pbuf_free(p);

    return ERR_OK;
}

static err_t tcp_conn(void *arg, struct tcp_pcb *pcb, err_t err)
{
    if (err != ERR_OK) return tcp_client_close();
    clientState = TCP_CLIENT_CONNECTED;
    tcp_recv(pcb, tcp_recv_callback);

    return ERR_OK;
}

err_t tcp_client_init(void)
{
    ip_addr_t serverIp;
    err_t err;

    IP4_ADDR(&serverIp, ip_addr[0], ip_addr[1], ip_addr[2], ip_addr[3]);

    tcpPcb = tcp_new();
    if (tcpPcb == NULL) return ERR_MEM;
    tcp_arg(tcpPcb, tcpPcb);
    tcp_err(tcpPcb, tcp_client_error);
    err = tcp_bind(tcpPcb, IP_ADDR_ANY, MODBUS_TCP_CLIENT_PORT);
    if (err != ERR_OK)
    {
        tcp_client_close();
        return err;
    }
    clientState = TCP_CLIENT_CONNECTING;
    connectionStarted = sys_now();
    err = tcp_connect(tcpPcb, &serverIp, MODBUS_TCP_SERVER_PORT, tcp_conn);
    if (err != ERR_OK)
    {
        tcp_client_close();
    }
    return err;
}

static void tcp_client_service(uint32_t now)
{
    static const uint16_t addresses[] = {0, 1, 0, 1};
    static const uint16_t values[] = {1, 1, 0, 0};
    if ((clientState == TCP_CLIENT_CONNECTING && now - connectionStarted >= TCP_CONNECT_TIMEOUT_MS) ||
        (requestPending && now - requestStarted >= MODBUS_RESPONSE_TIMEOUT_MS))
    {
        tcp_client_close();
    }
    if (clientState == TCP_CLIENT_DISCONNECTED)
    {
        if (now - lastAttempt >= MODBUS_COMMAND_INTERVAL_MS)
        {
            lastAttempt = now;
            (void)tcp_client_init();
        }
        return;
    }
    if (clientState != TCP_CLIENT_CONNECTED || requestPending ||
        now - lastCommand < MODBUS_COMMAND_INTERVAL_MS)
    {
        return;
    }
    eMBMasterWriteLEDCB(addresses[nextCommand], values[nextCommand]);
    PRINTF("%s LED%u\r\n", values[nextCommand] ? "Enable" : "Disable", addresses[nextCommand] + 1U);
    if (tcp_write(tcpPcb, sendTCPBuf, mbTCPWriteLen, TCP_WRITE_FLAG_COPY) != ERR_OK)
    {
        tcp_client_close();
        return;
    }
    requestPending = true;
    requestStarted = lastCommand = now;
    tcp_output(tcpPcb);
}

static void modbus_task(void *arg)
{
    struct netif *netif = (struct netif *)arg;
    struct dhcp *dhcp;
    int Time_dhcp=0;

    /* Wait for address from DHCP */
    PRINTF("FOR TASK ETH Get IP address from DHCP...\r\n");

    do {
        if (netif_is_up(netif))
    {
        dhcp = netif_dhcp_data(netif);
    } else {
        dhcp = NULL;
    }
        sys_msleep(20U);
        Time_dhcp++;
    } while ((dhcp == NULL) || (dhcp->state != DHCP_STATE_BOUND)|| Time_dhcp <= 30);

    PRINTF("\r\nIPv4 Address : %s\r\n", ipaddr_ntoa(&netif->ip_addr));
    PRINTF("IPv4 Subnet mask : %s\r\n", ipaddr_ntoa(&netif->netmask));
    PRINTF("IPv4 Gateway : %s\r\n\r\n", ipaddr_ntoa(&netif->gw));

    for( ;; ) {
        sys_msleep(100U);
        LOCK_TCPIP_CORE();
        tcp_client_service(sys_now());
        UNLOCK_TCPIP_CORE();
    }
}

/*!
 * @brief Initializes lwIP stack.
 */
static void stack_init(void *arg)
{
    static struct netif netif;
    ethernetif_config_t enet_config = {
        .phyHandle   = &phyHandle,
        .phyAddr     = EXAMPLE_PHY_ADDRESS,
        .phyOps      = EXAMPLE_PHY_OPS,
        .phyResource = EXAMPLE_PHY_RESOURCE,
        .srcClockHz  = EXAMPLE_CLOCK_FREQ,
#ifdef configMAC_ADDR
        .macAddress = configMAC_ADDR,
#endif
#if ETH_LINK_POLLING_INTERVAL_MS == 0
        .phyIntGpio    = EXAMPLE_PHY_INT_PORT,
        .phyIntGpioPin = EXAMPLE_PHY_INT_PIN
#endif
    };

    LWIP_UNUSED_ARG(arg);

    /* Set MAC address. */
#ifndef configMAC_ADDR
    (void)SILICONID_ConvertToMacAddr(&enet_config.macAddress);
#endif

    HAL_GpioPreInit();

    tcpip_init(NULL, NULL);

    LOCK_TCPIP_CORE();
    netif_add_ext_callback(&linkStatusCallbackInfo, linkStatusCallback);
    UNLOCK_TCPIP_CORE();

    netifapi_netif_add(&netif, NULL, NULL, NULL, &enet_config, EXAMPLE_NETIF_INIT_FN, tcpip_input);
    netifapi_netif_set_default(&netif);
    netifapi_netif_set_up(&netif);

    while (ethernetif_wait_linkup(&netif, 5000) != ERR_OK)
    {
        PRINTF("PHY Auto-negotiation failed. Please check the cable connection and link partner setting.\r\n");
    }

    netifapi_dhcp_start(&netif);

    PRINTF("\r\n************************************************\r\n");
    PRINTF(" Modbus TCP example\r\n");
    PRINTF("************************************************\r\n");

    if (sys_thread_new("modbus_task", modbus_task, &netif, INIT_THREAD_STACKSIZE, TASK_PRIORITY) == NULL)
    {
        LWIP_ASSERT("modbus_task(): Task creation failed.", 0);
    }

    vTaskDelete(NULL);
}

/*!
 * @brief Main function.
 */
int main(void)
{
    BOARD_InitHardware();

    PRINTF("Please input Modbus Server ip address(for example 192.168.1.2):\r\n");
    PRINTF("Note: don't use backspace key or space key!\r\n");
    while (1)
    {
        SCANF("%15s", input_ip);
        PRINTF("Modbus Server ip: %s\r\n", input_ip);
        if (check_ip_addr(input_ip) == 0)
        {
            break;
        }
        PRINTF("Please input valid ip address!\r\n");
    }
    
    /* Initialize lwIP from thread */
    if (sys_thread_new("stack_init", stack_init, NULL, INIT_THREAD_STACKSIZE, TASK_PRIORITY) == NULL)
    {
        LWIP_ASSERT("stack_init(): Task creation failed.", 0);
    }

    /* run RTOS */
    vTaskStartScheduler();
    return 0;
}

