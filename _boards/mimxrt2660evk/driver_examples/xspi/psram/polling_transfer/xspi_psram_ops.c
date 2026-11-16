/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_xspi.h"
#include "fsl_llc.h"
#include "app.h"
#include <assert.h>
#include <string.h>

static xspi_device_ddr_config_t s_deviceDdrConfig = {
    .ddrDataAlignedClk         = kXSPI_DDRDataAlignedWith2xInternalRefClk,
    .enableByteSwapInOctalMode = false,
    .enableDdr                 = true,
};

static xspi_device_config_t s_deviceConfig = {
    .xspiRootClk                                              = 500000000U,
    .enableCknPad                                             = false,
    .deviceInterface                                          = kXSPI_HyperBus,
    .interfaceSettings.hyperBusSettings.x16Mode               = kXSPI_x16ModeEnabledOnlyData,
    .interfaceSettings.hyperBusSettings.enableVariableLatency = true,
    .interfaceSettings.hyperBusSettings.forceBit10To1         = false,
    .interfaceSettings.hyperBusSettings.pageSize              = 1024U,
    .CSHoldTime                                               = 2U,
    .CSSetupTime                                              = 2U,
    .sampleClkConfig.sampleClkSource                          = kXSPI_SampleClkFromExternalDQS,
#if defined(FSL_FEATURE_XSPI_HAS_DQS_LAT_EN) && FSL_FEATURE_XSPI_HAS_DQS_LAT_EN
    .sampleClkConfig.enableDQSLatency = false,
#endif
    .sampleClkConfig.dllConfig.dllMode     = kXSPI_AutoUpdateMode,
    .sampleClkConfig.dllConfig.useRefValue = true,
    .sampleClkConfig.dllConfig.enableCdl8  = true,
    .addrMode                              = kXSPI_Device4ByteAddressable,
    .columnAddrWidth                       = 3U,
    .enableCASInterleaving                 = false,
    .deviceSize                            = {0x4000U, 0x4000U},
    .ptrDeviceRegInfo                      = NULL,
    .ptrDeviceDdrConfig                    = &s_deviceDdrConfig,
};

static xspi_sfp_mdad_config_t s_sfpMdadConfig = {
    .tgMdad =
        {
            {
                .assignIsValid        = true,
                .enableDescriptorLock = false,
                .maskType             = kXSPI_MdadMaskTypeAnd,
                .mask                 = 0U,
                .masterIdReference    = 0U,
                .secureAttribute      = kXSPI_AttributeMasterNonsecureSecureBoth,
            },
            {
                .assignIsValid        = true,
                .enableDescriptorLock = false,
                .maskType             = kXSPI_MdadMaskTypeAnd,
                .mask                 = 0U,
                .masterIdReference    = 0U,
                .secureAttribute      = kXSPI_AttributeMasterNonsecureSecureBoth,
            },
        },
};

static xspi_sfp_frad_config_t s_sfpFradConfig = {
    .fradConfig =
        {
            {
                .startAddress        = 0x80000000U,
                .endAddress          = 0x8FFF0000U,
                .tg0MasterAccess     = 0x7U,
                .tg1MasterAccess     = 0x7U,
                .assignIsValid       = true,
                .descriptorLock      = kXSPI_DescriptorLockDisabled,
                .exclusiveAccessLock = kXSPI_ExclusiveAccessLockDisabled,
            },
        },
};

