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
 * @file    UARTv1/hal_uart_lld.c
 * @brief   UM324xF Classic HAL UART1..6 and USART7..8 callback UART code.
 *
 * @addtogroup UART
 * @{
 */

#include "hal.h"

#if (HAL_USE_UART == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   UART1 UART driver identifier.
 */
#if UM32_UART_USE_UART1 || defined(__DOXYGEN__)
UARTDriver UARTD1;
#endif

/**
 * @brief   UART2 UART driver identifier.
 */
#if UM32_UART_USE_UART2 || defined(__DOXYGEN__)
UARTDriver UARTD2;
#endif

/**
 * @brief   UART3 UART driver identifier.
 */
#if UM32_UART_USE_UART3 || defined(__DOXYGEN__)
UARTDriver UARTD3;
#endif

/**
 * @brief   UART4 UART driver identifier.
 */
#if UM32_UART_USE_UART4 || defined(__DOXYGEN__)
UARTDriver UARTD4;
#endif

/**
 * @brief   UART5 UART driver identifier.
 */
#if UM32_UART_USE_UART5 || defined(__DOXYGEN__)
UARTDriver UARTD5;
#endif

/**
 * @brief   UART6 UART driver identifier.
 */
#if UM32_UART_USE_UART6 || defined(__DOXYGEN__)
UARTDriver UARTD6;
#endif

/**
 * @brief   USART7 UART driver identifier.
 */
#if UM32_UART_USE_USART7 || defined(__DOXYGEN__)
UARTDriver UARTD7;
#endif

/**
 * @brief   USART8 UART driver identifier.
 */
#if UM32_UART_USE_USART8 || defined(__DOXYGEN__)
UARTDriver UARTD8;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Places the receiver into the @p UART_RX_IDLE character loop.
 *
 * @param[in] uartp     pointer to the @p UARTDriver object
 */
static void uart_enter_rx_idle_loop(UARTDriver *uartp) {

  uartp->rxptr = NULL;
  uartp->rxcnt = 0U;
}

/**
 * @brief   Determines whether physical TX-end notification is requested.
 */
static inline bool needs_tx2(const UARTDriver *uartp) {

#if UART_USE_WAIT == TRUE
  return (uartp->config->txend2_cb != NULL) || !uartp->early;
#else
  return uartp->config->txend2_cb != NULL;
#endif
}

/**
 * @brief   Processes one received byte according to the current RX state.
 */
static void handle_rx_byte(UARTDriver *uartp, uint8_t b) {

  if (uartp->rxstate == UART_RX_IDLE) {
    uartp->rxbuf = (uint16_t)b;
    _uart_rx_idle_code(uartp);
  }
  else if (uartp->rxcnt > 0U) {
    *uartp->rxptr++ = b;
    uartp->rxcnt--;
    if (uartp->rxcnt == 0U) {
      _uart_rx_complete_isr_code(uartp);
    }
  }
}

#if UM32_UART_HAS_UART || defined(__DOXYGEN__)
#if defined(__CHIBIOS_RT__) || defined(__DOXYGEN__)
/**
 * @brief   Physical TX-complete check callback for DesignWare UART1..6.
 */
static void uart_tx_check(virtual_timer_t *vtp, void *arg) {
  UARTDriver *uartp = arg;

  (void)vtp;
  nvicSetPending(uartp->irq);
}

/**
 * @brief   Receiver idle-timeout check callback for DesignWare UART1..6.
 */
static void uart_rx_idle_check(virtual_timer_t *vtp, void *arg) {
  UARTDriver *uartp = arg;

  (void)vtp;
  chSysLockFromISR();
  if (uartp->state == UART_READY) {
    uartp->rx_idle_pending = true;
    nvicSetPending(uartp->irq);
  }
  chSysUnlockFromISR();
}
#endif

/**
 * @brief   Maps DesignWare LSR error flags to @p uartflags_t.
 */
static uartflags_t translate_uart_errors(uint32_t lsr) {
  uartflags_t sts = UART_NO_ERROR;

  if ((lsr & UART_LSR_OE) != 0U) {
    sts |= UART_OVERRUN_ERROR;
  }
  if ((lsr & UART_LSR_PE) != 0U) {
    sts |= UART_PARITY_ERROR;
  }
  if ((lsr & UART_LSR_FE) != 0U) {
    sts |= UART_FRAMING_ERROR;
  }
  if ((lsr & UART_LSR_BI) != 0U) {
    sts |= UART_BREAK_DETECTED;
  }
  return sts;
}

/**
 * @brief   Initializes a DesignWare UARTDriver instance.
 */
static void init_uart_drv(UARTDriver *uartp,
                          UART_TypeDef *uart,
                          volatile uint32_t *ckenr,
                          volatile uint32_t *rstr,
                          uint32_t ckmask,
                          uint32_t clock,
                          uint32_t irq,
                          uint32_t prio) {

  uartObjectInit(uartp);
  uartp->uart      = uart;
  uartp->usart     = NULL;
  uartp->ckenr     = ckenr;
  uartp->rstr      = rstr;
  uartp->ckmask    = ckmask;
  uartp->clock     = clock;
  uartp->irq       = irq;
  uartp->prio      = prio;
  uartp->txptr     = NULL;
  uartp->txcnt     = 0U;
  uartp->rxptr     = NULL;
  uartp->rxcnt     = 0U;
  uartp->rxbuf     = 0U;
  uartp->rxmask    = 0xFFU;
  uartp->tx2_armed = false;
#if defined(__CHIBIOS_RT__)
  chVTObjectInit(&uartp->txvt);
  chVTObjectInit(&uartp->rxvt);
  uartp->idle_delay      = (sysinterval_t)1U;
  uartp->rx_idle_pending = false;
#endif
}
#endif /* UM32_UART_HAS_UART */

#if UM32_UART_HAS_USART || defined(__DOXYGEN__)
/**
 * @brief   Maps USART7/USART8 CSR error flags to @p uartflags_t.
 */
static uartflags_t translate_usart_errors(uint32_t csr) {
  uartflags_t sts = UART_NO_ERROR;

  if ((csr & USART_CSR_OVRE) != 0U) {
    sts |= UART_OVERRUN_ERROR;
  }
  if ((csr & USART_CSR_PARE) != 0U) {
    sts |= UART_PARITY_ERROR;
  }
  if ((csr & USART_CSR_FRAME) != 0U) {
    sts |= UART_FRAMING_ERROR;
  }
  if ((csr & USART_CSR_RXBRK) != 0U) {
    sts |= UART_BREAK_DETECTED;
  }
  return sts;
}

/**
 * @brief   Initializes a USART7/USART8 UARTDriver instance.
 */
static void init_usart_drv(UARTDriver *uartp,
                           USART_TypeDef *usart,
                           volatile uint32_t *ckenr,
                           volatile uint32_t *rstr,
                           uint32_t ckmask,
                           uint32_t clock,
                           uint32_t irq,
                           uint32_t prio) {

  uartObjectInit(uartp);
  uartp->uart      = NULL;
  uartp->usart     = usart;
  uartp->ckenr     = ckenr;
  uartp->rstr      = rstr;
  uartp->ckmask    = ckmask;
  uartp->clock     = clock;
  uartp->irq       = irq;
  uartp->prio      = prio;
  uartp->txptr     = NULL;
  uartp->txcnt     = 0U;
  uartp->rxptr     = NULL;
  uartp->rxcnt     = 0U;
  uartp->rxbuf     = 0U;
  uartp->rxmask    = 0xFFU;
  uartp->tx2_armed = false;
#if UM32_UART_HAS_UART && defined(__CHIBIOS_RT__)
  chVTObjectInit(&uartp->txvt);
  chVTObjectInit(&uartp->rxvt);
  uartp->idle_delay      = (sysinterval_t)1U;
  uartp->rx_idle_pending = false;
#endif
}
#endif /* UM32_UART_HAS_USART */

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if UM32_UART_USE_UART1 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_UART1_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  uart_lld_serve_interrupt(&UARTD1);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_UART_USE_UART2 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_UART2_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  uart_lld_serve_interrupt(&UARTD2);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_UART_USE_UART3 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_UART3_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  uart_lld_serve_interrupt(&UARTD3);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_UART_USE_UART4 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_UART4_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  uart_lld_serve_interrupt(&UARTD4);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_UART_USE_UART5 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_UART5_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  uart_lld_serve_interrupt(&UARTD5);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_UART_USE_UART6 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_UART6_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  uart_lld_serve_interrupt(&UARTD6);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_UART_USE_USART7 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_USART7_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  uart_lld_serve_interrupt(&UARTD7);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_UART_USE_USART8 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_USART8_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  uart_lld_serve_interrupt(&UARTD8);
  OSAL_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level UART driver initialization.
 *
 * @notapi
 */
void uart_lld_init(void) {

#if UM32_UART_USE_UART1
  init_uart_drv(&UARTD1, UART1, &RCM->APB2CKENR, &RCM->APB2RSTR,
                RCM_APB2CKENR_UART1EN, UM32_PCLK2,
                UM32_UART1_NUMBER, UM32_UART_UART1_IRQ_PRIORITY);
#endif
#if UM32_UART_USE_UART2
  init_uart_drv(&UARTD2, UART2, &RCM->APB0CKENR, &RCM->APB0RSTR,
                RCM_APB0CKENR_UART2EN, UM32_PCLK0,
                UM32_UART2_NUMBER, UM32_UART_UART2_IRQ_PRIORITY);
#endif
#if UM32_UART_USE_UART3
  init_uart_drv(&UARTD3, UART3, &RCM->APB1CKENR, &RCM->APB1RSTR,
                RCM_APB1CKENR_UART3EN, UM32_PCLK1,
                UM32_UART3_NUMBER, UM32_UART_UART3_IRQ_PRIORITY);
#endif
#if UM32_UART_USE_UART4
  init_uart_drv(&UARTD4, UART4, &RCM->APB1CKENR, &RCM->APB1RSTR,
                RCM_APB1CKENR_UART4EN, UM32_PCLK1,
                UM32_UART4_NUMBER, UM32_UART_UART4_IRQ_PRIORITY);
#endif
#if UM32_UART_USE_UART5
  init_uart_drv(&UARTD5, UART5, &RCM->APB1CKENR, &RCM->APB1RSTR,
                RCM_APB1CKENR_UART5EN, UM32_PCLK1,
                UM32_UART5_NUMBER, UM32_UART_UART5_IRQ_PRIORITY);
#endif
#if UM32_UART_USE_UART6
  init_uart_drv(&UARTD6, UART6, &RCM->APB1CKENR, &RCM->APB1RSTR,
                RCM_APB1CKENR_UART6EN, UM32_PCLK1,
                UM32_UART6_NUMBER, UM32_UART_UART6_IRQ_PRIORITY);
#endif
#if UM32_UART_USE_USART7
  init_usart_drv(&UARTD7, USART7, &RCM->APB0CKENR, &RCM->APB0RSTR,
                 RCM_APB0CKENR_USART7EN, UM32_PCLK0,
                 UM32_USART7_NUMBER, UM32_UART_USART7_IRQ_PRIORITY);
#endif
#if UM32_UART_USE_USART8
  init_usart_drv(&UARTD8, USART8, &RCM->APB2CKENR, &RCM->APB2RSTR,
                 RCM_APB2CKENR_USART8EN, UM32_PCLK2,
                 UM32_USART8_NUMBER, UM32_UART_USART8_IRQ_PRIORITY);
#endif
}

/**
 * @brief   Configures and activates the UART peripheral.
 *
 * @param[in] uartp     pointer to the @p UARTDriver object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t uart_lld_start(UARTDriver *uartp) {
  uint32_t lcr, mcr;
  uint8_t rxmask;

  um32_uart_cr_to_lcr(uartp->config->cr1, uartp->config->cr2,
                      uartp->config->cr3, &lcr, &mcr, &rxmask);

#if UM32_UART_HAS_USART
  if (uartp->usart != NULL) {
    uint32_t mr, brgr, ier;

    *uartp->ckenr |= uartp->ckmask;
    if (!um32_usart_calc_config(uartp->usart, uartp->clock,
                                uartp->config->speed, lcr, mcr,
                                &mr, &brgr)) {
      if (uartp->state == UART_READY) {
        uart_lld_stop(uartp);
      }
      else {
        *uartp->ckenr &= ~uartp->ckmask;
      }
      return HAL_RET_CONFIG_ERROR;
    }

    nvicDisableVector(uartp->irq);
    *uartp->rstr |= uartp->ckmask;
    *uartp->rstr &= ~uartp->ckmask;
    nvicClearPending(uartp->irq);
    um32_usart_setup_hw(uartp->usart, mr, brgr, mcr);

    uartp->rxmask    = rxmask;
    uartp->txptr     = NULL;
    uartp->txcnt     = 0U;
    uartp->tx2_armed = false;
    uartp->rxbuf     = 0U;
    uartp->rxstate   = UART_RX_IDLE;
    uartp->txstate   = UART_TX_IDLE;
    uart_enter_rx_idle_loop(uartp);

    ier = USART_IER_RXRDY | USART_IER_OVRE |
          USART_IER_PARE  | USART_IER_FRAME | USART_IER_RXBRK;
    if (((uartp->config->cr1 & USART_CR1_IDLEIE) != 0U) ||
        (uartp->config->timeout_cb != NULL)) {
      ier |= USART_IER_TIMEOUT;
    }
    uartp->usart->IER = ier;
    nvicEnableVector(uartp->irq, uartp->prio);
    return HAL_RET_SUCCESS;
  }
#endif

#if UM32_UART_HAS_UART
  {
    uint32_t intdiv, frac;
#if defined(__CHIBIOS_RT__)
    uint32_t ticks;
#endif

    if (!um32_uart_calc_divisor(uartp->clock, uartp->config->speed,
                                lcr, mcr, &intdiv, &frac)) {
      if (uartp->state == UART_READY) {
        uart_lld_stop(uartp);
      }
      return HAL_RET_CONFIG_ERROR;
    }
#if defined(__CHIBIOS_RT__)
    if (!um32_uart_calc_idle_ticks((uint32_t)OSAL_ST_FREQUENCY,
                                   (uint32_t)TIME_MAX_INTERVAL,
                                   uartp->config->speed, &ticks)) {
      if (uartp->state == UART_READY) {
        uart_lld_stop(uartp);
      }
      return HAL_RET_CONFIG_ERROR;
    }
#endif

    nvicDisableVector(uartp->irq);
#if defined(__CHIBIOS_RT__)
    chVTResetI(&uartp->txvt);
    chVTResetI(&uartp->rxvt);
    uartp->idle_delay      = (sysinterval_t)ticks;
    uartp->rx_idle_pending = false;
#endif
    *uartp->ckenr |= uartp->ckmask;
    *uartp->rstr  |= uartp->ckmask;
    *uartp->rstr  &= ~uartp->ckmask;
    nvicClearPending(uartp->irq);
    um32_uart_setup_hw(uartp->uart, intdiv, frac, lcr, mcr);

    uartp->rxmask    = rxmask;
    uartp->txptr     = NULL;
    uartp->txcnt     = 0U;
    uartp->tx2_armed = false;
    uartp->rxbuf     = 0U;
    uartp->rxstate   = UART_RX_IDLE;
    uartp->txstate   = UART_TX_IDLE;
    uart_enter_rx_idle_loop(uartp);

    uartp->uart->IER = UART_IER_ERBFI | UART_IER_ELSI;
    nvicEnableVector(uartp->irq, uartp->prio);
    return HAL_RET_SUCCESS;
  }
#else
  return HAL_RET_CONFIG_ERROR;
#endif
}

/**
 * @brief   Deactivates the UART peripheral.
 *
 * @param[in] uartp     pointer to the @p UARTDriver object
 *
 * @notapi
 */
void uart_lld_stop(UARTDriver *uartp) {

  if (uartp->state != UART_READY) {
    return;
  }

  nvicDisableVector(uartp->irq);
  uartp->txptr     = NULL;
  uartp->txcnt     = 0U;
  uartp->rxptr     = NULL;
  uartp->rxcnt     = 0U;
  uartp->tx2_armed = false;

#if UM32_UART_HAS_USART
  if (uartp->usart != NULL) {
    uartp->usart->IDR = 0xFFFFFFFFUL;
    *uartp->rstr  |= uartp->ckmask;
    *uartp->rstr  &= ~uartp->ckmask;
    *uartp->ckenr &= ~uartp->ckmask;
    nvicClearPending(uartp->irq);
    return;
  }
#endif
#if UM32_UART_HAS_UART
#if defined(__CHIBIOS_RT__)
  chVTResetI(&uartp->txvt);
  chVTResetI(&uartp->rxvt);
  uartp->rx_idle_pending = false;
#endif
  uartp->uart->IER = 0U;
  uartp->uart->MCR = 0U;
  *uartp->rstr  |= uartp->ckmask;
  *uartp->rstr  &= ~uartp->ckmask;
  *uartp->ckenr &= ~uartp->ckmask;
  nvicClearPending(uartp->irq);
#endif
}

/**
 * @brief   Starts a transmission on the UART peripheral.
 *
 * @param[in] uartp     pointer to the @p UARTDriver object
 * @param[in] n         number of data frames to send
 * @param[in] txbuf     pointer to the transmit buffer
 *
 * @notapi
 */
void uart_lld_start_send(UARTDriver *uartp, size_t n, const void *txbuf) {

  uartp->txptr     = (const uint8_t *)txbuf;
  uartp->txcnt     = n;
  uartp->tx2_armed = needs_tx2(uartp);

#if UM32_UART_HAS_USART
  if (uartp->usart != NULL) {
    uartp->usart->IDR = USART_IDR_TXEMPTY;
    uartp->usart->IER = USART_IER_TXRDY;
    return;
  }
#endif
#if UM32_UART_HAS_UART
#if defined(__CHIBIOS_RT__)
  chVTResetI(&uartp->txvt);
#endif
  uartp->uart->IER |= UART_IER_ETBEI;
  if ((uartp->uart->USR & UART_USR_TFNF) != 0U) {
    nvicSetPending(uartp->irq);
  }
#endif
}

/**
 * @brief   Stops any ongoing transmission.
 *
 * @param[in] uartp     pointer to the @p UARTDriver object
 * @return              The number of data frames not transmitted.
 *
 * @notapi
 */
size_t uart_lld_stop_send(UARTDriver *uartp) {
  size_t rem = uartp->txcnt;

  uartp->txptr     = NULL;
  uartp->txcnt     = 0U;
  uartp->tx2_armed = false;

#if UM32_UART_HAS_USART
  if (uartp->usart != NULL) {
    uartp->usart->IDR = USART_IDR_TXRDY | USART_IDR_TXEMPTY;
    return rem;
  }
#endif
#if UM32_UART_HAS_UART
#if defined(__CHIBIOS_RT__)
  chVTResetI(&uartp->txvt);
#endif
  uartp->uart->IER &= ~UART_IER_ETBEI;
#endif
  return rem;
}

/**
 * @brief   Starts a receive operation on the UART peripheral.
 *
 * @param[in] uartp     pointer to the @p UARTDriver object
 * @param[in] n         number of data frames to receive
 * @param[out] rxbuf    pointer to the receive buffer
 *
 * @notapi
 */
void uart_lld_start_receive(UARTDriver *uartp, size_t n, void *rxbuf) {

  uartp->rxptr = (uint8_t *)rxbuf;
  uartp->rxcnt = n;

#if UM32_UART_HAS_USART
  if (uartp->usart != NULL) {
    if ((uartp->usart->CSR & USART_CSR_RXRDY) != 0U) {
      nvicSetPending(uartp->irq);
    }
    return;
  }
#endif
#if UM32_UART_HAS_UART
  if ((uartp->uart->USR & UART_USR_RFNE) != 0U) {
    nvicSetPending(uartp->irq);
  }
#endif
}

/**
 * @brief   Stops any ongoing receive operation.
 *
 * @param[in] uartp     pointer to the @p UARTDriver object
 * @return              The number of data frames not received.
 *
 * @notapi
 */
size_t uart_lld_stop_receive(UARTDriver *uartp) {
  size_t rem = uartp->rxcnt;

  uart_enter_rx_idle_loop(uartp);
  return rem;
}

/**
 * @brief   UART/USART common interrupt service routine.
 *
 * @param[in] uartp     pointer to the @p UARTDriver object
 *
 * @notapi
 */
void uart_lld_serve_interrupt(UARTDriver *uartp) {

  if (uartp->state != UART_READY) {
#if UM32_UART_HAS_USART
    if (uartp->usart != NULL) {
      uartp->usart->IDR = 0xFFFFFFFFUL;
      return;
    }
#endif
#if UM32_UART_HAS_UART
    uartp->uart->IER = 0U;
    (void)uartp->uart->USR;
#endif
    return;
  }

#if UM32_UART_HAS_USART
  if (uartp->usart != NULL) {
    USART_TypeDef *u = uartp->usart;
    uint32_t csr = u->CSR;

    while ((csr & (USART_CSR_RXRDY | UM32_USART_CSR_ERR_MASK)) != 0U) {
      if ((csr & UM32_USART_CSR_ERR_MASK) != 0U) {
        uartflags_t err = translate_usart_errors(csr);

        u->CR = USART_CR_RSTSTA;
        _uart_rx_error_isr_code(uartp, err);
      }
      if ((csr & USART_CSR_RXRDY) != 0U) {
        uint8_t b = (uint8_t)(u->RHR & uartp->rxmask);

        handle_rx_byte(uartp, b);
      }
      csr = u->CSR;
    }

    if (((u->IMR & USART_IMR_TIMEOUT) != 0U) &&
        ((csr & USART_CSR_TIMEOUT) != 0U)) {
      u->CR = USART_CR_STTTO;
      _uart_timeout_isr_code(uartp);
    }

    if ((uartp->txstate == UART_TX_ACTIVE) && (uartp->txcnt > 0U) &&
        ((u->CSR & USART_CSR_TXRDY) != 0U)) {
      u->THR = (uint32_t)(*uartp->txptr++);
      uartp->txcnt--;
      if (uartp->txcnt == 0U) {
        u->IDR = USART_IDR_TXRDY;
        if (uartp->tx2_armed) {
          u->IER = USART_IER_TXEMPTY;
        }
        _uart_tx1_isr_code(uartp);
      }
    }

    if (uartp->tx2_armed && (uartp->txstate == UART_TX_IDLE) &&
        ((u->IMR & USART_IMR_TXEMPTY) != 0U) &&
        ((u->CSR & USART_CSR_TXEMPTY) != 0U)) {
      u->IDR = USART_IDR_TXEMPTY;
      uartp->tx2_armed = false;
      _uart_tx2_isr_code(uartp);
    }
    return;
  }
#endif

#if UM32_UART_HAS_UART
  {
    UART_TypeDef *u = uartp->uart;
    uint32_t iir, iid, lsr;
    bool got_rx = false;
    bool want_idle = (((uartp->config->cr1 & USART_CR1_IDLEIE) != 0U) ||
                      (uartp->config->timeout_cb != NULL));

    iir = u->IIR;
    iid = iir & UART_IIR_IID;
    if (iid == UM32_UART_IIR_IID_BUSY) {
      (void)u->USR;
    }

    lsr = u->LSR;
    while (((lsr & (UART_LSR_DR | UART_LSR_OE | UART_LSR_PE |
                    UART_LSR_FE | UART_LSR_BI)) != 0U) ||
           ((u->USR & UART_USR_RFNE) != 0U)) {
      if ((lsr & (UART_LSR_OE | UART_LSR_PE |
                  UART_LSR_FE | UART_LSR_BI)) != 0U) {
        _uart_rx_error_isr_code(uartp, translate_uart_errors(lsr));
      }
      if (((lsr & UART_LSR_DR) != 0U) || ((u->USR & UART_USR_RFNE) != 0U)) {
        uint8_t b = (uint8_t)(u->RBR & uartp->rxmask);

        handle_rx_byte(uartp, b);
        got_rx = true;
      }
      lsr = u->LSR;
    }

    if (iid == UM32_UART_IIR_IID_CTI) {
#if defined(__CHIBIOS_RT__)
      osalSysLockFromISR();
      chVTResetI(&uartp->rxvt);
      uartp->rx_idle_pending = false;
      osalSysUnlockFromISR();
#endif
      if (want_idle) {
        _uart_timeout_isr_code(uartp);
      }
    }
#if defined(__CHIBIOS_RT__)
    else if (got_rx && want_idle) {
      osalSysLockFromISR();
      uartp->rx_idle_pending = false;
      chVTSetI(&uartp->rxvt, uartp->idle_delay, uart_rx_idle_check, uartp);
      osalSysUnlockFromISR();
    }
    else if (uartp->rx_idle_pending) {
      osalSysLockFromISR();
      uartp->rx_idle_pending = false;
      osalSysUnlockFromISR();
      if (want_idle) {
        _uart_timeout_isr_code(uartp);
      }
    }
#else
    (void)got_rx;
#endif

    if ((uartp->txstate == UART_TX_ACTIVE) && (uartp->txcnt > 0U) &&
        ((u->USR & UART_USR_TFNF) != 0U)) {
      while ((uartp->txcnt > 0U) && ((u->USR & UART_USR_TFNF) != 0U)) {
        u->THR = (uint32_t)(*uartp->txptr++);
        uartp->txcnt--;
      }
      if (uartp->txcnt == 0U) {
        if (!uartp->tx2_armed) {
          u->IER &= ~UART_IER_ETBEI;
        }
        _uart_tx1_isr_code(uartp);
      }
    }

    if (uartp->tx2_armed && (uartp->txstate == UART_TX_IDLE)) {
      uint32_t cur_lsr = u->LSR;

      if ((cur_lsr & UART_LSR_TEMT) != 0U) {
        u->IER &= ~UART_IER_ETBEI;
        uartp->tx2_armed = false;
        _uart_tx2_isr_code(uartp);
      }
      else if ((cur_lsr & UART_LSR_THRE) != 0U) {
        u->IER &= ~UART_IER_ETBEI;
#if defined(__CHIBIOS_RT__)
        osalSysLockFromISR();
        if (!chVTIsArmedI(&uartp->txvt)) {
          chVTSetI(&uartp->txvt, 1U, uart_tx_check, uartp);
        }
        osalSysUnlockFromISR();
#endif
      }
    }
  }
#endif
}

#endif /* HAL_USE_UART == TRUE */

/** @} */
