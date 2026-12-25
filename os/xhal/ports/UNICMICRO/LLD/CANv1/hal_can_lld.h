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
 * @file    CANv1/hal_can_lld.h
 * @brief   UM324xF CAN subsystem low level driver header.
 *
 * @addtogroup CAN
 * @{
 */

#ifndef HAL_CAN_LLD_H
#define HAL_CAN_LLD_H

#if HAL_USE_CAN || defined(__DOXYGEN__)

#include "um32_can.h"

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    UM324xF configuration options
 * @{
 */
/**
 * @brief   CAN1 driver enable switch.
 */
#if !defined(UM32_CAN_USE_CAN1) || defined(__DOXYGEN__)
#define UM32_CAN_USE_CAN1                   FALSE
#endif

/**
 * @brief   CAN2 driver enable switch.
 */
#if !defined(UM32_CAN_USE_CAN2) || defined(__DOXYGEN__)
#define UM32_CAN_USE_CAN2                   FALSE
#endif

/**
 * @brief   CAN pedantic bus-error reporting switch (@p BEI interrupt).
 */
#if !defined(UM32_CAN_REPORT_ALL_ERRORS) || defined(__DOXYGEN__)
#define UM32_CAN_REPORT_ALL_ERRORS          FALSE
#endif

/**
 * @brief   CAN1 interrupt priority level setting.
 */
#if !defined(UM32_CAN_CAN1_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_CAN_CAN1_IRQ_PRIORITY          11
#endif

/**
 * @brief   CAN2 interrupt priority level setting.
 */
#if !defined(UM32_CAN_CAN2_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_CAN_CAN2_IRQ_PRIORITY          11
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if UM32_CAN_USE_CAN1 && !UM32_HAS_CAN1
#error "CAN1 not present in the selected device"
#endif

#if UM32_CAN_USE_CAN2 && !UM32_HAS_CAN2
#error "CAN2 not present in the selected device"
#endif

#if !UM32_CAN_USE_CAN1 && !UM32_CAN_USE_CAN2
#error "CAN driver activated but no CAN peripheral assigned"
#endif

#if UM32_CAN_USE_CAN1 &&                                                    \
    !CH_IRQ_IS_VALID_PRIORITY(UM32_CAN_CAN1_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to CAN1"
#endif

#if UM32_CAN_USE_CAN2 &&                                                    \
    !CH_IRQ_IS_VALID_PRIORITY(UM32_CAN_CAN2_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to CAN2"
#endif

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Platform-dependent CAN configuration fields.
 */
#define can_lld_config_fields                                               \
  uint32_t                  mr;                                             \
  uint32_t                  btr;                                            \
  uint32_t                  bitrate;                                        \
  uint32_t                  acr;                                            \
  uint32_t                  amr

/**
 * @brief   Platform-dependent CAN driver fields.
 */
#define can_lld_driver_fields                                               \
  CAN_TypeDef               *can

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if UM32_CAN_USE_CAN1 && !defined(__DOXYGEN__)
extern hal_can_driver_c CAND1;
#endif

#if UM32_CAN_USE_CAN2 && !defined(__DOXYGEN__)
extern hal_can_driver_c CAND2;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void can_lld_init(void);
  msg_t can_lld_start(hal_can_driver_c *canp);
  void can_lld_stop(hal_can_driver_c *canp);
  void can_lld_reset(hal_can_driver_c *canp);
  const hal_can_config_t *can_lld_setcfg(hal_can_driver_c *canp,
                                         const hal_can_config_t *config);
  const hal_can_config_t *can_lld_selcfg(hal_can_driver_c *canp,
                                         unsigned cfgnum);
  void can_lld_set_callback(hal_can_driver_c *canp, drv_cb_t cb);
  bool can_lld_is_tx_empty(hal_can_driver_c *canp, canmbx_t mailbox);
  void can_lld_transmit(hal_can_driver_c *canp, canmbx_t mailbox,
                        const CANTxFrame *ctfp);
  bool can_lld_is_rx_nonempty(hal_can_driver_c *canp, canmbx_t mailbox);
  void can_lld_receive(hal_can_driver_c *canp, canmbx_t mailbox,
                       CANRxFrame *crfp);
  void can_lld_abort(hal_can_driver_c *canp, canmbx_t mailbox);
#if CAN_USE_SLEEP_MODE
  void can_lld_sleep(hal_can_driver_c *canp);
  void can_lld_wakeup(hal_can_driver_c *canp);
#endif
  msg_t canUM32SetFilter(hal_can_driver_c *canp, bool single_mode,
                         uint32_t acr, uint32_t amr);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_CAN */

#endif /* HAL_CAN_LLD_H */

/** @} */