static const uint32_t s_customLUT[CUSTOM_LUT_LENGTH] = {
    [5U * HYPERRAM_CMD_LUT_SEQ_IDX_BURST_READ] =
        XSPI_LUT_SEQ(kXSPI_Command_DDR, kXSPI_8PAD, 0xA0, kXSPI_Command_RADDR_DDR, kXSPI_8PAD, 0x18),
    [5U * HYPERRAM_CMD_LUT_SEQ_IDX_BURST_READ + 1U] =
        XSPI_LUT_SEQ(kXSPI_Command_CADDR_DDR, kXSPI_8PAD, 0x10, kXSPI_Command_DUMMY_SDR, kXSPI_8PAD, 6U),
    [5U * HYPERRAM_CMD_LUT_SEQ_IDX_BURST_READ + 2U] =
        XSPI_LUT_SEQ(kXSPI_Command_READ_DDR, kXSPI_8PAD, 0x08, kXSPI_Command_STOP, kXSPI_1PAD, 0U),
    [5U * HYPERRAM_CMD_LUT_SEQ_IDX_BURST_WRITE] =
        XSPI_LUT_SEQ(kXSPI_Command_DDR, kXSPI_8PAD, 0x20, kXSPI_Command_RADDR_DDR, kXSPI_8PAD, 0x18),
    [5U * HYPERRAM_CMD_LUT_SEQ_IDX_BURST_WRITE + 1U] =
        XSPI_LUT_SEQ(kXSPI_Command_CADDR_DDR, kXSPI_8PAD, 0x10, kXSPI_Command_DUMMY_SDR, kXSPI_8PAD, 6U),
    [5U * HYPERRAM_CMD_LUT_SEQ_IDX_BURST_WRITE + 2U] =
        XSPI_LUT_SEQ(kXSPI_Command_WRITE_DDR, kXSPI_8PAD, 0x08, kXSPI_Command_STOP, kXSPI_1PAD, 0U),
    [5U * HYPERRAM_CMD_LUT_SEQ_IDX_REG_READ] =
        XSPI_LUT_SEQ(kXSPI_Command_DDR, kXSPI_8PAD, 0xE0, kXSPI_Command_RADDR_DDR, kXSPI_8PAD, 0x18),
    [5U * HYPERRAM_CMD_LUT_SEQ_IDX_REG_READ + 1U] =
        XSPI_LUT_SEQ(kXSPI_Command_CADDR_DDR, kXSPI_8PAD, 0x10, kXSPI_Command_DUMMY_SDR, kXSPI_8PAD, 6U),
    [5U * HYPERRAM_CMD_LUT_SEQ_IDX_REG_READ + 2U] =
        XSPI_LUT_SEQ(kXSPI_Command_READ_DDR, kXSPI_8PAD, 0x08, kXSPI_Command_STOP, kXSPI_1PAD, 0U),
    [5U * HYPERRAM_CMD_LUT_SEQ_IDX_REG_WRITE] =
        XSPI_LUT_SEQ(kXSPI_Command_DDR, kXSPI_8PAD, 0x60, kXSPI_Command_RADDR_DDR, kXSPI_8PAD, 0x18),
    [5U * HYPERRAM_CMD_LUT_SEQ_IDX_REG_WRITE + 1U] =
        XSPI_LUT_SEQ(kXSPI_Command_CADDR_DDR, kXSPI_8PAD, 0x10, kXSPI_Command_WRITE_DDR, kXSPI_8PAD, 0x08),
    [5U * HYPERRAM_CMD_LUT_SEQ_IDX_REG_WRITE + 2U] =
        XSPI_LUT_SEQ(kXSPI_Command_STOP, kXSPI_1PAD, 0U, kXSPI_Command_STOP, kXSPI_1PAD, 0U),
};

static status_t xspi_hyper_ram_transfer(XSPI_Type *base,
                                        uint32_t deviceAddress,
                                        uint32_t *buffer,
                                        uint32_t length,
                                        xspi_command_type_t command,
                                        uint8_t seqIndex)
{
    xspi_transfer_t transfer = {0};

    transfer.deviceAddress   = deviceAddress;
    transfer.cmdType         = command;
    transfer.seqIndex        = seqIndex;
    transfer.targetGroup     = kXSPI_TargetGroup0;
    transfer.data            = buffer;
    transfer.dataSize        = length;
    transfer.lockArbitration = false;
    return XSPI_TransferBlocking(base, &transfer);
}

static status_t xspi_hyper_ram_optimize_latency(XSPI_Type *base)
{
    union
    {
        uint32_t word;
        uint16_t half[2];
    } cr0 = {0U};
    status_t status;

    status = xspi_hyper_ram_transfer(base, BOARD_XSPI1_AMBA_BASE_DIRECT + (1U << 11U), &cr0.word, sizeof(cr0),
                                     kXSPI_Read, HYPERRAM_CMD_LUT_SEQ_IDX_REG_READ);
    if (status != kStatus_Success)
    {
        return status;
    }

    cr0.half[1] &= ~(1U << 3U);
    cr0.half[0] = (uint16_t)((cr0.half[0] & ~(0x07U << 4U)) | (0x03U << 4U));
    status      = xspi_hyper_ram_transfer(base, BOARD_XSPI1_AMBA_BASE_DIRECT + (1U << 11U), &cr0.word, sizeof(cr0),
                                          kXSPI_Write, HYPERRAM_CMD_LUT_SEQ_IDX_REG_WRITE);
    if (status != kStatus_Success)
    {
        return status;
    }

    status = xspi_hyper_ram_transfer(base, BOARD_XSPI1_AMBA_BASE_DIRECT + (1U << 11U), &cr0.word, sizeof(cr0),
                                     kXSPI_Read, HYPERRAM_CMD_LUT_SEQ_IDX_REG_READ);
    if (status != kStatus_Success)
    {
        return status;
    }
    return ((cr0.half[1] & 0x8U) != 0U) ? kStatus_Fail : kStatus_Success;
}

