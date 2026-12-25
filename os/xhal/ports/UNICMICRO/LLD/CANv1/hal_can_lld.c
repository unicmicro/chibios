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

#if HAL_USE_CAN || defined(__DOXYGEN__)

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
hal_can_driver_c CAND1;
#endif

/** @brief CAN2 driver identifier.*/
#if UM32_CAN_USE_CAN2 || defined(__DOXYGEN__)
hal_can_driver_c CAND2;
#endif

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Shared CAN IRQ handler routine.
 *
 * @param[in] canp      pointer to the @p hal_can_driver_c object
 */
static void can_lld_serve_interrupt(hal_can_driver_c *canp) {
  const hal_can_config_t *cfg = (const hal_can_config_t *)canp->config;
  uint32_t cfg0;
  uint32_t imr;
  uint32_t isr;
  uint32_t ecc = 0U;
  canerror_t err_flags = 0U;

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

  if ((canp->state != HAL_DRV_STATE_READY) && (canp->state != CAN_SLEEP)) {
    return;
  }

#if CAN_USE_SLEEP_MODE
  if ((canp->state == CAN_SLEEP) && ((isr & CAN_CONFIG0_RI) != 0U)) {
    _can_wakeup_isr(canp);
  }
#endif

  if ((isr & CAN_CONFIG0_DOI) != 0U) {
    err_flags |= CAN_OVERFLOW_ERROR;
  }

  if ((isr & CAN_CONFIG0_EWI) != 0U) {
    if ((cfg0 & CAN_CONFIG0_BS) != 0U) {
      err_flags |= CAN_BUS_OFF_ERROR;
      if (((cfg0 & CAN_CONFIG0_RM) != 0U) &&
          (cfg != NULL) &&
          ((cfg->mr & UM32_CAN_MR_ABOM) != 0U)) {
        canp->can->CONFIG0 = (cfg0 & UM32_CAN_CONFIG0_MODE_MASK) &
                             ~CAN_CONFIG0_RM;
      }
    }
    else {
      if ((cfg0 & CAN_CONFIG0_ES) != 0U) {
        err_flags |= CAN_LIMIT_WARNING;
      }
      if ((cfg0 & CAN_CONFIG0_TBS) != 0U) {
        _can_tx_empty_isr(canp, CAN_MAILBOX_TO_MASK(1U));
      }
    }
  }

  if ((isr & CAN_CONFIG0_EPI) != 0U) {
    err_flags |= CAN_LIMIT_ERROR;
  }

#if UM32_CAN_REPORT_ALL_ERRORS == TRUE
  if (((isr & CAN_CONFIG0_BEI) != 0U) && ((imr & CAN_CONFIG1_BEIM) != 0U)) {
    err_flags |= (canerror_t)(CAN_FRAMING_ERROR | (ecc << 16U));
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
CH_IRQ_HANDLER(UM32_CAN1_HANDLER) {

  CH_IRQ_PROLOGUE();

  can_lld_serve_interrupt(&CAND1);

  CH_IRQ_EPILOGUE();
}
#endif

#if UM32_CAN_USE_CAN2 || defined(__DOXYGEN__)
/**
 * @brief   CAN2 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_CAN2_HANDLER) {

  CH_IRQ_PROLOGUE();

  can_lld_serve_interrupt(&CAND2);

  CH_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Initializes the driver without accessing stopped hardware.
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
 * @brief   Configures and starts the CAN controller.
 *
 * @param[in,out] canp          Pointer to the CAN driver instance.
 * @return                      The operation status.
 *
 * @notapi
 */
msg_t can_lld_start(hal_can_driver_c *canp) {
  const hal_can_config_t *cfg = (const hal_can_config_t *)canp->config;
  uint32_t btr = 0U;
  uint32_t amr;

  if (cfg == NULL) {
    cfg = can_lld_selcfg(canp, 0U);
  }
  if ((cfg == NULL) || (can_lld_setcfg(canp, cfg) == NULL)) {
    return HAL_RET_CONFIG_ERROR;
  }
  if (!um32_can_resolve_timing(cfg->mr, cfg->btr, cfg->bitrate, &btr)) {
    return HAL_RET_CONFIG_ERROR;
  }
  canp->config = cfg;

  chSysLock();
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
  chSysUnlock();

  if (!um32_can_enter_reset(canp->can)) {
    goto failed;
  }

  amr = cfg->amr;
  if ((cfg->acr == 0U) &&
      (amr == 0U) &&
      ((cfg->mr & UM32_CAN_MR_EXACT_FILTER) == 0U)) {
    amr = UM32_CAN_FILTER_MASK_ALL;
  }

  canp->can->CONFIG0 = CAN_CONFIG0_RM | CAN_CONFIG0_RXF_CLR |
                       (cfg->mr & UM32_CAN_MR_HW_MASK) |
                       UM32_CAN_CONFIG0_ISR_MASK;
  canp->can->ACR     = cfg->acr;
  canp->can->AMR     = amr;
  canp->can->CONFIG1 = btr | UM32_CAN_BASE_IMR;
  can_lld_reset(canp);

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
  chSysLock();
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
  chSysUnlock();
  return HAL_RET_HW_FAILURE;
}

/**
 * @brief   Disables interrupts and resets the CAN controller.
 *
 * @param[in,out] canp          Pointer to the CAN driver instance.
 *
 * @notapi
 */
void can_lld_stop(hal_can_driver_c *canp) {

  if (canp->state != HAL_DRV_STATE_STOP) {
    canp->can->CONFIG1 = 0U;
    canp->can->CONFIG0 = CAN_CONFIG0_RM | CAN_CONFIG0_RXF_CLR |
                         UM32_CAN_CONFIG0_ISR_MASK;

    chSysLock();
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
    chSysUnlock();
  }
}

/**
 * @brief   Resets the frontend's cached notifications.
 *
 * @param[in,out] canp          Pointer to the CAN driver instance.
 *
 * @notapi
 */
void can_lld_reset(hal_can_driver_c *canp) {

  canp->events          = 0U;
  canp->rx_mailbox_mask = 0U;
  canp->tx_mailbox_mask = 0U;
  canp->tx_error_mask   = 0U;
  canp->errors          = 0U;
}

/**
 * @brief   Validates a configuration without touching hardware.
 *
 * @param[in,out] canp          Pointer to the CAN driver instance.
 * @param[in]     config        Pointer to the configuration structure.
 * @return                      The accepted configuration or @p NULL.
 *
 * @notapi
 */
const hal_can_config_t *can_lld_setcfg(hal_can_driver_c *canp,
                                       const hal_can_config_t *config) {
  uint32_t btr;

  if (config == NULL) {
    return can_lld_selcfg(canp, 0U);
  }
  if (!um32_can_resolve_timing(config->mr, config->btr,
                               config->bitrate, &btr)) {
    return NULL;
  }
  if ((canp->state == HAL_DRV_STATE_READY) && (config != canp->config)) {
    return NULL;
  }

  return config;
}

/**
 * @brief   Selects a user configuration; no guessed default bit rate.
 *
 * @param[in,out] canp          Pointer to the CAN driver instance.
 * @param[in]     cfgnum        Configuration selector.
 * @return                      The selected configuration or @p NULL.
 *
 * @notapi
 */
const hal_can_config_t *can_lld_selcfg(hal_can_driver_c *canp,
                                       unsigned cfgnum) {

#if CAN_USE_CONFIGURATIONS
  extern const can_configurations_t can_configurations;

  if (cfgnum < can_configurations.cfgsnum) {
    return can_lld_setcfg(canp, &can_configurations.cfgs[cfgnum]);
  }
#else
  (void)canp;
  (void)cfgnum;
#endif

  return NULL;
}

/**
 * @brief   Associates a callback to the CAN driver instance.
 *
 * @param[in,out] canp          Pointer to the CAN driver instance.
 * @param[in]     cb            Callback function pointer.
 *
 * @notapi
 */
void can_lld_set_callback(hal_can_driver_c *canp, drv_cb_t cb) {

  (void)canp;
  (void)cb;
}

/**
 * @brief   Determines whether a frame can be transmitted.
 *
 * @param[in,out] canp          Pointer to the CAN driver instance.
 * @param[in]     mailbox       Mailbox number, @p CAN_ANY_MAILBOX or @p 1.
 * @return                      The queue space availability.
 *
 * @notapi
 */
bool can_lld_is_tx_empty(hal_can_driver_c *canp, canmbx_t mailbox) {

  if ((mailbox == CAN_ANY_MAILBOX) || (mailbox == 1U)) {
    return (canp->can->CONFIG0 & (CAN_CONFIG0_BS | CAN_CONFIG0_TBS)) ==
           CAN_CONFIG0_TBS;
  }

  return false;
}

/**
 * @brief   Inserts a frame into the transmit buffer.
 *
 * @param[in,out] canp          Pointer to the CAN driver instance.
 * @param[in]     mailbox       Mailbox number, @p CAN_ANY_MAILBOX or @p 1.
 * @param[in]     ctfp          Frame to transmit.
 *
 * @notapi
 */
void can_lld_transmit(hal_can_driver_c *canp,
                      canmbx_t mailbox,
                      const CANTxFrame *ctfp) {

  if ((mailbox == CAN_ANY_MAILBOX) || (mailbox == 1U)) {
    const hal_can_config_t *cfg = (const hal_can_config_t *)canp->config;
    bool single_shot = ((cfg->mr & UM32_CAN_MR_NART) != 0U);

    um32_can_hw_transmit(canp->can, ctfp, single_shot);
  }
}

/**
 * @brief   Determines whether a frame has been received.
 *
 * @param[in,out] canp          Pointer to the CAN driver instance.
 * @param[in]     mailbox       Mailbox number, @p CAN_ANY_MAILBOX or @p 1.
 * @return                      @p true if at least one complete frame is ready.
 *
 * @notapi
 */
bool can_lld_is_rx_nonempty(hal_can_driver_c *canp, canmbx_t mailbox) {

  if ((mailbox == CAN_ANY_MAILBOX) || (mailbox == 1U)) {
    return (canp->can->CONFIG0 & CAN_CONFIG0_RI) != 0U;
  }

  return false;
}

/**
 * @brief   Receives a frame from the input FIFO.
 *
 * @param[in,out] canp          Pointer to the CAN driver instance.
 * @param[in]     mailbox       Mailbox number, @p CAN_ANY_MAILBOX or @p 1.
 * @param[out]    crfp          Receive buffer.
 *
 * @notapi
 */
void can_lld_receive(hal_can_driver_c *canp,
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
 * @param[in,out] canp          Pointer to the CAN driver instance.
 * @param[in]     mailbox       Mailbox number (@p 1).
 *
 * @notapi
 */
void can_lld_abort(hal_can_driver_c *canp, canmbx_t mailbox) {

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
 *
 * @param[in,out] canp          Pointer to the CAN driver instance.
 *
 * @notapi
 */
void can_lld_sleep(hal_can_driver_c *canp) {

  (void)canp;
}

/**
 * @brief   Leaves software sleep state.
 *
 * @param[in,out] canp          Pointer to the CAN driver instance.
 *
 * @notapi
 */
void can_lld_wakeup(hal_can_driver_c *canp) {

  (void)canp;
}
#endif /* CAN_USE_SLEEP_MODE */

/**
 * @brief   Reprograms the UM324xF CAN acceptance filter (briefly enters reset).
 *
 * @param[in,out] canp          Pointer to a started CAN driver instance.
 * @param[in]     single_mode   @p true for single 32-bit filter (@p AFM = 1),
 *                              @p false for dual filter (@p AFM = 0).
 * @param[in]     acr           Acceptance code word (@p CAN_ACR).
 * @param[in]     amr           Acceptance mask word (@p CAN_AMR, @p 1 = ignore).
 * @return                      The operation status.
 *
 * @api
 */
msg_t canUM32SetFilter(hal_can_driver_c *canp, bool single_mode,
                       uint32_t acr, uint32_t amr) {
  uint32_t mode_bits;

  chDbgCheck(canp != NULL);

  chSysLock();
  chDbgAssert(canp->state == HAL_DRV_STATE_READY, "invalid state");

  if (!um32_can_enter_reset(canp->can)) {
    chSysUnlock();
    return HAL_RET_HW_FAILURE;
  }

  mode_bits = (canp->can->CONFIG0 & CAN_CONFIG0_LOM) |
              (single_mode ? CAN_CONFIG0_AFM : 0U);
  canp->can->CONFIG0 = CAN_CONFIG0_RM | mode_bits;
  canp->can->ACR     = acr;
  canp->can->AMR     = amr;

  if (!um32_can_exit_reset(canp->can)) {
    chSysUnlock();
    return HAL_RET_HW_FAILURE;
  }

  chSysUnlock();
  return HAL_RET_SUCCESS;
}

#endif /* HAL_USE_CAN */

/** @} */
