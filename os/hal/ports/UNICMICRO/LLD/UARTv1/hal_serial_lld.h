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
 * @file    UARTv1/hal_serial_lld.h
 * @brief   UM324xF Classic HAL UART1..6, USART7..8 and LPUART1 SERIAL header.
 *
 * @addtogroup SERIAL
 * @{
 */

#ifndef HAL_SERIAL_LLD_H
#define HAL_SERIAL_LLD_H

#if (HAL_USE_SERIAL == TRUE) || defined(__DOXYGEN__)

#include "um32_uart.h"

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Enhanced SERIAL LLD API with configuration status reporting.
 */
#define SD_LLD_ENHANCED_API

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    UM324xF SERIAL configuration options
 * @{
 */
/**
 * @brief   SERIAL driver 1 (UART1) enable switch.
 */
#if !defined(UM32_SERIAL_USE_UART1) || defined(__DOXYGEN__)
#define UM32_SERIAL_USE_UART1               FALSE
#endif

/**
 * @brief   SERIAL driver 2 (UART2) enable switch.
 */
#if !defined(UM32_SERIAL_USE_UART2) || defined(__DOXYGEN__)
#define UM32_SERIAL_USE_UART2               FALSE
#endif

/**
 * @brief   SERIAL driver 3 (UART3) enable switch.
 */
#if !defined(UM32_SERIAL_USE_UART3) || defined(__DOXYGEN__)
#define UM32_SERIAL_USE_UART3               FALSE
#endif

/**
 * @brief   SERIAL driver 4 (UART4) enable switch.
 */
#if !defined(UM32_SERIAL_USE_UART4) || defined(__DOXYGEN__)
#define UM32_SERIAL_USE_UART4               FALSE
#endif

/**
 * @brief   SERIAL driver 5 (UART5) enable switch.
 */
#if !defined(UM32_SERIAL_USE_UART5) || defined(__DOXYGEN__)
#define UM32_SERIAL_USE_UART5               FALSE
#endif

/**
 * @brief   SERIAL driver 6 (UART6) enable switch.
 */
#if !defined(UM32_SERIAL_USE_UART6) || defined(__DOXYGEN__)
#define UM32_SERIAL_USE_UART6               FALSE
#endif

/**
 * @brief   SERIAL driver 7 (USART7) enable switch.
 */
#if !defined(UM32_SERIAL_USE_USART7) || defined(__DOXYGEN__)
#define UM32_SERIAL_USE_USART7              FALSE
#endif

/**
 * @brief   SERIAL driver 8 (USART8) enable switch.
 */
#if !defined(UM32_SERIAL_USE_USART8) || defined(__DOXYGEN__)
#define UM32_SERIAL_USE_USART8              FALSE
#endif

/**
 * @brief   SERIAL driver 9 (LPUART1) enable switch.
 */
#if !defined(UM32_SERIAL_USE_LPUART1) || defined(__DOXYGEN__)
#define UM32_SERIAL_USE_LPUART1             FALSE
#endif

/**
 * @brief   Default SERIAL interrupt priority level fallback.
 */
#if !defined(UM32_SERIAL_UART_PRIORITY) || defined(__DOXYGEN__)
#define UM32_SERIAL_UART_PRIORITY           12
#endif

/**
 * @brief   UART1 interrupt priority level setting.
 */
#if !defined(UM32_SERIAL_UART1_PRIORITY) || defined(__DOXYGEN__)
#define UM32_SERIAL_UART1_PRIORITY          UM32_SERIAL_UART_PRIORITY
#endif

/**
 * @brief   UART2 interrupt priority level setting.
 */
#if !defined(UM32_SERIAL_UART2_PRIORITY) || defined(__DOXYGEN__)
#define UM32_SERIAL_UART2_PRIORITY          UM32_SERIAL_UART_PRIORITY
#endif

/**
 * @brief   UART3 interrupt priority level setting.
 */
#if !defined(UM32_SERIAL_UART3_PRIORITY) || defined(__DOXYGEN__)
#define UM32_SERIAL_UART3_PRIORITY          UM32_SERIAL_UART_PRIORITY
#endif

/**
 * @brief   UART4 interrupt priority level setting.
 */
#if !defined(UM32_SERIAL_UART4_PRIORITY) || defined(__DOXYGEN__)
#define UM32_SERIAL_UART4_PRIORITY          UM32_SERIAL_UART_PRIORITY
#endif

/**
 * @brief   UART5 interrupt priority level setting.
 */
#if !defined(UM32_SERIAL_UART5_PRIORITY) || defined(__DOXYGEN__)
#define UM32_SERIAL_UART5_PRIORITY          UM32_SERIAL_UART_PRIORITY
#endif

/**
 * @brief   UART6 interrupt priority level setting.
 */
#if !defined(UM32_SERIAL_UART6_PRIORITY) || defined(__DOXYGEN__)
#define UM32_SERIAL_UART6_PRIORITY          UM32_SERIAL_UART_PRIORITY
#endif

/**
 * @brief   USART7 interrupt priority level setting.
 */
#if !defined(UM32_SERIAL_USART7_PRIORITY) || defined(__DOXYGEN__)
#define UM32_SERIAL_USART7_PRIORITY         UM32_SERIAL_UART_PRIORITY
#endif

/**
 * @brief   USART8 interrupt priority level setting.
 */
#if !defined(UM32_SERIAL_USART8_PRIORITY) || defined(__DOXYGEN__)
#define UM32_SERIAL_USART8_PRIORITY         UM32_SERIAL_UART_PRIORITY
#endif

/**
 * @brief   LPUART1 interrupt priority level setting.
 */
#if !defined(UM32_SERIAL_LPUART1_PRIORITY) || defined(__DOXYGEN__)
#define UM32_SERIAL_LPUART1_PRIORITY        UM32_SERIAL_UART_PRIORITY
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#define UM32_SERIAL_HAS_UART                (UM32_SERIAL_USE_UART1 ||       \
                                             UM32_SERIAL_USE_UART2 ||       \
                                             UM32_SERIAL_USE_UART3 ||       \
                                             UM32_SERIAL_USE_UART4 ||       \
                                             UM32_SERIAL_USE_UART5 ||       \
                                             UM32_SERIAL_USE_UART6)

#define UM32_SERIAL_HAS_USART               (UM32_SERIAL_USE_USART7 ||      \
                                             UM32_SERIAL_USE_USART8)

