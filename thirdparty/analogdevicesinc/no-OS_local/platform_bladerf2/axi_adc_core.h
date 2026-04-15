/***************************************************************************//**
 *   @file   axi_adc_core.h
 *   @brief  bladeRF2 stub for the no-OS AXI ADC core driver.
 *
 *   The bladeRF2 platform does not use the generic no-OS axi_adc_core driver.
 *   This stub provides the minimal type/function/macro declarations that
 *   ad9361_api.c and ad9361_conv.c need when AXI_ADC_NOT_PRESENT is not
 *   defined, implemented in platform.c.
 *
 *   @author Nuand LLC
********************************************************************************
 * This file is part of the bladeRF project: https://www.nuand.com/bladeRF
 *
 * Copyright (C) 2024 Nuand LLC
 *
 * SPDX-License-Identifier: LGPL-2.1
*******************************************************************************/
#ifndef AXI_ADC_CORE_H_
#define AXI_ADC_CORE_H_

#include <stdint.h>
#include "no_os_util.h"

/* ---- Register map (matches Analog Devices HDL) ---- */

#define AXI_ADC_REG_RSTN            0x0040
#define AXI_ADC_MMCM_RSTN           NO_OS_BIT(1)
#define AXI_ADC_RSTN                NO_OS_BIT(0)

#define AXI_ADC_REG_CNTRL           0x0044
#define AXI_ADC_R1_MODE             NO_OS_BIT(2)
#define AXI_ADC_DDR_EDGESEL         NO_OS_BIT(1)
#define AXI_ADC_PIN_MODE            NO_OS_BIT(0)

#define AXI_ADC_REG_STATUS          0x005C
#define AXI_ADC_MUX_PN_ERR          NO_OS_BIT(3)
#define AXI_ADC_MUX_PN_OOS          NO_OS_BIT(2)
#define AXI_ADC_MUX_OVER_RANGE      NO_OS_BIT(1)
#define AXI_ADC_STATUS              NO_OS_BIT(0)

#define AXI_ADC_REG_CHAN_CNTRL(c)       (0x0400 + (c) * 0x40)
#define AXI_ADC_PN_SEL                  NO_OS_BIT(10)
#define AXI_ADC_IQCOR_ENB               NO_OS_BIT(9)
#define AXI_ADC_DCFILT_ENB              NO_OS_BIT(8)
#define AXI_ADC_FORMAT_SIGNEXT          NO_OS_BIT(6)
#define AXI_ADC_FORMAT_TYPE             NO_OS_BIT(5)
#define AXI_ADC_FORMAT_ENABLE           NO_OS_BIT(4)
#define AXI_ADC_PN23_TYPE               NO_OS_BIT(1)
#define AXI_ADC_ENABLE                  NO_OS_BIT(0)

#define AXI_ADC_REG_CHAN_STATUS(c)      (0x0404 + (c) * 0x40)
#define AXI_ADC_PN_ERR                  NO_OS_BIT(2)
#define AXI_ADC_PN_OOS                  NO_OS_BIT(1)
#define AXI_ADC_OVER_RANGE              NO_OS_BIT(0)

#define AXI_ADC_REG_CHAN_CNTRL_1(c)     (0x0410 + (c) * 0x40)
#define AXI_ADC_DCFILT_OFFSET(x)        (((x) & 0xFFFFL) << 16)
#define AXI_ADC_TO_DCFILT_OFFSET(x)     (((x) >> 16) & 0xFFFF)
#define AXI_ADC_DCFILT_COEFF(x)         (((x) & 0xFFFF) << 0)
#define AXI_ADC_TO_DCFILT_COEFF(x)      (((x) >> 0) & 0xFFFF)

#define AXI_ADC_REG_CHAN_CNTRL_2(c)     (0x0414 + (c) * 0x40)
#define AXI_ADC_IQCOR_COEFF_1(x)        (((x) & 0xFFFFL) << 16)
#define AXI_ADC_TO_IQCOR_COEFF_1(x)     (((x) >> 16) & 0xFFFF)
#define AXI_ADC_IQCOR_COEFF_2(x)        (((x) & 0xFFFF) << 0)
#define AXI_ADC_TO_IQCOR_COEFF_2(x)     (((x) >> 0) & 0xFFFF)

#define AXI_ADC_REG_CHAN_CNTRL_3(c)     (0x0418 + (c) * 0x40)
#define AXI_ADC_ADC_PN_SEL(x)          (((x) & 0xF) << 16)
#define AXI_ADC_TO_ADC_PN_SEL(x)       (((x) >> 16) & 0xF)
#define AXI_ADC_ADC_DATA_SEL(x)        (((x) & 0xF) << 0)
#define AXI_ADC_TO_ADC_DATA_SEL(x)     (((x) >> 0) & 0xF)

#define AXI_ADC_REG_DELAY(l)            (0x0800 + (l) * 0x4)

/* ---- PN sequence selector ---- */

enum axi_adc_pn_sel {
    AXI_ADC_PN9         = 0,
    AXI_ADC_PN23A       = 1,
    AXI_ADC_PN7         = 4,
    AXI_ADC_PN15        = 5,
    AXI_ADC_PN23        = 6,
    AXI_ADC_PN31        = 7,
    AXI_ADC_PN_CUSTOM   = 9,
    AXI_ADC_PN_END      = 12,
};

/* ---- Descriptor types ---- */

/**
 * Minimal AXI ADC initialisation parameters.
 * For bladeRF2 the only required field is the device pointer, passed in
 * via @c extra (set to @c struct bladerf* before calling ad9361_init).
 */
struct axi_adc_init {
    const char *name;   /**< Descriptive name (unused, may be NULL) */
    void       *extra;  /**< Platform-specific data: @c struct bladerf* */
};

/**
 * AXI ADC descriptor returned by axi_adc_init().
 */
struct axi_adc {
    void *extra;  /**< @c struct bladerf* for bladeRF2 */
};

/* ---- Function declarations ---- */

int32_t axi_adc_init(struct axi_adc **adc, const struct axi_adc_init *init);
int32_t axi_adc_read(struct axi_adc *adc, uint32_t reg, uint32_t *val);
int32_t axi_adc_write(struct axi_adc *adc, uint32_t reg, uint32_t val);
int32_t axi_adc_set_pnsel(struct axi_adc *adc, uint32_t chan,
                           enum axi_adc_pn_sel sel);
void    axi_adc_idelay_set(struct axi_adc *adc, uint32_t lane, uint32_t val);
int32_t axi_adc_remove(struct axi_adc *adc);

#endif /* AXI_ADC_CORE_H_ */
