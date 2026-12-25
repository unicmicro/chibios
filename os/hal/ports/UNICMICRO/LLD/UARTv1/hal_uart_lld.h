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
 * @file    UARTv1/hal_uart_lld.h
 * @brief   UM324xF Classic HAL UART1..6 and USART7..8 callback UART header.
 *
 * @addtogroup UART
 * @{
 */

#ifndef HAL_UART_LLD_H
#define HAL_UART_LLD_H

#if (HAL_USE_UART == TRUE) || defined(__DOXYGEN__)

#include "um32_uart.h"

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Enhanced UART LLD API with configuration status reporting.
 */
#define UART_LLD_ENHANCED_API

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    UM324xF UART configuration options
 * @{
 */
/**
 * @brief   UART driver 1 (UART1) enable switch.
 */
#if !defined(UM32_UART_USE_UART1) || defined(__DOXYGEN__)
#define UM32_UART_USE_UART1                 FALSE
#endif

/**
 * @brief   UART driver 2 (UART2) enable switch.
 */
#if !defined(UM32_UART_USE_UART2) || defined(__DOXYGEN__)
#define UM32_UART_USE_UART2                 FALSE
#endif

/**
 * @brief   UART driver 3 (UART3) enable switch.
 */
#if !defined(UM32_UART_USE_UART3) || defined(__DOXYGEN__)
#define UM32_UART_USE_UART3                 FALSE
#endif

/**
 * @brief   UART driver 4 (UART4) enable switch.
 */
#if !defined(UM32_UART_USE_UART4) || defined(__DOXYGEN__)
#define UM32_UART_USE_UART4                 FALSE
#endif

/**
 * @brief   UART driver 5 (UART5) enable switch.
 */
#if !defined(UM32_UART_USE_UART5) || defined(__DOXYGEN__)
#define UM32_UART_USE_UART5                 FALSE
#endif

/**
 * @brief   UART driver 6 (UART6) enable switch.
 */
#if !defined(UM32_UART_USE_UART6) || defined(__DOXYGEN__)
#define UM32_UART_USE_UART6                 FALSE
#endif

/**
 * @brief   UART driver 7 (USART7) enable switch.
 */
#if !defined(UM32_UART_USE_USART7) || defined(__DOXYGEN__)
#define UM32_UART_USE_USART7                FALSE
#endif

/**
 * @brief   UART driver 8 (USART8) enable switch.
 */
#if !defined(UM32_UART_USE_USART8) || defined(__DOXYGEN__)
#define UM32_UART_USE_USART8                FALSE
#endif

/**
 * @brief   UART1 interrupt priority level setting.
 */
#if !defined(UM32_UART_UART1_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_UART_UART1_IRQ_PRIORITY        12
#endif

/**
 * @brief   UART2 interrupt priority level setting.
 */
#if !defined(UM32_UART_UART2_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_UART_UART2_IRQ_PRIORITY        12
#endif

/**
 * @brief   UART3 interrupt priority level setting.
 */
#if !defined(UM32_UART_UART3_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_UART_UART3_IRQ_PRIORITY        12
#endif

/**
 * @brief   UART4 interrupt priority level setting.
 */
#if !defined(UM32_UART_UART4_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_UART_UART4_IRQ_PRIORITY        12
#endif

/**
 * @brief   UART5 interrupt priority level setting.
 */
#if !defined(UM32_UART_UART5_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_UART_UART5_IRQ_PRIORITY        12
#endif

/**
 * @brief   UART6 interrupt priority level setting.
 */
#if !defined(UM32_UART_UART6_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_UART_UART6_IRQ_PRIORITY        12
#endif

/**
 * @brief   USART7 interrupt priority level setting.
 */
#if !defined(UM32_UART_USART7_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_UART_USART7_IRQ_PRIORITY       12
#endif

/**
 * @brief   USART8 interrupt priority level setting.
 */
#if !defined(UM32_UART_USART8_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_UART_USART8_IRQ_PRIORITY       12
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#define UM32_UART_HAS_UART                  (UM32_UART_USE_UART1 ||         \
                                             UM32_UART_USE_UART2 ||         \
                                             UM32_UART_USE_UART3 ||         \
                                             UM32_UART_USE_UART4 ||         \
                                             UM32_UART_USE_UART5 ||         \
                                             UM32_UART_USE_UART6)

#define UM32_UART_HAS_USART                 (UM32_UART_USE_USART7 ||        \
                                             UM32_UART_USE_USART8)

