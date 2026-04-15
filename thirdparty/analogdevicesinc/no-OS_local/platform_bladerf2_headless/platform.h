/*******************************************************************************
 *   @file   platform.h
 *   @brief  bladeRF2 NIOS platform driver header for the AD9361 no-OS driver.
 *           Updated for no-OS main (no_os_ HAL prefix, ops-table pattern).
 *
 *   @author Nuand LLC
 *******************************************************************************
 * This file is part of the bladeRF project: https://www.nuand.com/bladeRF
 *
 * Copyright (C) 2014-2024 Nuand LLC
 *
 * SPDX-License-Identifier: LGPL-2.1
 ******************************************************************************/
#ifndef PLATFORM_H_
#define PLATFORM_H_

/******************************************************************************/
/***************************** Include Files **********************************/
/******************************************************************************/

#include <stdint.h>
#include "app_config.h"
#include "ad9361_util.h"
#include "no_os_spi.h"
#include "no_os_gpio.h"
#include "axi_adc_core.h"
#include "axi_dac_core.h"
#include "ad9361_api.h"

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

#define ADI_REG_DELAY_CNTRL     0x0060 /* <= v8.0 */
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

#define ADI_REG_CHAN_CNTRL_1(c) (0x0410 + (c) * 0x40)
#define ADI_DCFILT_OFFSET(x)    (((x) & 0xFFFF) << 16)
#define ADI_TO_DCFILT_OFFSET(x) (((x) >> 16) & 0xFFFF)
#define ADI_DCFILT_COEFF(x)     (((x) & 0xFFFF) << 0)
#define ADI_TO_DCFILT_COEFF(x)  (((x) >> 0) & 0xFFFF)

#define ADI_REG_CHAN_CNTRL_2(c) (0x0414 + (c) * 0x40)
#define ADI_IQCOR_COEFF_1(x)    (((x) & 0xFFFF) << 16)
#define ADI_TO_IQCOR_COEFF_1(x) (((x) >> 16) & 0xFFFF)
#define ADI_IQCOR_COEFF_2(x)    (((x) & 0xFFFF) << 0)
#define ADI_TO_IQCOR_COEFF_2(x) (((x) >> 0) & 0xFFFF)

#define PCORE_VERSION(major, minor, letter) \
    ((major << 16) | (minor << 8) | letter)
#define PCORE_VERSION_MAJOR(version) (version >> 16)
#define PCORE_VERSION_MINOR(version) ((version >> 8) & 0xff)
#define PCORE_VERSION_LETTER(version) (version & 0xff)

#define ADI_REG_CHAN_CNTRL_3(c) (0x0418 + (c) * 0x40) /* v8.0 */
#define ADI_ADC_PN_SEL(x)       (((x) & 0xF) << 16)
#define ADI_TO_ADC_PN_SEL(x)    (((x) >> 16) & 0xF)
#define ADI_ADC_DATA_SEL(x)     (((x) & 0xF) << 0)
#define ADI_TO_ADC_DATA_SEL(x)  (((x) >> 0) & 0xF)

/* PCORE Version > 8.00 */
#define ADI_REG_DELAY(l)        (0x0800 + (l) * 0x4)

/* Bitwise positions of GPOs in RFFE control register */
#define RFFE_CONTROL_RESET_N    0
#define RFFE_CONTROL_SYNC_IN    4

/* PN sequence selector used by axiadc_set_pnsel (old-style adc_core.c API) */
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

/******************************************************************************/
/************************ Functions Declarations ******************************/
/******************************************************************************/

/** Platform ops vtables — set into AD9361_InitParam by bladerf_nios_rfic_setup_params() */
extern const struct no_os_spi_platform_ops  bladerf_nios_spi_ops;
extern const struct no_os_gpio_platform_ops bladerf_nios_gpio_ops;

/**
 * @brief Populate the SPI/GPIO platform_ops fields of an AD9361_InitParam.
 *
 * Must be called once before ad9361_init().  Sets:
 *   - init_param->spi_param.platform_ops
 *   - init_param->gpio_resetb / gpio_sync platform_ops and pin numbers
 *   - init_param->gpio_cal_sw1 / gpio_cal_sw2 as invalid (get_optional → NULL)
 *   - init_param->rx_adc_init to a static descriptor
 */
void bladerf_nios_rfic_setup_params(AD9361_InitParam *init_param);

/* axiadc helpers (used by adc_core.c / dac_core.c) */
#ifndef AXI_ADC_NOT_PRESENT
int axiadc_init(struct ad9361_rf_phy *phy, void *userdata);
int axiadc_post_setup(struct ad9361_rf_phy *phy);
int axiadc_read(struct axiadc_state *st, uint32_t addr, uint32_t *data);
int axiadc_write(struct axiadc_state *st, uint32_t addr, uint32_t data);
int axiadc_set_pnsel(struct axiadc_state *st,
                     unsigned int channel,
                     enum adc_pn_sel sel);
int axiadc_idelay_set(struct axiadc_state *st,
                      unsigned int lane,
                      unsigned int val);
#endif

#endif /* PLATFORM_H_ */
