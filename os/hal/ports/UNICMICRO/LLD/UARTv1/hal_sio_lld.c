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
 * @brief   UM324xF Classic HAL UART1..6, USART7..8 and LPUART1 SIO code.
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

/**
 * @brief   LPUART1 SIO driver identifier.
 */
#if UM32_SIO_USE_LPUART1 || defined(__DOXYGEN__)
SIODriver SIOD9;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Driver default configuration.
 */
static const SIOConfig default_config = SIO_DEFAULT_CONFIGURATION;

#if UM32_SIO_HAS_LPUART || defined(__DOXYGEN__)
/**
 * @brief   LPUART1 default configuration (9600-8-N-1).
 */
static const SIOConfig default_lpuart_config = {
  .baud = UM32_LPUART_DEFAULT_BITRATE,
  .lcr  = UM32_UART_LCR_8N1,
  .mcr  = 0U
};
#endif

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

#if UM32_SIO_HAS_UART || UM32_SIO_HAS_LPUART || defined(__DOXYGEN__)
/**
 * @brief   Returns the live RX FIFO / buffer occupancy count.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @return              Number of unread bytes currently buffered in hardware.
 */
static inline uint8_t hw_rx_level(const SIODriver *siop) {

#if UM32_SIO_HAS_LPUART
  if (siop->lpuart != NULL) {
    return ((siop->lpuart->STA & LPUART_STA_RXF) != 0U) ? 1U : 0U;
  }
#endif
#if UM32_SIO_HAS_UART
  return (uint8_t)siop->uart->RFL;
#else
  return 0U;
#endif
}

#if defined(__CHIBIOS_RT__) || defined(__DOXYGEN__)
/**
 * @brief   Receive idle check timer callback (UART1..6 and LPUART1).
 *
 * @param[in] vtp       pointer to the @p virtual_timer_t object
 * @param[in] arg       pointer to the @p SIODriver object
 */