#if !UM32_UART_HAS_UART && !UM32_UART_HAS_USART
#error "UART driver activated but no UART/USART peripheral assigned"
#endif

#if UM32_UART_USE_UART1
#if !UM32_HAS_UART1 || defined(UM32_UART1_IS_USED)
#error "UARTD1 requires UART1 but it is unavailable or already used"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_UART_UART1_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to UART1"
#endif
#define UM32_UART1_IS_USED
#endif

#if UM32_UART_USE_UART2
#if !UM32_HAS_UART2 || defined(UM32_UART2_IS_USED)
#error "UARTD2 requires UART2 but it is unavailable or already used"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_UART_UART2_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to UART2"
#endif
#define UM32_UART2_IS_USED
#endif

#if UM32_UART_USE_UART3
#if !UM32_HAS_UART3 || defined(UM32_UART3_IS_USED)
#error "UARTD3 requires UART3 but it is unavailable or already used"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_UART_UART3_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to UART3"
#endif
#define UM32_UART3_IS_USED
#endif

#if UM32_UART_USE_UART4
#if !UM32_HAS_UART4 || defined(UM32_UART4_IS_USED)
#error "UARTD4 requires UART4 but it is unavailable or already used"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_UART_UART4_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to UART4"
#endif
#define UM32_UART4_IS_USED
#endif

#if UM32_UART_USE_UART5
#if !UM32_HAS_UART5 || defined(UM32_UART5_IS_USED)
#error "UARTD5 requires UART5 but it is unavailable or already used"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_UART_UART5_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to UART5"
#endif
#define UM32_UART5_IS_USED
#endif

#if UM32_UART_USE_UART6
#if !UM32_HAS_UART6 || defined(UM32_UART6_IS_USED)
#error "UARTD6 requires UART6 but it is unavailable or already used"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_UART_UART6_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to UART6"
#endif
#define UM32_UART6_IS_USED
#endif

#if UM32_UART_USE_USART7
#if !UM32_HAS_USART7 || defined(UM32_USART7_IS_USED)
#error "UARTD7 requires USART7 but it is unavailable or already used"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_UART_USART7_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to USART7"
#endif
#define UM32_USART7_IS_USED
#endif

#if UM32_UART_USE_USART8
#if !UM32_HAS_USART8 || defined(UM32_USART8_IS_USED)
#error "UARTD8 requires USART8 but it is unavailable or already used"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_UART_USART8_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to USART8"
#endif
#define UM32_USART8_IS_USED
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   UART driver condition flags type.
 */
typedef uint32_t uartflags_t;

/**
 * @brief   Type of an UART driver.
 */
typedef struct hal_uart_driver UARTDriver;

/**
 * @brief   Generic UART notification callback type.
 *
 * @param[in] uartp     pointer to the @p UARTDriver object
 */
typedef void (*uartcb_t)(UARTDriver *uartp);

/**
 * @brief   Character received UART notification callback type.
 *
 * @param[in] uartp     pointer to the @p UARTDriver object
 * @param[in] c         received character
 */
typedef void (*uartccb_t)(UARTDriver *uartp, uint16_t c);

/**
 * @brief   Receive error UART notification callback type.
 *
 * @param[in] uartp     pointer to the @p UARTDriver object
 * @param[in] e         receive error mask
 */
typedef void (*uartecb_t)(UARTDriver *uartp, uartflags_t e);

/**
 * @brief   Type of an UART configuration structure.
 */
typedef struct hal_uart_config {
  /**
   * @brief   End of transmission buffer callback.
   */
  uartcb_t                  txend1_cb;
  /**
   * @brief   Physical end of transmission callback.
   */
  uartcb_t                  txend2_cb;
  /**
   * @brief   Receive buffer filled callback.
   */
  uartcb_t                  rxend_cb;
  /**
   * @brief   Character received while out of the @p UART_RX_ACTIVE state.
   */
  uartccb_t                 rxchar_cb;
  /**
   * @brief   Receive error callback.
   */
  uartecb_t                 rxerr_cb;
  /* End of the mandatory fields.*/
  /**
   * @brief   Receiver idle / character-timeout callback.
   */
  uartcb_t                  timeout_cb;
  /**
   * @brief   Bit rate.
   */
  uint32_t                  speed;
  /**
   * @brief   Word-length, parity and idle-timeout flags (CR1).
   */
  uint16_t                  cr1;
  /**
   * @brief   Stop-bit flags (CR2).
   */
  uint16_t                  cr2;
  /**
   * @brief   Hardware flow-control flags (CR3).
   */
  uint16_t                  cr3;
} UARTConfig;

