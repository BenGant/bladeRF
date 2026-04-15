/***************************************************************************//**
 *   @file   app_config.h
 *   @brief  bladeRF2 build configuration for the AD9361 no-OS driver.
 *           Replaces the upstream projects/ad9361/src/app_config.h.
 *   @author Nuand LLC
********************************************************************************
 * This file is part of the bladeRF project: https://www.nuand.com/bladeRF
 *
 * Copyright (C) 2024 Nuand LLC
 *
 * SPDX-License-Identifier: LGPL-2.1
*******************************************************************************/
#ifndef CONFIG_H_
#define CONFIG_H_

#define HAVE_VERBOSE_MESSAGES /* Recommended during development prints errors and warnings */
//#define HAVE_DEBUG_MESSAGES /* For Debug purposes only */

/*
 * In case memory footprint is a concern these options allow
 * to disable unused functionality which may free up a few kb
 */

#define HAVE_SPLIT_GAIN_TABLE   1 /* only set to 0 in case split_gain_table_mode_enable = 0 */
#define HAVE_TDD_SYNTH_TABLE    1 /* only set to 0 in case split_gain_table_mode_enable = 0 */

#define AD9361_DEVICE           1 /* set it 1 if AD9361 device is used, 0 otherwise */
#define AD9364_DEVICE           0 /* set it 1 if AD9364 device is used, 0 otherwise */
#define AD9363A_DEVICE          0 /* set it 1 if AD9363A device is used, 0 otherwise */

//#define CONSOLE_COMMANDS
//#define XILINX_PLATFORM
//#define ALTERA_PLATFORM  /* not needed — platform ops vtable handles register access */
//#define FMCOMMS5
//#define PICOZED_SDR
//#define PICOZED_SDR_CMOS
//#define CAPTURE_SCRIPT
//#define AXI_ADC_NOT_PRESENT
//#define TDD_SWITCH_STATE_EXAMPLE

/* Backward-compatibility alias so that adc_core.c / dac_core.c can still
 * call do_div() — it maps directly to the new no_os_do_div(). */
#include "no_os_util.h"
#ifndef do_div
#define do_div(n, base) no_os_do_div((n), (base))
#endif

#endif
