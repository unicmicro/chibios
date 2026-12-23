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
 * @brief   UM324xF Classic HAL I2C master low level driver source.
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
#if UM32_I2C_USE_I2C1 || defined(__DOXYGEN__)
I2CDriver I2CD1;
#endif

/**
 * @brief   I2C2 driver identifier.
 */
#if UM32_I2C_USE_I2C2 || defined(__DOXYGEN__)
I2CDriver I2CD2;
#endif

/**
 * @brief   I2C3 driver identifier.
 */
#if UM32_I2C_USE_I2C3 || defined(__DOXYGEN__)
I2CDriver I2CD3;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Pulses RCM reset on the selected I2C peripheral.
 */
static void i2c_lld_reset_peripheral(I2CDriver *i2cp) {

  if (false) {
  }
#if UM32_I2C_USE_I2C1
  else if (&I2CD1 == i2cp) {
    rcmResetI2C1();
  }
#endif
#if UM32_I2C_USE_I2C2
  else if (&I2CD2 == i2cp) {
    rcmResetI2C2();
  }
#endif
#if UM32_I2C_USE_I2C3
  else if (&I2CD3 == i2cp) {
    rcmResetI2C3();
  }
#endif
  else {
    osalDbgAssert(false, "invalid I2C instance");
  }
}

/**
 * @brief   Applies a register snapshot leaving the controller enabled and idle.
 */
