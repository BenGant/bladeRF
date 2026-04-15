/***************************************************************************//**
 *   @file   platform.c
 *   @brief  bladeRF2 platform driver for the AD9361 no-OS driver.
 *           Updated for no-OS main (no_os_ HAL prefix, ops-table pattern).
 *
 *   Architecture:
 *     - SPI and GPIO are exposed via no_os_spi_platform_ops /
 *       no_os_gpio_platform_ops vtables stored in bladerf_spi_ops /
 *       bladerf_gpio_ops.  The struct bladerf* device pointer travels
 *       through the `extra` field of the init-param → descriptor chain.
 *     - Delay functions (no_os_udelay / no_os_mdelay) wrap usleep().
 *     - Memory allocation (no_os_malloc / no_os_calloc / no_os_free) wrap
 *       the standard C library.
 *     - axi_adc_init() / axi_adc_read() are thin stubs that plug into
 *       the ad9361_api.c call-sites; the real FPGA ADC/DAC setup happens
 *       in ad9361_post_setup() which is called by the library at the end
 *       of ad9361_init().
 *
 *   @author Nuand LLC
********************************************************************************
 * This file is part of the bladeRF project: https://www.nuand.com/bladeRF
 *
 * Copyright (C) 2014-2024 Nuand LLC
 *
 * SPDX-License-Identifier: LGPL-2.1
*******************************************************************************/

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>

#include "board/board.h"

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
    usleep((useconds_t)msecs * 1000u);
}

unsigned long msleep_interruptible(unsigned int msecs)
{
    usleep((useconds_t)msecs * 1000u);
    return 0;
}

/******************************************************************************/
/*                           SPI platform ops                                 */
/******************************************************************************/

/**
 * @brief Initialise the bladeRF2 SPI descriptor.
 *
 * The bladerf device pointer is taken from @p param->extra and stored in
 * @p (*desc)->extra for use in subsequent write_and_read calls.
 */
static int32_t bladerf_spi_init(struct no_os_spi_desc **desc,
                                 const struct no_os_spi_init_param *param)
{
    struct no_os_spi_desc *d = calloc(1, sizeof(*d));
    if (!d)
        return -ENOMEM;

    d->extra         = param->extra;   /* struct bladerf * */
    d->platform_ops  = param->platform_ops;
    *desc = d;
    return 0;
}

/**
 * @brief Combined SPI write-and-read for the AD9361 register bus.
 *
 * The AD9361 driver always formats @p buf as:
 *   buf[0..1] = 16-bit command word (MSB first)
 *               bit 15 set → read, cleared → write
 *   buf[2..]  = data bytes (written for writes; filled in for reads)
 */
static int32_t bladerf_spi_write_and_read(struct no_os_spi_desc *desc,
                                           uint8_t *buf, uint16_t len)
{
    struct bladerf *dev = desc->extra;
    uint16_t cmd;
    uint64_t data;
    int status;
    unsigned int i;

    if (len < 2)
        return -EINVAL;

    cmd = ((uint16_t)buf[0] << 8) | buf[1];

    if (cmd & 0x8000) {
        /* Read transaction */
        unsigned int num = (unsigned int)(len - 2);
        status = dev->backend->ad9361_spi_read(dev, cmd, &data);
        if (status < 0)
            return -EIO;
        for (i = 0; i < num; i++) {
            buf[2 + i] = (uint8_t)((data >> (8 * (7 - i))) & 0xFF);
        }
    } else {
        /* Write transaction */
        unsigned int num = (unsigned int)(len - 2);
        data = 0;
        for (i = 0; i < num; i++) {
            data |= ((uint64_t)buf[2 + i]) << (8 * (7 - i));
        }
        status = dev->backend->ad9361_spi_write(dev, cmd, data);
        if (status < 0)
            return -EIO;
    }
    return 0;
}

static int32_t bladerf_spi_remove(struct no_os_spi_desc *desc)
{
    free(desc);
    return 0;
}

const struct no_os_spi_platform_ops bladerf_spi_ops = {
    .init          = bladerf_spi_init,
    .write_and_read = bladerf_spi_write_and_read,
    .remove        = bladerf_spi_remove,
};

/******************************************************************************/
/*                          GPIO platform ops                                 */
/******************************************************************************/

