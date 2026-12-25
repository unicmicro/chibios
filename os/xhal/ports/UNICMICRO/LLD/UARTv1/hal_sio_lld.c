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
 * @brief   UM324xF UART1..6 and USART7..8 SIO low level driver code.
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
#define RX_ERRORS                   (SIO_EV_ALL_ERRORS | SIO_EV_RX_BREAK)

/* Receive data events, served through the one-shot RX interrupt.*/
#define RX_EVENTS                   (SIO_EV_RX_NOTEMPTY | SIO_EV_RX_IDLE)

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

/**
 * @brief   USART7 SIO driver identifier.
 */
#if UM32_SIO_USE_USART7 || defined(__DOXYGEN__)
SIODriver SIOD7;
#endif

/**
 * @brief   USART8 SIO driver identifier.
 */
#if UM32_SIO_USE_USART8 || defined(__DOXYGEN__)
SIODriver SIOD8;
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
  sioevents_t waited = siop->sync_txend != NULL ? SIO_EV_TX_END : 0U;

  if ((siop->sync_rx != NULL) || (siop->sync_rxidle != NULL)) {
    waited |= RX_ERRORS;
  }
  if (siop->sync_rxidle != NULL) {
    waited |= SIO_EV_RX_IDLE;
  }
  return waited;
#else
  (void)siop;
  return 0U;
#endif
}

/**
 * @brief   Ends the receiver idle state when a receive burst is in progress.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 */
static void rx_end_idle(SIODriver *siop) {

  siop->rx_burst = true;
  siop->rx_idle = false;
  if ((siop->delivered & SIO_EV_RX_IDLE) != 0U) {
    siop->latched &= ~SIO_EV_RX_IDLE;
    siop->delivered &= ~SIO_EV_RX_IDLE;
  }
  siop->wakeups &= ~SIO_EV_RX_IDLE;
}

#if UM32_SIO_HAS_UART || defined(__DOXYGEN__)
/**
 * @brief   Latches the DesignWare UART line status events.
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
    flags |= SIO_EV_RX_BREAK;
  }
  if (((lsr & UART_LSR_TEMT) != 0U) && siop->tx_pending) {
    flags |= SIO_EV_TX_END;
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
 * @brief   Returns whether THRE must start a transmission end check.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @return              @p true if a completion timer check is required.
 */
static inline bool needs_tx_check(SIODriver *siop) {
  bool requested = (siop->enabled & SIO_EV_TX_END) != 0U;

#if SIO_USE_SYNCHRONIZATION == TRUE
  requested = requested || (siop->sync_txend != NULL);
#endif
  return requested && siop->tx_pending && !chVTIsArmedI(&siop->txvt);
}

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
      siop->latched |= SIO_EV_RX_IDLE;
      siop->wakeups |= waited_events(siop) & SIO_EV_RX_IDLE;
      if (((siop->enabled | siop->wakeups) & SIO_EV_RX_IDLE) != 0U) {
        nvicSetPending(siop->irq);
      }
    }
    if (count != 0U) {
      chVTSetI(vtp, siop->idle_delay, rx_check, arg);
    }
  }
  chSysUnlockFromISR();
}

/**
 * @brief   Records receiver activity and restarts the idle timer.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 */
static void rx_activity(SIODriver *siop) {

  rx_end_idle(siop);
  siop->rxcount = (uint8_t)siop->uart->RFL;
  if ((siop->enabled & SIO_EV_RX_IDLE) != 0U) {
    chVTSetI(&siop->rxvt, siop->idle_delay, rx_check, siop);
  }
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
  else if (((siop->enabled & SIO_EV_RX_IDLE) != 0U) &&
           (siop->rx_burst || !sio_lld_is_rx_empty(siop)) &&
           !chVTIsArmedI(&siop->rxvt)) {
    chVTSetI(&siop->rxvt, siop->idle_delay, rx_check, siop);
  }
}

