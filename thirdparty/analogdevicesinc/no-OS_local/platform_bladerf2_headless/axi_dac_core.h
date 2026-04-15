/***************************************************************************//**
 *   @file   axi_dac_core.h
 *   @brief  bladeRF2 NIOS stub for the no-OS AXI DAC core driver.
 *
 *   The NIOS firmware platform does not use the generic no-OS axi_dac_core
 *   driver.  This stub provides the minimal type/function declarations that
 *   ad9361_api.c needs when AXI_ADC_NOT_PRESENT is not defined, implemented
 *   as no-ops in platform.c.
 *
 *   @author Nuand LLC
 ******************************************************************************
 * This file is part of the bladeRF project: https://www.nuand.com/bladeRF
 *
 * Copyright (C) 2024 Nuand LLC
 *
 * SPDX-License-Identifier: LGPL-2.1
 ******************************************************************************/
#ifndef AXI_DAC_CORE_H_
#define AXI_DAC_CORE_H_

#include <stdint.h>

/**
 * Minimal AXI DAC initialisation parameters (unused by bladeRF2 NIOS).
 */
struct axi_dac_init {
    const char *name;
};

/**
 * AXI DAC descriptor (unused by bladeRF2 NIOS — tx_dac_init is set to NULL).
 */
struct axi_dac {
    int dummy;
};

int32_t axi_dac_init(struct axi_dac **dac, const struct axi_dac_init *init);
int32_t axi_dac_remove(struct axi_dac *dac);

#endif /* AXI_DAC_CORE_H_ */
