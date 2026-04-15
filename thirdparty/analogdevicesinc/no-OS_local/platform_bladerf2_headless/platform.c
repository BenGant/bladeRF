/*******************************************************************************
 *   @file   platform.c
 *   @brief  bladeRF2 NIOS platform driver for the AD9361 no-OS driver.
 *           Updated for no-OS main (no_os_ HAL prefix, ops-table pattern).
 *
 *   Architecture:
 *     - SPI is exposed via no_os_spi_platform_ops (bladerf_nios_spi_ops).
 *       Calls adi_spi_read() / adi_spi_write() from devices.h for direct MMIO.
 *     - GPIO is exposed via no_os_gpio_platform_ops (bladerf_nios_gpio_ops).
 *       Calls rffe_csr_read() / rffe_csr_write() from devices_inline.h.
 *     - AXI ADC/DAC access uses adi_axi_read() / adi_axi_write() from devices.h.
 *     - Memory allocation wraps the NIOS HAL malloc/calloc/free.
 *     - Delays wrap the NIOS HAL usleep().
 *
 *   @author Nuand LLC
 *******************************************************************************
 * This file is part of the bladeRF project: https://www.nuand.com/bladeRF
 *
 * Copyright (C) 2014-2024 Nuand LLC
 *
 * SPDX-License-Identifier: LGPL-2.1
 ******************************************************************************/

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>

#include "devices.h"
#include "devices_inline.h"
#include "platform.h"
#include "adc_core.h"
#include "dac_core.h"

/******************************************************************************/
/*                        Memory allocation wrappers                          */
/******************************************************************************/

void *no_os_malloc(size_t size)
{
    return malloc(size);
}

void *no_os_calloc(size_t nitems, size_t size)
{
    return calloc(nitems, size);
}

void no_os_free(void *ptr)
{
    free(ptr);
}

/******************************************************************************/
/*                           Delay functions                                  */
/******************************************************************************/

void no_os_udelay(uint32_t usecs)
{
    usleep(usecs);
}

void no_os_mdelay(uint32_t msecs)
{
    usleep((unsigned long)msecs * 1000UL);
}

unsigned long msleep_interruptible(unsigned int msecs)
{
    usleep((unsigned long)msecs * 1000UL);
    return 0;
}

/******************************************************************************/
/*                           SPI platform ops                                 */
/******************************************************************************/

/**
 * @brief Allocate a SPI descriptor.
 *
 * No device pointer is needed: the NIOS firmware uses direct MMIO
 * via adi_spi_read() / adi_spi_write().
 */
static int32_t bladerf_nios_spi_init(struct no_os_spi_desc **desc,
                                      const struct no_os_spi_init_param *param)
{
    struct no_os_spi_desc *d = calloc(1, sizeof(*d));
    if (!d)
        return -ENOMEM;

    d->platform_ops = param->platform_ops;
    *desc = d;
    return 0;
}

/**
 * @brief Combined SPI write-and-read for the AD9361 register bus.
 *
 * The AD9361 driver formats @p buf as:
 *   buf[0..1] = 16-bit command word (MSB first)
 *               In the new driver: AD_WRITE = bit 15 SET, AD_READ = bit 15 CLEAR
 *   buf[2..]  = data bytes (sent for writes; filled in for reads)
 */
static int32_t bladerf_nios_spi_write_and_read(struct no_os_spi_desc *desc,
                                                uint8_t *buf, uint16_t len)
{
    uint16_t cmd;
    uint64_t data;
    unsigned int i;
    unsigned int num;

    if (len < 2)
        return -EINVAL;

    cmd = ((uint16_t)buf[0] << 8) | buf[1];
    num = (unsigned int)(len - 2);

    if (cmd & 0x8000) {
        /* Write transaction: bit 15 set (AD_WRITE) */
        data = 0;
        for (i = 0; i < num; i++) {
            data |= ((uint64_t)buf[2 + i]) << (8 * (7 - i));
        }
        adi_spi_write(cmd, data);
    } else {
        /* Read transaction: bit 15 clear (AD_READ) */
        data = adi_spi_read(cmd);
        for (i = 0; i < num; i++) {
            buf[2 + i] = (uint8_t)((data >> (8 * (7 - i))) & 0xFF);
        }
    }
    return 0;
}

static int32_t bladerf_nios_spi_remove(struct no_os_spi_desc *desc)
{
    free(desc);
    return 0;
}

const struct no_os_spi_platform_ops bladerf_nios_spi_ops = {
    .init           = bladerf_nios_spi_init,
    .write_and_read  = bladerf_nios_spi_write_and_read,
    .remove         = bladerf_nios_spi_remove,
};

/******************************************************************************/
/*                          GPIO platform ops                                 */
/******************************************************************************/

/**
 * @brief Allocate a GPIO descriptor.
 *
 * The GPIO number (RFFE bit position) is taken from param->number.
 * NIOS uses rffe_csr_read/write for direct register access.
 */
