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
 * @file    CANv1/hal_can_lld.c
 * @brief   UM324xF CAN subsystem low level driver source.
 *
 * @addtogroup CAN
 * @{
 */

#include "hal.h"

#if (HAL_USE_CAN == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

#if UM32_CAN_REPORT_ALL_ERRORS == TRUE
#define UM32_CAN_BASE_IMR                   (CAN_CONFIG1_RIM  |             \
                                             CAN_CONFIG1_TIM  |             \
                                             CAN_CONFIG1_DOIM |             \
                                             CAN_CONFIG1_EWIM |             \
                                             CAN_CONFIG1_EPIM |             \
                                             CAN_CONFIG1_BEIM)
#else
#define UM32_CAN_BASE_IMR                   (CAN_CONFIG1_RIM  |             \
                                             CAN_CONFIG1_TIM  |             \
                                             CAN_CONFIG1_DOIM |             \
                                             CAN_CONFIG1_EWIM |             \
                                             CAN_CONFIG1_EPIM)
#endif

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/** @brief CAN1 driver identifier.*/
#if UM32_CAN_USE_CAN1 || defined(__DOXYGEN__)
CANDriver CAND1;
#endif

/** @brief CAN2 driver identifier.*/
#if UM32_CAN_USE_CAN2 || defined(__DOXYGEN__)
CANDriver CAND2;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Shared CAN IRQ handler routine.
 *
 * @param[in] canp      pointer to the @p CANDriver object
 */
