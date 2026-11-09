/*
 * Copyright 2025-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdio.h>
#include <string.h>
#include "stdint.h"
#include "app.h"

#include "lwip/api.h"
#include "lwip/tcp.h"

#include "mb.h"
#include "mbport.h"
#include "modbus_tcp_stream.h"
#include "FreeRTOS.h"
#include "queue.h"

#define MODBUS_REQUEST_QUEUE_LENGTH 4U

typedef struct {
    uint16_t length;
    uint8_t data[MODBUS_TCP_ADU_SIZE];
} modbus_request_t;

/* ----------------------- Static variables ---------------------------------*/
typedef struct {
    struct tcp_pcb *server_pcb;
    struct tcp_pcb *active_client;
    uint8_t buffer[MAX_BUFFER_SIZE];
    modbus_tcp_stream_t receive_stream;
    QueueHandle_t requests;
    uint32_t connection_generation;
    uint32_t request_generation;
    uint8_t request_active;
    uint8_t request_notified;
} network_context_t;

static network_context_t net_ctx = {0};

/* ----------------------- Static functions ---------------------------------*/
static err_t prvxMBTCPPortReceive(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t err);
static void prvvMBTCPPortError(void *arg, err_t err);
static err_t accept_connection(void *arg, struct tcp_pcb *new_pcb, err_t err);

static void prvScheduleRequest(void) {
    if (!net_ctx.request_active && !net_ctx.request_notified &&
        uxQueueMessagesWaiting(net_ctx.requests) != 0) {
        net_ctx.request_notified = xMBPortEventPost(EV_FRAME_RECEIVED);
    }
}

/* ----------------------- Begin implementation -----------------------------*/
int8_t xMBTCPPortInit(uint16_t port) {
    struct tcp_pcb *temp_pcb;
    uint16_t listen_port = port ? port : TCP_PORT_DEFAULT;

    if (net_ctx.requests == NULL) {
        net_ctx.requests = xQueueCreate(MODBUS_REQUEST_QUEUE_LENGTH, sizeof(modbus_request_t));
        if (net_ctx.requests == NULL) return 0;
    }
    temp_pcb = tcp_new();
    if (!temp_pcb) return 0;
 
    if (tcp_bind(temp_pcb, IP_ADDR_ANY, listen_port) != ERR_OK) {
        tcp_close(temp_pcb);
        return 0;
    }
 
    net_ctx.server_pcb = tcp_listen(temp_pcb);
    if (!net_ctx.server_pcb) {
        tcp_close(temp_pcb);
        return 0;
    }
 
    tcp_accept(net_ctx.server_pcb, accept_connection);
    return 1;
}

static err_t prvvMBPortReleaseClient(struct tcp_pcb *pcb) {
    if (!pcb) return ERR_OK;

    if (pcb != net_ctx.server_pcb) {
        tcp_recv(pcb, NULL);
        tcp_err(pcb, NULL);
        tcp_arg(pcb, NULL);
    }
    if (pcb == net_ctx.active_client) {
        net_ctx.active_client = NULL;
        modbus_tcp_stream_reset(&net_ctx.receive_stream);
        xQueueReset(net_ctx.requests);
        ++net_ctx.connection_generation;
    }
    if (pcb == net_ctx.server_pcb) {
        net_ctx.server_pcb = NULL;
    }
    if (tcp_close(pcb) != ERR_OK) {
        tcp_abort(pcb);
        return ERR_ABRT;
    }
    return ERR_OK;
}

void vMBTCPPortDisable( void )
{
    prvvMBPortReleaseClient( net_ctx.active_client );
}

err_t accept_connection(void *arg, struct tcp_pcb *new_pcb, err_t err) {
    if (err != ERR_OK) return err;
    
    if (!net_ctx.active_client) {
        net_ctx.active_client = new_pcb;
        ++net_ctx.connection_generation;
        modbus_tcp_stream_reset(&net_ctx.receive_stream);

        tcp_recv(new_pcb, prvxMBTCPPortReceive);
        tcp_err(new_pcb, prvvMBTCPPortError);
        tcp_arg(new_pcb, new_pcb);
        
        return ERR_OK;
    }
    
    return prvvMBPortReleaseClient(new_pcb);
}

err_t prvxMBTCPPortReceive(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t err) {
    if (err != ERR_OK) return err;
    if (!p) {
        return prvvMBPortReleaseClient(pcb);
    }
 
    tcp_recved(pcb, p->tot_len);
    for (const struct pbuf *part = p; part != NULL; part = part->next) {
        const uint8_t *payload = part->payload;
        for (uint16_t index = 0; index < part->len; ++index) {
            int complete = modbus_tcp_stream_push(&net_ctx.receive_stream, payload[index]);
            if (complete < 0) {
                pbuf_free(p);
                return prvvMBPortReleaseClient(pcb);
            }
            if (complete) {
                modbus_request_t request;
                request.length = net_ctx.receive_stream.used;
                memcpy(request.data, net_ctx.receive_stream.data, request.length);
                if (xQueueSend(net_ctx.requests, &request, 0) != pdTRUE) {
                    pbuf_free(p);
                    return prvvMBPortReleaseClient(pcb);
                }
                modbus_tcp_stream_reset(&net_ctx.receive_stream);
                prvScheduleRequest();
            }
        }
    }
 
    pbuf_free(p);
    return ERR_OK;
}

int8_t xMBTCPPortGetRequest( uint8_t ** ppucMBTCPFrame, uint16_t * usTCPLength )
{
    modbus_request_t request;
    int8_t result = 0;
    sys_lock_tcpip_core();
    net_ctx.request_notified = 0;
    if (!net_ctx.request_active && net_ctx.active_client &&
        xQueueReceive(net_ctx.requests, &request, 0) == pdTRUE) {
        memcpy(net_ctx.buffer, request.data, request.length);
        net_ctx.request_generation = net_ctx.connection_generation;
        net_ctx.request_active = 1;
        *ppucMBTCPFrame = net_ctx.buffer;
        *usTCPLength = request.length;
        result = 1;
    }
    sys_unlock_tcpip_core();
    return result;
}

void prvvMBTCPPortError(void *arg, err_t err) {
    if (arg == net_ctx.active_client) {
        net_ctx.active_client = NULL;
        xQueueReset(net_ctx.requests);
        ++net_ctx.connection_generation;
        modbus_tcp_stream_reset(&net_ctx.receive_stream);
    }
}
 
int8_t xMBTCPPortSendResponse(const uint8_t *data, uint16_t length) {
    int8_t result = 0;

    /* Lock tcp core */
    sys_lock_tcpip_core();

    if (net_ctx.request_active && net_ctx.active_client &&
        net_ctx.request_generation == net_ctx.connection_generation) {
        if (tcp_sndbuf(net_ctx.active_client) >= length &&
            tcp_write(net_ctx.active_client, data, length, NETCONN_COPY) == ERR_OK) {
            tcp_output(net_ctx.active_client);
            result = 1;
        } else {
            prvvMBPortReleaseClient(net_ctx.active_client);
        }
    }
    net_ctx.request_active = 0;
    prvScheduleRequest();

    /* Unlock tcp core */
    sys_unlock_tcpip_core();

    return result;
}

void vMBTCPPortClose(void) {
    prvvMBPortReleaseClient(net_ctx.active_client);
    prvvMBPortReleaseClient(net_ctx.server_pcb);
}

