/***************************************************************************//**
 *   @file   app_config.h
 *   @brief  bladeRF2 NIOS build configuration for the AD9361 no-OS driver.
 *           Included by ad9361_util.h; replaces the upstream app_config.h.
 *
 *   @author Nuand LLC
 ******************************************************************************
 * This file is part of the bladeRF project: https://www.nuand.com/bladeRF
 *
 * Copyright (C) 2024 Nuand LLC
 *
 * SPDX-License-Identifier: LGPL-2.1
 ******************************************************************************/
#ifndef CONFIG_H_
#define CONFIG_H_

/* Recommended during development: prints errors and warnings */
//#define HAVE_VERBOSE_MESSAGES

/* For debug purposes only */
//#define HAVE_DEBUG_MESSAGES

/*
 * In case memory footprint is a concern these options allow
 * to disable unused functionality which may free up a few kb.
 * Only set to 0 when split_gain_table_mode_enable = 0.
 */
#define HAVE_SPLIT_GAIN_TABLE 0
#define HAVE_TDD_SYNTH_TABLE  0

#define AD9361_DEVICE           1  /* set to 1 if AD9361 device is used */
#define AD9364_DEVICE           0  /* set to 1 if AD9364 device is used */
#define AD9363A_DEVICE          0  /* set to 1 if AD9363A device is used */

//#define CONSOLE_COMMANDS
//#define XILINX_PLATFORM
#define ALTERA_PLATFORM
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

#endif /* CONFIG_H_ */
