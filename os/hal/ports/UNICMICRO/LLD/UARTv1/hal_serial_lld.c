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
 * @file    UARTv1/hal_serial_lld.c
 * @brief   UM324xF Classic HAL UART1..6, USART7..8 and LPUART1 SERIAL code.
 *
 * @addtogroup SERIAL
 * @{
 */

#include "hal.h"

#if (HAL_USE_SERIAL == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   UART1 serial driver identifier.
 */
#if UM32_SERIAL_USE_UART1 || defined(__DOXYGEN__)
SerialDriver SD1;
#endif

/**
 * @brief   UART2 serial driver identifier.
 */
#if UM32_SERIAL_USE_UART2 || defined(__DOXYGEN__)
SerialDriver SD2;
#endif

/**
 * @brief   UART3 serial driver identifier.
 */
#if UM32_SERIAL_USE_UART3 || defined(__DOXYGEN__)
SerialDriver SD3;
#endif

/**
 * @brief   UART4 serial driver identifier.
 */
#if UM32_SERIAL_USE_UART4 || defined(__DOXYGEN__)
SerialDriver SD4;
#endif

/**
 * @brief   UART5 serial driver identifier.
 */
#if UM32_SERIAL_USE_UART5 || defined(__DOXYGEN__)
SerialDriver SD5;
#endif

/**
 * @brief   UART6 serial driver identifier.
 */
#if UM32_SERIAL_USE_UART6 || defined(__DOXYGEN__)
SerialDriver SD6;
#endif

/**
 * @brief   USART7 serial driver identifier.
 */
#if UM32_SERIAL_USE_USART7 || defined(__DOXYGEN__)
SerialDriver SD7;
#endif

/**
 * @brief   USART8 serial driver identifier.
 */
#if UM32_SERIAL_USE_USART8 || defined(__DOXYGEN__)
SerialDriver SD8;
#endif

/**
 * @brief   LPUART1 serial driver identifier.
 */
#if UM32_SERIAL_USE_LPUART1 || defined(__DOXYGEN__)
SerialDriver SD9;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Driver default configuration.
 */
static const SerialConfig default_config = {
  SERIAL_DEFAULT_BITRATE,
  0U,
  USART_CR2_STOP1_BITS,
  0U,
  NULL,
  NULL
};

#if UM32_SERIAL_HAS_LPUART || defined(__DOXYGEN__)
/**
 * @brief   LPUART1 default configuration (9600-8-N-1).
 */
static const SerialConfig default_lpuart_config = {
  UM32_LPUART_DEFAULT_BITRATE,
  0U,
  USART_CR2_STOP1_BITS,
  0U,
  NULL,
  NULL
};
#endif

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Arms transmit interrupts when data enters the output queue.
 *
 * @param[in] sdp       pointer to the @p SerialDriver object
 */
static void notify_tx(SerialDriver *sdp) {

  if (sdp->state != SD_READY) {
    return;
  }

  sdp->tx_pending = true;
#if UM32_SERIAL_HAS_LPUART
  if (sdp->lpuart != NULL) {
    sdp->lpuart->CON |= LPUART_CON_TXIE | LPUART_CON_TCIE;
    if (((sdp->lpuart->STA & LPUART_STA_TXE) != 0U) &&
        ((sdp->lpuart->IF & LPUART_IF_TX_IF) == 0U)) {
      nvicSetPending(sdp->irq);
    }
    return;
  }
#endif
#if UM32_SERIAL_HAS_USART
  if (sdp->usart != NULL) {
    sdp->usart->IER = USART_IER_TXRDY | USART_IER_TXEMPTY;
    return;
  }
#endif
#if UM32_SERIAL_HAS_UART
  sdp->uart->IER |= UART_IER_ETBEI;
#endif
}

#if UM32_SERIAL_USE_UART1 || defined(__DOXYGEN__)
static void notify1(io_queue_t *qp) {

  (void)qp;
  notify_tx(&SD1);
}
#endif

#if UM32_SERIAL_USE_UART2 || defined(__DOXYGEN__)
static void notify2(io_queue_t *qp) {

  (void)qp;
  notify_tx(&SD2);
}
#endif

#if UM32_SERIAL_USE_UART3 || defined(__DOXYGEN__)
static void notify3(io_queue_t *qp) {

  (void)qp;
  notify_tx(&SD3);
}
#endif

#if UM32_SERIAL_USE_UART4 || defined(__DOXYGEN__)
static void notify4(io_queue_t *qp) {

  (void)qp;
  notify_tx(&SD4);
}
#endif

#if UM32_SERIAL_USE_UART5 || defined(__DOXYGEN__)
static void notify5(io_queue_t *qp) {

  (void)qp;
  notify_tx(&SD5);
}
#endif

#if UM32_SERIAL_USE_UART6 || defined(__DOXYGEN__)
static void notify6(io_queue_t *qp) {

  (void)qp;
  notify_tx(&SD6);
}
#endif

#if UM32_SERIAL_USE_USART7 || defined(__DOXYGEN__)
static void notify7(io_queue_t *qp) {

  (void)qp;
  notify_tx(&SD7);
}
#endif

#if UM32_SERIAL_USE_USART8 || defined(__DOXYGEN__)
static void notify8(io_queue_t *qp) {

  (void)qp;
  notify_tx(&SD8);
}
#endif

#if UM32_SERIAL_USE_LPUART1 || defined(__DOXYGEN__)
static void notify9(io_queue_t *qp) {

  (void)qp;
  notify_tx(&SD9);
}
#endif

#if ((UM32_SERIAL_HAS_UART || UM32_SERIAL_HAS_LPUART) &&                    \
     defined(__CHIBIOS_RT__)) || defined(__DOXYGEN__)