static int32_t bladerf_nios_gpio_get(struct no_os_gpio_desc **desc,
                                      const struct no_os_gpio_init_param *param)
{
    struct no_os_gpio_desc *d = calloc(1, sizeof(*d));
    if (!d)
        return -ENOMEM;

    d->number       = param->number;
    d->platform_ops = param->platform_ops;
    *desc = d;
    return 0;
}

static int32_t bladerf_nios_gpio_get_optional(struct no_os_gpio_desc **desc,
                                               const struct no_os_gpio_init_param *param)
{
    if (!param || param->number < 0) {
        *desc = NULL;
        return 0;
    }
    return bladerf_nios_gpio_get(desc, param);
}

static int32_t bladerf_nios_gpio_remove(struct no_os_gpio_desc *desc)
{
    free(desc);
    return 0;
}

static int32_t bladerf_nios_gpio_direction_input(struct no_os_gpio_desc *desc)
{
    /* All AD9361 GPIOs are output-only on bladeRF2 */
    return 0;
}

static int32_t bladerf_nios_gpio_direction_output(struct no_os_gpio_desc *desc,
                                                   uint8_t value)
{
    uint32_t reg;

    if (!desc)
        return 0;

    reg = rffe_csr_read();
    if (value)
        reg |= (1u << desc->number);
    else
        reg &= ~(1u << desc->number);

    rffe_csr_write(reg);
    return 0;
}

static int32_t bladerf_nios_gpio_get_direction(struct no_os_gpio_desc *desc,
                                                uint8_t *direction)
{
    *direction = NO_OS_GPIO_OUT;
    return 0;
}

static int32_t bladerf_nios_gpio_set_value(struct no_os_gpio_desc *desc,
                                            uint8_t value)
{
    uint32_t reg;

    if (!desc)
        return 0;

    reg = rffe_csr_read();
    if (value)
        reg |= (1u << desc->number);
    else
        reg &= ~(1u << desc->number);

    rffe_csr_write(reg);
    return 0;
}

static int32_t bladerf_nios_gpio_get_value(struct no_os_gpio_desc *desc,
                                            uint8_t *value)
{
    if (!desc)
        return 0;

    *value = (rffe_csr_read() >> desc->number) & 1u;
    return 0;
}

const struct no_os_gpio_platform_ops bladerf_nios_gpio_ops = {
    .gpio_ops_get              = bladerf_nios_gpio_get,
    .gpio_ops_get_optional     = bladerf_nios_gpio_get_optional,
    .gpio_ops_remove           = bladerf_nios_gpio_remove,
    .gpio_ops_direction_input  = bladerf_nios_gpio_direction_input,
    .gpio_ops_direction_output = bladerf_nios_gpio_direction_output,
    .gpio_ops_get_direction    = bladerf_nios_gpio_get_direction,
    .gpio_ops_set_value        = bladerf_nios_gpio_set_value,
    .gpio_ops_get_value        = bladerf_nios_gpio_get_value,
};

/******************************************************************************/
/*               AXI ADC implementation (new no-OS axi_adc_core API)         */
/******************************************************************************/

int32_t axi_adc_init(struct axi_adc **adc, const struct axi_adc_init *init)
{
    struct axi_adc *a = calloc(1, sizeof(*a));
    if (!a)
        return -ENOMEM;
    (void)init; /* no device pointer needed — NIOS uses direct MMIO */
    *adc = a;
    return 0;
}

int32_t axi_adc_read(struct axi_adc *adc, uint32_t reg, uint32_t *val)
{
    (void)adc;
    *val = adi_axi_read((uint16_t)reg);
    return 0;
}

int32_t axi_adc_write(struct axi_adc *adc, uint32_t reg, uint32_t val)
{
    (void)adc;
    adi_axi_write((uint16_t)reg, val);
    return 0;
}

int32_t axi_adc_set_pnsel(struct axi_adc *adc, uint32_t chan,
                           enum axi_adc_pn_sel sel)
{
    int32_t status;
    uint32_t reg;

    status = axi_adc_read(adc, AXI_ADC_REG_CHAN_CNTRL_3(chan), &reg);
    if (status != 0)
        return status;

    reg &= ~AXI_ADC_ADC_PN_SEL(~0);
    reg |= AXI_ADC_ADC_PN_SEL(sel);

    return axi_adc_write(adc, AXI_ADC_REG_CHAN_CNTRL_3(chan), reg);
}

void axi_adc_idelay_set(struct axi_adc *adc, uint32_t lane, uint32_t val)
{
    /* bladeRF2 does not use FPGA delay primitives at this level */
    (void)adc; (void)lane; (void)val;
}

int32_t axi_adc_remove(struct axi_adc *adc)
{
    free(adc);
    return 0;
}

/******************************************************************************/
/*                  AXI DAC stubs (tx_dac_init is NULL)                       */
/******************************************************************************/

int32_t axi_dac_init(struct axi_dac **dac, const struct axi_dac_init *init)
{
    (void)dac; (void)init;
    return 0;
}