static void rx_check(virtual_timer_t *vtp, void *arg) {
  SIODriver *siop = arg;
  uint8_t count;

  chSysLockFromISR();
  if (siop->state == SIO_READY) {
    count = hw_rx_level(siop);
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
  siop->rxcount = hw_rx_level(siop);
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
#endif /* UM32_SIO_HAS_UART || UM32_SIO_HAS_LPUART */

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
#endif

/**
 * @brief   Initializes a DesignWare UART SIO driver instance.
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
  siop->lpuart = NULL;
  siop->ckenr  = ckenr;
  siop->rstr   = rstr;
  siop->ckmask = ckmask;
  siop->clock  = clock;
  siop->irq    = irq;
  siop->prio   = prio;
  siop->rxmask = 0xFFU;
#if defined(__CHIBIOS_RT__)
  chVTObjectInit(&siop->rxvt);
  chVTObjectInit(&siop->txvt);
#endif
}
#endif /* UM32_SIO_HAS_UART */

#if UM32_SIO_HAS_USART || UM32_SIO_HAS_LPUART || defined(__DOXYGEN__)
/**
 * @brief   Returns whether hardware TX-complete interrupt must be enabled.
 *
 * @param[in] siop      pointer to the @p SIODriver object
 * @return              @p true if TXEMPTY / TCIE must be unmasked.
 */
static inline bool needs_hw_tx_check(SIODriver *siop) {
  bool requested = (siop->enabled & SIO_EV_TXDONE) != 0U;

#if SIO_USE_SYNCHRONIZATION == TRUE
  requested = requested || (siop->sync_txend != NULL);
#endif
  return requested && siop->tx_pending;
}
#endif

#if UM32_SIO_HAS_USART || defined(__DOXYGEN__)
/**
 * @brief   Latches and acknowledges USART7/USART8 CSR status events.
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
      flags |= SIO_EV_RXBREAK;
    }
  }
  if ((csr & USART_CSR_TIMEOUT) != 0U) {
    u->CR = USART_CR_STTTO;
    siop->rxcount = ((csr & USART_CSR_RXRDY) != 0U) ? 1U : 0U;
    siop->rx_burst = false;
    if (!siop->rx_idle) {
      siop->rx_idle = true;
      flags |= SIO_EV_RXIDLE;
    }
  }
  if (((csr & USART_CSR_TXEMPTY) != 0U) && siop->tx_pending) {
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
  return csr;
}

/**
 * @brief   Initializes a USART7/USART8 SIO driver instance.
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
  siop->lpuart = NULL;
  siop->ckenr  = ckenr;
  siop->rstr   = rstr;
  siop->ckmask = ckmask;
  siop->clock  = clock;
  siop->irq    = irq;
  siop->prio   = prio;
  siop->rxmask = 0xFFU;
#if defined(__CHIBIOS_RT__)
  chVTObjectInit(&siop->rxvt);
  chVTObjectInit(&siop->txvt);
#endif
}
#endif /* UM32_SIO_HAS_USART */

#if UM32_SIO_HAS_LPUART || defined(__DOXYGEN__)
/**
 * @brief   Latches and acknowledges LPUART1 STA/IF status events.
 */
CC_NO_INLINE
static uint32_t latch_lpuart_status(SIODriver *siop,
                                    uint32_t sta,
                                    uint32_t lif,
                                    bool notify) {
  LPUART_TypeDef *lpu = siop->lpuart;
  sioevents_t flags = 0U;
  uint32_t sta_clr = sta & UM32_LPUART_STA_W1C_MASK;

  if (sta_clr != 0U) {
    lpu->STA = sta_clr;
    if ((sta & LPUART_STA_RXOV) != 0U) {
      rx_end_idle(siop);
      siop->rxcount = UINT8_MAX;
      flags |= SIO_EV_OVERRUN_ERR;
    }
    if ((sta & LPUART_STA_PERR) != 0U) {
      flags |= SIO_EV_PARITY_ERR;
    }
    if ((sta & LPUART_STA_FERR) != 0U) {
      flags |= SIO_EV_FRAMING_ERR;
    }
  }
  if ((lif & LPUART_IF_RXNEG_IF) != 0U) {
    lpu->IF = LPUART_IF_RXNEG_IF;
  }
  if (((sta & UM32_LPUART_STA_IDLE) == UM32_LPUART_STA_IDLE) &&
      siop->tx_pending) {
    lpu->IF = LPUART_IF_TC_IF;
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
  return sta;
}

/**
 * @brief   Initializes the LPUART1 SIO driver instance.
 */
static void init_lpuart(SIODriver *siop,
                        LPUART_TypeDef *lpuart,
                        uint32_t irq,
                        uint32_t prio) {

  sioObjectInit(siop);
  siop->uart   = NULL;
  siop->usart  = NULL;
  siop->lpuart = lpuart;
  siop->ckenr  = NULL;
  siop->rstr   = NULL;
  siop->ckmask = 0U;
  siop->clock  = 0U;
  siop->irq    = irq;
  siop->prio   = prio;
  siop->rxmask = 0xFFU;
#if defined(__CHIBIOS_RT__)
  chVTObjectInit(&siop->rxvt);
  chVTObjectInit(&siop->txvt);
#endif
}
#endif /* UM32_SIO_HAS_LPUART */

/**
 * @brief   Samples the line status register under system lock.
 */
static uint32_t sample_status(SIODriver *siop, bool notify) {

#if UM32_SIO_HAS_LPUART
  if (siop->lpuart != NULL) {
    uint32_t sta = siop->lpuart->STA;
    uint32_t lif = siop->lpuart->IF;

    if (((sta & UM32_LPUART_STA_W1C_MASK) != 0U) ||
        ((lif & LPUART_IF_RXNEG_IF) != 0U) ||
        (((sta & UM32_LPUART_STA_IDLE) == UM32_LPUART_STA_IDLE) &&
         siop->tx_pending)) {
      return latch_lpuart_status(siop, sta, lif, notify);
    }
    return sta;
  }
#endif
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
 * @brief   Updates the UART/USART/LPUART interrupt enables.
 */
static void set_irqs(SIODriver *siop) {
  sioevents_t armed = siop->enabled & ~siop->delivered;
  uint32_t ier = 0U;

#if UM32_SIO_HAS_LPUART
  if (siop->lpuart != NULL) {
    uint32_t con = siop->lpuart->CON & ~(LPUART_CON_RXIE | LPUART_CON_ERRIE |
                                         LPUART_CON_TXIE | LPUART_CON_TCIE);

    if ((siop->enabled & RX_ERRORS) != 0U) {
      con |= LPUART_CON_ERRIE;
    }
    if (((siop->enabled & RX_EVENTS) != 0U) && !siop->rx_seen) {
      con |= LPUART_CON_RXIE;
    }
    if ((armed & SIO_EV_TXNOTFULL) != 0U) {
      con |= LPUART_CON_TXIE;
      if (((siop->lpuart->STA & LPUART_STA_TXE) != 0U) &&
          ((siop->lpuart->IF & LPUART_IF_TX_IF) == 0U)) {
        nvicSetPending(siop->irq);
      }
    }
    if (needs_hw_tx_check(siop)) {
      con |= LPUART_CON_TCIE;
    }
    siop->lpuart->CON = con;
    return;
  }
#endif
#if UM32_SIO_HAS_USART
  if (siop->usart != NULL) {
    if ((siop->enabled & RX_ERRORS) != 0U) {
      ier |= USART_IER_OVRE | USART_IER_PARE |
             USART_IER_FRAME | USART_IER_RXBRK;
    }
    if (((siop->enabled & RX_EVENTS) != 0U) && !siop->rx_seen) {
      ier |= USART_IER_RXRDY;
    }
    if (((siop->enabled | waited_events(siop)) & SIO_EV_RXIDLE) != 0U) {
      ier |= USART_IER_TIMEOUT;
    }
    if ((armed & SIO_EV_TXNOTFULL) != 0U) {
      ier |= USART_IER_TXRDY;
    }
    if (needs_hw_tx_check(siop)) {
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
  if (((armed & SIO_EV_TXNOTFULL) != 0U) || needs_tx_check(siop)) {
    ier |= UART_IER_ETBEI;
  }
  siop->uart->IER = ier;
#else
  (void)armed;
  (void)ier;
#endif
}

/**
 * @brief   Resets the UART/USART/LPUART peripheral and driver event state.
 * @note    Must be called with the system locked.
 */
static void reset_uart(SIODriver *siop) {

#if UM32_SIO_HAS_LPUART
  if (siop->lpuart != NULL) {
    pmuEnableLPUART();
    pmuResetLPUART();
#if defined(__CHIBIOS_RT__)
    chVTResetI(&siop->rxvt);
#endif
  }
  else
#endif
  {
    *siop->ckenr |= siop->ckmask;
    *siop->rstr  |= siop->ckmask;
    *siop->rstr  &= ~siop->ckmask;
  }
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
#if defined(__CHIBIOS_RT__)
    chVTResetI(&siop->rxvt);
    chVTResetI(&siop->txvt);
#endif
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
OSAL_IRQ_HANDLER(UM32_UART1_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD1);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_UART2 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_UART2_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD2);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_UART3 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_UART3_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD3);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_UART4 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_UART4_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD4);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_UART5 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_UART5_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD5);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_UART6 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_UART6_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD6);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_USART7 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_USART7_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD7);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_USART8 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_USART8_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD8);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SIO_USE_LPUART1 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_LPUART_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD9);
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
#if UM32_SIO_USE_LPUART1
  init_lpuart(&SIOD9, LPUART,
              UM32_LPUART_NUMBER, UM32_SIO_LPUART1_IRQ_PRIORITY);