/**
 * @brief   Receiver idle-timeout check callback for UART1..6 and LPUART1.
 */
static void serial_rx_idle_check(virtual_timer_t *vtp, void *arg) {
  SerialDriver *sdp = arg;

  (void)vtp;
  chSysLockFromISR();
  if (sdp->state == SD_READY) {
    sdp->rx_idle_pending = true;
    nvicSetPending(sdp->irq);
  }
  chSysUnlockFromISR();
}
#endif

#if UM32_SERIAL_HAS_UART || defined(__DOXYGEN__)
#if defined(__CHIBIOS_RT__) || defined(__DOXYGEN__)
/**
 * @brief   Physical TX-complete check callback for DesignWare UART1..6.
 */
static void serial_tx_check(virtual_timer_t *vtp, void *arg) {
  SerialDriver *sdp = arg;

  (void)vtp;
  nvicSetPending(sdp->irq);
}
#endif

/**
 * @brief   Maps DesignWare LSR error flags to SerialDriver channel flags.
 */
static void report_uart_errors_i(SerialDriver *sdp, uint32_t lsr) {
  eventflags_t sts = 0U;

  if ((lsr & UART_LSR_OE) != 0U) {
    sts |= SD_OVERRUN_ERROR;
  }
  if ((lsr & UART_LSR_PE) != 0U) {
    sts |= SD_PARITY_ERROR;
  }
  if ((lsr & UART_LSR_FE) != 0U) {
    sts |= SD_FRAMING_ERROR;
  }
  if ((lsr & UART_LSR_BI) != 0U) {
    sts |= SD_BREAK_DETECTED;
  }
  if (sts != 0U) {
    chnAddFlagsI(sdp, sts);
  }
}

/**
 * @brief   Initializes a DesignWare UART SerialDriver instance.
 */
static void init_uart_sd(SerialDriver *sdp,
                         qnotify_t onotify,
                         UART_TypeDef *uart,
                         volatile uint32_t *ckenr,
                         volatile uint32_t *rstr,
                         uint32_t ckmask,
                         uint32_t clock,
                         uint32_t irq,
                         uint32_t prio) {

  sdObjectInit(sdp, NULL, onotify);
  sdp->uart       = uart;
  sdp->usart      = NULL;
  sdp->lpuart     = NULL;
  sdp->ckenr      = ckenr;
  sdp->rstr       = rstr;
  sdp->ckmask     = ckmask;
  sdp->clock      = clock;
  sdp->irq        = irq;
  sdp->prio       = prio;
  sdp->irq_cb     = NULL;
  sdp->ctx        = NULL;
  sdp->rxmask     = 0xFFU;
  sdp->tx_pending = false;
#if defined(__CHIBIOS_RT__)
  chVTObjectInit(&sdp->txvt);
  chVTObjectInit(&sdp->rxvt);
  sdp->idle_delay      = (sysinterval_t)1U;
  sdp->rx_idle_pending = false;
#endif
}
#endif /* UM32_SERIAL_HAS_UART */

#if UM32_SERIAL_HAS_USART || defined(__DOXYGEN__)
/**
 * @brief   Maps USART7/USART8 CSR error flags to SerialDriver channel flags.
 */