/**
 * @brief   Initializes a DesignWare UART SIO driver instance.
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
  siop->usart  = NULL;
  siop->ckenr  = ckenr;
  siop->rstr   = rstr;
  siop->ckmask = ckmask;
  siop->clock  = clock;
  siop->irq    = irq;
  siop->prio   = prio;
  chVTObjectInit(&siop->rxvt);
  chVTObjectInit(&siop->txvt);
}
#endif /* UM32_SIO_HAS_UART */

#if UM32_SIO_HAS_USART || defined(__DOXYGEN__)
/**
 * @brief   Latches and acknowledges USART7/USART8 CSR status events.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @param[in] csr       sampled CSR register value
 * @param[in] notify    pend the USART interrupt for newly latched events
 * @return              The @p csr value.
 */
CC_NO_INLINE
static uint32_t latch_usart_status(SIODriver *siop,
                                   uint32_t csr,
                                   bool notify) {
  USART_TypeDef *u = siop->usart;
  sioevents_t flags = 0U;

  if ((csr & UM32_USART_CSR_ERR_MASK) != 0U) {
    u->CR = USART_CR_RSTSTA;
    if ((csr & USART_CSR_OVRE) != 0U) {
      rx_end_idle(siop);
      siop->rxcount = UINT8_MAX;
      flags |= SIO_EV_OVERRUN_ERR;
    }
    if ((csr & USART_CSR_PARE) != 0U) {
      flags |= SIO_EV_PARITY_ERR;
    }
    if ((csr & USART_CSR_FRAME) != 0U) {
      flags |= SIO_EV_FRAMING_ERR;
    }
    if ((csr & USART_CSR_RXBRK) != 0U) {
      flags |= SIO_EV_RX_BREAK;
    }
  }
  if ((csr & USART_CSR_TIMEOUT) != 0U) {
    u->CR = USART_CR_STTTO;
    siop->rxcount = ((csr & USART_CSR_RXRDY) != 0U) ? 1U : 0U;
    siop->rx_burst = false;
    if (!siop->rx_idle) {
      siop->rx_idle = true;
      flags |= SIO_EV_RX_IDLE;
    }
  }
  if (((csr & USART_CSR_TXEMPTY) != 0U) && siop->tx_pending) {
    flags |= SIO_EV_TX_END;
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
  return csr;
}

/**
 * @brief   Returns whether USART TXEMPTY interrupt must be enabled.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @return              @p true if TXEMPTY must be unmasked.
 */
static inline bool needs_usart_tx_check(SIODriver *siop) {
  bool requested = (siop->enabled & SIO_EV_TX_END) != 0U;

#if SIO_USE_SYNCHRONIZATION == TRUE
  requested = requested || (siop->sync_txend != NULL);
#endif
  return requested && siop->tx_pending;
}

/**
 * @brief   Initializes a USART7/USART8 SIO driver instance.
 *
 * @param[out] siop     pointer to the @p SIODriver object
 * @param[in] usart     pointer to the USART registers block
 * @param[in] ckenr     pointer to the RCM clock-enable register
 * @param[in] rstr      pointer to the RCM peripheral-reset register
 * @param[in] ckmask    clock/reset bit mask
 * @param[in] clock     APB kernel clock frequency in Hz
 * @param[in] irq       NVIC interrupt number
 * @param[in] prio      NVIC interrupt priority
 */
static void init_usart(SIODriver *siop,
                       USART_TypeDef *usart,
                       volatile uint32_t *ckenr,
                       volatile uint32_t *rstr,
                       uint32_t ckmask,
                       uint32_t clock,
                       uint32_t irq,
                       uint32_t prio) {

  sioObjectInit(siop);
  siop->uart   = NULL;
  siop->usart  = usart;
  siop->ckenr  = ckenr;
  siop->rstr   = rstr;
  siop->ckmask = ckmask;
  siop->clock  = clock;
  siop->irq    = irq;
  siop->prio   = prio;
}
#endif /* UM32_SIO_HAS_USART */

/**
 * @brief   Samples the line status register under system lock.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @param[in] notify    pend the interrupt for newly latched events
 * @return              The sampled LSR or CSR register value.
 */
static uint32_t sample_status(SIODriver *siop, bool notify) {

#if UM32_SIO_HAS_USART
  if (siop->usart != NULL) {
    uint32_t csr = siop->usart->CSR;

    if (((csr & (UM32_USART_CSR_ERR_MASK | USART_CSR_TIMEOUT)) != 0U) ||
        (((csr & USART_CSR_TXEMPTY) != 0U) && siop->tx_pending)) {
      return latch_usart_status(siop, csr, notify);
    }
    return csr;
  }
#endif
#if UM32_SIO_HAS_UART
  {
    uint32_t lsr = siop->uart->LSR;

    if (((lsr & (UART_LSR_OE | UART_LSR_PE | UART_LSR_FE |
                 UART_LSR_BI)) != 0U) ||
        (((lsr & UART_LSR_TEMT) != 0U) && siop->tx_pending)) {
      return latch_status(siop, lsr, notify);
    }
    return lsr;
  }
#else
  return 0U;
#endif
}

/**
 * @brief   Updates the UART/USART interrupt enables.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 */
static void set_irqs(SIODriver *siop) {
  sioevents_t armed = siop->enabled & ~siop->delivered;
  uint32_t ier = 0U;

#if UM32_SIO_HAS_USART
  if (siop->usart != NULL) {
    if ((siop->enabled & RX_ERRORS) != 0U) {
      ier |= USART_IER_OVRE | USART_IER_PARE |
             USART_IER_FRAME | USART_IER_RXBRK;
    }
    if (((siop->enabled & RX_EVENTS) != 0U) && !siop->rx_seen) {
      ier |= USART_IER_RXRDY;
    }
    if (((siop->enabled | waited_events(siop)) & SIO_EV_RX_IDLE) != 0U) {
      ier |= USART_IER_TIMEOUT;
    }
    if ((armed & SIO_EV_TX_NOTFULL) != 0U) {
      ier |= USART_IER_TXRDY;
    }
    if (needs_usart_tx_check(siop)) {
      ier |= USART_IER_TXEMPTY;
    }
    siop->usart->IDR = ~ier;
    siop->usart->IER = ier;
    return;
  }
#endif
#if UM32_SIO_HAS_UART
  if ((siop->enabled & RX_ERRORS) != 0U) {
    ier |= UART_IER_ELSI;
  }
  if (((siop->enabled & RX_EVENTS) != 0U) && !siop->rx_seen) {
    ier |= UART_IER_ERBFI;
  }
  if (((armed & SIO_EV_TX_NOTFULL) != 0U) || needs_tx_check(siop)) {
    ier |= UART_IER_ETBEI;
  }
  siop->uart->IER = ier;
#endif
}

/**
 * @brief   Resets the UART/USART peripheral and driver event state.
 * @note    Must be called with the system locked.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 */
static void reset_uart(SIODriver *siop) {

  *siop->ckenr |= siop->ckmask;
  *siop->rstr  |= siop->ckmask;
  *siop->rstr  &= ~siop->ckmask;
#if UM32_SIO_HAS_USART
  if (siop->usart != NULL) {
    siop->usart->IDR = 0xFFFFFFFFUL;
    siop->usart->CR  = USART_CR_RSTRX | USART_CR_RSTTX |
                       USART_CR_RXDIS | USART_CR_TXDIS | USART_CR_RSTSTA;
  }
#endif
#if UM32_SIO_HAS_UART
  if (siop->uart != NULL) {
    siop->uart->IER = 0U;
    siop->uart->MCR = 0U;
    chVTResetI(&siop->rxvt);
    chVTResetI(&siop->txvt);
  }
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
    events |= SIO_EV_RX_NOTEMPTY;
  }
  if (!sio_lld_is_tx_full(siop)) {
    events |= SIO_EV_TX_NOTFULL;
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
CH_IRQ_HANDLER(UM32_UART1_HANDLER) {

  CH_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD1);
  CH_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_UART2 || defined(__DOXYGEN__)
/**
 * @brief   UART2 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_UART2_HANDLER) {

  CH_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD2);
  CH_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_UART3 || defined(__DOXYGEN__)
/**
 * @brief   UART3 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_UART3_HANDLER) {

  CH_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD3);
  CH_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_UART4 || defined(__DOXYGEN__)
/**
 * @brief   UART4 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_UART4_HANDLER) {

  CH_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD4);
  CH_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_UART5 || defined(__DOXYGEN__)
/**
 * @brief   UART5 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_UART5_HANDLER) {

  CH_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD5);
  CH_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_UART6 || defined(__DOXYGEN__)
/**
 * @brief   UART6 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_UART6_HANDLER) {

  CH_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD6);
  CH_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_USART7 || defined(__DOXYGEN__)
/**
 * @brief   USART7 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_USART7_HANDLER) {

  CH_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD7);
  CH_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_USART8 || defined(__DOXYGEN__)
/**
 * @brief   USART8 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_USART8_HANDLER) {

  CH_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD8);
  CH_IRQ_EPILOGUE();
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
#if UM32_SIO_USE_USART7
  init_usart(&SIOD7, USART7, &RCM->APB0CKENR, &RCM->APB0RSTR,
             RCM_APB0CKENR_USART7EN, UM32_PCLK0,
             UM32_USART7_NUMBER, UM32_SIO_USART7_IRQ_PRIORITY);
#endif
#if UM32_SIO_USE_USART8
  init_usart(&SIOD8, USART8, &RCM->APB2CKENR, &RCM->APB2RSTR,
             RCM_APB2CKENR_USART8EN, UM32_PCLK2,
             UM32_USART8_NUMBER, UM32_SIO_USART8_IRQ_PRIORITY);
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
  syssts_t sts;

  sts = chSysGetStatusAndLockX();
  *siop->ckenr |= siop->ckmask;
  chSysRestoreStatusX(sts);

  siop->config = sio_lld_setcfg(siop, siop->config);
  if (siop->config == NULL) {
    sts = chSysGetStatusAndLockX();
    *siop->ckenr &= ~siop->ckmask;
    chSysRestoreStatusX(sts);
    return HAL_RET_CONFIG_ERROR;
  }

  nvicEnableVector(siop->irq, siop->prio);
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
  syssts_t sts = chSysGetStatusAndLockX();

  nvicDisableVector(siop->irq);
  reset_uart(siop);
  *siop->ckenr &= ~siop->ckmask;
  chSysRestoreStatusX(sts);
}

/**
 * @brief   SIO configuration.
 * @details Validates the 16x integer + 1/64 fractional baud divisor before
 *          touching the UART; baud errors over 2.5% are rejected.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @param[in] config    pointer to the @p SIOConfig structure, @p NULL
 *                      selects the default configuration
 * @return              A pointer to the current configuration structure.
 * @retval NULL         if the configuration cannot be applied.
 *
 * @notapi
 */
const SIOConfig *sio_lld_setcfg(SIODriver *siop, const SIOConfig *config) {
  uint32_t baud;
  syssts_t sts;

  if (config == NULL) {
    config = &default_config;
  }

  baud = config->baud;
#if UM32_SIO_HAS_USART
  if (siop->usart != NULL) {
    uint32_t mr, brgr;

    if (!um32_usart_calc_config(siop->usart, siop->clock, baud,
                                config->lcr, config->mcr, &mr, &brgr)) {
      return NULL;
    }

    sts = chSysGetStatusAndLockX();
    reset_uart(siop);
    um32_usart_setup_hw(siop->usart, mr, brgr, config->mcr);
    set_irqs(siop);
    chSysRestoreStatusX(sts);

    return config;
  }
#endif
#if UM32_SIO_HAS_UART
  {
    uint32_t intdiv, frac, ticks, extra;

    if (!um32_uart_calc_divisor(siop->clock, baud, config->lcr, config->mcr,
                                &intdiv, &frac)) {
      return NULL;
    }

    /* Four maximum-length frames (48 bit times) plus one tick for rounding.*/
    ticks = CH_CFG_ST_FREQUENCY / baud;
    extra = (((48U * (CH_CFG_ST_FREQUENCY % baud)) + baud - 1U) / baud) + 1U;
    if (ticks > (((uint32_t)TIME_MAX_INTERVAL - extra) / 48U)) {
      return NULL;
    }
    ticks = (48U * ticks) + extra;

    sts = chSysGetStatusAndLockX();
    reset_uart(siop);
    um32_uart_setup_hw(siop->uart, intdiv, frac, config->lcr, config->mcr);
    siop->idle_delay = (sysinterval_t)ticks;
    set_irqs(siop);
    chSysRestoreStatusX(sts);

    return config;
  }
#else
  (void)baud;
  (void)sts;
  return NULL;
#endif
}

/**
 * @brief   Selects one of the pre-defined SIO configurations.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @param[in] cfgnum    driver configuration number
 * @return              The configuration pointer.
 * @retval NULL         if the configuration does not exist or cannot be
 *                      applied.
 *
 * @notapi
 */
const hal_sio_config_t *sio_lld_selcfg(SIODriver *siop,
                                       unsigned cfgnum) {

#if SIO_USE_CONFIGURATIONS == TRUE
  extern const sio_configurations_t sio_configurations;

  if (cfgnum >= sio_configurations.cfgsnum) {
    return NULL;
  }

  return (const void *)sio_lld_setcfg(siop, &sio_configurations.cfgs[cfgnum]);
#else

  if (cfgnum > 0U) {
    return NULL;
  }

  return (const void *)sio_lld_setcfg(siop, NULL);
#endif
}

/**
 * @brief   Enable flags change notification.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 *
 * @notapi
 */
void sio_lld_update_enable_flags(SIODriver *siop) {
  syssts_t sts = chSysGetStatusAndLockX();

  siop->delivered &= siop->enabled;
#if UM32_SIO_HAS_USART
  if (siop->usart != NULL) {
    (void)sample_status(siop, false);
  }
#endif
#if UM32_SIO_HAS_UART
  if (siop->uart != NULL) {
    if ((siop->enabled & SIO_EV_RX_IDLE) == 0U) {
      chVTResetI(&siop->rxvt);
    }
    else {
      rx_track(siop, (uint8_t)siop->uart->RFL != siop->rxcount);
    }
#if SIO_USE_SYNCHRONIZATION == FALSE
    if ((siop->enabled & SIO_EV_TX_END) == 0U) {
      chVTResetI(&siop->txvt);
    }
#endif
  }
#endif
  set_irqs(siop);
  if (((siop->enabled & siop->latched & ~siop->delivered) != 0U) ||
      (siop->rx_seen && ((siop->enabled & ~siop->delivered &
                          SIO_EV_RX_NOTEMPTY) != 0U))) {
    nvicSetPending(siop->irq);
  }
  chSysRestoreStatusX(sts);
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
  syssts_t sts = chSysGetStatusAndLockX();
  bool errors;

  (void)sample_status(siop, true);
  errors = (siop->latched & RX_ERRORS) != 0U;
  chSysRestoreStatusX(sts);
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
  uint8_t level;

#if UM32_SIO_HAS_USART
  if (siop->usart != NULL) {
    uint32_t csr = siop->usart->CSR;

    level = ((csr & USART_CSR_RXRDY) != 0U) ? 1U : 0U;
    return idle && ((csr & USART_CSR_OVRE) == 0U) &&
           (level == count) && *idlep && (*countp == count);
  }
#endif
#if UM32_SIO_HAS_UART
  level = (uint8_t)siop->uart->RFL;
  return idle && (level == count) && *idlep && (*countp == count);
#else
  (void)level;
  return false;
#endif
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
  syssts_t sts = chSysGetStatusAndLockX();
  bool ongoing;

#if UM32_SIO_HAS_USART
  if (siop->usart != NULL) {
    ongoing = (sample_status(siop, true) & USART_CSR_TXEMPTY) == 0U;
#if SIO_USE_SYNCHRONIZATION == TRUE
    if (ongoing && siop->tx_pending &&
        ((siop->usart->IMR & USART_IMR_TXEMPTY) == 0U)) {
      siop->usart->IER = USART_IER_TXEMPTY;
    }
#endif
    chSysRestoreStatusX(sts);
    return ongoing;
  }
#endif
#if UM32_SIO_HAS_UART
  ongoing = (sample_status(siop, true) & UART_LSR_TEMT) == 0U;
#if SIO_USE_SYNCHRONIZATION == TRUE
  if (ongoing && siop->tx_pending &&
      ((siop->enabled & SIO_EV_TX_END) == 0U) &&
      !chVTIsArmedI(&siop->txvt)) {
    chVTSetI(&siop->txvt, 1U, tx_check, siop);
  }
#endif
  chSysRestoreStatusX(sts);
  return ongoing;
#else
  chSysRestoreStatusX(sts);
  return false;
#endif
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
  syssts_t sts = chSysGetStatusAndLockX();
  sioevents_t events = get_events(siop);

  chSysRestoreStatusX(sts);
  return events;
}

/**
 * @brief   Gets and clears SIO event flags.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @param[in] events    events to be returned and cleared
 * @return              The pending event flags.
 *
 * @notapi
 */
sioevents_t sio_lld_get_and_clear_events(SIODriver *siop,
                                         sioevents_t events) {
  syssts_t sts = chSysGetStatusAndLockX();
  sioevents_t pending = get_events(siop) & events;

  siop->latched &= ~pending;
  siop->delivered &= ~(pending & ~SIO_EV_ALL_DATA);
  chSysRestoreStatusX(sts);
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

  return sio_lld_get_and_clear_events(siop, RX_ERRORS);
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
  syssts_t sts = chSysGetStatusAndLockX();
  size_t rd = 0U;

#if UM32_SIO_HAS_USART
  if (siop->usart != NULL) {
    uint8_t count = ((siop->usart->CSR & USART_CSR_RXRDY) != 0U) ? 1U : 0U;

    while ((rd < n) && !sio_lld_is_rx_empty(siop)) {
      (void)sample_status(siop, true);
      buffer[rd++] = (uint8_t)(siop->usart->RHR & 0xFFU);
    }
    if (rd != 0U) {
      uint8_t left = ((siop->usart->CSR & USART_CSR_RXRDY) != 0U) ? 1U : 0U;
      bool grew;

      siop->rx_seen = false;
      siop->delivered &= ~SIO_EV_RX_NOTEMPTY;
      grew = (count != siop->rxcount) || ((rd + (size_t)left) != (size_t)count);
      siop->rxcount = left;
      if (grew) {
        rx_end_idle(siop);
      }
      set_irqs(siop);
    }
    chSysRestoreStatusX(sts);
    return rd;
  }
#endif
#if UM32_SIO_HAS_UART
  {
    uint8_t count = (uint8_t)siop->uart->RFL;

    while ((rd < n) && !sio_lld_is_rx_empty(siop)) {
      (void)sample_status(siop, true);
      buffer[rd++] = (uint8_t)siop->uart->RBR;
    }
    if (rd != 0U) {
      uint8_t left = (uint8_t)siop->uart->RFL;
      bool grew;

      siop->rx_seen = false;
      siop->delivered &= ~SIO_EV_RX_NOTEMPTY;
      grew = (count != siop->rxcount) || ((rd + (size_t)left) != (size_t)count);
      siop->rxcount = left;
      rx_track(siop, grew);
      set_irqs(siop);
    }
  }
#else
  (void)buffer;
  (void)n;
#endif
  chSysRestoreStatusX(sts);
  return rd;
}

/**
 * @brief   Writes data into the TX FIFO / holding register.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @param[in] buffer    pointer to the buffer of frames to be written
 * @param[in] n         maximum number of frames to be written
 * @return              The number of frames copied from the buffer.
 *
 * @notapi
 */
size_t sio_lld_write(SIODriver *siop, const uint8_t *buffer, size_t n) {
  syssts_t sts = chSysGetStatusAndLockX();
  size_t wr = 0U;

#if UM32_SIO_HAS_USART
  if (siop->usart != NULL) {
    while ((wr < n) && !sio_lld_is_tx_full(siop)) {
      siop->usart->THR = (uint32_t)buffer[wr++];
    }
    if (wr != 0U) {
      siop->tx_pending = true;
      siop->latched &= ~SIO_EV_TX_END;
      siop->wakeups &= ~SIO_EV_TX_END;
      siop->delivered &= ~(SIO_EV_TX_NOTFULL | SIO_EV_TX_END);
      set_irqs(siop);
    }
    chSysRestoreStatusX(sts);
    return wr;
  }
#endif
#if UM32_SIO_HAS_UART
  while ((wr < n) && !sio_lld_is_tx_full(siop)) {
    siop->uart->THR = (uint32_t)buffer[wr++];
  }
  if (wr != 0U) {
    chVTResetI(&siop->txvt);
    siop->tx_pending = true;
    siop->latched &= ~SIO_EV_TX_END;
    siop->wakeups &= ~SIO_EV_TX_END;
    siop->delivered &= ~(SIO_EV_TX_NOTFULL | SIO_EV_TX_END);
    set_irqs(siop);
  }
#else
  (void)buffer;
  (void)n;
#endif
  chSysRestoreStatusX(sts);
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
  bool rx_errors;

  chSysLockFromISR();

  if (siop->state == HAL_DRV_STATE_STOPPING) {
#if UM32_SIO_HAS_USART
    if (siop->usart != NULL) {
      siop->usart->IDR = 0xFFFFFFFFUL;
    }
#endif
#if UM32_SIO_HAS_UART
    if (siop->uart != NULL) {
      siop->uart->IER = 0U;
      (void)siop->uart->USR;
      chVTResetI(&siop->rxvt);
      chVTResetI(&siop->txvt);
    }
#endif
    siop->wakeups = 0U;
    chSysUnlockFromISR();
    return;
  }

#if UM32_SIO_HAS_USART
  if (siop->usart != NULL) {
    uint32_t csr = sample_status(siop, false);

    wakeups = siop->wakeups;
    siop->wakeups = 0U;
    events = siop->latched;
    if ((csr & USART_CSR_RXRDY) != 0U) {
      bool grew = (siop->rxcount == 0U);

      if (grew && ((csr & USART_CSR_TIMEOUT) == 0U)) {
        rx_end_idle(siop);
        siop->rxcount = 1U;
        wakeups &= ~SIO_EV_RX_IDLE;
      }
      siop->rx_seen = true;
      events = siop->latched | SIO_EV_RX_NOTEMPTY;
    }
    wakeups |= siop->latched & waited_events(siop);
    if ((csr & USART_CSR_TXRDY) != 0U) {
      events |= SIO_EV_TX_NOTFULL;
    }
  }
  else
#endif
  {
#if UM32_SIO_HAS_UART
    uint32_t iir, lsr;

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
        wakeups &= ~SIO_EV_RX_IDLE;
      }
      siop->rx_seen = true;
      events = siop->latched | SIO_EV_RX_NOTEMPTY;
    }
    wakeups |= siop->latched & waited_events(siop);
    if ((lsr & UART_LSR_THRE) != 0U) {
      events |= SIO_EV_TX_NOTFULL;
      if (needs_tx_check(siop)) {
        chVTSetI(&siop->txvt, 1U, tx_check, siop);
      }
    }
#else
    events = 0U;
    wakeups = 0U;
#endif
  }

  rx_errors = ((events | wakeups) & RX_ERRORS) != 0U;
  events &= siop->enabled & ~siop->delivered;
  siop->delivered |= siop->cb != NULL ? events
                                      : events & ~SIO_EV_RX_NOTEMPTY;
  wakeups |= events;
  set_irqs(siop);
  chSysUnlockFromISR();

  if (rx_errors) {
    __sio_wakeup_errors(siop);
  }
  else {
    if ((events & SIO_EV_RX_NOTEMPTY) != 0U) {
      __sio_wakeup_rx(siop);
    }
    if ((wakeups & SIO_EV_RX_IDLE) != 0U) {
      __sio_wakeup_rxidle(siop);
    }
  }
  if ((events & SIO_EV_TX_NOTFULL) != 0U) {
    __sio_wakeup_tx(siop);
  }
  if ((wakeups & SIO_EV_TX_END) != 0U) {
    __sio_wakeup_txend(siop);
  }
  if (events != 0U) {
    __sio_callback(siop);
  }
}

#endif /* HAL_USE_SIO == TRUE */

/** @} */
