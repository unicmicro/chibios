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

#if (HAL_USE_CAN == TRUE) || defined(__DOXYGEN__)

#include "um32_can.h"

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   This driver reports startup/configuration failures to @p canStart().
 */
#define CAN_LLD_ENHANCED_API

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
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_CAN_CAN1_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to CAN1"
#endif

#if UM32_CAN_USE_CAN2 &&                                                    \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_CAN_CAN2_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to CAN2"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Type of a CAN driver.
 */
typedef struct hal_can_driver CANDriver;

/**
 * @brief   Type of a transmission mailbox index.
 */
typedef uint32_t canmbx_t;

#if (CAN_ENFORCE_USE_CALLBACKS == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   Type of a CAN notification callback.
 *
 * @param[in] canp      pointer to the @p CANDriver object triggering the
 *                      callback
 * @param[in] flags     flags associated to the mailbox callback
 */
typedef void (*can_callback_t)(CANDriver *canp, uint32_t flags);
#endif

/**
 * @brief   Type of a CAN configuration structure.
 * @note    Specify either @p btr (raw @p UM32_CAN_BTR_* timing fields) or
 *          @p bitrate (automatic exact solver from @p UM32_PCLK3 when
 *          @p btr == 0). Leaving both @p acr and @p amr at zero selects
 *          accept-all filtering unless @p UM32_CAN_MR_EXACT_FILTER is set in
 *          @p mr.
 */
typedef struct hal_can_config {
  /**
   * @brief   Mode and option flags (@p UM32_CAN_MR_*).
   */
  uint32_t                  mr;
  /**
   * @brief   Bit-timing fields in @p CAN_CONFIG1, or @p 0 to use @p bitrate.
   */
  uint32_t                  btr;
  /**
   * @brief   Target bit rate in bit/s when @p btr is @p 0 (1..1000000).
   */
  uint32_t                  bitrate;
  /**
   * @brief   Acceptance code register (@p CAN_ACR).
   */
  uint32_t                  acr;
  /**
   * @brief   Acceptance mask register (@p CAN_AMR, @p 1 = ignore bit).
   */
  uint32_t                  amr;
} CANConfig;

/**
 * @brief   Structure representing a CAN driver.
 */
struct hal_can_driver {
  /**
   * @brief   Driver state.
   */
  canstate_t                state;
  /**
   * @brief   Current configuration data.
   */
  const CANConfig           *config;
  /**
   * @brief   Transmission threads queue.
   */
  threads_queue_t           txqueue;
  /**
   * @brief   Receive threads queue.
   */
  threads_queue_t           rxqueue;
#if (CAN_ENFORCE_USE_CALLBACKS == FALSE) || defined(__DOXYGEN__)
  /**
   * @brief   One or more frames became available.
   */
  event_source_t            rxfull_event;
  /**
   * @brief   Transmit buffer became available.
   */
  event_source_t            txempty_event;
  /**
   * @brief   A CAN bus error happened.
   */
  event_source_t            error_event;
#if CAN_USE_SLEEP_MODE || defined(__DOXYGEN__)
  /**
   * @brief   Entering sleep state event.
   */
  event_source_t            sleep_event;
  /**
   * @brief   Exiting sleep state event.
   */
  event_source_t            wakeup_event;
#endif
#else
  /**
   * @brief   One or more frames became available callback.
   */
  can_callback_t            rxfull_cb;
  /**
   * @brief   Transmit buffer became available callback.
   */
  can_callback_t            txempty_cb;
  /**
   * @brief   CAN bus error callback.
   */
  can_callback_t            error_cb;
#if (CAN_USE_SLEEP_MODE == TRUE) || defined(__DOXYGEN__)
  /**
   * @brief   Exiting sleep state callback.
   */
  can_callback_t            wakeup_cb;
#endif
#endif
  /* End of the mandatory fields.*/
  /**
   * @brief   Pointer to the CAN registers block.
   */
  CAN_TypeDef               *can;
};

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if UM32_CAN_USE_CAN1 && !defined(__DOXYGEN__)
extern CANDriver CAND1;
#endif

#if UM32_CAN_USE_CAN2 && !defined(__DOXYGEN__)
extern CANDriver CAND2;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void can_lld_init(void);
  msg_t can_lld_start(CANDriver *canp);
  void can_lld_stop(CANDriver *canp);
  bool can_lld_is_tx_empty(CANDriver *canp, canmbx_t mailbox);
  void can_lld_transmit(CANDriver *canp,
                        canmbx_t mailbox,
                        const CANTxFrame *ctfp);
  bool can_lld_is_rx_nonempty(CANDriver *canp, canmbx_t mailbox);
  void can_lld_receive(CANDriver *canp,
                       canmbx_t mailbox,
                       CANRxFrame *crfp);
  void can_lld_abort(CANDriver *canp,
                     canmbx_t mailbox);
#if CAN_USE_SLEEP_MODE
  void can_lld_sleep(CANDriver *canp);
  void can_lld_wakeup(CANDriver *canp);
#endif
  msg_t canUM32SetFilter(CANDriver *canp, bool single_mode,
                         uint32_t acr, uint32_t amr);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_CAN == TRUE */

#endif /* HAL_CAN_LLD_H */

/** @} */