/**
 * @brief Allocate a GPIO descriptor.
 *
 * The bladerf device pointer is taken from @p param->extra.
 * The GPIO number (RFFE bit position) is taken from @p param->number.
 */
static int32_t bladerf_gpio_get(struct no_os_gpio_desc **desc,
                                 const struct no_os_gpio_init_param *param)
{
    struct no_os_gpio_desc *d = calloc(1, sizeof(*d));
    if (!d)
        return -ENOMEM;

    d->number       = param->number;
    d->platform_ops = param->platform_ops;
    d->extra        = param->extra;   /* struct bladerf * */
    *desc = d;
    return 0;
}

static int32_t bladerf_gpio_get_optional(struct no_os_gpio_desc **desc,
                                          const struct no_os_gpio_init_param *param)
{
    if (!param || param->number < 0) {
        *desc = NULL;
        return 0;
    }
    return bladerf_gpio_get(desc, param);
}

static int32_t bladerf_gpio_remove(struct no_os_gpio_desc *desc)
{
    free(desc);
    return 0;
}

static int32_t bladerf_gpio_direction_input(struct no_os_gpio_desc *desc)
{
    /* All AD9361 GPIOs are output-only on bladeRF2 */
    return 0;
}

static int32_t bladerf_gpio_direction_output(struct no_os_gpio_desc *desc,
                                              uint8_t value)
{
    /* Direction is fixed; just set the initial value */
    if (!desc)
        return 0;

    struct bladerf *dev = desc->extra;
    int32_t number = desc->number;
    int status;
    uint32_t reg;

    status = dev->backend->rffe_control_read(dev, &reg);
    if (status < 0)
        return -EIO;

    if (value)
        reg |= (1u << number);
    else
        reg &= ~(1u << number);

    status = dev->backend->rffe_control_write(dev, reg);
    return (status < 0) ? -EIO : 0;
}

static int32_t bladerf_gpio_get_direction(struct no_os_gpio_desc *desc,
                                           uint8_t *direction)
{
    *direction = NO_OS_GPIO_OUT;
    return 0;
}

static int32_t bladerf_gpio_set_value(struct no_os_gpio_desc *desc,
                                       uint8_t value)
{
    if (!desc)
        return 0;

    struct bladerf *dev = desc->extra;
    int32_t number = desc->number;
    int status;
    uint32_t reg;

    status = dev->backend->rffe_control_read(dev, &reg);
    if (status < 0)
        return -EIO;

    if (value)
        reg |= (1u << number);
    else
        reg &= ~(1u << number);

    status = dev->backend->rffe_control_write(dev, reg);
    return (status < 0) ? -EIO : 0;
}

static int32_t bladerf_gpio_get_value(struct no_os_gpio_desc *desc,
                                       uint8_t *value)
{
    if (!desc)
        return 0;

    struct bladerf *dev = desc->extra;
    int32_t number = desc->number;
    int status;
    uint32_t reg;

    status = dev->backend->rffe_control_read(dev, &reg);
    if (status < 0)
        return -EIO;

    *value = (reg >> number) & 1u;
    return 0;
}

const struct no_os_gpio_platform_ops bladerf_gpio_ops = {
    .gpio_ops_get            = bladerf_gpio_get,
    .gpio_ops_get_optional   = bladerf_gpio_get_optional,
    .gpio_ops_remove         = bladerf_gpio_remove,
    .gpio_ops_direction_input  = bladerf_gpio_direction_input,
    .gpio_ops_direction_output = bladerf_gpio_direction_output,
    .gpio_ops_get_direction  = bladerf_gpio_get_direction,
    .gpio_ops_set_value      = bladerf_gpio_set_value,
    .gpio_ops_get_value      = bladerf_gpio_get_value,
};

/******************************************************************************/
/*                     AXI ADC / DAC stub implementations                    */
/******************************************************************************/

/**
 * @brief Allocate the axi_adc descriptor.
 *
 * The bladerf device pointer is taken from @p init->extra and stored for use
 * in axi_adc_read().  The real FPGA ADC/DAC initialisation happens later in
 * ad9361_post_setup().
 */
