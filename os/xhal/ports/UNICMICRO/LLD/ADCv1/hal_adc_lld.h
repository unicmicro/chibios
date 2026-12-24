/*
    ChibiOS - Copyright (C) 2006-2026 Giovanni Di Sirio.

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/

/**
 * @file    ADCv1/hal_adc_lld.h
 * @brief   UM324xF XHAL ADC subsystem low level driver header.
 *
 * @addtogroup HAL_ADC
 * @{
 */

#ifndef HAL_ADC_LLD_H
#define HAL_ADC_LLD_H

#if (HAL_USE_ADC == TRUE) || defined(__DOXYGEN__)

#include "um32_adc.h"

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    UM324xF ADC configuration options
 * @{
 */
/**
 * @brief   ADC1 driver enable switch.
 */
#if !defined(UM32_ADC_USE_ADC1) || defined(__DOXYGEN__)
#define UM32_ADC_USE_ADC1                   FALSE
#endif

/**
 * @brief   ADC2 driver enable switch.
 */
#if !defined(UM32_ADC_USE_ADC2) || defined(__DOXYGEN__)
#define UM32_ADC_USE_ADC2                   FALSE
#endif

/**
 * @brief   ADC1 interrupt priority level setting.
 */
#if !defined(UM32_ADC_ADC1_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_ADC_ADC1_IRQ_PRIORITY          5
#endif

/**
 * @brief   ADC2 interrupt priority level setting.
 */
#if !defined(UM32_ADC_ADC2_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_ADC_ADC2_IRQ_PRIORITY          5
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if !defined(UM32_HAS_ADC1) || !defined(UM32_HAS_ADC2)
#error "UM32_HAS_ADCx not defined in registry"
#endif

#if !UM32_ADC_USE_ADC1 && !UM32_ADC_USE_ADC2
#error "ADC driver activated but no ADC peripheral assigned"
#endif

#if UM32_ADC_USE_ADC1 && !UM32_HAS_ADC1
#error "ADC1 not present in the selected device"
#endif

#if UM32_ADC_USE_ADC2 && !UM32_HAS_ADC2
#error "ADC2 not present in the selected device"
#endif

#if UM32_ADC_USE_ADC1 &&                                                    \
    !CH_IRQ_IS_VALID_KERNEL_PRIORITY(UM32_ADC_ADC1_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to ADC1"
#endif

#if UM32_ADC_USE_ADC2 &&                                                    \
    !CH_IRQ_IS_VALID_KERNEL_PRIORITY(UM32_ADC_ADC2_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to ADC2"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   ADC sample data type.
 */
typedef uint16_t adcsample_t;

/**
 * @brief   Channels number in a conversion group.
 */
typedef uint16_t adc_channels_num_t;

/**
 * @brief   Type of an ADC error mask.
 */
typedef uint32_t adcerror_t;

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Low level fields of the ADC driver structure.
 */
#define adc_lld_driver_fields                                               \
  /* Pointer to the ADCx registers block.*/                                 \
  ADC_TypeDef               *adc;                                           \
  /* Current buffer row index.*/                                            \
  size_t                    current_row;                                    \
  /* Unpacked regular sequence channel indices.*/                           \
  uint8_t                   seq_ch[UM32_ADC_MAX_SEQUENCE]

/**
 * @brief   Low level fields of the ADC configuration structure.
 */
#define adc_lld_config_fields                                               \
  /* ADC_CLKCTRL value, or 0 for the default 36 MHz ADCCLK timing.*/        \
  uint32_t                  clkctrl;                                        \
  /* ADC_ANCTRL reference, differential and buffer configuration bits.*/    \
  uint32_t                  anctrl

/**
 * @brief   Low level fields of the ADC configuration group structure.
 * @note    At EORC each sequence rank reads @p CHDAT[ch], which holds the
 *          latest conversion result for channel @p ch in that scan pass.
 */
#define adc_lld_configuration_group_fields                                  \
  /* ADC_DGCTRL trigger and data-format configuration bits.*/               \
  uint32_t                  dgctrl;                                         \
  /* ADC_CHAVGCFG0 hardware averaging for channels 0..9.*/                  \
  uint32_t                  chavgcfg0;                                      \
  /* ADC_CHAVGCFG1 hardware averaging for channels 10..15.*/                \
  uint32_t                  chavgcfg1;                                      \
  /* ADC_RGLCHCFG0 regular sequence ranks 1..6.*/                           \
  uint32_t                  rglchcfg0;                                      \
  /* ADC_RGLCHCFG1 regular sequence ranks 7..12.*/                          \
  uint32_t                  rglchcfg1;                                      \
  /* ADC_RGLCHCFG2 regular sequence ranks 13..18.*/                         \
  uint32_t                  rglchcfg2;                                      \
  /* ADC_RGLCHCFG3 regular sequence ranks 19..20 (length set by driver).*/  \
  uint32_t                  rglchcfg3;                                      \
  /* ADC_WDGEN channel watchdog enable mask (0 disables watchdog).*/        \
  uint32_t                  wdgen;                                          \
  /* ADC_WDGCOND watchdog low/high thresholds and window condition.*/       \
  uint32_t                  wdgcond

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if (UM32_ADC_USE_ADC1 == TRUE) && !defined(__DOXYGEN__)
extern hal_adc_driver_c ADCD1;
#endif

#if (UM32_ADC_USE_ADC2 == TRUE) && !defined(__DOXYGEN__)
extern hal_adc_driver_c ADCD2;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void adc_lld_init(void);
  msg_t adc_lld_start(hal_adc_driver_c *adcp);
  void adc_lld_stop(hal_adc_driver_c *adcp);
  const hal_adc_config_t *adc_lld_setcfg(hal_adc_driver_c *adcp,
                                         const hal_adc_config_t *config);
  const hal_adc_config_t *adc_lld_selcfg(hal_adc_driver_c *adcp,
                                         unsigned cfgnum);
  void adc_lld_set_callback(hal_adc_driver_c *adcp, drv_cb_t cb);
  msg_t adc_lld_start_conversion(hal_adc_driver_c *adcp, unsigned grpnum,
                                 adcsample_t *samples, size_t depth);
  void adc_lld_stop_conversion(hal_adc_driver_c *adcp);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_ADC == TRUE */

#endif /* HAL_ADC_LLD_H */

/** @} */