void xspi_hyper_ram_init(XSPI_Type *base)
{
    xspi_ahb_access_config_t ahbAccessConfig;
    xspi_ahb_write_config_t ahbWriteConfig = {
        .AWRSeqIndex        = HYPERRAM_CMD_LUT_SEQ_IDX_BURST_WRITE,
        .blockRead          = false,
        .blockSequenceWrite = false,
    };
    xspi_ip_access_config_t ipAccessConfig;
    xspi_config_t config;
    uint32_t tempLUT[CUSTOM_LUT_LENGTH];
    uint32_t primask;

    memcpy(tempLUT, s_customLUT, sizeof(tempLUT));
    primask = DisableGlobalIRQ();
    SCB_DisableDCache();
    SCB_DisableICache();
    LLC_CleanInvalidateCache(CMPT__LLC);

    config.ptrAhbAccessConfig = &ahbAccessConfig;
    config.ptrIpAccessConfig  = &ipAccessConfig;
    XSPI_GetDefaultConfig(&config);

    ahbAccessConfig.ahbErrorPayload.highPayload   = 0x5A5A5A5AU;
    ahbAccessConfig.ahbErrorPayload.lowPayload    = 0x5A5A5A5AU;
    ahbAccessConfig.ARDSeqIndex                   = HYPERRAM_CMD_LUT_SEQ_IDX_BURST_READ;
    ahbAccessConfig.enableAHBBufferWriteFlush     = true;
    ahbAccessConfig.enableAHBPrefetch             = true;
    ahbAccessConfig.ptrAhbWriteConfig             = &ahbWriteConfig;
    ipAccessConfig.ipAccessTimeoutValue           = 0xFFFFFFFFU;
    ipAccessConfig.ptrSfpFradConfig               = &s_sfpFradConfig;
    ipAccessConfig.ptrSfpMdadConfig               = &s_sfpMdadConfig;
    ipAccessConfig.sfpArbitrationLockTimeoutValue = 0xFFFFFFU;

    XSPI_Init(base, &config);
    (void)XSPI_SetDeviceConfig(base, &s_deviceConfig);

    XSPI_UpdateLUT(base, 0U, tempLUT, CUSTOM_LUT_LENGTH);
    (void)XSPI_UpdateDeviceAddrMode(base, kXSPI_DeviceByteAddressable);

    xspi_hyper_ram_optimize_latency(base);
    (void)XSPI_UpdateDeviceAddrMode(base, kXSPI_Device4ByteAddressable);

    SCB_EnableICache();
    SCB_EnableDCache();
    EnableGlobalIRQ(primask);
}

status_t xspi_hyper_ram_ipcommand_write_data(XSPI_Type *base, uint32_t address, uint32_t *buffer, uint32_t length)
{
    uint32_t cacheAddress = EXAMPLE_XSPI_AMBA_BASE + address;
    status_t status;

    SCB_CleanInvalidateDCache_by_Addr((uint32_t *)(uintptr_t)cacheAddress, (int32_t)length);
    (void)LLC_CleanInvalidateCacheByRange(cacheAddress, length);
    status = xspi_hyper_ram_transfer(base, EXAMPLE_XSPI_AMBA_BASE_DIRECT + address, buffer, length, kXSPI_Write,
                                     HYPERRAM_CMD_LUT_SEQ_IDX_BURST_WRITE);
    if (status != kStatus_Success)
    {
        return status;
    }
    SCB_InvalidateDCache_by_Addr((uint32_t *)(uintptr_t)cacheAddress, (int32_t)length);
    (void)LLC_CleanInvalidateCacheByRange(cacheAddress, length);
    return kStatus_Success;
}

status_t xspi_hyper_ram_ipcommand_read_data(XSPI_Type *base, uint32_t address, uint32_t *buffer, uint32_t length)
{
    return xspi_hyper_ram_transfer(base, EXAMPLE_XSPI_AMBA_BASE_DIRECT + address, buffer, length, kXSPI_Read,
                                   HYPERRAM_CMD_LUT_SEQ_IDX_BURST_READ);
}

void xspi_hyper_ram_ahbcommand_write_data(XSPI_Type *base, uint32_t address, uint32_t *buffer, uint32_t length)
{
    (void)base;
    memcpy((void *)(EXAMPLE_XSPI_AMBA_BASE + address), buffer, length);
    SCB_CleanInvalidateDCache_by_Addr((uint32_t *)(uintptr_t)(EXAMPLE_XSPI_AMBA_BASE + address), (int32_t)length);
}

void xspi_hyper_ram_ahbcommand_read_data(XSPI_Type *base, uint32_t address, uint32_t *buffer, uint32_t length)
{
    (void)base;
    memcpy(buffer, (const void *)(EXAMPLE_XSPI_AMBA_BASE + address), length);
}
