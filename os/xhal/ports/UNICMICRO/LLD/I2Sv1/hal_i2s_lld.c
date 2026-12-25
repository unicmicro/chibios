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
 * @file    I2Sv1/hal_i2s_lld.c
 * @brief   UM324xF XHAL I2S subsystem low level driver source.
 *
 * @addtogroup I2S
 * @{
 */

#include "hal.h"

#if (HAL_USE_I2S == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/** @brief I2SD1 driver identifier.*/
#if (UM32_I2S_USE_I2S1 == TRUE) || defined(__DOXYGEN__)
I2SDriver I2SD1;
#endif

/** @brief I2SD2 driver identifier.*/
#if (UM32_I2S_USE_I2S2 == TRUE) || defined(__DOXYGEN__)
I2SDriver I2SD2;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Returns the active XHAL @p I2SConfig pointer.
 *
 * @param[in] i2sp      pointer to the @p I2SDriver object
 * @return              Pointer to the active @p I2SConfig structure.
 *
 * @notapi
 */
static inline const I2SConfig *um32_i2s_get_cfg(const I2SDriver *i2sp) {

  return (const I2SConfig *)i2sp->config;
}

/**
 * @brief   Delivers half/full buffer events to the upper XHAL I2S layer.
 *
 * @param[in] i2sp      pointer to the @p I2SDriver object
 * @param[in] ev        bitmask of @p UM32_I2S_STEP_HALF / @p FULL events
 *
 * @notapi
 */
static void um32_i2s_notify(I2SDriver *i2sp, uint32_t ev) {

  if ((ev & UM32_I2S_STEP_HALF) != 0U) {
    _i2s_isr_half_code(i2sp);
  }
  if (i2sp->active && ((ev & UM32_I2S_STEP_FULL) != 0U)) {
    _i2s_isr_full_code(i2sp);
  }
}

/**
 * @brief   Shared I2S FIFO and error interrupt service routine.
 *
 * @param[in] i2sp      pointer to the @p I2SDriver object
 *
 * @notapi
 */
static void um32_i2s_serve_interrupt(I2SDriver *i2sp) {
  I2S_TypeDef *i2s = i2sp->i2s;
  const I2SConfig *cfg = um32_i2s_get_cfg(i2sp);
  uint32_t isr;
  uint32_t i;

  isr = i2s->ISR & i2s->IER;
  if ((isr & (I2S_ISR_RXOERR_INTF | I2S_ISR_FRAME_ERR_INTF)) != 0U) {
    i2serror_t err = I2S_NO_ERROR;

    if ((isr & I2S_ISR_RXOERR_INTF) != 0U) {
      err |= I2S_ERR_OVERRUN;
    }
    if ((isr & I2S_ISR_FRAME_ERR_INTF) != 0U) {
      err |= I2S_ERR_FRAME;
    }
    i2s->ICR = isr & (I2S_ICR_RXOERR_INTCLR | I2S_ICR_FRAME_ERR_INTCLR);
    _i2s_isr_error_code(i2sp, err);
    return;
  }

  if (!i2sp->active || (cfg == NULL)) {
    i2s->ICR = UM32_I2S_ICR_ALL;
    return;
  }

  if (i2sp->pending_ev != 0U) {
    uint32_t pending = i2sp->pending_ev;

    i2sp->pending_ev = 0U;
    um32_i2s_notify(i2sp, pending);
    if (!i2sp->active) {
      return;
    }
  }

  if (cfg->rx_buffer != NULL) {
    for (i = 0U; i < UM32_I2S_FIFO_DEPTH; i++) {
      uint32_t ev;

      if ((i2s->CSR & I2S_CSR_RXFIFO_EMPTY) != 0U) {
        break;
      }
      ev = um32_i2s_pop_rx_word(i2s, cfg->dfr, cfg->rx_buffer,
                                cfg->size, &i2sp->rx_idx);
      if (ev != 0U) {
        um32_i2s_notify(i2sp, ev);
        if (!i2sp->active) {
          return;
        }
      }
    }
    i2s->ICR = I2S_ICR_RX_INTCLR;
  }

  if (cfg->tx_buffer != NULL) {
    for (i = 0U; i < UM32_I2S_FIFO_DEPTH; i++) {
      uint32_t ev;

      if ((i2s->CSR & I2S_CSR_TXFIFO_FULL) != 0U) {
        break;
      }
      ev = um32_i2s_push_tx_word(i2s, cfg->dfr, cfg->tx_buffer,
                                 cfg->size, &i2sp->tx_idx);
      if ((cfg->rx_buffer == NULL) && (ev != 0U)) {
        um32_i2s_notify(i2sp, ev);
        if (!i2sp->active) {
          return;
        }
      }
    }
    i2s->ICR = I2S_ICR_TX_INTCLR;
  }
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if (UM32_I2S_USE_I2S1 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   I2S1 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_I2S1_HANDLER) {

  CH_IRQ_PROLOGUE();

  um32_i2s_serve_interrupt(&I2SD1);

  CH_IRQ_EPILOGUE();
}
#endif

#if (UM32_I2S_USE_I2S2 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   I2S2 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_I2S2_HANDLER) {

  CH_IRQ_PROLOGUE();

  um32_i2s_serve_interrupt(&I2SD2);

  CH_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level I2S driver initialization.
 *
 * @notapi
 */
void i2s_lld_init(void) {

#if UM32_I2S_USE_I2S1 == TRUE
  i2sObjectInit(&I2SD1);
  I2SD1.i2s        = I2S1;
  I2SD1.tx_idx     = 0U;
  I2SD1.rx_idx     = 0U;
  I2SD1.pending_ev = 0U;
  I2SD1.active     = false;
#endif

#if UM32_I2S_USE_I2S2 == TRUE
  i2sObjectInit(&I2SD2);
  I2SD2.i2s        = I2S2;
  I2SD2.tx_idx     = 0U;
  I2SD2.rx_idx     = 0U;
  I2SD2.pending_ev = 0U;
  I2SD2.active     = false;
#endif
}

/**
 * @brief   Configures and activates the I2S peripheral.
 *
 * @param[in] i2sp      pointer to the @p I2SDriver object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t i2s_lld_start(I2SDriver *i2sp) {
  const I2SConfig *cfg = um32_i2s_get_cfg(i2sp);
  bool has_buf = ((cfg->tx_buffer != NULL) || (cfg->rx_buffer != NULL));

  if (!um32_i2s_validate_cfg(cfg->gcr, cfg->dfr, cfg->mclk_cfg,
                             cfg->size, has_buf)) {
    return HAL_RET_CONFIG_ERROR;
  }

#if UM32_I2S_USE_I2S1 == TRUE
  if (&I2SD1 == i2sp) {
    rcmEnableI2S1();
    rcmResetI2S1();
    nvicEnableVector(UM32_I2S1_NUMBER, UM32_I2S_I2S1_IRQ_PRIORITY);
  }
#endif
#if UM32_I2S_USE_I2S2 == TRUE
  if (&I2SD2 == i2sp) {
    rcmEnableI2S2();
    rcmResetI2S2();
    nvicEnableVector(UM32_I2S2_NUMBER, UM32_I2S_I2S2_IRQ_PRIORITY);
  }
#endif

  i2sp->active     = false;
  i2sp->pending_ev = 0U;
  um32_i2s_configure_hw(i2sp->i2s, cfg->gcr, cfg->dfr, cfg->mclk_cfg);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the I2S peripheral.
 *
 * @param[in] i2sp      pointer to the @p I2SDriver object
 *
 * @notapi
 */
void i2s_lld_stop(I2SDriver *i2sp) {

  if (i2sp->state != HAL_DRV_STATE_STOP) {
    i2sp->active     = false;
    i2sp->pending_ev = 0U;
    um32_i2s_stop_exchange_hw(i2sp->i2s);

#if UM32_I2S_USE_I2S1 == TRUE
    if (&I2SD1 == i2sp) {
      nvicDisableVector(UM32_I2S1_NUMBER);
      rcmDisableI2S1();
    }
#endif
#if UM32_I2S_USE_I2S2 == TRUE
    if (&I2SD2 == i2sp) {
      nvicDisableVector(UM32_I2S2_NUMBER);
      rcmDisableI2S2();
    }
#endif
  }
}

/**
 * @brief   Applies an I2S configuration structure.
 *
 * @param[in] i2sp      pointer to the @p I2SDriver object
 * @param[in] config    pointer to the @p I2SConfig structure
 * @return              The accepted configuration pointer or @p NULL.
 *
 * @notapi
 */
const I2SConfig *i2s_lld_setcfg(I2SDriver *i2sp, const I2SConfig *config) {
  bool has_buf;

  (void)i2sp;

  if (config == NULL) {
    return NULL;
  }

  has_buf = ((config->tx_buffer != NULL) || (config->rx_buffer != NULL));
  if (!um32_i2s_validate_cfg(config->gcr, config->dfr, config->mclk_cfg,
                             config->size, has_buf)) {
    return NULL;
  }

  return config;
}

/**
 * @brief   Selects one of the predefined I2S configurations.
 *
 * @param[in] i2sp      pointer to the @p I2SDriver object
 * @param[in] cfgnum    configuration index
 * @return              Configuration pointer or @p NULL.
 *
 * @notapi
 */
const I2SConfig *i2s_lld_selcfg(I2SDriver *i2sp, unsigned cfgnum) {

  (void)i2sp;
  (void)cfgnum;

  return NULL;
}

/**
 * @brief   Starts an I2S data exchange.
 *
 * @param[in] i2sp      pointer to the @p I2SDriver object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t i2s_lld_start_exchange(I2SDriver *i2sp) {
  I2S_TypeDef *i2s = i2sp->i2s;
  const I2SConfig *cfg = um32_i2s_get_cfg(i2sp);
  uint32_t gcr;
  uint32_t ier = 0U;
  uint32_t i;

  um32_i2s_stop_exchange_hw(i2s);
  i2sp->tx_idx     = 0U;
  i2sp->rx_idx     = 0U;
  i2sp->pending_ev = 0U;
  i2sp->active     = true;

  gcr = (cfg->gcr & UM32_I2S_GCR_CFG_MASK) |
        I2S_GCR_TXFIFO_WTMK | I2S_GCR_I2S_EN;
  if (cfg->tx_buffer != NULL) {
    gcr |= I2S_GCR_SD_DIR | I2S_GCR_TXEN;
    ier |= I2S_IER_TX_INTEN;
  }
  if (cfg->rx_buffer != NULL) {
    gcr |= I2S_GCR_RXEN;
    ier |= I2S_IER_RX_INTEN | I2S_IER_RXOERR_INTEN;
  }
  if ((cfg->gcr & I2S_GCR_MST_MODE) == 0U) {
    ier |= I2S_IER_FRAME_ERR_INTEN;
  }

  /* Hardware ignores writes to WR unless I2S_EN and TXEN are both 1.*/
  i2s->GCR = gcr;

  if (cfg->tx_buffer != NULL) {
    size_t spw = um32_i2s_samples_per_word(cfg->dfr);
    size_t half = cfg->size >> 1U;

    for (i = 0U; i < UM32_I2S_FIFO_DEPTH; i++) {
      uint32_t ev;

      if ((i2s->CSR & I2S_CSR_TXFIFO_FULL) != 0U) {
        break;
      }
      if ((cfg->rx_buffer == NULL) && (i > 0U) &&
          ((i2sp->tx_idx + spw) >= half)) {
        break;
      }
      ev = um32_i2s_push_tx_word(i2s, cfg->dfr, cfg->tx_buffer,
                                 cfg->size, &i2sp->tx_idx);
      if (cfg->rx_buffer == NULL) {
        i2sp->pending_ev |= ev;
      }
    }
    i2s->ICR = I2S_ICR_UNDERRUN_INTCLR;
  }

  i2s->IER = ier;
  i2s->GCR = gcr | I2S_GCR_INTEN;

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Stops the ongoing data exchange.
 *
 * @param[in] i2sp      pointer to the @p I2SDriver object
 *
 * @notapi
 */
void i2s_lld_stop_exchange(I2SDriver *i2sp) {

  i2sp->active     = false;
  i2sp->pending_ev = 0U;
  um32_i2s_stop_exchange_hw(i2sp->i2s);
}

#endif /* HAL_USE_I2S == TRUE */

/** @} */
