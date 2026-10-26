/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _SPI_FLR_LOOPBACK_OPS_H_
#define _SPI_FLR_LOOPBACK_OPS_H_

#include "app.h"

/* SPI leader operations used by the FLEXSPI_FLR loopback protocol. */

status_t leader_send_mailbox(EXAMPLE_LEADER_TYPE *base, uint8_t index, uint32_t value);
status_t leader_get_mailbox(EXAMPLE_LEADER_TYPE *base, uint8_t index, uint32_t *value);
status_t leader_status_get(EXAMPLE_LEADER_TYPE *base, uint32_t *value);
status_t leader_read_memory(EXAMPLE_LEADER_TYPE *base, uint32_t dstAddr, const uint32_t *src, uint32_t length);
status_t leader_write_memory(EXAMPLE_LEADER_TYPE *base, uint32_t dstAddr, const uint32_t *src, uint32_t length);
status_t leader_init(EXAMPLE_LEADER_TYPE *base);

#endif /* _SPI_FLR_LOOPBACK_OPS_H_ */