int32_t axi_adc_init(struct axi_adc **adc, const struct axi_adc_init *init)
{
    struct axi_adc *a = calloc(1, sizeof(*a));
    if (!a)
        return -ENOMEM;

    a->extra = init ? init->extra : NULL;
    *adc = a;
    return 0;
}

/**
 * @brief Read an AXI ADC register.
 *
 * Called by ad9361_api.c to read ADI_REG_VERSION into adc_state->pcore_version.
 */
int32_t axi_adc_read(struct axi_adc *adc, uint32_t reg, uint32_t *val)
{
    if (!adc || !adc->extra)
        return -EINVAL;

    struct bladerf *dev = adc->extra;
    int status = dev->backend->adi_axi_read(dev, reg, val);
    return (status < 0) ? -EIO : 0;
}

int32_t axi_adc_write(struct axi_adc *adc, uint32_t reg, uint32_t val)
{
    if (!adc || !adc->extra)
        return -EINVAL;

    struct bladerf *dev = adc->extra;
    int status = dev->backend->adi_axi_write(dev, reg, val);
    return (status < 0) ? -EIO : 0;
}

int32_t axi_adc_set_pnsel(struct axi_adc *adc, uint32_t chan,
                           enum axi_adc_pn_sel sel)
{
    int32_t status;
    uint32_t reg;

    /* Use the 3-register CHAN_CNTRL_3 path (pcore version > 7) */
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

/**
 * @brief DAC init stub — bladeRF2 does not use the upstream DAC core.
 * tx_dac_init is set to NULL in ad936x_params.c; this is never called.
 */
int32_t axi_dac_init(struct axi_dac **dac, const struct axi_dac_init *init)
{
    (void)dac; (void)init;
    return 0;
}

int32_t axi_dac_remove(struct axi_dac *dac)
{
    free(dac);
    return 0;
}

/******************************************************************************/
/*              AXI ADC register access (used by adc_core / dac_core)        */
/******************************************************************************/

int axiadc_read(struct axiadc_state *st, uint32_t addr, uint32_t *data)
{
    struct bladerf *dev = st->userdata;
    int status = dev->backend->adi_axi_read(dev, addr, data);
    return (status < 0) ? -EIO : 0;
}

int axiadc_write(struct axiadc_state *st, uint32_t addr, uint32_t data)
{
    struct bladerf *dev = st->userdata;
    int status = dev->backend->adi_axi_write(dev, addr, data);
    return (status < 0) ? -EIO : 0;
}

int axiadc_set_pnsel(struct axiadc_state *st, unsigned int channel,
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
        return axiadc_write(st, ADI_REG_CHAN_CNTRL_3(channel), reg);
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
        return axiadc_write(st, ADI_REG_CHAN_CNTRL(channel), reg);
    }
}

int axiadc_idelay_set(struct axiadc_state *st, unsigned int lane,
                      unsigned int val)
{
    if (PCORE_VERSION_MAJOR(st->pcore_version) > 8) {
        return axiadc_write(st, ADI_REG_DELAY(lane), val);
    } else {
        int status = axiadc_write(st, ADI_REG_DELAY_CNTRL, 0);
        if (status != 0)
            return status;
        return axiadc_write(st, ADI_REG_DELAY_CNTRL,
                            ADI_DELAY_ADDRESS(lane) | ADI_DELAY_WDATA(val) |
                            ADI_DELAY_SEL);
    }
}

/******************************************************************************/
/*              ad9361_post_setup — platform callback from ad9361_api.c      */
/******************************************************************************/

/**
 * @brief Platform post-setup callback invoked by ad9361_init() after the
 *        RF transceiver core is ready.
 *
 * This is where we initialise the bladeRF2 FPGA ADC/DAC cores.  At this
 * point phy->spi->extra carries the struct bladerf* device pointer, and
 * phy->adc_state has been allocated by the library.
 */
int32_t ad9361_post_setup(struct ad9361_rf_phy *phy)
{
    struct bladerf *dev = phy->spi->extra;
    int status;

    /* Wire the bladerf device into adc_state so axiadc_read/write work */
    phy->adc_state->userdata = dev;

    status = adc_init(phy);
    if (status < 0)
        return status;

    status = dac_init(phy, DATA_SEL_DMA, 0);
    return status;
}