#endif
}

/**
 * @brief   Configures and activates the SIO peripheral.
 */
msg_t sio_lld_start(SIODriver *siop) {
  const SIOConfig *config;
  syssts_t sts;

  if (siop->config == NULL) {
#if UM32_SIO_HAS_LPUART
    if (siop->lpuart != NULL) {
      siop->config = &default_lpuart_config;
    }
    else
#endif
    {
      siop->config = &default_config;
    }
  }
  config = siop->config;

#if UM32_SIO_HAS_LPUART
  if (siop->lpuart != NULL) {
    uint32_t baud_code, modu, con;
#if defined(__CHIBIOS_RT__)
    uint32_t ticks, extra;
#endif

    if (!um32_lpuart_calc_config(config->baud, config->lcr, config->mcr,
                                 &baud_code, &modu, &con)) {
      if (siop->state == SIO_READY) {
        sio_lld_stop(siop);
      }
      return HAL_RET_CONFIG_ERROR;
    }

#if defined(__CHIBIOS_RT__)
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
    if (!um32_lpuart_setup_hw(siop->lpuart, baud_code, modu, con)) {
      pmuDisableLPUART();
      osalSysRestoreStatusX(sts);
      return HAL_RET_HW_FAILURE;
    }
    siop->rxmask = ((con & LPUART_CON_DL) != 0U) ? 0x7FU : 0xFFU;
#if defined(__CHIBIOS_RT__)
    siop->idle_delay = (sysinterval_t)ticks;
#endif
    set_irqs(siop);
    nvicEnableVector(siop->irq, siop->prio);
    osalSysRestoreStatusX(sts);

    return HAL_RET_SUCCESS;
  }
#endif

#if UM32_SIO_HAS_USART
  if (siop->usart != NULL) {
    uint32_t mr, brgr;

    sts = osalSysGetStatusAndLockX();
    *siop->ckenr |= siop->ckmask;
    osalSysRestoreStatusX(sts);

    if (!um32_usart_calc_config(siop->usart, siop->clock, config->baud,
                                config->lcr, config->mcr, &mr, &brgr)) {
      if (siop->state == SIO_READY) {
        sio_lld_stop(siop);
      }
      else {
        sts = osalSysGetStatusAndLockX();
        *siop->ckenr &= ~siop->ckmask;
        osalSysRestoreStatusX(sts);
      }
      return HAL_RET_CONFIG_ERROR;
    }

    sts = osalSysGetStatusAndLockX();
    reset_uart(siop);
    um32_usart_setup_hw(siop->usart, mr, brgr, config->mcr);
    siop->rxmask = ((config->lcr & UART_LCR_DLS) == UM32_UART_LCR_WL7) ?
                   0x7FU : 0xFFU;
    set_irqs(siop);
    nvicEnableVector(siop->irq, siop->prio);
    osalSysRestoreStatusX(sts);

    return HAL_RET_SUCCESS;
  }
#endif

#if UM32_SIO_HAS_UART
  {
    uint32_t intdiv, frac;
#if defined(__CHIBIOS_RT__)
    uint32_t ticks, extra;
#endif

    if (!um32_uart_calc_divisor(siop->clock, config->baud,
                                config->lcr, config->mcr,
                                &intdiv, &frac)) {
      if (siop->state == SIO_READY) {
        sio_lld_stop(siop);
      }
      return HAL_RET_CONFIG_ERROR;
    }

#if defined(__CHIBIOS_RT__)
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
    siop->rxmask = ((config->lcr & UART_LCR_DLS) == UM32_UART_LCR_WL7) ?
                   0x7FU : 0xFFU;
#if defined(__CHIBIOS_RT__)
    siop->idle_delay = (sysinterval_t)ticks;
#endif
    set_irqs(siop);
    nvicEnableVector(siop->irq, siop->prio);
    osalSysRestoreStatusX(sts);

    return HAL_RET_SUCCESS;
  }
#else
  (void)config;
  (void)sts;
  return HAL_RET_CONFIG_ERROR;
#endif
}