#if (UM32_UART_HAS_UART && defined(__CHIBIOS_RT__)) || defined(__DOXYGEN__)
#define UM32_UART_RT_TIMER_FIELDS                                           \
  virtual_timer_t           txvt;                                           \
  virtual_timer_t           rxvt;                                           \
  sysinterval_t             idle_delay;                                     \
  bool                      rx_idle_pending;
#else
#define UM32_UART_RT_TIMER_FIELDS
#endif

/**
 * @brief   Structure representing an UART driver.
 */
struct hal_uart_driver {
  /**
   * @brief   Driver state.
   */
  uartstate_t               state;
  /**
   * @brief   Transmitter state.
   */
  uarttxstate_t             txstate;
  /**
   * @brief   Receiver state.
   */
  uartrxstate_t             rxstate;
  /**
   * @brief   Current configuration data.
   */
  const UARTConfig          *config;
#if (UART_USE_WAIT == TRUE) || defined(__DOXYGEN__)
  /**
   * @brief   Synchronization flag for transmit operations.
   */
  bool                      early;
  /**
   * @brief   Waiting thread on RX.
   */
  thread_reference_t        threadrx;
  /**
   * @brief   Waiting thread on TX.
   */
  thread_reference_t        threadtx;
#endif /* UART_USE_WAIT */
#if (UART_USE_MUTUAL_EXCLUSION == TRUE) || defined(__DOXYGEN__)
  /**
   * @brief   Mutex protecting the peripheral.
   */
  mutex_t                   mutex;
#endif /* UART_USE_MUTUAL_EXCLUSION */
#if defined(UART_DRIVER_EXT_FIELDS)
  UART_DRIVER_EXT_FIELDS
#endif
  /* End of the mandatory fields.*/
  UART_TypeDef              *uart;
  USART_TypeDef             *usart;
  volatile uint32_t         *ckenr;
  volatile uint32_t         *rstr;
  uint32_t                  ckmask;
  uint32_t                  clock;
  uint32_t                  irq;
  uint32_t                  prio;
  const uint8_t             *txptr;
  size_t                    txcnt;
  uint8_t                   *rxptr;
  size_t                    rxcnt;
  UM32_UART_RT_TIMER_FIELDS
  volatile uint16_t         rxbuf;
  uint8_t                   rxmask;
  bool                      tx2_armed;
};

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if UM32_UART_USE_UART1 && !defined(__DOXYGEN__)
extern UARTDriver UARTD1;
#endif

#if UM32_UART_USE_UART2 && !defined(__DOXYGEN__)
extern UARTDriver UARTD2;
#endif

#if UM32_UART_USE_UART3 && !defined(__DOXYGEN__)
extern UARTDriver UARTD3;
#endif

#if UM32_UART_USE_UART4 && !defined(__DOXYGEN__)
extern UARTDriver UARTD4;
#endif

#if UM32_UART_USE_UART5 && !defined(__DOXYGEN__)
extern UARTDriver UARTD5;
#endif

#if UM32_UART_USE_UART6 && !defined(__DOXYGEN__)
extern UARTDriver UARTD6;
#endif

#if UM32_UART_USE_USART7 && !defined(__DOXYGEN__)
extern UARTDriver UARTD7;
#endif

#if UM32_UART_USE_USART8 && !defined(__DOXYGEN__)
extern UARTDriver UARTD8;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void uart_lld_init(void);
  msg_t uart_lld_start(UARTDriver *uartp);
  void uart_lld_stop(UARTDriver *uartp);
  void uart_lld_start_send(UARTDriver *uartp, size_t n, const void *txbuf);
  size_t uart_lld_stop_send(UARTDriver *uartp);
  void uart_lld_start_receive(UARTDriver *uartp, size_t n, void *rxbuf);
  size_t uart_lld_stop_receive(UARTDriver *uartp);
  void uart_lld_serve_interrupt(UARTDriver *uartp);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_UART == TRUE */

#endif /* HAL_UART_LLD_H */

/** @} */
