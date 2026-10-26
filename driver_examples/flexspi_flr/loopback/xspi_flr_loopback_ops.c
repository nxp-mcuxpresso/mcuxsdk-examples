/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_xspi.h"
#include "app.h"
#include "spi_flr_loopback_ops.h"
#include "fsl_debug_console.h"

/*******************************************************************************
 * Variables
 *****************************************************************************/
extern xspi_device_config_t deviceconfig;
extern const uint32_t customLUT[CUSTOM_LUT_LENGTH];

static xspi_sfp_mdad_config_t s_loopMdadConfig = {
    .tgMdad[0] = {.assignIsValid = true,  .enableDescriptorLock = false, .maskType = 0U,
                  .mask = 0U, .masterIdReference = 0U, .secureAttribute = kXSPI_AttributeMasterNonsecureSecureBoth},
    .tgMdad[1] = {.assignIsValid = true,  .enableDescriptorLock = false, .maskType = 0U,
                  .mask = 0U, .masterIdReference = 0U, .secureAttribute = kXSPI_AttributeMasterNonsecureSecureBoth},
};
static xspi_sfp_frad_config_t s_loopFradConfig = {
    .fradConfig[0] = {.startAddress = EXAMPLE_LEADER_AMBA_BASE,
                      .endAddress = EXAMPLE_LEADER_AMBA_BASE + 0xFFFFU,
                      .tg0MasterAccess = 0x7U, .tg1MasterAccess = 0x7U, .assignIsValid = true,
                      .descriptorLock = kXSPI_DescriptorLockDisabled,
                      .exclusiveAccessLock = kXSPI_ExclusiveAccessLockDisabled},
};

/*******************************************************************************
 * Code
 ******************************************************************************/
static uint8_t get_lut_seqIndex(uint8_t cmd_type)
{
    if (cmd_type == (uint8_t)READ_REG_STATUS)
    {
        return FOLLOWER_CMD_LUT_SEQ_IDX_READ_REG_STATUS(EXAMPLE_FLEXSPI_SLV_MODE);
    }
    else if (cmd_type == (uint8_t)READ_MEMORY)
    {
        return FOLLOWER_CMD_LUT_SEQ_IDX_READ_MEMORY(EXAMPLE_FLEXSPI_SLV_MODE);
    }
    else if (cmd_type == (uint8_t)SEND_MAILBOX)
    {
        return FOLLOWER_CMD_LUT_SEQ_IDX_SEND_MAILBOX(EXAMPLE_FLEXSPI_SLV_MODE);
    }
    else if (cmd_type == (uint8_t)WRITE_MEMORY)
    {
        return FOLLOWER_CMD_LUT_SEQ_IDX_WRITE_MEMORY(EXAMPLE_FLEXSPI_SLV_MODE);
    }
    else
    {
        assert(false);
        return 0xFF;
    }
}

status_t leader_send_mailbox(XSPI_Type *base, uint8_t index, uint32_t value)
{
    xspi_transfer_t flashXfer = {0};

    /* Send a mailbox. */
    flashXfer.deviceAddress = EXAMPLE_LEADER_AMBA_BASE + 0x40U + (uint32_t)index * 4U;
    flashXfer.cmdType       = kXSPI_Write;
    flashXfer.seqIndex      = get_lut_seqIndex(SEND_MAILBOX);
    flashXfer.targetGroup   = kXSPI_TargetGroup0;
    flashXfer.data          = &value;
    flashXfer.dataSize      = 4;

    return XSPI_TransferBlocking(base, &flashXfer);
}

status_t leader_get_mailbox(XSPI_Type *base, uint8_t index, uint32_t *value)
{
    xspi_transfer_t flashXfer = {0};

    flashXfer.deviceAddress = EXAMPLE_LEADER_AMBA_BASE + 0x40U + (uint32_t)index * 4U;
    flashXfer.cmdType       = kXSPI_Read;
    flashXfer.seqIndex      = get_lut_seqIndex(READ_REG_STATUS);
    flashXfer.targetGroup   = kXSPI_TargetGroup0;
    flashXfer.data          = value;
    flashXfer.dataSize      = 4;

    return XSPI_TransferBlocking(base, &flashXfer);
}