static void can_lld_serve_interrupt(CANDriver *canp) {
  uint32_t cfg0;
  uint32_t imr;
  uint32_t isr;
  uint32_t ecc = 0U;
  eventflags_t err_flags = 0U;

  cfg0 = canp->can->CONFIG0;
  imr  = canp->can->CONFIG1;
  isr  = cfg0 & UM32_CAN_CONFIG0_ISR_MASK;

  if ((isr & CAN_CONFIG0_BEI) != 0U) {
    ecc = canp->can->ERRCR & UM32_CAN_ERRCR_ECC_MASK;
  }

  /* Acknowledge all pending interrupt flags except RI (acknowledged on pop).*/
  if ((isr & ~CAN_CONFIG0_RI) != 0U) {
    um32_can_write_action(canp->can, isr & ~CAN_CONFIG0_RI);
  }

  if ((canp->state != CAN_READY) && (canp->state != CAN_SLEEP)) {
    return;
  }

#if CAN_USE_SLEEP_MODE
  if ((canp->state == CAN_SLEEP) && ((isr & CAN_CONFIG0_RI) != 0U)) {
    canp->state = CAN_READY;
    _can_wakeup_isr(canp);
  }
#endif

  if ((isr & CAN_CONFIG0_DOI) != 0U) {
    err_flags |= (eventflags_t)CAN_OVERFLOW_ERROR;
  }

  if ((isr & CAN_CONFIG0_EWI) != 0U) {
    if ((cfg0 & CAN_CONFIG0_BS) != 0U) {
      err_flags |= (eventflags_t)CAN_BUS_OFF_ERROR;
      if (((cfg0 & CAN_CONFIG0_RM) != 0U) &&
          ((canp->config->mr & UM32_CAN_MR_ABOM) != 0U)) {
        canp->can->CONFIG0 = (cfg0 & UM32_CAN_CONFIG0_MODE_MASK) &
                             ~CAN_CONFIG0_RM;
      }
    }
    else {
      if ((cfg0 & CAN_CONFIG0_ES) != 0U) {
        err_flags |= (eventflags_t)CAN_LIMIT_WARNING;
      }
      if ((cfg0 & CAN_CONFIG0_TBS) != 0U) {
        _can_tx_empty_isr(canp, CAN_MAILBOX_TO_MASK(1U));
      }
    }
  }

  if ((isr & CAN_CONFIG0_EPI) != 0U) {
    err_flags |= (eventflags_t)CAN_LIMIT_ERROR;
  }

#if UM32_CAN_REPORT_ALL_ERRORS == TRUE
  if (((isr & CAN_CONFIG0_BEI) != 0U) && ((imr & CAN_CONFIG1_BEIM) != 0U)) {
    err_flags |= (eventflags_t)(CAN_FRAMING_ERROR | (ecc << 16U));
  }
#else
  (void)ecc;
#endif

  if (err_flags != 0U) {
    _can_error_isr(canp, err_flags);
  }

  if (((isr & CAN_CONFIG0_TI) != 0U) && ((imr & CAN_CONFIG1_TIM) != 0U)) {
    _can_tx_empty_isr(canp, CAN_MAILBOX_TO_MASK(1U));
  }

  if (((isr & CAN_CONFIG0_RI) != 0U) && ((imr & CAN_CONFIG1_RIM) != 0U)) {
    /* Mask RIM until can_lld_receive() drains the RX FIFO.*/
    canp->can->CONFIG1 &= ~CAN_CONFIG1_RIM;
    _can_rx_full_isr(canp, CAN_MAILBOX_TO_MASK(1U));
  }
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if UM32_CAN_USE_CAN1 || defined(__DOXYGEN__)
/**
 * @brief   CAN1 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_CAN1_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  can_lld_serve_interrupt(&CAND1);

  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_CAN_USE_CAN2 || defined(__DOXYGEN__)
/**
 * @brief   CAN2 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_CAN2_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  can_lld_serve_interrupt(&CAND2);

  OSAL_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level CAN driver initialization.
 *
 * @notapi
 */
void can_lld_init(void) {

#if UM32_CAN_USE_CAN1
  canObjectInit(&CAND1);
  CAND1.can = CAN1;
#endif

#if UM32_CAN_USE_CAN2
  canObjectInit(&CAND2);
  CAND2.can = CAN2;
#endif
}

/**
 * @brief   Configures and activates the CAN peripheral.
 *
 * @param[in] canp      pointer to the @p CANDriver object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t can_lld_start(CANDriver *canp) {
  uint32_t btr = 0U;
  uint32_t amr;

  if (canp->config == NULL) {
    return HAL_RET_CONFIG_ERROR;
  }
  if (!um32_can_resolve_timing(canp->config->mr,
                               canp->config->btr,
                               canp->config->bitrate,
                               &btr)) {
    return HAL_RET_CONFIG_ERROR;
  }

#if UM32_CAN_USE_CAN1
  if (&CAND1 == canp) {
    rcmEnableCAN1();
    rcmResetCAN1();
  }
#endif
#if UM32_CAN_USE_CAN2
  if (&CAND2 == canp) {
    rcmEnableCAN2();
    rcmResetCAN2();
  }
#endif

  if (!um32_can_enter_reset(canp->can)) {
    goto failed;
  }

  amr = canp->config->amr;
  if ((canp->config->acr == 0U) &&
      (amr == 0U) &&
      ((canp->config->mr & UM32_CAN_MR_EXACT_FILTER) == 0U)) {
    amr = UM32_CAN_FILTER_MASK_ALL;
  }

  canp->can->CONFIG0 = CAN_CONFIG0_RM | CAN_CONFIG0_RXF_CLR |
                       (canp->config->mr & UM32_CAN_MR_HW_MASK) |
                       UM32_CAN_CONFIG0_ISR_MASK;
  canp->can->ACR     = canp->config->acr;
  canp->can->AMR     = amr;
  canp->can->CONFIG1 = btr | UM32_CAN_BASE_IMR;

  if (!um32_can_exit_reset(canp->can)) {
    goto failed;
  }

#if UM32_CAN_USE_CAN1
  if (&CAND1 == canp) {
    nvicEnableVector(UM32_CAN1_NUMBER, UM32_CAN_CAN1_IRQ_PRIORITY);
  }
#endif
#if UM32_CAN_USE_CAN2
  if (&CAND2 == canp) {
    nvicEnableVector(UM32_CAN2_NUMBER, UM32_CAN_CAN2_IRQ_PRIORITY);
  }
#endif

  return HAL_RET_SUCCESS;

failed:
#if UM32_CAN_USE_CAN1
  if (&CAND1 == canp) {
    rcmResetCAN1();
    rcmDisableCAN1();
  }
#endif
#if UM32_CAN_USE_CAN2
  if (&CAND2 == canp) {
    rcmResetCAN2();
    rcmDisableCAN2();
  }
#endif
  return HAL_RET_HW_FAILURE;
}

/**
 * @brief   Deactivates the CAN peripheral.
 *
 * @param[in] canp      pointer to the @p CANDriver object
 *
 * @notapi
 */
void can_lld_stop(CANDriver *canp) {

  if (canp->state == CAN_READY) {
    canp->can->CONFIG1 = 0U;
    canp->can->CONFIG0 = CAN_CONFIG0_RM | CAN_CONFIG0_RXF_CLR |
                         UM32_CAN_CONFIG0_ISR_MASK;

#if UM32_CAN_USE_CAN1
    if (&CAND1 == canp) {
      nvicDisableVector(UM32_CAN1_NUMBER);
      rcmResetCAN1();
      rcmDisableCAN1();
    }
#endif
#if UM32_CAN_USE_CAN2
    if (&CAND2 == canp) {
      nvicDisableVector(UM32_CAN2_NUMBER);
      rcmResetCAN2();
      rcmDisableCAN2();
    }
#endif
  }
}

/**
 * @brief   Determines whether a frame can be transmitted.
 *
 * @param[in] canp      pointer to the @p CANDriver object
 * @param[in] mailbox   mailbox number, @p CAN_ANY_MAILBOX or @p 1
 * @return              The queue space availability.
 *
 * @notapi
 */
bool can_lld_is_tx_empty(CANDriver *canp, canmbx_t mailbox) {

  if ((mailbox == CAN_ANY_MAILBOX) || (mailbox == 1U)) {
    return (canp->can->CONFIG0 & (CAN_CONFIG0_BS | CAN_CONFIG0_TBS)) ==
           CAN_CONFIG0_TBS;
  }

  return false;
}

/**
 * @brief   Inserts a frame into the transmit buffer.
 *
 * @param[in] canp      pointer to the @p CANDriver object
 * @param[in] mailbox   mailbox number, @p CAN_ANY_MAILBOX or @p 1
 * @param[in] ctfp      pointer to the CAN frame to be transmitted
 *
 * @notapi
 */
void can_lld_transmit(CANDriver *canp,
                      canmbx_t mailbox,
                      const CANTxFrame *ctfp) {

  if ((mailbox == CAN_ANY_MAILBOX) || (mailbox == 1U)) {
    bool single_shot = ((canp->config->mr & UM32_CAN_MR_NART) != 0U);

    um32_can_hw_transmit(canp->can, ctfp, single_shot);
  }
}

/**
 * @brief   Determines whether a frame has been received.
 *
 * @param[in] canp      pointer to the @p CANDriver object
 * @param[in] mailbox   mailbox number, @p CAN_ANY_MAILBOX or @p 1
 * @return              @p true if at least one complete frame is queued.
 *
 * @notapi
 */
bool can_lld_is_rx_nonempty(CANDriver *canp, canmbx_t mailbox) {

  if ((mailbox == CAN_ANY_MAILBOX) || (mailbox == 1U)) {
    return (canp->can->CONFIG0 & CAN_CONFIG0_RI) != 0U;
  }

  return false;
}

/**
 * @brief   Receives a frame from the input FIFO.
 *
 * @param[in]  canp     pointer to the @p CANDriver object
 * @param[in]  mailbox  mailbox number, @p CAN_ANY_MAILBOX or @p 1
 * @param[out] crfp     pointer to the buffer where the CAN frame is copied
 *
 * @notapi
 */
void can_lld_receive(CANDriver *canp,
                     canmbx_t mailbox,
                     CANRxFrame *crfp) {

  if (((mailbox == CAN_ANY_MAILBOX) || (mailbox == 1U)) &&
      ((canp->can->CONFIG0 & CAN_CONFIG0_RI) != 0U)) {
    um32_can_hw_receive(canp->can, crfp);
    if ((canp->can->CONFIG0 & CAN_CONFIG0_RI) == 0U) {
      canp->can->CONFIG1 |= CAN_CONFIG1_RIM;
    }
  }
}

/**
 * @brief   Tries to abort an ongoing transmission.
 *
 * @param[in] canp      pointer to the @p CANDriver object
 * @param[in] mailbox   mailbox number (@p 1)
 *
 * @notapi
 */
void can_lld_abort(CANDriver *canp, canmbx_t mailbox) {

  if (mailbox == 1U) {
    um32_can_write_action(canp->can, CAN_CONFIG0_AT);
    if ((canp->can->CONFIG0 & (CAN_CONFIG0_TS | CAN_CONFIG0_TBS)) ==
        CAN_CONFIG0_TBS) {
      um32_can_write_action(canp->can, CAN_CONFIG0_TI);
    }
  }
}

#if CAN_USE_SLEEP_MODE || defined(__DOXYGEN__)
/**
 * @brief   Enters software sleep state.
 * @note    The UM324xF CAN IP has no hardware sleep mode; RX traffic wakes
 *          the driver from the @p RI interrupt.
 *
 * @param[in] canp      pointer to the @p CANDriver object
 *
 * @notapi
 */
void can_lld_sleep(CANDriver *canp) {

  (void)canp;
}

/**
 * @brief   Leaves software sleep state.
 *
 * @param[in] canp      pointer to the @p CANDriver object
 *
 * @notapi
 */
void can_lld_wakeup(CANDriver *canp) {

  (void)canp;
}
#endif /* CAN_USE_SLEEP_MODE */

/**
 * @brief   Reprograms the UM324xF CAN acceptance filter (briefly enters reset).
 *
 * @param[in] canp        pointer to a started @p CANDriver object
 * @param[in] single_mode @p true for single 32-bit filter (@p AFM = 1),
 *                        @p false for dual filter (@p AFM = 0)
 * @param[in] acr         acceptance code word (@p CAN_ACR)
 * @param[in] amr         acceptance mask word (@p CAN_AMR, @p 1 = ignore bit)
 * @return                The operation status.
 *
 * @api
 */
msg_t canUM32SetFilter(CANDriver *canp, bool single_mode,
                       uint32_t acr, uint32_t amr) {
  uint32_t mode_bits;

  osalDbgCheck(canp != NULL);

  osalSysLock();
  osalDbgAssert(canp->state == CAN_READY, "invalid state");

  if (!um32_can_enter_reset(canp->can)) {
    osalSysUnlock();
    return HAL_RET_HW_FAILURE;
  }

  mode_bits = (canp->can->CONFIG0 & CAN_CONFIG0_LOM) |
              (single_mode ? CAN_CONFIG0_AFM : 0U);
  canp->can->CONFIG0 = CAN_CONFIG0_RM | mode_bits;
  canp->can->ACR     = acr;
  canp->can->AMR     = amr;

  if (!um32_can_exit_reset(canp->can)) {
    osalSysUnlock();
    return HAL_RET_HW_FAILURE;
  }

  osalSysUnlock();
  return HAL_RET_SUCCESS;
}

#endif /* HAL_USE_CAN == TRUE */

/** @} */