#define UM32_SERIAL_HAS_LPUART              (UM32_SERIAL_USE_LPUART1)

#if !UM32_SERIAL_HAS_UART && !UM32_SERIAL_HAS_USART && !UM32_SERIAL_HAS_LPUART
#error "SERIAL driver activated but no UART/USART/LPUART peripheral assigned"
#endif

#if UM32_SERIAL_USE_UART1
#if !UM32_HAS_UART1 || defined(UM32_UART1_IS_USED)
#error "SD1 requires UART1 but it is unavailable or already used"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_SERIAL_UART1_PRIORITY)
#error "Invalid IRQ priority assigned to UART1"
#endif
#define UM32_UART1_IS_USED
#endif

#if UM32_SERIAL_USE_UART2
#if !UM32_HAS_UART2 || defined(UM32_UART2_IS_USED)
#error "SD2 requires UART2 but it is unavailable or already used"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_SERIAL_UART2_PRIORITY)
#error "Invalid IRQ priority assigned to UART2"
#endif
#define UM32_UART2_IS_USED
#endif

#if UM32_SERIAL_USE_UART3
#if !UM32_HAS_UART3 || defined(UM32_UART3_IS_USED)
#error "SD3 requires UART3 but it is unavailable or already used"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_SERIAL_UART3_PRIORITY)
#error "Invalid IRQ priority assigned to UART3"
#endif
#define UM32_UART3_IS_USED
#endif

#if UM32_SERIAL_USE_UART4
#if !UM32_HAS_UART4 || defined(UM32_UART4_IS_USED)
#error "SD4 requires UART4 but it is unavailable or already used"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_SERIAL_UART4_PRIORITY)
#error "Invalid IRQ priority assigned to UART4"
#endif
#define UM32_UART4_IS_USED
#endif

#if UM32_SERIAL_USE_UART5
#if !UM32_HAS_UART5 || defined(UM32_UART5_IS_USED)
#error "SD5 requires UART5 but it is unavailable or already used"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_SERIAL_UART5_PRIORITY)
#error "Invalid IRQ priority assigned to UART5"
#endif
#define UM32_UART5_IS_USED
#endif

#if UM32_SERIAL_USE_UART6
#if !UM32_HAS_UART6 || defined(UM32_UART6_IS_USED)
#error "SD6 requires UART6 but it is unavailable or already used"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_SERIAL_UART6_PRIORITY)
#error "Invalid IRQ priority assigned to UART6"
#endif
#define UM32_UART6_IS_USED
#endif

#if UM32_SERIAL_USE_USART7
#if !UM32_HAS_USART7 || defined(UM32_USART7_IS_USED)
#error "SD7 requires USART7 but it is unavailable or already used"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_SERIAL_USART7_PRIORITY)
#error "Invalid IRQ priority assigned to USART7"
#endif
#define UM32_USART7_IS_USED
#endif

#if UM32_SERIAL_USE_USART8
#if !UM32_HAS_USART8 || defined(UM32_USART8_IS_USED)
#error "SD8 requires USART8 but it is unavailable or already used"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_SERIAL_USART8_PRIORITY)
#error "Invalid IRQ priority assigned to USART8"
#endif
#define UM32_USART8_IS_USED
#endif

