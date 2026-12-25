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
 * @file    I2Sv1/hal_i2s_lld.h
 * @brief   UM324xF XHAL I2S subsystem low level driver header.
 *
 * @addtogroup I2S
 * @{
 */

#ifndef HAL_I2S_LLD_H
#define HAL_I2S_LLD_H

#if (HAL_USE_I2S == TRUE) || defined(__DOXYGEN__)

#include "um32_i2s.h"

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @name    I2S error flags
 * @{
 */
#define I2S_NO_ERROR                        0U
#define I2S_ERR_OVERRUN                     (1U << 0U)
#define I2S_ERR_FRAME                       (1U << 1U)
/** @} */

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    UM324xF configuration options
 * @{
 */
/**
 * @brief   I2SD1 driver enable switch.
 */
#if !defined(UM32_I2S_USE_I2S1) || defined(__DOXYGEN__)
#define UM32_I2S_USE_I2S1                   FALSE
#endif

/**
 * @brief   I2SD2 driver enable switch.
 */
#if !defined(UM32_I2S_USE_I2S2) || defined(__DOXYGEN__)
#define UM32_I2S_USE_I2S2                   FALSE
#endif

/**
 * @brief   I2SD1 interrupt priority level setting.
 */
#if !defined(UM32_I2S_I2S1_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_I2S_I2S1_IRQ_PRIORITY          10
#endif

/**
 * @brief   I2SD2 interrupt priority level setting.
 */
#if !defined(UM32_I2S_I2S2_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_I2S_I2S2_IRQ_PRIORITY          10
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if UM32_I2S_USE_I2S1 && !UM32_HAS_I2S1
#error "I2S1 not present in the selected device"
#endif

#if UM32_I2S_USE_I2S2 && !UM32_HAS_I2S2
#error "I2S2 not present in the selected device"
#endif

#if !UM32_I2S_USE_I2S1 && !UM32_I2S_USE_I2S2
#error "I2S driver activated but no I2S peripheral assigned"
#endif

#if UM32_I2S_USE_I2S1 &&                                                    \
    !CH_IRQ_IS_VALID_PRIORITY(UM32_I2S_I2S1_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to I2S1"
#endif

#if UM32_I2S_USE_I2S2 &&                                                    \
    !CH_IRQ_IS_VALID_PRIORITY(UM32_I2S_I2S2_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to I2S2"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Type of I2S error flags.
 */
typedef uint32_t i2serror_t;

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Low level fields of the I2S driver structure.
 */
#define i2s_lld_driver_fields                                               \
  I2S_TypeDef               *i2s;                                           \
  size_t                    tx_idx;                                         \
  size_t                    rx_idx;                                         \
  uint32_t                  pending_ev;                                     \
  bool                      active

/**
 * @brief   Low level fields of the I2S configuration structure.
 */
#define i2s_lld_config_fields                                               \
  uint32_t                  gcr;                                            \
  uint32_t                  dfr;                                            \
  uint32_t                  mclk_cfg

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if (UM32_I2S_USE_I2S1 == TRUE) && !defined(__DOXYGEN__)
extern I2SDriver I2SD1;
#endif

#if (UM32_I2S_USE_I2S2 == TRUE) && !defined(__DOXYGEN__)
extern I2SDriver I2SD2;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void i2s_lld_init(void);
  msg_t i2s_lld_start(I2SDriver *i2sp);
  void i2s_lld_stop(I2SDriver *i2sp);
  const I2SConfig *i2s_lld_setcfg(I2SDriver *i2sp, const I2SConfig *config);
  const I2SConfig *i2s_lld_selcfg(I2SDriver *i2sp, unsigned cfgnum);
  msg_t i2s_lld_start_exchange(I2SDriver *i2sp);
  void i2s_lld_stop_exchange(I2SDriver *i2sp);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_I2S == TRUE */

#endif /* HAL_I2S_LLD_H */

/** @} */
