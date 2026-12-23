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
 * @file    I2Cv1/hal_i2c_lld.c
 * @brief   UM324xF XHAL I2C master low level driver source.
 *
 * @addtogroup I2C
 * @{
 */

#include "hal.h"

#if (HAL_USE_I2C == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   I2C1 driver identifier.
 */
#if (UM32_I2C_USE_I2C1 == TRUE) || defined(__DOXYGEN__)
hal_i2c_driver_c I2CD1;
#endif

/**
 * @brief   I2C2 driver identifier.
 */
#if (UM32_I2C_USE_I2C2 == TRUE) || defined(__DOXYGEN__)
hal_i2c_driver_c I2CD2;
#endif

/**
 * @brief   I2C3 driver identifier.
 */
#if (UM32_I2C_USE_I2C3 == TRUE) || defined(__DOXYGEN__)
hal_i2c_driver_c I2CD3;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Driver default configuration.
 */
static const hal_i2c_config_t i2c_default_config = I2C_DEFAULT_CONFIGURATION;

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Opens a new odd transfer generation under the system lock.
 */
static void i2c_lld_tgen_open(hal_i2c_driver_c *i2cp) {

  chDbgAssert((i2cp->tgen & 1U) == 0U, "transfer already in flight");

  i2cp->tgen++;
}

/**
 * @brief   Checks whether the selected I2C peripheral APB1 clock is enabled.
 */
static bool i2c_lld_is_clocked(const hal_i2c_driver_c *i2cp) {

  if (false) {
  }
#if UM32_I2C_USE_I2C1 == TRUE
  else if (&I2CD1 == i2cp) {
    return (RCM->APB1CKENR & RCM_APB1CKENR_I2C1EN) != 0U;
  }
#endif
#if UM32_I2C_USE_I2C2 == TRUE
  else if (&I2CD2 == i2cp) {
    return (RCM->APB1CKENR & RCM_APB1CKENR_I2C2EN) != 0U;
  }
#endif
#if UM32_I2C_USE_I2C3 == TRUE
  else if (&I2CD3 == i2cp) {
    return (RCM->APB1CKENR & RCM_APB1CKENR_I2C3EN) != 0U;
  }
#endif
  else {
    chDbgAssert(false, "invalid I2C instance");
  }

  return false;
}

/**
 * @brief   Pulses RCM reset on the selected I2C peripheral.
 */
static void i2c_lld_reset_peripheral(hal_i2c_driver_c *i2cp) {

  if (false) {
  }
#if UM32_I2C_USE_I2C1 == TRUE
  else if (&I2CD1 == i2cp) {
    rcmResetI2C1();
  }
#endif
#if UM32_I2C_USE_I2C2 == TRUE
  else if (&I2CD2 == i2cp) {
    rcmResetI2C2();
  }
#endif
#if UM32_I2C_USE_I2C3 == TRUE
  else if (&I2CD3 == i2cp) {
    rcmResetI2C3();
  }
#endif
  else {
    chDbgAssert(false, "invalid I2C instance");
  }
}

/**
 * @brief   Disables NVIC vector, resets peripheral and gates APB1 clock.
 */
static void i2c_lld_deactivate(hal_i2c_driver_c *i2cp) {

  if (false) {
  }
#if UM32_I2C_USE_I2C1 == TRUE
  else if (&I2CD1 == i2cp) {
    nvicDisableVector(UM32_I2C1_NUMBER);
    rcmResetI2C1();
    rcmDisableI2C1();
  }
#endif
#if UM32_I2C_USE_I2C2 == TRUE
  else if (&I2CD2 == i2cp) {
    nvicDisableVector(UM32_I2C2_NUMBER);
    rcmResetI2C2();
    rcmDisableI2C2();
  }
#endif
#if UM32_I2C_USE_I2C3 == TRUE
  else if (&I2CD3 == i2cp) {
    nvicDisableVector(UM32_I2C3_NUMBER);
    rcmResetI2C3();
    rcmDisableI2C3();
  }
#endif
  else {
    chDbgAssert(false, "invalid I2C instance");
  }
}

/**
 * @brief   Applies a register snapshot leaving the controller enabled and idle.
 */
static bool i2c_lld_apply_regs(hal_i2c_driver_c *i2cp,
                               const um32_i2c_regs_t *regs) {
  I2C_TypeDef *dp = i2cp->i2c;

  dp->INTMASK = 0U;
  dp->EN      = 0U;
  if (!um32_i2c_wait_enable_state(dp, 0U)) {
    i2c_lld_reset_peripheral(i2cp);
  }

  um32_i2c_write_regs(dp, regs);
  dp->EN = I2C_EN_ENABLE;
  if (!um32_i2c_wait_enable_state(dp, I2C_ENSR_IC_EN)) {
    return false;
  }

  um32_i2c_clear_all_flags(dp);

  return true;
}

/**
 * @brief   Checks whether the controller is idle and ready to start a transfer.
 */
static msg_t i2c_lld_check_startable(hal_i2c_driver_c *i2cp) {
  I2C_TypeDef *dp = i2cp->i2c;

  if (i2cp->abort_pending) {
    if ((dp->EN & I2C_EN_ABORT) != 0U) {
      return HAL_RET_HW_BUSY;
    }
    i2cp->abort_pending = false;
  }

  if ((dp->SR & I2C_SR_ACTIVITY) != 0U) {
    return HAL_RET_HW_BUSY;
  }

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Programs the target slave address through a confirmed enable cycle.
 */
static msg_t i2c_lld_setup_transfer(hal_i2c_driver_c *i2cp, i2caddr_t addr) {
  I2C_TypeDef *dp = i2cp->i2c;
  um32_i2c_regs_t regs;

  dp->INTMASK = 0U;
  dp->EN      = 0U;
  if (!um32_i2c_wait_enable_state(dp, 0U)) {
    um32_i2c_read_regs(dp, &regs);
    (void)i2c_lld_apply_regs(i2cp, &regs);
    return HAL_RET_HW_BUSY;
  }

  dp->TAR  = (uint32_t)addr & I2C_TAR_ADDR_Msk;
  dp->RXTL = 0U;
  dp->TXTL = 0U;
  dp->EN   = I2C_EN_ENABLE;
  if (!um32_i2c_wait_enable_state(dp, I2C_ENSR_IC_EN)) {
    um32_i2c_read_regs(dp, &regs);
    (void)i2c_lld_apply_regs(i2cp, &regs);
    return HAL_RET_HW_BUSY;
  }

  um32_i2c_clear_all_flags(dp);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Claims the terminal event, quiesces IRQs and wakes any waiter.
 */
static void i2c_lld_claim_terminal(hal_i2c_driver_c *i2cp, msg_t msg) {
  I2C_TypeDef *dp = i2cp->i2c;

  chDbgAssert((i2cp->tgen & 1U) != 0U, "generation already claimed");

  i2cp->tgen++;
  dp->INTMASK = 0U;
  um32_i2c_clear_all_flags(dp);

  i2cp->state = HAL_DRV_STATE_READY;
#if I2C_USE_SYNCHRONIZATION == TRUE
  chThdResumeI(&i2cp->sync_transfer, msg);
#else
  (void)msg;
#endif
}

/**
 * @brief   Transmission error and asynchronous abort completion service.
 */
static bool i2c_lld_serve_errors(hal_i2c_driver_c *i2cp) {
  I2C_TypeDef *dp = i2cp->i2c;
  uint32_t raw;
  bool claimed;

  raw = dp->RAWISR;
  if ((raw & I2C_RAWISR_TX_ABRT) != 0U) {
    i2cp->abort_pending = false;
  }

  claimed = ((i2cp->tgen & 1U) != 0U) && ((raw & UM32_I2C_ERROR_RAW) != 0U);
  if (claimed) {
    i2cp->errors |= um32_i2c_decode_errors(dp, raw);
    i2c_lld_claim_terminal(i2cp, MSG_RESET);
  }
  else if ((i2cp->tgen & 1U) == 0U) {
    dp->INTMASK = 0U;
    um32_i2c_clear_all_flags(dp);
  }
  else {
    /* Already consumed by a concurrent transfer setup.*/
  }

  return claimed;
}

/**
 * @brief   Feeds TX data or queues RX read commands when TX FIFO is empty.
 */
static void i2c_lld_serve_tx_empty(hal_i2c_driver_c *i2cp) {
  I2C_TypeDef *dp = i2cp->i2c;

  chDbgAssert((i2cp->tgen & 1U) != 0U, "no transfer in flight");

  if (i2cp->state == HAL_DRV_STATE_ACTIVE) {
    um32_i2c_push_tx_batch(dp, &i2cp->txptr, &i2cp->txbytes,
                           i2cp->rxreq, &i2cp->stop_expected);
    if (i2cp->txbytes == 0U) {
      if (i2cp->rxreq > 0U) {
        i2cp->state        = I2C_ACTIVE_RX;
        i2cp->send_restart = true;
      }
      else {
        dp->INTMASK &= ~I2C_INTMASK_TX_EMPTY;
      }
    }
  }
  else {
    um32_i2c_push_rx_requests(dp, &i2cp->rxreq, &i2cp->send_restart,
                              &i2cp->stop_expected);
  }
}

/**
 * @brief   Drains a completed RX batch and arms the next batch or STOP wait.
 */
static void i2c_lld_serve_rx_full(hal_i2c_driver_c *i2cp) {
  I2C_TypeDef *dp = i2cp->i2c;

  chDbgAssert((i2cp->tgen & 1U) != 0U, "no transfer in flight");

  um32_i2c_drain_rx_fifo(dp, &i2cp->rxptr, &i2cp->rxrem);

  if (i2cp->rxreq == 0U) {
    dp->INTMASK &= ~(I2C_INTMASK_RX_FULL | I2C_INTMASK_TX_EMPTY);
  }
  else {
    dp->INTMASK = (dp->INTMASK & ~I2C_INTMASK_RX_FULL) | I2C_INTMASK_TX_EMPTY;
  }
}

/**
 * @brief   STOP detection service with own-completion arbitration.
 */
static bool i2c_lld_serve_stop(hal_i2c_driver_c *i2cp) {
  I2C_TypeDef *dp = i2cp->i2c;
  bool claimed = false;

  chDbgAssert((i2cp->tgen & 1U) != 0U, "no transfer in flight");

  if ((dp->RAWISR & UM32_I2C_ERROR_RAW) != 0U) {
    (void)dp->CLRSTOPDET;
  }
  else {
    if (!um32_i2c_own_stop_completed(dp, i2cp->stop_expected)) {
      (void)dp->CLRSTOPDET;
    }

    if (um32_i2c_own_stop_completed(dp, i2cp->stop_expected)) {
      chDbgAssert((i2cp->txbytes == 0U) && (i2cp->rxreq == 0U),
                  "counters not drained");
      um32_i2c_drain_rx_fifo(dp, &i2cp->rxptr, &i2cp->rxrem);
      i2c_lld_claim_terminal(i2cp, MSG_OK);
      claimed = true;
    }
  }

  return claimed;
}

/**
 * @brief   Shared I2C interrupt dispatcher.
 */
static void i2c_lld_serve_interrupt(hal_i2c_driver_c *i2cp) {
  I2C_TypeDef *dp = i2cp->i2c;
  uint32_t intr;
  bool claimed = false;

  chSysLockFromISR();

  intr = dp->ISR;

  if (i2cp->state == HAL_DRV_STATE_STOPPING) {
    if (intr != 0U) {
      dp->INTMASK = 0U;
      um32_i2c_clear_all_flags(dp);
    }
  }
  else if ((intr & UM32_I2C_ERROR_INTMASK) != 0U) {
    claimed = i2c_lld_serve_errors(i2cp);
  }
  else if ((i2cp->tgen & 1U) == 0U) {
    if (intr != 0U) {
      dp->INTMASK = 0U;
      um32_i2c_clear_all_flags(dp);
    }
  }
  else if ((intr & I2C_ISR_TX_EMPTY) != 0U) {
    i2c_lld_serve_tx_empty(i2cp);
  }
  else if ((intr & I2C_ISR_RX_FULL) != 0U) {
    i2c_lld_serve_rx_full(i2cp);
  }
  else if ((intr & I2C_ISR_STOP_DET) != 0U) {
    claimed = i2c_lld_serve_stop(i2cp);
  }
  else {
    /* Spurious or already-cleared source.*/
  }

  chSysUnlockFromISR();

  if (claimed) {
    __cbdrv_invoke_cb(i2cp);
  }
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if (UM32_I2C_USE_I2C1 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   I2C1 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_I2C1_HANDLER) {

  CH_IRQ_PROLOGUE();

  i2c_lld_serve_interrupt(&I2CD1);

  CH_IRQ_EPILOGUE();
}
#endif

#if (UM32_I2C_USE_I2C2 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   I2C2 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_I2C2_HANDLER) {

  CH_IRQ_PROLOGUE();

  i2c_lld_serve_interrupt(&I2CD2);

  CH_IRQ_EPILOGUE();
}
#endif

#if (UM32_I2C_USE_I2C3 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   I2C3 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_I2C3_HANDLER) {

  CH_IRQ_PROLOGUE();

  i2c_lld_serve_interrupt(&I2CD3);

  CH_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level I2C driver initialization.
 *
 * @notapi
 */
void i2c_lld_init(void) {

#if UM32_I2C_USE_I2C1 == TRUE
  i2cObjectInit(&I2CD1);
  I2CD1.i2c           = I2C1;
  I2CD1.tgen          = 0U;
  I2CD1.stop_expected = false;
  I2CD1.abort_pending = false;
#endif

#if UM32_I2C_USE_I2C2 == TRUE
  i2cObjectInit(&I2CD2);
  I2CD2.i2c           = I2C2;
  I2CD2.tgen          = 0U;
  I2CD2.stop_expected = false;
  I2CD2.abort_pending = false;
#endif

#if UM32_I2C_USE_I2C3 == TRUE
  i2cObjectInit(&I2CD3);
  I2CD3.i2c           = I2C3;
  I2CD3.tgen          = 0U;
  I2CD3.stop_expected = false;
  I2CD3.abort_pending = false;
#endif
}

/**
 * @brief   Configures and activates the I2C peripheral.
 *
 * @param[in] i2cp      pointer to the @p hal_i2c_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t i2c_lld_start(hal_i2c_driver_c *i2cp) {

  if (false) {
  }
#if UM32_I2C_USE_I2C1 == TRUE
  else if (&I2CD1 == i2cp) {
    rcmEnableI2C1();
    rcmResetI2C1();
    nvicEnableVector(UM32_I2C1_NUMBER, UM32_I2C_I2C1_IRQ_PRIORITY);
  }
#endif
#if UM32_I2C_USE_I2C2 == TRUE
  else if (&I2CD2 == i2cp) {
    rcmEnableI2C2();
    rcmResetI2C2();
    nvicEnableVector(UM32_I2C2_NUMBER, UM32_I2C_I2C2_IRQ_PRIORITY);
  }
#endif
#if UM32_I2C_USE_I2C3 == TRUE
  else if (&I2CD3 == i2cp) {
    rcmEnableI2C3();
    rcmResetI2C3();
    nvicEnableVector(UM32_I2C3_NUMBER, UM32_I2C_I2C3_IRQ_PRIORITY);
  }
#endif
  else {
    chDbgAssert(false, "invalid I2C instance");
    return HAL_RET_NO_RESOURCE;
  }

  i2cp->config = i2c_lld_setcfg(i2cp, (const hal_i2c_config_t *)i2cp->config);
  if (i2cp->config == NULL) {
    i2c_lld_deactivate(i2cp);
    return HAL_RET_CONFIG_ERROR;
  }

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the I2C peripheral.
 *
 * @param[in] i2cp      pointer to the @p hal_i2c_driver_c object
 *
 * @notapi
 */
void i2c_lld_stop(hal_i2c_driver_c *i2cp) {

  if (i2cp->state != HAL_DRV_STATE_STOP) {
    chSysLock();
    if ((i2cp->tgen & 1U) != 0U) {
      i2cp->tgen++;
    }
    i2cp->abort_pending = false;
    i2cp->i2c->INTMASK  = 0U;
    chSysUnlock();

    i2c_lld_deactivate(i2cp);
  }
}

/**
 * @brief   Applies and validates an I2C configuration transactionally.
 *
 * @param[in] i2cp      pointer to the @p hal_i2c_driver_c object
 * @param[in] config    pointer to the @p hal_i2c_config_t structure
 * @return              A pointer to the applied configuration structure, or
 *                      @p NULL on error.
 *
 * @notapi
 */
const hal_i2c_config_t *i2c_lld_setcfg(hal_i2c_driver_c *i2cp,
                                       const hal_i2c_config_t *config) {
  um32_i2c_regs_t newregs, oldregs;
  uint32_t pclk1;

  if (config == NULL) {
    config = &i2c_default_config;
  }

  if (((i2cp->tgen & 1U) != 0U) || i2cp->abort_pending) {
    return NULL;
  }

  pclk1 = (uint32_t)halClockGetPointX(CLK_PCLK1);
  if (!um32_i2c_derive_regs(pclk1, config->baudrate,
                            (bool)(UM32_I2C_ADDRESS_MODE_10BIT == TRUE),
                            &newregs)) {
    return NULL;
  }

  if (!i2c_lld_is_clocked(i2cp)) {
    return config;
  }

  um32_i2c_read_regs(i2cp->i2c, &oldregs);
  if (!i2c_lld_apply_regs(i2cp, &newregs)) {
    (void)i2c_lld_apply_regs(i2cp, &oldregs);
    return NULL;
  }

  return config;
}

/**
 * @brief   Selects one of the pre-defined I2C configurations.
 *
 * @param[in] i2cp      pointer to the @p hal_i2c_driver_c object
 * @param[in] cfgnum    driver configuration number
 * @return              The configuration pointer.
 *
 * @notapi
 */
const hal_i2c_config_t *i2c_lld_selcfg(hal_i2c_driver_c *i2cp,
                                       unsigned cfgnum) {
#if I2C_USE_CONFIGURATIONS == TRUE
  extern const i2c_configurations_t i2c_configurations;

  if (cfgnum >= i2c_configurations.cfgsnum) {
    return NULL;
  }

  return i2c_lld_setcfg(i2cp, &i2c_configurations.cfgs[cfgnum]);
#else

  if (cfgnum > 0U) {
    return NULL;
  }

  return i2c_lld_setcfg(i2cp, NULL);
#endif
}

/**
 * @brief   Low level callback configuration hook.
 *
 * @param[in] i2cp      pointer to the @p hal_i2c_driver_c object
 * @param[in] cb        callback pointer
 *
 * @notapi
 */
void i2c_lld_set_callback(hal_i2c_driver_c *i2cp, drv_cb_t cb) {

  (void)i2cp;
  (void)cb;
}

/**
 * @brief   Stops the ongoing I2C transfer.
 *
 * @param[in] i2cp      pointer to the @p hal_i2c_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t i2c_lld_stop_transfer(hal_i2c_driver_c *i2cp) {
  I2C_TypeDef *dp = i2cp->i2c;

  if ((i2cp->tgen & 1U) != 0U) {
    i2cp->tgen++;
    dp->INTMASK         = I2C_INTMASK_TX_ABRT;
    i2cp->abort_pending = true;
    dp->EN              = I2C_EN_ENABLE | I2C_EN_ABORT;
  }

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Starts an asynchronous master receive transfer.
 *
 * @param[in] i2cp      pointer to the @p hal_i2c_driver_c object
 * @param[in] addr      slave device address
 * @param[out] rxbuf    pointer to the receive buffer
 * @param[in] rxbytes   number of bytes to be received
 * @return              The operation status.
 *
 * @notapi
 */
msg_t i2c_lld_start_master_receive(hal_i2c_driver_c *i2cp, i2caddr_t addr,
                                   uint8_t *rxbuf, size_t rxbytes) {
  msg_t msg;

  msg = i2c_lld_check_startable(i2cp);
  if (msg != HAL_RET_SUCCESS) {
    return msg;
  }

  msg = i2c_lld_setup_transfer(i2cp, addr);
  if (msg != HAL_RET_SUCCESS) {
    return msg;
  }

  i2cp->txptr         = NULL;
  i2cp->txbytes       = 0U;
  i2cp->rxptr         = rxbuf;
  i2cp->rxreq         = rxbytes;
  i2cp->rxrem         = rxbytes;
  i2cp->send_restart  = false;
  i2cp->stop_expected = false;

  i2c_lld_tgen_open(i2cp);
  i2cp->i2c->INTMASK = UM32_I2C_TRANSFER_INTMASK;

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Starts an asynchronous master transmit (and optional receive).
 *
 * @param[in] i2cp      pointer to the @p hal_i2c_driver_c object
 * @param[in] addr      slave device address
 * @param[in] txbuf     pointer to the transmit buffer
 * @param[in] txbytes   number of bytes to be transmitted
 * @param[out] rxbuf    pointer to the receive buffer
 * @param[in] rxbytes   number of bytes to be received
 * @return              The operation status.
 *
 * @notapi
 */
msg_t i2c_lld_start_master_transmit(hal_i2c_driver_c *i2cp, i2caddr_t addr,
                                    const uint8_t *txbuf, size_t txbytes,
                                    uint8_t *rxbuf, size_t rxbytes) {
  msg_t msg;

  msg = i2c_lld_check_startable(i2cp);
  if (msg != HAL_RET_SUCCESS) {
    return msg;
  }

  msg = i2c_lld_setup_transfer(i2cp, addr);
  if (msg != HAL_RET_SUCCESS) {
    return msg;
  }

  i2cp->txptr         = txbuf;
  i2cp->txbytes       = txbytes;
  i2cp->rxptr         = rxbuf;
  i2cp->rxreq         = rxbytes;
  i2cp->rxrem         = rxbytes;
  i2cp->send_restart  = false;
  i2cp->stop_expected = false;

  i2c_lld_tgen_open(i2cp);
  i2cp->i2c->INTMASK = UM32_I2C_TRANSFER_INTMASK;

  return HAL_RET_SUCCESS;
}

#endif /* HAL_USE_I2C == TRUE */

/** @} */