static bool i2c_lld_apply_regs(I2CDriver *i2cp,
                               const um32_i2c_regs_t *regs) {
  I2C_TypeDef *dp = i2cp->i2c;

  if (!um32_i2c_abort_and_disable_hw(dp)) {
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
 * @brief   Quiesces interrupt sources, clears flags and wakes the waiter.
 */
static void i2c_lld_terminate(I2CDriver *i2cp, msg_t msg) {
  I2C_TypeDef *dp = i2cp->i2c;

  dp->INTMASK = 0U;
  um32_i2c_clear_all_flags(dp);
  osalThreadResumeI(&i2cp->thread, msg);
}

/**
 * @brief   Decodes transmission errors and terminates the transfer.
 */
static void i2c_lld_serve_errors(I2CDriver *i2cp) {
  I2C_TypeDef *dp = i2cp->i2c;
  uint32_t raw;

  raw = dp->RAWISR;
  i2cp->errors |= um32_i2c_decode_errors(dp, raw);
  i2c_lld_terminate(i2cp, MSG_RESET);
}

/**
 * @brief   Feeds TX data or queues RX read commands when TX FIFO is empty.
 */
static void i2c_lld_serve_tx_empty(I2CDriver *i2cp) {
  I2C_TypeDef *dp = i2cp->i2c;

  if (i2cp->state == I2C_ACTIVE_TX) {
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
static void i2c_lld_serve_rx_full(I2CDriver *i2cp) {
  I2C_TypeDef *dp = i2cp->i2c;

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
static void i2c_lld_serve_stop(I2CDriver *i2cp) {
  I2C_TypeDef *dp = i2cp->i2c;

  if ((dp->RAWISR & UM32_I2C_ERROR_RAW) != 0U) {
    i2c_lld_serve_errors(i2cp);
    return;
  }

  if (!um32_i2c_own_stop_completed(dp, i2cp->stop_expected)) {
    (void)dp->CLRSTOPDET;
  }

  if (um32_i2c_own_stop_completed(dp, i2cp->stop_expected)) {
    um32_i2c_drain_rx_fifo(dp, &i2cp->rxptr, &i2cp->rxrem);
    i2c_lld_terminate(i2cp, MSG_OK);
  }
}

/**
 * @brief   Shared I2C interrupt dispatcher.
 */
static void i2c_lld_serve_interrupt(I2CDriver *i2cp) {
  I2C_TypeDef *dp = i2cp->i2c;
  uint32_t intr;

  osalSysLockFromISR();

  intr = dp->ISR;

  if (i2cp->thread == NULL) {
    if (intr != 0U) {
      dp->INTMASK = 0U;
      um32_i2c_clear_all_flags(dp);
    }
  }
  else if ((intr & UM32_I2C_ERROR_INTMASK) != 0U) {
    i2c_lld_serve_errors(i2cp);
  }
  else if ((intr & I2C_ISR_TX_EMPTY) != 0U) {
    i2c_lld_serve_tx_empty(i2cp);
  }
  else if ((intr & I2C_ISR_RX_FULL) != 0U) {
    i2c_lld_serve_rx_full(i2cp);
  }
  else if ((intr & I2C_ISR_STOP_DET) != 0U) {
    i2c_lld_serve_stop(i2cp);
  }
  else {
    /* Spurious or already-cleared source.*/
  }

  osalSysUnlockFromISR();
}

/**
 * @brief   Common master transfer setup and synchronization helper.
 * @note    Entered and exited with the system lock held.
 */
static msg_t i2c_lld_run_transfer(I2CDriver *i2cp, i2caddr_t addr,
                                  const uint8_t *txbuf, size_t txbytes,
                                  uint8_t *rxbuf, size_t rxbytes,
                                  sysinterval_t timeout) {
  I2C_TypeDef *dp = i2cp->i2c;
  um32_i2c_regs_t regs;
  sysinterval_t busy_limit, elapsed;
  systime_t start, end;
  msg_t msg;

  start      = osalOsGetSystemTimeX();
  busy_limit = OSAL_MS2I(UM32_I2C_BUSY_TIMEOUT);
  if ((timeout != TIME_INFINITE) && (timeout < busy_limit)) {
    busy_limit = timeout;
  }
  end = osalTimeAddX(start, busy_limit);

  while ((dp->SR & I2C_SR_ACTIVITY) != 0U) {
    (void)dp->CLRACTIVITY;
    if (!osalTimeIsInRangeX(osalOsGetSystemTimeX(), start, end)) {
      i2cp->errors |= I2C_TIMEOUT;
      return MSG_TIMEOUT;
    }
    osalSysUnlock();
    osalSysLock();
  }

  if (timeout != TIME_INFINITE) {
    elapsed = osalTimeDiffX(start, osalOsGetSystemTimeX());
    if (elapsed >= timeout) {
      i2cp->errors |= I2C_TIMEOUT;
      return MSG_TIMEOUT;
    }
    timeout -= elapsed;
  }

  dp->INTMASK = 0U;
  dp->EN      = 0U;
  if (!um32_i2c_wait_enable_state(dp, 0U)) {
    um32_i2c_read_regs(dp, &regs);
    (void)i2c_lld_apply_regs(i2cp, &regs);
    i2cp->errors |= I2C_BUS_ERROR;
    return MSG_RESET;
  }

  dp->TAR  = (uint32_t)addr & I2C_TAR_ADDR_Msk;
  dp->RXTL = 0U;
  dp->TXTL = 0U;
  dp->EN   = I2C_EN_ENABLE;
  if (!um32_i2c_wait_enable_state(dp, I2C_ENSR_IC_EN)) {
    um32_i2c_read_regs(dp, &regs);
    (void)i2c_lld_apply_regs(i2cp, &regs);
    i2cp->errors |= I2C_BUS_ERROR;
    return MSG_RESET;
  }

  um32_i2c_clear_all_flags(dp);

  i2cp->txptr         = txbuf;
  i2cp->txbytes       = txbytes;
  i2cp->rxptr         = rxbuf;
  i2cp->rxreq         = rxbytes;
  i2cp->rxrem         = rxbytes;
  i2cp->send_restart  = false;
  i2cp->stop_expected = false;

  dp->INTMASK = UM32_I2C_TRANSFER_INTMASK;

  msg = osalThreadSuspendTimeoutS(&i2cp->thread, timeout);
  if (msg == MSG_TIMEOUT) {
    dp->INTMASK = 0U;
    if (!um32_i2c_abort_and_disable_hw(dp)) {
      um32_i2c_read_regs(dp, &regs);
      (void)i2c_lld_apply_regs(i2cp, &regs);
    }
    else {
      dp->EN = I2C_EN_ENABLE;
      (void)um32_i2c_wait_enable_state(dp, I2C_ENSR_IC_EN);
      um32_i2c_clear_all_flags(dp);
    }
    i2cp->errors |= I2C_TIMEOUT;
  }

  return msg;
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if UM32_I2C_USE_I2C1 || defined(__DOXYGEN__)
/**
 * @brief   I2C1 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_I2C1_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  i2c_lld_serve_interrupt(&I2CD1);

  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_I2C_USE_I2C2 || defined(__DOXYGEN__)
/**
 * @brief   I2C2 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_I2C2_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  i2c_lld_serve_interrupt(&I2CD2);

  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_I2C_USE_I2C3 || defined(__DOXYGEN__)
/**
 * @brief   I2C3 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_I2C3_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  i2c_lld_serve_interrupt(&I2CD3);

  OSAL_IRQ_EPILOGUE();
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

#if UM32_I2C_USE_I2C1
  i2cObjectInit(&I2CD1);
  I2CD1.thread = NULL;
  I2CD1.i2c    = I2C1;
#endif

#if UM32_I2C_USE_I2C2
  i2cObjectInit(&I2CD2);
  I2CD2.thread = NULL;
  I2CD2.i2c    = I2C2;
#endif

#if UM32_I2C_USE_I2C3
  i2cObjectInit(&I2CD3);
  I2CD3.thread = NULL;
  I2CD3.i2c    = I2C3;
#endif
}

/**
 * @brief   Configures and activates the I2C peripheral.
 *
 * @param[in] i2cp      pointer to the @p I2CDriver object
 *
 * @notapi
 */
void i2c_lld_start(I2CDriver *i2cp) {
  um32_i2c_regs_t regs;
  bool ok;

  if (i2cp->state == I2C_STOP) {
    if (false) {
    }
#if UM32_I2C_USE_I2C1
    else if (&I2CD1 == i2cp) {
      rcmEnableI2C1();
      rcmResetI2C1();
      nvicEnableVector(UM32_I2C1_NUMBER, UM32_I2C_I2C1_IRQ_PRIORITY);
    }
#endif
#if UM32_I2C_USE_I2C2
    else if (&I2CD2 == i2cp) {
      rcmEnableI2C2();
      rcmResetI2C2();
      nvicEnableVector(UM32_I2C2_NUMBER, UM32_I2C_I2C2_IRQ_PRIORITY);
    }
#endif
#if UM32_I2C_USE_I2C3
    else if (&I2CD3 == i2cp) {
      rcmEnableI2C3();
      rcmResetI2C3();
      nvicEnableVector(UM32_I2C3_NUMBER, UM32_I2C_I2C3_IRQ_PRIORITY);
    }
#endif
    else {
      osalDbgAssert(false, "invalid I2C instance");
    }
  }

  ok = um32_i2c_derive_regs(UM32_PCLK1, i2cp->config->baudrate,
                            (bool)(UM32_I2C_ADDRESS_MODE_10BIT == TRUE),
                            &regs);
  osalDbgAssert(ok, "invalid I2C clock configuration");
  if (ok) {
    ok = i2c_lld_apply_regs(i2cp, &regs);
    osalDbgAssert(ok, "I2C enable handshake failed");
  }
}

/**
 * @brief   Deactivates the I2C peripheral.
 *
 * @param[in] i2cp      pointer to the @p I2CDriver object
 *
 * @notapi
 */
void i2c_lld_stop(I2CDriver *i2cp) {

  if (i2cp->state != I2C_STOP) {
    (void)um32_i2c_abort_and_disable_hw(i2cp->i2c);

    if (false) {
    }
#if UM32_I2C_USE_I2C1
    else if (&I2CD1 == i2cp) {
      nvicDisableVector(UM32_I2C1_NUMBER);
      rcmResetI2C1();
      rcmDisableI2C1();
    }
#endif
#if UM32_I2C_USE_I2C2
    else if (&I2CD2 == i2cp) {
      nvicDisableVector(UM32_I2C2_NUMBER);
      rcmResetI2C2();
      rcmDisableI2C2();
    }
#endif
#if UM32_I2C_USE_I2C3
    else if (&I2CD3 == i2cp) {
      nvicDisableVector(UM32_I2C3_NUMBER);
      rcmResetI2C3();
      rcmDisableI2C3();
    }
#endif
    else {
      osalDbgAssert(false, "invalid I2C instance");
    }
  }
}

/**
 * @brief   Receives data via the I2C bus as master.
 *
 * @param[in] i2cp      pointer to the @p I2CDriver object
 * @param[in] addr      slave device address
 * @param[out] rxbuf    pointer to the receive buffer
 * @param[in] rxbytes   number of bytes to be received
 * @param[in] timeout   the number of ticks before the operation timeouts
 * @return              The operation status.
 *
 * @notapi
 */
msg_t i2c_lld_master_receive_timeout(I2CDriver *i2cp, i2caddr_t addr,
                                     uint8_t *rxbuf, size_t rxbytes,
                                     sysinterval_t timeout) {

  return i2c_lld_run_transfer(i2cp, addr, NULL, 0U, rxbuf, rxbytes, timeout);
}

/**
 * @brief   Transmits data via the I2C bus as master.
 *
 * @param[in] i2cp      pointer to the @p I2CDriver object
 * @param[in] addr      slave device address
 * @param[in] txbuf     pointer to the transmit buffer
 * @param[in] txbytes   number of bytes to be transmitted
 * @param[out] rxbuf    pointer to the receive buffer
 * @param[in] rxbytes   number of bytes to be received
 * @param[in] timeout   the number of ticks before the operation timeouts
 * @return              The operation status.
 *
 * @notapi
 */
msg_t i2c_lld_master_transmit_timeout(I2CDriver *i2cp, i2caddr_t addr,
                                      const uint8_t *txbuf, size_t txbytes,
                                      uint8_t *rxbuf, size_t rxbytes,
                                      sysinterval_t timeout) {

  return i2c_lld_run_transfer(i2cp, addr, txbuf, txbytes, rxbuf, rxbytes,
                              timeout);
}

#endif /* HAL_USE_I2C == TRUE */

/** @} */