status_t leader_status_get(XSPI_Type *base, uint32_t *value)
{
    xspi_transfer_t flashXfer = {0};

    flashXfer.deviceAddress = EXAMPLE_LEADER_AMBA_BASE + 0x30;
    flashXfer.cmdType       = kXSPI_Read;
    flashXfer.seqIndex      = get_lut_seqIndex(READ_REG_STATUS);
    flashXfer.targetGroup   = kXSPI_TargetGroup0;
    flashXfer.data          = value;
    flashXfer.dataSize      = 4;

    return XSPI_TransferBlocking(base, &flashXfer);
}

status_t leader_read_memory(XSPI_Type *base, uint32_t dstAddr, const uint32_t *src, uint32_t length)
{
    status_t status;
    xspi_transfer_t flashXfer = {0};

    flashXfer.deviceAddress = EXAMPLE_LEADER_AMBA_BASE + dstAddr;
    flashXfer.cmdType       = kXSPI_Read;
    flashXfer.seqIndex      = get_lut_seqIndex(READ_MEMORY);
    flashXfer.targetGroup   = kXSPI_TargetGroup0;
    flashXfer.data          = (uint32_t *)(uint32_t)src;
    flashXfer.dataSize      = length;

    status = XSPI_TransferBlocking(base, &flashXfer);
    if (status != kStatus_Success)
    {
        return status;
    }

    /* Flush AHB buffers so a subsequent access re-fetches fresh data. */
    XSPI_SoftwareReset(base);

    return status;
}

status_t leader_write_memory(XSPI_Type *base, uint32_t dstAddr, const uint32_t *src, uint32_t length)
{
    xspi_transfer_t flashXfer = {0};
    status_t status;

    flashXfer.deviceAddress = EXAMPLE_LEADER_AMBA_BASE + dstAddr;
    flashXfer.cmdType       = kXSPI_Write;
    flashXfer.seqIndex      = get_lut_seqIndex(WRITE_MEMORY);
    flashXfer.targetGroup   = kXSPI_TargetGroup0;
    flashXfer.data          = (uint32_t *)(uint32_t)src;
    flashXfer.dataSize      = length;

    status = XSPI_TransferBlocking(base, &flashXfer);
    if (status != kStatus_Success)
    {
        return status;
    }

    /* Flush AHB buffers so a subsequent access re-fetches fresh data. */
    XSPI_SoftwareReset(base);

    return status;
}

status_t leader_init(XSPI_Type *base)
{
    xspi_config_t config = {0};
    static xspi_ip_access_config_t s_ipAccessConfig;
    /* static: keep this LUT buffer off the stack. */
    static uint32_t tempLUT[CUSTOM_LUT_LENGTH];

    /* Copy the LUT to RAM: a LUT update can corrupt the read sequence (LUT[0]). */
    (void)memcpy(tempLUT, customLUT, sizeof(tempLUT));

    /* Attach the permissive SFP descriptors (see s_loopMdadConfig). The timeout
     * values must also be non-zero, else the SFAR/arbitration write times out. */
    config.ptrIpAccessConfig = &s_ipAccessConfig;
    XSPI_GetDefaultConfig(&config);
    config.ptrIpAccessConfig->ptrSfpMdadConfig               = &s_loopMdadConfig;
    config.ptrIpAccessConfig->ptrSfpFradConfig               = &s_loopFradConfig;
    config.ptrIpAccessConfig->sfpArbitrationLockTimeoutValue = 0xFFFFFFUL;
    config.ptrIpAccessConfig->ipAccessTimeoutValue           = 0xFFFFFFFFUL;

    XSPI_Init(base, &config);
    (void)XSPI_SetDeviceConfig(base, &deviceconfig);
    XSPI_UpdateLUT(base, 0, tempLUT, CUSTOM_LUT_LENGTH);
    XSPI_SoftwareReset(base);

    return kStatus_Success;
}
