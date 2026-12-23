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
 * @file    UARTv1/hal_sio_lld.c
 * @brief   UM324xF Classic HAL DesignWare 16550 UART SIO low level code.
 *
 * @addtogroup SIO
 * @{
 */

#include "hal.h"

#if (HAL_USE_SIO == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/* Receive error events, also reported to the RX waiters.*/
#define RX_ERRORS                   SIO_EV_ALL_ERRORS

/* Receive data events, served through the one-shot RX interrupt.*/
#define RX_EVENTS                   (SIO_EV_RXNOTEMPY | SIO_EV_RXIDLE)

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   UART1 SIO driver identifier.
 */
#if UM32_SIO_USE_UART1 || defined(__DOXYGEN__)
SIODriver SIOD1;
#endif

/**
 * @brief   UART2 SIO driver identifier.
 */
#if UM32_SIO_USE_UART2 || defined(__DOXYGEN__)
SIODriver SIOD2;
#endif

/**
 * @brief   UART3 SIO driver identifier.
 */
#if UM32_SIO_USE_UART3 || defined(__DOXYGEN__)
SIODriver SIOD3;
#endif

/**
 * @brief   UART4 SIO driver identifier.
 */
#if UM32_SIO_USE_UART4 || defined(__DOXYGEN__)
SIODriver SIOD4;
#endif

/**
 * @brief   UART5 SIO driver identifier.
 */
#if UM32_SIO_USE_UART5 || defined(__DOXYGEN__)
SIODriver SIOD5;
#endif

/**
 * @brief   UART6 SIO driver identifier.
 */
#if UM32_SIO_USE_UART6 || defined(__DOXYGEN__)
SIODriver SIOD6;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Driver default configuration.
 */
static const SIOConfig default_config = SIO_DEFAULT_CONFIGURATION;

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Returns the events awaited by synchronization threads.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @return              The awaited events.
 */
static inline sioevents_t waited_events(SIODriver *siop) {

#if SIO_USE_SYNCHRONIZATION == TRUE
  sioevents_t waited = siop->sync_txend != NULL ? SIO_EV_TXDONE : 0U;

  if ((siop->sync_rx != NULL) || (siop->sync_rxidle != NULL)) {
    waited |= RX_ERRORS;
  }
  if (siop->sync_rxidle != NULL) {
    waited |= SIO_EV_RXIDLE;
  }
  return waited;
#else
  (void)siop;
  return 0U;
#endif
}

/**
 * @brief   Latches the line status events.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @param[in] lsr       sampled LSR register value
 * @param[in] notify    pend the UART interrupt for newly latched events
 * @return              The @p lsr value.
 */
CC_NO_INLINE
static uint32_t latch_status(SIODriver *siop, uint32_t lsr, bool notify) {
  sioevents_t flags = 0U;

  if ((lsr & UART_LSR_OE) != 0U) {
    siop->rxcount = UINT8_MAX;
    flags |= SIO_EV_OVERRUN_ERR;
  }
  if ((lsr & UART_LSR_PE) != 0U) {
    flags |= SIO_EV_PARITY_ERR;
  }
  if ((lsr & UART_LSR_FE) != 0U) {
    flags |= SIO_EV_FRAMING_ERR;
  }
  if ((lsr & UART_LSR_BI) != 0U) {
    flags |= SIO_EV_RXBREAK;
  }
  if (((lsr & UART_LSR_TEMT) != 0U) && siop->tx_pending) {
    flags |= SIO_EV_TXDONE;
    siop->tx_pending = false;
  }

  flags &= ~siop->latched;
  siop->latched |= flags;
  if (notify && (flags != 0U)) {
    sioevents_t waited = waited_events(siop);

    if ((flags & (siop->enabled | waited)) != 0U) {
      siop->wakeups |= flags & waited;
      nvicSetPending(siop->irq);
    }
  }
  return lsr;
}

/**
 * @brief   Samples the destructive line status register under system lock.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @param[in] notify    pend the UART interrupt for newly latched events
 * @return              The sampled LSR register value.
 */
static uint32_t sample_status(SIODriver *siop, bool notify) {
  uint32_t lsr = siop->uart->LSR;

  if (((lsr & (UART_LSR_OE | UART_LSR_PE | UART_LSR_FE |
               UART_LSR_BI)) != 0U) ||
      (((lsr & UART_LSR_TEMT) != 0U) && siop->tx_pending)) {
    return latch_status(siop, lsr, notify);
  }
  return lsr;
}

/**
 * @brief   Returns whether THRE must start a transmission end check.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @return              @p true if a completion timer check is required.
 */
static inline bool needs_tx_check(SIODriver *siop) {
  bool requested = (siop->enabled & SIO_EV_TXDONE) != 0U;

#if SIO_USE_SYNCHRONIZATION == TRUE
  requested = requested || (siop->sync_txend != NULL);
#endif
#if defined(__CHIBIOS_RT__)
  return requested && siop->tx_pending && !chVTIsArmedI(&siop->txvt);
#else
  return requested && siop->tx_pending;
#endif
}

/**
 * @brief   Updates the UART interrupt enables.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 */
static void set_irqs(SIODriver *siop) {
  sioevents_t armed = siop->enabled & ~siop->delivered;
  uint32_t ier = 0U;

  if ((siop->enabled & RX_ERRORS) != 0U) {
    ier |= UART_IER_ELSI;
  }
  if (((siop->enabled & RX_EVENTS) != 0U) && !siop->rx_seen) {
    ier |= UART_IER_ERBFI;
  }
  if (((armed & SIO_EV_TXNOTFULL) != 0U) || needs_tx_check(siop)) {
    ier |= UART_IER_ETBEI;
  }
  siop->uart->IER = ier;
}

/**
 * @brief   Ends the receiver idle state when a receive burst is in progress.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 */
static void rx_end_idle(SIODriver *siop) {

  siop->rx_burst = true;
  siop->rx_idle = false;
  if ((siop->delivered & SIO_EV_RXIDLE) != 0U) {
    siop->latched &= ~SIO_EV_RXIDLE;
    siop->delivered &= ~SIO_EV_RXIDLE;
  }
  siop->wakeups &= ~SIO_EV_RXIDLE;
}

#if defined(__CHIBIOS_RT__) || defined(__DOXYGEN__)
/**
 * @brief   Transmission end check timer callback.
 *
 * @param[in] vtp       pointer to the @p virtual_timer_t object
 * @param[in] arg       pointer to the @p SIODriver object
 */
static void tx_check(virtual_timer_t *vtp, void *arg) {
  SIODriver *siop = arg;

  (void)vtp;
  nvicSetPending(siop->irq);
}

/**
 * @brief   Receive idle check timer callback.
 *
 * @param[in] vtp       pointer to the @p virtual_timer_t object
 * @param[in] arg       pointer to the @p SIODriver object
 */
static void rx_check(virtual_timer_t *vtp, void *arg) {
  SIODriver *siop = arg;
  uint8_t count;

  chSysLockFromISR();
  if (siop->state == SIO_READY) {
    count = (uint8_t)siop->uart->RFL;
    if (count != siop->rxcount) {
      siop->rxcount = count;
      rx_end_idle(siop);
      chVTSetI(vtp, siop->idle_delay, rx_check, arg);
    }
    else {
      siop->rx_burst = false;
      if (!siop->rx_idle) {
        siop->rx_idle = true;
        siop->latched |= SIO_EV_RXIDLE;
        siop->wakeups |= waited_events(siop) & SIO_EV_RXIDLE;
        if (((siop->enabled | siop->wakeups) & SIO_EV_RXIDLE) != 0U) {
          nvicSetPending(siop->irq);
        }
      }
      if (count != 0U) {
        chVTSetI(vtp, siop->idle_delay, rx_check, arg);
      }
    }
  }
  chSysUnlockFromISR();
}
#endif /* defined(__CHIBIOS_RT__) */

/**
 * @brief   Records receiver activity and restarts the idle timer.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 */
static void rx_activity(SIODriver *siop) {

  rx_end_idle(siop);
  siop->rxcount = (uint8_t)siop->uart->RFL;
#if defined(__CHIBIOS_RT__)
  if ((siop->enabled & SIO_EV_RXIDLE) != 0U) {
    chVTSetI(&siop->rxvt, siop->idle_delay, rx_check, siop);
  }
#endif
}

/**
 * @brief   Tracks receiver activity after a FIFO observation.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @param[in] grew      @p true if the FIFO grew or its sample was invalidated
 */
static void rx_track(SIODriver *siop, bool grew) {

  if (grew) {
    rx_activity(siop);
  }
#if defined(__CHIBIOS_RT__)
  else if (((siop->enabled & SIO_EV_RXIDLE) != 0U) &&
           (siop->rx_burst || !sio_lld_is_rx_empty(siop)) &&
           !chVTIsArmedI(&siop->rxvt)) {
    chVTSetI(&siop->rxvt, siop->idle_delay, rx_check, siop);
  }
#endif
}

/**
 * @brief   Initializes a driver instance.
 *
 * @param[out] siop     pointer to the @p SIODriver object
 * @param[in] uart      pointer to the UART registers block
 * @param[in] ckenr     pointer to the RCM clock-enable register
 * @param[in] rstr      pointer to the RCM peripheral-reset register
 * @param[in] ckmask    clock/reset bit mask
 * @param[in] clock     APB kernel clock frequency in Hz
 * @param[in] irq       NVIC interrupt number
 * @param[in] prio      NVIC interrupt priority
 */
static void init_uart(SIODriver *siop,
                      UART_TypeDef *uart,
                      volatile uint32_t *ckenr,
                      volatile uint32_t *rstr,
                      uint32_t ckmask,
                      uint32_t clock,
                      uint32_t irq,
                      uint32_t prio) {

  sioObjectInit(siop);
  siop->uart   = uart;
  siop->ckenr  = ckenr;
  siop->rstr   = rstr;
  siop->ckmask = ckmask;
  siop->clock  = clock;
  siop->irq    = irq;
  siop->prio   = prio;
#if defined(__CHIBIOS_RT__)
  chVTObjectInit(&siop->rxvt);
  chVTObjectInit(&siop->txvt);
#endif
}

/**
 * @brief   Resets the UART peripheral and driver event state.
 * @note    Must be called with the system locked.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 */
static void reset_uart(SIODriver *siop) {

  *siop->ckenr |= siop->ckmask;
  *siop->rstr  |= siop->ckmask;
  *siop->rstr  &= ~siop->ckmask;
  siop->uart->IER = 0U;
  siop->uart->MCR = 0U;
#if defined(__CHIBIOS_RT__)
  chVTResetI(&siop->rxvt);
  chVTResetI(&siop->txvt);
#endif
  nvicClearPending(siop->irq);
  siop->latched    = 0U;
  siop->delivered  = 0U;
  siop->wakeups    = 0U;
  siop->rxcount    = 0U;
  siop->rx_seen    = false;
  siop->rx_burst   = false;
  siop->rx_idle    = false;
  siop->tx_pending = false;
}

/**
 * @brief   Returns all the pending events.
 * @note    Must be called with the system locked.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @return              The pending event flags.
 */
static sioevents_t get_events(SIODriver *siop) {
  sioevents_t events;

  (void)sample_status(siop, true);
  events = siop->latched;
  if (!sio_lld_is_rx_empty(siop)) {
    events |= SIO_EV_RXNOTEMPY;
  }
  if (!sio_lld_is_tx_full(siop)) {
    events |= SIO_EV_TXNOTFULL;
  }
  return events;
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if UM32_SIO_USE_UART1 || defined(__DOXYGEN__)
/**
 * @brief   UART1 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_UART1_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD1);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_UART2 || defined(__DOXYGEN__)
/**
 * @brief   UART2 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_UART2_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD2);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_UART3 || defined(__DOXYGEN__)
/**
 * @brief   UART3 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_UART3_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD3);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_UART4 || defined(__DOXYGEN__)
/**
 * @brief   UART4 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_UART4_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD4);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_UART5 || defined(__DOXYGEN__)
/**
 * @brief   UART5 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_UART5_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD5);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_UART6 || defined(__DOXYGEN__)
/**
 * @brief   UART6 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_UART6_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD6);
  OSAL_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level SIO driver initialization.
 *
 * @notapi
 */
void sio_lld_init(void) {

#if UM32_SIO_USE_UART1
  init_uart(&SIOD1, UART1, &RCM->APB2CKENR, &RCM->APB2RSTR,
            RCM_APB2CKENR_UART1EN, UM32_PCLK2,
            UM32_UART1_NUMBER, UM32_SIO_UART1_IRQ_PRIORITY);
#endif
#if UM32_SIO_USE_UART2
  init_uart(&SIOD2, UART2, &RCM->APB0CKENR, &RCM->APB0RSTR,
            RCM_APB0CKENR_UART2EN, UM32_PCLK0,
            UM32_UART2_NUMBER, UM32_SIO_UART2_IRQ_PRIORITY);
#endif
#if UM32_SIO_USE_UART3
  init_uart(&SIOD3, UART3, &RCM->APB1CKENR, &RCM->APB1RSTR,
            RCM_APB1CKENR_UART3EN, UM32_PCLK1,
            UM32_UART3_NUMBER, UM32_SIO_UART3_IRQ_PRIORITY);
#endif
#if UM32_SIO_USE_UART4
  init_uart(&SIOD4, UART4, &RCM->APB1CKENR, &RCM->APB1RSTR,
            RCM_APB1CKENR_UART4EN, UM32_PCLK1,
            UM32_UART4_NUMBER, UM32_SIO_UART4_IRQ_PRIORITY);
#endif
#if UM32_SIO_USE_UART5
  init_uart(&SIOD5, UART5, &RCM->APB1CKENR, &RCM->APB1RSTR,
            RCM_APB1CKENR_UART5EN, UM32_PCLK1,
            UM32_UART5_NUMBER, UM32_SIO_UART5_IRQ_PRIORITY);
#endif
#if UM32_SIO_USE_UART6
  init_uart(&SIOD6, UART6, &RCM->APB1CKENR, &RCM->APB1RSTR,
            RCM_APB1CKENR_UART6EN, UM32_PCLK1,
            UM32_UART6_NUMBER, UM32_SIO_UART6_IRQ_PRIORITY);
#endif
}

/**
 * @brief   Configures and activates the SIO peripheral.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @return              The operation status.
 * @retval HAL_RET_SUCCESS      if the peripheral has been started.
 * @retval HAL_RET_CONFIG_ERROR if the configuration cannot be applied.
 *
 * @notapi
 */
msg_t sio_lld_start(SIODriver *siop) {
  const SIOConfig *config;
  uint32_t intdiv, frac;
#if defined(__CHIBIOS_RT__)
  uint32_t ticks, extra;
#endif
  syssts_t sts;

  if (siop->config == NULL) {
    siop->config = &default_config;
  }
  config = siop->config;

  if (!um32_uart_calc_divisor(siop->clock, config->baud,
                              config->lcr, config->mcr,
                              &intdiv, &frac)) {
    if (siop->state == SIO_READY) {
      sio_lld_stop(siop);
    }
    return HAL_RET_CONFIG_ERROR;
  }

#if defined(__CHIBIOS_RT__)
  /* Four maximum-length frames (48 bit times) plus one tick for rounding.*/
  ticks = OSAL_ST_FREQUENCY / config->baud;
  extra = (((48U * (OSAL_ST_FREQUENCY % config->baud)) +
            config->baud - 1U) / config->baud) + 1U;
  if (ticks > (((uint32_t)TIME_MAX_INTERVAL - extra) / 48U)) {
    if (siop->state == SIO_READY) {
      sio_lld_stop(siop);
    }
    return HAL_RET_CONFIG_ERROR;
  }
  ticks = (48U * ticks) + extra;
#endif

  sts = osalSysGetStatusAndLockX();
  reset_uart(siop);
  um32_uart_setup_hw(siop->uart, intdiv, frac, config->lcr, config->mcr);
#if defined(__CHIBIOS_RT__)
  siop->idle_delay = (sysinterval_t)ticks;
#endif
  set_irqs(siop);
  nvicEnableVector(siop->irq, siop->prio);
  osalSysRestoreStatusX(sts);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the SIO peripheral.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 *
 * @notapi
 */
void sio_lld_stop(SIODriver *siop) {
  syssts_t sts = osalSysGetStatusAndLockX();

  nvicDisableVector(siop->irq);
  reset_uart(siop);
  *siop->ckenr &= ~siop->ckmask;
  osalSysRestoreStatusX(sts);
}

/**
 * @brief   Enable flags change notification.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 *
 * @notapi
 */
void sio_lld_update_enable_flags(SIODriver *siop) {
  syssts_t sts;

  if (siop->state != SIO_READY) {
    return;
  }

  sts = osalSysGetStatusAndLockX();
  siop->delivered &= siop->enabled;
#if defined(__CHIBIOS_RT__)
  if ((siop->enabled & SIO_EV_RXIDLE) == 0U) {
    chVTResetI(&siop->rxvt);
  }
  else {
    rx_track(siop, (uint8_t)siop->uart->RFL != siop->rxcount);
  }
#if SIO_USE_SYNCHRONIZATION == FALSE
  if ((siop->enabled & SIO_EV_TXDONE) == 0U) {
    chVTResetI(&siop->txvt);
  }
#endif
#endif
  set_irqs(siop);
  if (((siop->enabled & siop->latched & ~siop->delivered) != 0U) ||
      (siop->rx_seen && ((siop->enabled & ~siop->delivered &
                          SIO_EV_RXNOTEMPY) != 0U))) {
    nvicSetPending(siop->irq);
  }
  osalSysRestoreStatusX(sts);
}

/**
 * @brief   Determines if RX has pending error events to be read and cleared.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @return              The RX error events status.
 *
 * @notapi
 */
bool sio_lld_has_rx_errors(SIODriver *siop) {
  syssts_t sts = osalSysGetStatusAndLockX();
  bool errors;

  (void)sample_status(siop, true);
  errors = (siop->latched & RX_ERRORS) != 0U;
  osalSysRestoreStatusX(sts);
  return errors;
}

/**
 * @brief   Determines the activity state of the receiver.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @return              The RX activity state.
 * @retval false        if RX is in active state.
 * @retval true         if RX is in idle state.
 *
 * @notapi
 */
bool sio_lld_is_rx_idle(SIODriver *siop) {
  volatile uint8_t *countp = &siop->rxcount;
  volatile bool *idlep = &siop->rx_idle;
  uint8_t count = *countp;
  bool idle = *idlep;
  uint8_t level = (uint8_t)siop->uart->RFL;

  return idle && (level == count) && *idlep && (*countp == count);
}

/**
 * @brief   Determines the transmission state.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @return              The TX state.
 * @retval false        if transmission is idle
 * @retval true         if transmission is ongoing
 *
 * @notapi
 */
bool sio_lld_is_tx_ongoing(SIODriver *siop) {
  syssts_t sts = osalSysGetStatusAndLockX();
  bool ongoing;

  ongoing = (sample_status(siop, true) & UART_LSR_TEMT) == 0U;
#if defined(__CHIBIOS_RT__) && (SIO_USE_SYNCHRONIZATION == TRUE)
  if (ongoing && siop->tx_pending &&
      ((siop->enabled & SIO_EV_TXDONE) == 0U) &&
      !chVTIsArmedI(&siop->txvt)) {
    chVTSetI(&siop->txvt, 1U, tx_check, siop);
  }
#endif
  osalSysRestoreStatusX(sts);
  return ongoing;
}

/**
 * @brief   Returns the pending SIO event flags.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @return              The pending event flags.
 *
 * @notapi
 */
sioevents_t sio_lld_get_events(SIODriver *siop) {
  syssts_t sts = osalSysGetStatusAndLockX();
  sioevents_t events = get_events(siop);

  osalSysRestoreStatusX(sts);
  return events;
}

/**
 * @brief   Gets and clears SIO event flags.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @return              The pending event flags.
 *
 * @notapi
 */
sioevents_t sio_lld_get_and_clear_events(SIODriver *siop) {
  syssts_t sts = osalSysGetStatusAndLockX();
  sioevents_t pending = get_events(siop);

  siop->latched &= ~pending;
  siop->delivered &= ~(pending & ~SIO_EV_ALL_DATA);
  osalSysRestoreStatusX(sts);
  return pending;
}

/**
 * @brief   Gets and clears SIO error event flags.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @return              The pending error event flags.
 *
 * @notapi
 */
sioevents_t sio_lld_get_and_clear_errors(SIODriver *siop) {
  syssts_t sts = osalSysGetStatusAndLockX();
  sioevents_t pending = get_events(siop) & RX_ERRORS;

  siop->latched &= ~pending;
  siop->delivered &= ~pending;
  osalSysRestoreStatusX(sts);
  return pending;
}

/**
 * @brief   Reads data from the RX FIFO.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @param[out] buffer   pointer to the buffer for read frames
 * @param[in] n         maximum number of frames to be read
 * @return              The number of frames copied into the buffer.
 *
 * @notapi
 */
size_t sio_lld_read(SIODriver *siop, uint8_t *buffer, size_t n) {
  syssts_t sts = osalSysGetStatusAndLockX();
  uint8_t count = (uint8_t)siop->uart->RFL;
  size_t rd = 0U;

  while ((rd < n) && !sio_lld_is_rx_empty(siop)) {
    (void)sample_status(siop, true);
    buffer[rd++] = (uint8_t)siop->uart->RBR;
  }
  if (rd != 0U) {
    uint8_t left = (uint8_t)siop->uart->RFL;
    bool grew;

    siop->rx_seen = false;
    siop->delivered &= ~SIO_EV_RXNOTEMPY;
    grew = (count != siop->rxcount) || ((rd + (size_t)left) != (size_t)count);
    siop->rxcount = left;
    rx_track(siop, grew);
    set_irqs(siop);
  }
  osalSysRestoreStatusX(sts);
  return rd;
}

/**
 * @brief   Writes data into the TX FIFO.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @param[in] buffer    pointer to the buffer of frames to be written
 * @param[in] n         maximum number of frames to be written
 * @return              The number of frames copied from the buffer.
 *
 * @notapi
 */
size_t sio_lld_write(SIODriver *siop, const uint8_t *buffer, size_t n) {
  syssts_t sts = osalSysGetStatusAndLockX();
  size_t wr = 0U;

  while ((wr < n) && !sio_lld_is_tx_full(siop)) {
    siop->uart->THR = (uint32_t)buffer[wr++];
  }
  if (wr != 0U) {
#if defined(__CHIBIOS_RT__)
    chVTResetI(&siop->txvt);
#endif
    siop->tx_pending = true;
    siop->latched &= ~SIO_EV_TXDONE;
    siop->wakeups &= ~SIO_EV_TXDONE;
    siop->delivered &= ~(SIO_EV_TXNOTFULL | SIO_EV_TXDONE);
    set_irqs(siop);
  }
  osalSysRestoreStatusX(sts);
  return wr;
}

/**
 * @brief   Returns one frame from the RX FIFO.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @return              The frame from RX FIFO or @p MSG_TIMEOUT.
 *
 * @notapi
 */
msg_t sio_lld_get(SIODriver *siop) {
  uint8_t data;

  if (sio_lld_read(siop, &data, 1U) == 0U) {
    return MSG_TIMEOUT;
  }
  return (msg_t)data;
}

/**
 * @brief   Pushes one frame into the TX FIFO.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @param[in] data      frame to be written
 *
 * @notapi
 */
void sio_lld_put(SIODriver *siop, uint_fast16_t data) {
  uint8_t byte = (uint8_t)data;

  (void)sio_lld_write(siop, &byte, 1U);
}

/**
 * @brief   Control operation on a serial port.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @param[in] operation control operation code
 * @param[in,out] arg   operation argument
 * @return              The control operation status.
 *
 * @notapi
 */
msg_t sio_lld_control(SIODriver *siop, unsigned int operation, void *arg) {

  (void)siop;
  (void)operation;
  (void)arg;

  return HAL_RET_UNKNOWN_CTL;
}

/**
 * @brief   Serves a UART interrupt.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 *
 * @notapi
 */
void sio_lld_serve_interrupt(SIODriver *siop) {
  sioevents_t events, wakeups;
  uint32_t iir, lsr;
  bool rx_errors;

  osalSysLockFromISR();

  if (siop->state != SIO_READY) {
    siop->uart->IER = 0U;
    (void)siop->uart->USR;
#if defined(__CHIBIOS_RT__)
    chVTResetI(&siop->rxvt);
    chVTResetI(&siop->txvt);
#endif
    siop->wakeups = 0U;
    osalSysUnlockFromISR();
    return;
  }

  /* Acknowledge IIR (and USR if DesignWare raised busy-detect IID 0x07).*/
  iir = siop->uart->IIR;
  if ((iir & UART_IIR_IID) == UM32_UART_IIR_IID_BUSY) {
    (void)siop->uart->USR;
  }

  lsr = sample_status(siop, false);
  wakeups = siop->wakeups;
  siop->wakeups = 0U;
  events = siop->latched;
  if (((lsr & UART_LSR_DR) != 0U) || !sio_lld_is_rx_empty(siop)) {
    bool grew = (uint8_t)siop->uart->RFL != siop->rxcount;

    rx_track(siop, grew);
    if (grew) {
      wakeups &= ~SIO_EV_RXIDLE;
    }
    siop->rx_seen = true;
    events = siop->latched | SIO_EV_RXNOTEMPY;
  }
  wakeups |= siop->latched & waited_events(siop);
  if ((lsr & UART_LSR_THRE) != 0U) {
    events |= SIO_EV_TXNOTFULL;
#if defined(__CHIBIOS_RT__)
    if (needs_tx_check(siop)) {
      chVTSetI(&siop->txvt, 1U, tx_check, siop);
    }
#endif
  }
  rx_errors = ((events | wakeups) & RX_ERRORS) != 0U;
  events &= siop->enabled & ~siop->delivered;
  siop->delivered |= siop->cb != NULL ? events
                                      : events & ~SIO_EV_RXNOTEMPY;
  wakeups |= events;
  set_irqs(siop);
  osalSysUnlockFromISR();

  (void)rx_errors;
#if SIO_USE_SYNCHRONIZATION == TRUE
  if (rx_errors) {
    __sio_wakeup_errors(siop);
  }
  else {
    if ((events & SIO_EV_RXNOTEMPY) != 0U) {
      __sio_wakeup_rx(siop);
    }
    if ((wakeups & SIO_EV_RXIDLE) != 0U) {
      __sio_wakeup_rxidle(siop);
    }
  }
  if ((events & SIO_EV_TXNOTFULL) != 0U) {
    __sio_wakeup_tx(siop);
  }
  if ((wakeups & SIO_EV_TXDONE) != 0U) {
    __sio_wakeup_txend(siop);
  }
#endif
  if (events != 0U) {
    __sio_callback(siop);
  }
}

#endif /* HAL_USE_SIO == TRUE */

/** @} */