#if UM32_SERIAL_USE_LPUART1
#if !UM32_HAS_LPUART || defined(UM32_LPUART1_IS_USED)
#error "SD9 requires LPUART1 but it is unavailable or already used"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_SERIAL_LPUART1_PRIORITY)
#error "Invalid IRQ priority assigned to LPUART1"
#endif
#define UM32_LPUART1_IS_USED
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Receiver idle / character-timeout notification callback type.
 */
typedef void (*uartirq_t)(void *ctx);

/**
 * @brief   UM324xF Serial Driver configuration structure.
 */
typedef struct hal_serial_config {
  /**
   * @brief   Bit rate.
   */
  uint32_t                  speed;
  /* End of the mandatory fields.*/
  /**
   * @brief   Word-length and parity flags (CR1 M / PCE / PS).
   */
  uint16_t                  cr1;
  /**
   * @brief   Stop-bit flags (CR2 STOP).
   */
  uint16_t                  cr2;
  /**
   * @brief   Hardware flow-control flags (CR3 RTSE / CTSE).
   */
  uint16_t                  cr3;
  /**
   * @brief   Optional callback invoked on receiver idle / character timeout.
   */
  uartirq_t                 irq_cb;
  /**
   * @brief   Opaque context passed to @p irq_cb.
   */
  void                      *ctx;
} SerialConfig;

#if ((UM32_SERIAL_HAS_UART || UM32_SERIAL_HAS_LPUART) &&                    \
     defined(__CHIBIOS_RT__)) || defined(__DOXYGEN__)
#define UM32_SERIAL_RT_TIMER_FIELDS                                         \
  virtual_timer_t           txvt;                                           \
  virtual_timer_t           rxvt;                                           \
  sysinterval_t             idle_delay;                                     \
  bool                      rx_idle_pending;
#else
#define UM32_SERIAL_RT_TIMER_FIELDS
#endif

/**
 * @brief   @p SerialDriver specific data.
 */
#define _serial_driver_data                                                 \
  _base_asynchronous_channel_data                                           \
  /* Driver state.*/                                                        \
  sdstate_t                 state;                                          \
  /* Input queue.*/                                                         \
  input_queue_t             iqueue;                                         \
  /* Output queue.*/                                                        \
  output_queue_t            oqueue;                                         \
  /* Input circular buffer.*/                                               \
  uint8_t                   ib[SERIAL_BUFFERS_SIZE];                        \
  /* Output circular buffer.*/                                              \
  uint8_t                   ob[SERIAL_BUFFERS_SIZE];                        \
  /* End of the mandatory fields.*/                                         \
  UART_TypeDef              *uart;                                          \
  USART_TypeDef             *usart;                                         \
  LPUART_TypeDef            *lpuart;                                        \
  volatile uint32_t         *ckenr;                                         \
  volatile uint32_t         *rstr;                                          \
  uint32_t                  ckmask;                                         \
  uint32_t                  clock;                                          \
  uint32_t                  irq;                                            \
  uint32_t                  prio;                                           \
  uartirq_t                 irq_cb;                                         \
  void                      *ctx;                                           \
  UM32_SERIAL_RT_TIMER_FIELDS                                               \
  uint8_t                   rxmask;                                         \
  bool                      tx_pending;

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if UM32_SERIAL_USE_UART1 && !defined(__DOXYGEN__)
extern SerialDriver SD1;
#endif

#if UM32_SERIAL_USE_UART2 && !defined(__DOXYGEN__)
extern SerialDriver SD2;
#endif

#if UM32_SERIAL_USE_UART3 && !defined(__DOXYGEN__)
extern SerialDriver SD3;
#endif

#if UM32_SERIAL_USE_UART4 && !defined(__DOXYGEN__)
extern SerialDriver SD4;
#endif

#if UM32_SERIAL_USE_UART5 && !defined(__DOXYGEN__)
extern SerialDriver SD5;
#endif

#if UM32_SERIAL_USE_UART6 && !defined(__DOXYGEN__)
extern SerialDriver SD6;
#endif

#if UM32_SERIAL_USE_USART7 && !defined(__DOXYGEN__)
extern SerialDriver SD7;
#endif

#if UM32_SERIAL_USE_USART8 && !defined(__DOXYGEN__)
extern SerialDriver SD8;
#endif

#if UM32_SERIAL_USE_LPUART1 && !defined(__DOXYGEN__)
extern SerialDriver SD9;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void sd_lld_init(void);
  msg_t sd_lld_start(SerialDriver *sdp, const SerialConfig *config);
  void sd_lld_stop(SerialDriver *sdp);
  void sd_lld_serve_interrupt(SerialDriver *sdp);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_SERIAL == TRUE */

#endif /* HAL_SERIAL_LLD_H */

/** @} */