int32_t axi_dac_remove(struct axi_dac *dac)
{
    (void)dac;
    return 0;
}

/******************************************************************************/
/*           axiadc helpers (used by old-style adc_core.c / dac_core.c)      */
/******************************************************************************/

int axiadc_init(struct ad9361_rf_phy *phy, void *userdata)
{
    int status;

    phy->adc_state->userdata = userdata;

    status = adc_init(phy);
    if (status < 0)
        return status;

    status = dac_init(phy, DATA_SEL_DMA, 0);
    if (status < 0)
        return status;

    return 0;
}

int axiadc_post_setup(struct ad9361_rf_phy *phy)
{
    return ad9361_post_setup(phy);
}

int axiadc_read(struct axiadc_state *st, uint32_t addr, uint32_t *data)
{
    (void)st;
    *data = adi_axi_read((uint16_t)addr);
    return 0;
}

int axiadc_write(struct axiadc_state *st, uint32_t addr, uint32_t data)
{
    (void)st;
    adi_axi_write((uint16_t)addr, data);
    return 0;
}

int axiadc_set_pnsel(struct axiadc_state *st,
                     unsigned int channel,
                     enum adc_pn_sel sel)
{
    int status;
    uint32_t reg;

    if (PCORE_VERSION_MAJOR(st->pcore_version) > 7) {
        status = axiadc_read(st, ADI_REG_CHAN_CNTRL_3(channel), &reg);
        if (status != 0)
            return status;

        reg &= ~ADI_ADC_PN_SEL(~0);
        reg |= ADI_ADC_PN_SEL(sel);

        status = axiadc_write(st, ADI_REG_CHAN_CNTRL_3(channel), reg);
        if (status != 0)
            return status;
    } else {
        status = axiadc_read(st, ADI_REG_CHAN_CNTRL(channel), &reg);
        if (status != 0)
            return status;

        if (sel == ADC_PN_CUSTOM) {
            reg |= ADI_PN_SEL;
        } else if (sel == ADC_PN9) {
            reg &= ~ADI_PN23_TYPE;
            reg &= ~ADI_PN_SEL;
        } else {
            reg |= ADI_PN23_TYPE;
            reg &= ~ADI_PN_SEL;
        }

        status = axiadc_write(st, ADI_REG_CHAN_CNTRL(channel), reg);
        if (status != 0)
            return status;
    }

    return 0;
}

int axiadc_idelay_set(struct axiadc_state *st,
                      unsigned int lane,
                      unsigned int val)
{
    int status;

    if (PCORE_VERSION_MAJOR(st->pcore_version) > 8) {
        status = axiadc_write(st, ADI_REG_DELAY(lane), val);
        if (status != 0)
            return status;
    } else {
        status = axiadc_write(st, ADI_REG_DELAY_CNTRL, 0);
        if (status != 0)
            return status;

        status = axiadc_write(st, ADI_REG_DELAY_CNTRL,
                              ADI_DELAY_ADDRESS(lane) | ADI_DELAY_WDATA(val) |
                                  ADI_DELAY_SEL);
        if (status != 0)
            return status;
    }

    return 0;
}

/******************************************************************************/
/*           ad9361_post_setup — platform callback from ad9361_api.c         */
/******************************************************************************/

/**
 * @brief Platform post-setup callback invoked by ad9361_init() after the
 *        RF transceiver core is ready.
 *
 * Initialises the bladeRF2 FPGA ADC/DAC cores.
 */
int32_t ad9361_post_setup(struct ad9361_rf_phy *phy)
{
    int status;

    status = adc_init(phy);
    if (status < 0)
        return status;

    return dac_init(phy, DATA_SEL_DMA, 0);
}

/******************************************************************************/
/*           bladerf_nios_rfic_setup_params                                   */
/******************************************************************************/

static struct axi_adc_init bladerf_nios_adc_init = {
    .name = "bladerf-nios-adc",
};

/**
 * @brief Populate the SPI/GPIO/ADC platform_ops fields of an AD9361_InitParam.
 *
 * Must be called once before ad9361_init().
 */
void bladerf_nios_rfic_setup_params(AD9361_InitParam *p)
{
    /* SPI */
    p->spi_param.platform_ops = &bladerf_nios_spi_ops;

    /* Reset GPIO (RFFE bit 0) */
    p->gpio_resetb.number       = RFFE_CONTROL_RESET_N;
    p->gpio_resetb.platform_ops = &bladerf_nios_gpio_ops;

    /* MCS sync GPIO (RFFE bit 4) */
    p->gpio_sync.number       = RFFE_CONTROL_SYNC_IN;
    p->gpio_sync.platform_ops = &bladerf_nios_gpio_ops;

    /* Calibration switches not present — get_optional returns NULL */
    p->gpio_cal_sw1.number = -1;
    p->gpio_cal_sw2.number = -1;

    /* AXI ADC descriptor for pcore_version read */
    p->rx_adc_init = &bladerf_nios_adc_init;
}