static void report_usart_errors_i(SerialDriver *sdp, uint32_t csr) {
  eventflags_t sts = 0U;

  if ((csr & USART_CSR_OVRE) != 0U) {
    sts |= SD_OVERRUN_ERROR;
  }
  if ((csr & USART_CSR_PARE) != 0U) {
    sts |= SD_PARITY_ERROR;
  }
  if ((csr & USART_CSR_FRAME) != 0U) {
    sts |= SD_FRAMING_ERROR;
  }
  if ((csr & USART_CSR_RXBRK) != 0U) {
    sts |= SD_BREAK_DETECTED;
  }
  if (sts != 0U) {
    chnAddFlagsI(sdp, sts);
  }
}

/**
 * @brief   Initializes a USART7/USART8 SerialDriver instance.
 */
static void init_usart_sd(SerialDriver *sdp,
                          qnotify_t onotify,
                          USART_TypeDef *usart,
                          volatile uint32_t *ckenr,
                          volatile uint32_t *rstr,
                          uint32_t ckmask,
                          uint32_t clock,
                          uint32_t irq,
                          uint32_t prio) {

  sdObjectInit(sdp, NULL, onotify);
  sdp->uart       = NULL;
  sdp->usart      = usart;
  sdp->lpuart     = NULL;
  sdp->ckenr      = ckenr;
  sdp->rstr       = rstr;
  sdp->ckmask     = ckmask;
  sdp->clock      = clock;
  sdp->irq        = irq;
  sdp->prio       = prio;
  sdp->irq_cb     = NULL;
  sdp->ctx        = NULL;
  sdp->rxmask     = 0xFFU;
  sdp->tx_pending = false;
#if (UM32_SERIAL_HAS_UART || UM32_SERIAL_HAS_LPUART) && defined(__CHIBIOS_RT__)
  chVTObjectInit(&sdp->txvt);
  chVTObjectInit(&sdp->rxvt);
  sdp->idle_delay      = (sysinterval_t)1U;
  sdp->rx_idle_pending = false;
#endif
}
#endif /* UM32_SERIAL_HAS_USART */

#if UM32_SERIAL_HAS_LPUART || defined(__DOXYGEN__)
/**
 * @brief   Maps LPUART1 STA error flags to SerialDriver channel flags.
 */
static void report_lpuart_errors_i(SerialDriver *sdp, uint32_t sta) {
  eventflags_t sts = 0U;

  if ((sta & LPUART_STA_RXOV) != 0U) {
    sts |= SD_OVERRUN_ERROR;
  }
  if ((sta & LPUART_STA_PERR) != 0U) {
    sts |= SD_PARITY_ERROR;
  }
  if ((sta & LPUART_STA_FERR) != 0U) {
    sts |= SD_FRAMING_ERROR;
  }
  if (sts != 0U) {
    chnAddFlagsI(sdp, sts);
  }
}

/**
 * @brief   Initializes the LPUART1 SerialDriver instance.
 */
static void init_lpuart_sd(SerialDriver *sdp,
                           qnotify_t onotify,
                           LPUART_TypeDef *lpuart,
                           uint32_t irq,
                           uint32_t prio) {

  sdObjectInit(sdp, NULL, onotify);
  sdp->uart       = NULL;
  sdp->usart      = NULL;
  sdp->lpuart     = lpuart;
  sdp->ckenr      = NULL;
  sdp->rstr       = NULL;
  sdp->ckmask     = 0U;
  sdp->clock      = 0U;
  sdp->irq        = irq;
  sdp->prio       = prio;
  sdp->irq_cb     = NULL;
  sdp->ctx        = NULL;
  sdp->rxmask     = 0xFFU;
  sdp->tx_pending = false;
#if defined(__CHIBIOS_RT__)
  chVTObjectInit(&sdp->txvt);
  chVTObjectInit(&sdp->rxvt);
  sdp->idle_delay      = (sysinterval_t)1U;
  sdp->rx_idle_pending = false;
#endif
}
#endif /* UM32_SERIAL_HAS_LPUART */

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if UM32_SERIAL_USE_UART1 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_UART1_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sd_lld_serve_interrupt(&SD1);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SERIAL_USE_UART2 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_UART2_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sd_lld_serve_interrupt(&SD2);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SERIAL_USE_UART3 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_UART3_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sd_lld_serve_interrupt(&SD3);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SERIAL_USE_UART4 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_UART4_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sd_lld_serve_interrupt(&SD4);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SERIAL_USE_UART5 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_UART5_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sd_lld_serve_interrupt(&SD5);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SERIAL_USE_UART6 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_UART6_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sd_lld_serve_interrupt(&SD6);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SERIAL_USE_USART7 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_USART7_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sd_lld_serve_interrupt(&SD7);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SERIAL_USE_USART8 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_USART8_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sd_lld_serve_interrupt(&SD8);
  OSAL_IRQ_EPILOGUE();
}
#endif