/**
 * @brief   Deactivates the SIO peripheral.
 */
void sio_lld_stop(SIODriver *siop) {
  syssts_t sts = osalSysGetStatusAndLockX();

  nvicDisableVector(siop->irq);
#if UM32_SIO_HAS_LPUART
  if (siop->lpuart != NULL) {
    um32_lpuart_stop_hw(siop->lpuart);
    reset_uart(siop);
    pmuDisableLPUART();
    osalSysRestoreStatusX(sts);
    return;
  }
#endif
  reset_uart(siop);
  *siop->ckenr &= ~siop->ckmask;
  osalSysRestoreStatusX(sts);
}

/**
 * @brief   Enable flags change notification.
 */
void sio_lld_update_enable_flags(SIODriver *siop) {
  syssts_t sts;

  if (siop->state != SIO_READY) {
    return;
  }

  sts = osalSysGetStatusAndLockX();
  siop->delivered &= siop->enabled;
#if UM32_SIO_HAS_LPUART
  if (siop->lpuart != NULL) {
    (void)sample_status(siop, false);
#if defined(__CHIBIOS_RT__)
    if ((siop->enabled & SIO_EV_RXIDLE) == 0U) {
      chVTResetI(&siop->rxvt);
    }
    else {
      rx_track(siop, hw_rx_level(siop) != siop->rxcount);
    }
#endif
  }
#endif
#if UM32_SIO_HAS_USART
  if (siop->usart != NULL) {
    (void)sample_status(siop, false);
  }
#endif
#if UM32_SIO_HAS_UART && defined(__CHIBIOS_RT__)
  if (siop->uart != NULL) {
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
  }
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
 */
bool sio_lld_is_rx_idle(SIODriver *siop) {
  volatile uint8_t *countp = &siop->rxcount;
  volatile bool *idlep = &siop->rx_idle;
  uint8_t count = *countp;
  bool idle = *idlep;
  uint8_t level;

#if UM32_SIO_HAS_LPUART
  if (siop->lpuart != NULL) {
    uint32_t sta = siop->lpuart->STA;

    level = ((sta & LPUART_STA_RXF) != 0U) ? 1U : 0U;
    return idle && ((sta & LPUART_STA_RXOV) == 0U) &&
           (level == count) && *idlep && (*countp == count);
  }
#endif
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
 */
bool sio_lld_is_tx_ongoing(SIODriver *siop) {
  syssts_t sts = osalSysGetStatusAndLockX();
  bool ongoing;

#if UM32_SIO_HAS_LPUART
  if (siop->lpuart != NULL) {
    ongoing = (sample_status(siop, true) & UM32_LPUART_STA_IDLE) !=
              UM32_LPUART_STA_IDLE;
#if SIO_USE_SYNCHRONIZATION == TRUE
    if (ongoing && siop->tx_pending &&
        ((siop->lpuart->CON & LPUART_CON_TCIE) == 0U)) {
      siop->lpuart->CON |= LPUART_CON_TCIE;
    }
#endif
    osalSysRestoreStatusX(sts);
    return ongoing;
  }
#endif
#if UM32_SIO_HAS_USART
  if (siop->usart != NULL) {
    ongoing = (sample_status(siop, true) & USART_CSR_TXEMPTY) == 0U;
#if SIO_USE_SYNCHRONIZATION == TRUE
    if (ongoing && siop->tx_pending &&
        ((siop->usart->IMR & USART_IMR_TXEMPTY) == 0U)) {
      siop->usart->IER = USART_IER_TXEMPTY;
    }
#endif
    osalSysRestoreStatusX(sts);
    return ongoing;
  }
#endif
#if UM32_SIO_HAS_UART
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
#else
  (void)ongoing;
  osalSysRestoreStatusX(sts);
  return false;
#endif
}

/**
 * @brief   Returns the pending SIO event flags.
 */
sioevents_t sio_lld_get_events(SIODriver *siop) {
  syssts_t sts = osalSysGetStatusAndLockX();
  sioevents_t events = get_events(siop);

  osalSysRestoreStatusX(sts);
  return events;
}

/**
 * @brief   Gets and clears SIO event flags.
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
 * @brief   Reads data from the RX FIFO / holding register.
 */
size_t sio_lld_read(SIODriver *siop, uint8_t *buffer, size_t n) {
  syssts_t sts = osalSysGetStatusAndLockX();
  size_t rd = 0U;

#if UM32_SIO_HAS_LPUART
  if (siop->lpuart != NULL) {
    uint8_t count = hw_rx_level(siop);

    while ((rd < n) && !sio_lld_is_rx_empty(siop)) {
      (void)sample_status(siop, true);
      buffer[rd++] = (uint8_t)(siop->lpuart->RXD & siop->rxmask);
      siop->lpuart->IF = LPUART_IF_RX_IF;
    }
    if (rd != 0U) {
      uint8_t left = hw_rx_level(siop);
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
#endif
#if UM32_SIO_HAS_USART
  if (siop->usart != NULL) {
    uint8_t count = ((siop->usart->CSR & USART_CSR_RXRDY) != 0U) ? 1U : 0U;

    while ((rd < n) && !sio_lld_is_rx_empty(siop)) {
      (void)sample_status(siop, true);
      buffer[rd++] = (uint8_t)(siop->usart->RHR & siop->rxmask);
    }
    if (rd != 0U) {
      uint8_t left = ((siop->usart->CSR & USART_CSR_RXRDY) != 0U) ? 1U : 0U;
      bool grew;

      siop->rx_seen = false;
      siop->delivered &= ~SIO_EV_RXNOTEMPY;
      grew = (count != siop->rxcount) || ((rd + (size_t)left) != (size_t)count);
      siop->rxcount = left;
      if (grew) {
        rx_end_idle(siop);
      }
      set_irqs(siop);
    }
    osalSysRestoreStatusX(sts);
    return rd;
  }
#endif
#if UM32_SIO_HAS_UART
  {
    uint8_t count = (uint8_t)siop->uart->RFL;

    while ((rd < n) && !sio_lld_is_rx_empty(siop)) {
      (void)sample_status(siop, true);
      buffer[rd++] = (uint8_t)(siop->uart->RBR & siop->rxmask);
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
  }
#else
  (void)buffer;
  (void)n;
#endif
  osalSysRestoreStatusX(sts);
  return rd;
}

/**
 * @brief   Writes data into the TX FIFO / holding register.
 */
size_t sio_lld_write(SIODriver *siop, const uint8_t *buffer, size_t n) {
  syssts_t sts = osalSysGetStatusAndLockX();
  size_t wr = 0U;

#if UM32_SIO_HAS_LPUART
  if (siop->lpuart != NULL) {
    while ((wr < n) && !sio_lld_is_tx_full(siop)) {
      siop->lpuart->IF  = LPUART_IF_TX_IF | LPUART_IF_TC_IF;
      siop->lpuart->TXD = (uint32_t)buffer[wr++];
    }
    if (wr != 0U) {
      siop->tx_pending = true;
      siop->latched &= ~SIO_EV_TXDONE;
      siop->wakeups &= ~SIO_EV_TXDONE;
      siop->delivered &= ~(SIO_EV_TXNOTFULL | SIO_EV_TXDONE);
      set_irqs(siop);
    }
    osalSysRestoreStatusX(sts);
    return wr;
  }
#endif
#if UM32_SIO_HAS_USART
  if (siop->usart != NULL) {
    while ((wr < n) && !sio_lld_is_tx_full(siop)) {
      siop->usart->THR = (uint32_t)buffer[wr++];
    }
    if (wr != 0U) {
      siop->tx_pending = true;
      siop->latched &= ~SIO_EV_TXDONE;
      siop->wakeups &= ~SIO_EV_TXDONE;
      siop->delivered &= ~(SIO_EV_TXNOTFULL | SIO_EV_TXDONE);
      set_irqs(siop);
    }
    osalSysRestoreStatusX(sts);
    return wr;
  }
#endif
#if UM32_SIO_HAS_UART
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
#else
  (void)buffer;
  (void)n;
#endif
  osalSysRestoreStatusX(sts);
  return wr;
}

/**
 * @brief   Returns one frame from the RX FIFO.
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
 */
void sio_lld_put(SIODriver *siop, uint_fast16_t data) {
  uint8_t byte = (uint8_t)data;

  (void)sio_lld_write(siop, &byte, 1U);
}

/**
 * @brief   Control operation on a serial port.
 */
msg_t sio_lld_control(SIODriver *siop, unsigned int operation, void *arg) {

  (void)siop;
  (void)operation;
  (void)arg;

  return HAL_RET_UNKNOWN_CTL;
}

/**
 * @brief   Serves a UART/USART/LPUART interrupt.
 */
void sio_lld_serve_interrupt(SIODriver *siop) {
  sioevents_t events, wakeups;
  bool rx_errors;

  osalSysLockFromISR();

  if (siop->state != SIO_READY) {
#if UM32_SIO_HAS_LPUART
    if (siop->lpuart != NULL) {
      siop->lpuart->CON &= ~(LPUART_CON_RXIE | LPUART_CON_ERRIE |
                             LPUART_CON_TXIE | LPUART_CON_TCIE);
#if defined(__CHIBIOS_RT__)
      chVTResetI(&siop->rxvt);
#endif
    }
#endif
#if UM32_SIO_HAS_USART
    if (siop->usart != NULL) {
      siop->usart->IDR = 0xFFFFFFFFUL;
    }
#endif
#if UM32_SIO_HAS_UART
    if (siop->uart != NULL) {
      siop->uart->IER = 0U;
      (void)siop->uart->USR;
#if defined(__CHIBIOS_RT__)
      chVTResetI(&siop->rxvt);
      chVTResetI(&siop->txvt);
#endif
    }
#endif
    siop->wakeups = 0U;
    osalSysUnlockFromISR();
    return;
  }

#if UM32_SIO_HAS_LPUART
  if (siop->lpuart != NULL) {
    uint32_t sta = sample_status(siop, false);

    wakeups = siop->wakeups;
    siop->wakeups = 0U;
    events = siop->latched;
    if ((sta & LPUART_STA_RXF) != 0U) {
      bool grew = (siop->rxcount == 0U);

      rx_track(siop, grew);
      if (grew) {
        wakeups &= ~SIO_EV_RXIDLE;
      }
      siop->rx_seen = true;
      events = siop->latched | SIO_EV_RXNOTEMPY;
    }
    wakeups |= siop->latched & waited_events(siop);
    if ((sta & LPUART_STA_TXE) != 0U) {
      if ((siop->lpuart->IF & LPUART_IF_TX_IF) != 0U) {
        siop->lpuart->IF = LPUART_IF_TX_IF;
      }
      events |= SIO_EV_TXNOTFULL;
    }
  }
  else
#endif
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
        wakeups &= ~SIO_EV_RXIDLE;
      }
      siop->rx_seen = true;
      events = siop->latched | SIO_EV_RXNOTEMPY;
    }
    wakeups |= siop->latched & waited_events(siop);
    if ((csr & USART_CSR_TXRDY) != 0U) {
      events |= SIO_EV_TXNOTFULL;
    }
  }
  else
#endif
  {
#if UM32_SIO_HAS_UART
    uint32_t iir, lsr;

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
#else
    events = 0U;
    wakeups = 0U;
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
