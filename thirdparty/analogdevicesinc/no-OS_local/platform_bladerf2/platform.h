/***************************************************************************//**
 *   @file   platform.h
 *   @brief  bladeRF2 platform driver for the AD9361 no-OS driver.
 *           Updated for no-OS main (no_os_ HAL prefix, ops-table pattern).
 *   @author Nuand LLC
********************************************************************************
 * This file is part of the bladeRF project: https://www.nuand.com/bladeRF
 *
 * Copyright (C) 2014-2024 Nuand LLC
 *
 * SPDX-License-Identifier: LGPL-2.1
*******************************************************************************/
#ifndef PLATFORM_H_
#define PLATFORM_H_

/******************************************************************************/
/***************************** Include Files **********************************/
/******************************************************************************/

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "ad9361_util.h"
#include "app_config.h"
#include "no_os_spi.h"
#include "no_os_gpio.h"

/******************************************************************************/
/********************** Macros and Constants Definitions **********************/
/******************************************************************************/
#define ADI_REG_VERSION         0x0000

#define ADI_REG_ID              0x0004

#define ADI_REG_RSTN            0x0040
#define ADI_RSTN                (1 << 0)
#define ADI_MMCM_RSTN           (1 << 1)

#define ADI_REG_CNTRL           0x0044
#define ADI_R1_MODE             (1 << 2)
#define ADI_DDR_EDGESEL         (1 << 1)
#define ADI_PIN_MODE            (1 << 0)

#define ADI_REG_STATUS          0x005C
#define ADI_MUX_PN_ERR          (1 << 3)
#define ADI_MUX_PN_OOS          (1 << 2)
#define ADI_MUX_OVER_RANGE      (1 << 1)
#define ADI_STATUS              (1 << 0)

#define ADI_REG_DELAY_CNTRL     0x0060  /* <= v8.0 */
#define ADI_DELAY_SEL           (1 << 17)
#define ADI_DELAY_RWN           (1 << 16)
#define ADI_DELAY_ADDRESS(x)    (((x) & 0xFF) << 8)
#define ADI_TO_DELAY_ADDRESS(x) (((x) >> 8) & 0xFF)
#define ADI_DELAY_WDATA(x)      (((x) & 0x1F) << 0)
#define ADI_TO_DELAY_WDATA(x)   (((x) >> 0) & 0x1F)

#define ADI_REG_CHAN_CNTRL(c)   (0x0400 + (c) * 0x40)
#define ADI_PN_SEL              (1 << 10) /* !v8.0 */
#define ADI_IQCOR_ENB           (1 << 9)
#define ADI_DCFILT_ENB          (1 << 8)
#define ADI_FORMAT_SIGNEXT      (1 << 6)
#define ADI_FORMAT_TYPE         (1 << 5)
#define ADI_FORMAT_ENABLE       (1 << 4)
#define ADI_PN23_TYPE           (1 << 1) /* !v8.0 */
#define ADI_ENABLE              (1 << 0)

#define ADI_REG_CHAN_STATUS(c)  (0x0404 + (c) * 0x40)
#define ADI_PN_ERR              (1 << 2)
#define ADI_PN_OOS              (1 << 1)
#define ADI_OVER_RANGE          (1 << 0)

#define ADI_REG_CHAN_CNTRL_1(c)     (0x0410 + (c) * 0x40)
#define ADI_DCFILT_OFFSET(x)        (((x) & 0xFFFF) << 16)
#define ADI_TO_DCFILT_OFFSET(x)     (((x) >> 16) & 0xFFFF)
#define ADI_DCFILT_COEFF(x)         (((x) & 0xFFFF) << 0)
#define ADI_TO_DCFILT_COEFF(x)      (((x) >> 0) & 0xFFFF)

#define ADI_REG_CHAN_CNTRL_2(c)     (0x0414 + (c) * 0x40)
#define ADI_IQCOR_COEFF_1(x)        (((x) & 0xFFFF) << 16)
#define ADI_TO_IQCOR_COEFF_1(x)     (((x) >> 16) & 0xFFFF)
#define ADI_IQCOR_COEFF_2(x)        (((x) & 0xFFFF) << 0)
#define ADI_TO_IQCOR_COEFF_2(x)     (((x) >> 0) & 0xFFFF)

#define PCORE_VERSION(major, minor, letter) ((major << 16) | (minor << 8) | letter)
#define PCORE_VERSION_MAJOR(version) (version >> 16)
#define PCORE_VERSION_MINOR(version) ((version >> 8) & 0xff)
#define PCORE_VERSION_LETTER(version) (version & 0xff)

#define ADI_REG_CHAN_CNTRL_3(c)     (0x0418 + (c) * 0x40) /* v8.0 */
#define ADI_ADC_PN_SEL(x)           (((x) & 0xF) << 16)
#define ADI_TO_ADC_PN_SEL(x)        (((x) >> 16) & 0xF)
#define ADI_ADC_DATA_SEL(x)         (((x) & 0xF) << 0)
#define ADI_TO_ADC_DATA_SEL(x)      (((x) >> 0) & 0xF)

/* PCORE Version > 8.00 */
#define ADI_REG_DELAY(l)            (0x0800 + (l) * 0x4)

enum adc_pn_sel {
    ADC_PN9       = 0,
    ADC_PN23A     = 1,
    ADC_PN7       = 4,
    ADC_PN15      = 5,
    ADC_PN23      = 6,
    ADC_PN31      = 7,
    ADC_PN_CUSTOM = 9,
    ADC_PN_END    = 10,
};

enum adc_data_sel {
    ADC_DATA_SEL_NORM,
    ADC_DATA_SEL_LB,   /* DAC loopback */
    ADC_DATA_SEL_RAMP, /* TBD */
};

/* Bitwise positions of GPOs in RFFE control register */
#define RFFE_CONTROL_RESET_N  0
#define RFFE_CONTROL_SYNC_IN  4

/******************************************************************************/
/************************ Platform ops tables *********************************/
/******************************************************************************/

/** SPI platform ops for the bladeRF2 backend. */
extern const struct no_os_spi_platform_ops bladerf_spi_ops;

/** GPIO platform ops for the bladeRF2 backend. */
extern const struct no_os_gpio_platform_ops bladerf_gpio_ops;

/******************************************************************************/
/************************ Functions Declarations ******************************/
/******************************************************************************/

/* no-OS HAL implementations required by the AD9361 driver */
void no_os_udelay(uint32_t usecs);
void no_os_mdelay(uint32_t msecs);
unsigned long msleep_interruptible(unsigned int msecs);

/* no-OS memory allocation wrappers */
void *no_os_malloc(size_t size);
void *no_os_calloc(size_t nitems, size_t size);
void  no_os_free(void *ptr);

/* Platform callback required by ad9361_api.c (called at end of ad9361_init) */
int32_t ad9361_post_setup(struct ad9361_rf_phy *phy);

/* AXI ADC/DAC stub implementations */
#include "axi_adc_core.h"
#include "axi_dac_core.h"

/* AXI ADC register access (used by adc_core.c / dac_core.c) */
#ifndef AXI_ADC_NOT_PRESENT
int axiadc_read(struct axiadc_state *st, uint32_t addr, uint32_t *data);
int axiadc_write(struct axiadc_state *st, uint32_t addr, uint32_t data);
int axiadc_set_pnsel(struct axiadc_state *st, unsigned int channel,
                     enum adc_pn_sel sel);
int axiadc_idelay_set(struct axiadc_state *st, unsigned int lane,
                      unsigned int val);
#endif

#endif /* PLATFORM_H_ */