#if UM32_SERIAL_USE_LPUART1 || defined(__DOXYGEN__)
OSAL_IRQ_HANDLER(UM32_LPUART_HANDLER) {

  OSAL_IRQ_PROLOGUE();
  sd_lld_serve_interrupt(&SD9);
  OSAL_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level serial driver initialization.
 *
 * @notapi
 */
void sd_lld_init(void) {

#if UM32_SERIAL_USE_UART1
  init_uart_sd(&SD1, notify1, UART1, &RCM->APB2CKENR, &RCM->APB2RSTR,
               RCM_APB2CKENR_UART1EN, UM32_PCLK2,
               UM32_UART1_NUMBER, UM32_SERIAL_UART1_PRIORITY);
#endif
#if UM32_SERIAL_USE_UART2
  init_uart_sd(&SD2, notify2, UART2, &RCM->APB0CKENR, &RCM->APB0RSTR,
               RCM_APB0CKENR_UART2EN, UM32_PCLK0,
               UM32_UART2_NUMBER, UM32_SERIAL_UART2_PRIORITY);
#endif
#if UM32_SERIAL_USE_UART3
  init_uart_sd(&SD3, notify3, UART3, &RCM->APB1CKENR, &RCM->APB1RSTR,
               RCM_APB1CKENR_UART3EN, UM32_PCLK1,
               UM32_UART3_NUMBER, UM32_SERIAL_UART3_PRIORITY);
#endif
#if UM32_SERIAL_USE_UART4
  init_uart_sd(&SD4, notify4, UART4, &RCM->APB1CKENR, &RCM->APB1RSTR,
               RCM_APB1CKENR_UART4EN, UM32_PCLK1,
               UM32_UART4_NUMBER, UM32_SERIAL_UART4_PRIORITY);
#endif
#if UM32_SERIAL_USE_UART5
  init_uart_sd(&SD5, notify5, UART5, &RCM->APB1CKENR, &RCM->APB1RSTR,
               RCM_APB1CKENR_UART5EN, UM32_PCLK1,
               UM32_UART5_NUMBER, UM32_SERIAL_UART5_PRIORITY);
#endif
#if UM32_SERIAL_USE_UART6
  init_uart_sd(&SD6, notify6, UART6, &RCM->APB1CKENR, &RCM->APB1RSTR,
               RCM_APB1CKENR_UART6EN, UM32_PCLK1,
               UM32_UART6_NUMBER, UM32_SERIAL_UART6_PRIORITY);
#endif
#if UM32_SERIAL_USE_USART7
  init_usart_sd(&SD7, notify7, USART7, &RCM->APB0CKENR, &RCM->APB0RSTR,
                RCM_APB0CKENR_USART7EN, UM32_PCLK0,
                UM32_USART7_NUMBER, UM32_SERIAL_USART7_PRIORITY);
#endif
#if UM32_SERIAL_USE_USART8
  init_usart_sd(&SD8, notify8, USART8, &RCM->APB2CKENR, &RCM->APB2RSTR,
                RCM_APB2CKENR_USART8EN, UM32_PCLK2,
                UM32_USART8_NUMBER, UM32_SERIAL_USART8_PRIORITY);
#endif
#if UM32_SERIAL_USE_LPUART1
  init_lpuart_sd(&SD9, notify9, LPUART,
                 UM32_LPUART_NUMBER, UM32_SERIAL_LPUART1_PRIORITY);
#endif
}

/**
 * @brief   Low level serial driver configuration and (re)start.
 *
 * @param[in] sdp       pointer to a @p SerialDriver object
 * @param[in] config    the architecture-dependent serial driver configuration
 * @return              The operation status.
 *
 * @notapi
 */
msg_t sd_lld_start(SerialDriver *sdp, const SerialConfig *config) {
  uint32_t lcr, mcr;
  uint8_t rxmask;

  if (config == NULL) {
#if UM32_SERIAL_HAS_LPUART
    if (sdp->lpuart != NULL) {
      config = &default_lpuart_config;
    }
    else
#endif
    {
      config = &default_config;
    }
  }

  um32_uart_cr_to_lcr(config->cr1, config->cr2, config->cr3,
                      &lcr, &mcr, &rxmask);

#if UM32_SERIAL_HAS_LPUART
  if (sdp->lpuart != NULL) {
    uint32_t baud_code, modu, con;
    uint32_t ie_mask;
#if defined(__CHIBIOS_RT__)
    uint32_t ticks;
#endif

    if (!um32_lpuart_calc_config(config->speed, lcr, mcr,
                                 &baud_code, &modu, &con)) {
      if (sdp->state == SD_READY) {
        sd_lld_stop(sdp);
      }
      return HAL_RET_CONFIG_ERROR;
    }
#if defined(__CHIBIOS_RT__)
    if (!um32_uart_calc_idle_ticks((uint32_t)OSAL_ST_FREQUENCY,
                                   (uint32_t)TIME_MAX_INTERVAL,
                                   config->speed, &ticks)) {
      if (sdp->state == SD_READY) {
        sd_lld_stop(sdp);
      }
      return HAL_RET_CONFIG_ERROR;
    }
#endif

    nvicDisableVector(sdp->irq);
#if defined(__CHIBIOS_RT__)
    chVTResetI(&sdp->rxvt);
    sdp->idle_delay      = (sysinterval_t)ticks;
    sdp->rx_idle_pending = false;
#endif
    pmuEnableLPUART();
    pmuResetLPUART();
    nvicClearPending(sdp->irq);
    if (!um32_lpuart_setup_hw(sdp->lpuart, baud_code, modu, con)) {
      pmuDisableLPUART();
      return HAL_RET_HW_FAILURE;
    }

    sdp->rxmask     = rxmask;
    sdp->irq_cb     = config->irq_cb;
    sdp->ctx        = config->ctx;
    sdp->tx_pending = !oqIsEmptyI(&sdp->oqueue);
    ie_mask         = LPUART_CON_RXIE | LPUART_CON_ERRIE;
    if (sdp->tx_pending) {
      ie_mask |= LPUART_CON_TXIE | LPUART_CON_TCIE;
    }
    sdp->lpuart->CON |= ie_mask;
    nvicEnableVector(sdp->irq, sdp->prio);
    if (sdp->tx_pending && ((sdp->lpuart->STA & LPUART_STA_TXE) != 0U) &&
        ((sdp->lpuart->IF & LPUART_IF_TX_IF) == 0U)) {
      nvicSetPending(sdp->irq);
    }
    return HAL_RET_SUCCESS;
  }
#endif

#if UM32_SERIAL_HAS_USART
  if (sdp->usart != NULL) {
    uint32_t mr, brgr, ier;

    *sdp->ckenr |= sdp->ckmask;
    if (!um32_usart_calc_config(sdp->usart, sdp->clock, config->speed,
                                lcr, mcr, &mr, &brgr)) {
      if (sdp->state == SD_READY) {
        sd_lld_stop(sdp);
      }
      else {
        *sdp->ckenr &= ~sdp->ckmask;
      }
      return HAL_RET_CONFIG_ERROR;
    }

    nvicDisableVector(sdp->irq);
    *sdp->rstr |= sdp->ckmask;
    *sdp->rstr &= ~sdp->ckmask;
    nvicClearPending(sdp->irq);
    um32_usart_setup_hw(sdp->usart, mr, brgr, mcr);

    sdp->rxmask     = rxmask;
    sdp->irq_cb     = config->irq_cb;
    sdp->ctx        = config->ctx;
    sdp->tx_pending = !oqIsEmptyI(&sdp->oqueue);
    ier             = USART_IER_RXRDY | USART_IER_OVRE |
                      USART_IER_PARE  | USART_IER_FRAME | USART_IER_RXBRK;
    if (sdp->irq_cb != NULL) {
      ier |= USART_IER_TIMEOUT;
    }
    if (sdp->tx_pending) {
      ier |= USART_IER_TXRDY | USART_IER_TXEMPTY;
    }
    sdp->usart->IER = ier;
    nvicEnableVector(sdp->irq, sdp->prio);
    return HAL_RET_SUCCESS;
  }
#endif

#if UM32_SERIAL_HAS_UART
  {
    uint32_t intdiv, frac, ier;
#if defined(__CHIBIOS_RT__)
    uint32_t ticks;
#endif

    if (!um32_uart_calc_divisor(sdp->clock, config->speed,
                                lcr, mcr, &intdiv, &frac)) {
      if (sdp->state == SD_READY) {
        sd_lld_stop(sdp);
      }
      return HAL_RET_CONFIG_ERROR;
    }
#if defined(__CHIBIOS_RT__)
    if (!um32_uart_calc_idle_ticks((uint32_t)OSAL_ST_FREQUENCY,
                                   (uint32_t)TIME_MAX_INTERVAL,
                                   config->speed, &ticks)) {
      if (sdp->state == SD_READY) {
        sd_lld_stop(sdp);
      }
      return HAL_RET_CONFIG_ERROR;
    }
#endif

    nvicDisableVector(sdp->irq);
#if defined(__CHIBIOS_RT__)
    chVTResetI(&sdp->txvt);
    chVTResetI(&sdp->rxvt);
    sdp->idle_delay      = (sysinterval_t)ticks;
    sdp->rx_idle_pending = false;
#endif
    *sdp->ckenr |= sdp->ckmask;
    *sdp->rstr  |= sdp->ckmask;
    *sdp->rstr  &= ~sdp->ckmask;
    nvicClearPending(sdp->irq);
    um32_uart_setup_hw(sdp->uart, intdiv, frac, lcr, mcr);

    sdp->rxmask     = rxmask;
    sdp->irq_cb     = config->irq_cb;
    sdp->ctx        = config->ctx;
    sdp->tx_pending = !oqIsEmptyI(&sdp->oqueue);
    ier             = UART_IER_ERBFI | UART_IER_ELSI;
    if (sdp->tx_pending) {
      ier |= UART_IER_ETBEI;
    }
    sdp->uart->IER = ier;
    nvicEnableVector(sdp->irq, sdp->prio);
    return HAL_RET_SUCCESS;
  }
#else
  return HAL_RET_CONFIG_ERROR;
#endif
}

/**
 * @brief   Low level serial driver stop.
 *
 * @param[in] sdp       pointer to a @p SerialDriver object
 *
 * @notapi
 */
void sd_lld_stop(SerialDriver *sdp) {

  if (sdp->state != SD_READY) {
    return;
  }

  nvicDisableVector(sdp->irq);
  sdp->tx_pending = false;
  sdp->irq_cb     = NULL;
  sdp->ctx        = NULL;

#if UM32_SERIAL_HAS_LPUART
  if (sdp->lpuart != NULL) {
#if defined(__CHIBIOS_RT__)
    chVTResetI(&sdp->rxvt);
    sdp->rx_idle_pending = false;
#endif
    um32_lpuart_stop_hw(sdp->lpuart);
    pmuResetLPUART();
    pmuDisableLPUART();
    nvicClearPending(sdp->irq);
    return;
  }
#endif
#if UM32_SERIAL_HAS_USART
  if (sdp->usart != NULL) {
    sdp->usart->IDR = 0xFFFFFFFFUL;
    *sdp->rstr  |= sdp->ckmask;
    *sdp->rstr  &= ~sdp->ckmask;
    *sdp->ckenr &= ~sdp->ckmask;
    nvicClearPending(sdp->irq);
    return;
  }
#endif
#if UM32_SERIAL_HAS_UART
#if defined(__CHIBIOS_RT__)
  chVTResetI(&sdp->txvt);
  chVTResetI(&sdp->rxvt);
  sdp->rx_idle_pending = false;
#endif
  sdp->uart->IER = 0U;
  sdp->uart->MCR = 0U;
  *sdp->rstr  |= sdp->ckmask;
  *sdp->rstr  &= ~sdp->ckmask;
  *sdp->ckenr &= ~sdp->ckmask;
  nvicClearPending(sdp->irq);
#endif
}

/**
 * @brief   Common SERIAL IRQ handler for UART1..6, USART7..8 and LPUART1.
 *
 * @param[in] sdp       pointer to a @p SerialDriver object
 *
 * @notapi
 */
void sd_lld_serve_interrupt(SerialDriver *sdp) {

#if UM32_SERIAL_HAS_LPUART
  if (sdp->lpuart != NULL) {
    LPUART_TypeDef *lpu = sdp->lpuart;
    uint32_t sta = lpu->STA;
    uint32_t lif = lpu->IF;
    uint32_t sta_clr = sta & UM32_LPUART_STA_W1C_MASK;
    uartirq_t cb = NULL;
    void *cb_ctx = NULL;

    osalSysLockFromISR();
    if (sdp->state != SD_READY) {
      lpu->CON &= ~(LPUART_CON_RXIE | LPUART_CON_ERRIE |
                    LPUART_CON_TXIE | LPUART_CON_TCIE);
#if defined(__CHIBIOS_RT__)
      chVTResetI(&sdp->rxvt);
      sdp->rx_idle_pending = false;
#endif
      osalSysUnlockFromISR();
      return;
    }

    if (sta_clr != 0U) {
      lpu->STA = sta_clr;
      report_lpuart_errors_i(sdp, sta);
    }
    if ((lif & LPUART_IF_RXNEG_IF) != 0U) {
      lpu->IF = LPUART_IF_RXNEG_IF;
    }
    if ((sta & LPUART_STA_RXF) != 0U) {
      uint8_t b = (uint8_t)(lpu->RXD & sdp->rxmask);

      lpu->IF = LPUART_IF_RX_IF;
      sdIncomingDataI(sdp, b);
#if defined(__CHIBIOS_RT__)
      if (sdp->irq_cb != NULL) {
        sdp->rx_idle_pending = false;
        chVTSetI(&sdp->rxvt, sdp->idle_delay, serial_rx_idle_check, sdp);
      }
#endif
    }
#if defined(__CHIBIOS_RT__)
    else if (sdp->rx_idle_pending) {
      sdp->rx_idle_pending = false;
      cb     = sdp->irq_cb;
      cb_ctx = sdp->ctx;
    }
#endif

    if (((lpu->CON & LPUART_CON_TXIE) != 0U) &&
        ((lpu->STA & LPUART_STA_TXE) != 0U)) {
      msg_t b;

      if ((lpu->IF & LPUART_IF_TX_IF) != 0U) {
        lpu->IF = LPUART_IF_TX_IF;
      }
      b = oqGetI(&sdp->oqueue);
      if (b < MSG_OK) {
        chnAddFlagsI(sdp, CHN_OUTPUT_EMPTY);
        lpu->CON &= ~LPUART_CON_TXIE;
      }
      else {
        lpu->IF  = LPUART_IF_TX_IF | LPUART_IF_TC_IF;
        lpu->TXD = (uint32_t)(uint8_t)b;
        sdp->tx_pending = true;
        lpu->CON |= LPUART_CON_TCIE;
      }
    }

    if (((lpu->CON & LPUART_CON_TCIE) != 0U) &&
        ((lpu->STA & UM32_LPUART_STA_IDLE) == UM32_LPUART_STA_IDLE)) {
      lpu->IF = LPUART_IF_TC_IF;
      if (oqIsEmptyI(&sdp->oqueue) &&
          ((lpu->CON & LPUART_CON_TXIE) == 0U)) {
        lpu->CON &= ~LPUART_CON_TCIE;
        sdp->tx_pending = false;
        chnAddFlagsI(sdp, CHN_TRANSMISSION_END);
      }
    }
    osalSysUnlockFromISR();

    if (cb != NULL) {
      cb(cb_ctx);
    }
    return;
  }
#endif

#if UM32_SERIAL_HAS_USART
  if (sdp->usart != NULL) {
    USART_TypeDef *u = sdp->usart;
    uint32_t csr;
    uartirq_t cb = NULL;
    void *cb_ctx = NULL;

    osalSysLockFromISR();
    if (sdp->state != SD_READY) {
      u->IDR = 0xFFFFFFFFUL;
      osalSysUnlockFromISR();
      return;
    }

    csr = u->CSR;
    while ((csr & (USART_CSR_RXRDY | UM32_USART_CSR_ERR_MASK)) != 0U) {
      if ((csr & UM32_USART_CSR_ERR_MASK) != 0U) {
        u->CR = USART_CR_RSTSTA;
        report_usart_errors_i(sdp, csr);
      }
      if ((csr & USART_CSR_RXRDY) != 0U) {
        uint8_t b = (uint8_t)(u->RHR & sdp->rxmask);

        sdIncomingDataI(sdp, b);
      }
      csr = u->CSR;
    }

    if ((csr & USART_CSR_TIMEOUT) != 0U) {
      u->CR  = USART_CR_STTTO;
      cb     = sdp->irq_cb;
      cb_ctx = sdp->ctx;
    }

    if (((u->IMR & USART_IMR_TXRDY) != 0U) &&
        ((csr & USART_CSR_TXRDY) != 0U)) {
      msg_t b = oqGetI(&sdp->oqueue);

      if (b < MSG_OK) {
        chnAddFlagsI(sdp, CHN_OUTPUT_EMPTY);
        u->IDR = USART_IDR_TXRDY;
      }
      else {
        u->THR = (uint32_t)(uint8_t)b;
        sdp->tx_pending = true;
        u->IER = USART_IER_TXEMPTY;
      }
    }

    if (((u->IMR & USART_IMR_TXEMPTY) != 0U) &&
        ((u->CSR & USART_CSR_TXEMPTY) != 0U)) {
      if (oqIsEmptyI(&sdp->oqueue) && ((u->IMR & USART_IMR_TXRDY) == 0U)) {
        u->IDR = USART_IDR_TXEMPTY;
        sdp->tx_pending = false;
        chnAddFlagsI(sdp, CHN_TRANSMISSION_END);
      }
    }
    osalSysUnlockFromISR();

    if (cb != NULL) {
      cb(cb_ctx);
    }
    return;
  }
#endif

#if UM32_SERIAL_HAS_UART
  {
    UART_TypeDef *u = sdp->uart;
    uint32_t iir, iid, lsr;
    uartirq_t cb = NULL;
    void *cb_ctx = NULL;
    bool got_rx = false;

    osalSysLockFromISR();
    if (sdp->state != SD_READY) {
      u->IER = 0U;
      (void)u->USR;
#if defined(__CHIBIOS_RT__)
      chVTResetI(&sdp->txvt);
      chVTResetI(&sdp->rxvt);
      sdp->rx_idle_pending = false;
#endif
      osalSysUnlockFromISR();
      return;
    }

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
        report_uart_errors_i(sdp, lsr);
      }
      if (((lsr & UART_LSR_DR) != 0U) || ((u->USR & UART_USR_RFNE) != 0U)) {
        uint8_t b = (uint8_t)(u->RBR & sdp->rxmask);

        sdIncomingDataI(sdp, b);
        got_rx = true;
      }
      lsr = u->LSR;
    }

    if (iid == UM32_UART_IIR_IID_CTI) {
#if defined(__CHIBIOS_RT__)
      chVTResetI(&sdp->rxvt);
      sdp->rx_idle_pending = false;
#endif
      cb     = sdp->irq_cb;
      cb_ctx = sdp->ctx;
    }
#if defined(__CHIBIOS_RT__)
    else if (got_rx) {
      if (sdp->irq_cb != NULL) {
        sdp->rx_idle_pending = false;
        chVTSetI(&sdp->rxvt, sdp->idle_delay, serial_rx_idle_check, sdp);
      }
    }
    else if (sdp->rx_idle_pending) {
      sdp->rx_idle_pending = false;
      cb     = sdp->irq_cb;
      cb_ctx = sdp->ctx;
    }
#else
    (void)got_rx;
#endif

    if (((u->IER & UART_IER_ETBEI) != 0U) &&
        ((u->USR & UART_USR_TFNF) != 0U)) {
      while ((u->USR & UART_USR_TFNF) != 0U) {
        msg_t b = oqGetI(&sdp->oqueue);

        if (b < MSG_OK) {
          chnAddFlagsI(sdp, CHN_OUTPUT_EMPTY);
          u->IER &= ~UART_IER_ETBEI;
          break;
        }
        u->THR = (uint32_t)(uint8_t)b;
#if defined(__CHIBIOS_RT__)
        chVTResetI(&sdp->txvt);
#endif
        sdp->tx_pending = true;
      }
    }

    if (sdp->tx_pending && oqIsEmptyI(&sdp->oqueue) &&
        ((u->IER & UART_IER_ETBEI) == 0U)) {
      if ((u->LSR & UART_LSR_TEMT) != 0U) {
        sdp->tx_pending = false;
        chnAddFlagsI(sdp, CHN_TRANSMISSION_END);
      }
#if defined(__CHIBIOS_RT__)
      else if (!chVTIsArmedI(&sdp->txvt)) {
        chVTSetI(&sdp->txvt, 1U, serial_tx_check, sdp);
      }
#endif
    }
    osalSysUnlockFromISR();

    if (cb != NULL) {
      cb(cb_ctx);
    }
  }
#endif
}

#endif /* HAL_USE_SERIAL == TRUE */

/** @} */
