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
 * @file    UM324xF/um32_isr.h
 * @brief   UM324xF Classic HAL ISR handler header.
 *
 * @addtogroup HAL
 * @{
 */

#ifndef UM32_ISR_H
#define UM32_ISR_H

#include "um32_vectors.h"

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    Configuration options
 * @{
 */
/**
 * @brief   EXTI0..EXTI4, EXTI9_5 and EXTI15_10 interrupt priority level.
 */
#if !defined(UM32_IRQ_EXTI_PRIORITY) || defined(__DOXYGEN__)
#define UM32_IRQ_EXTI_PRIORITY                  6
#endif

/**
 * @brief   TIM1..TIM14 interrupt priority levels.
 */
#if !defined(UM32_IRQ_TIM1_BRK_TIM9_PRIORITY) || defined(__DOXYGEN__)
#define UM32_IRQ_TIM1_BRK_TIM9_PRIORITY         7
#endif

#if !defined(UM32_IRQ_TIM1_UP_TIM10_PRIORITY) || defined(__DOXYGEN__)
#define UM32_IRQ_TIM1_UP_TIM10_PRIORITY         7
#endif

#if !defined(UM32_IRQ_TIM1_TRG_COM_TIM11_PRIORITY) || defined(__DOXYGEN__)
#define UM32_IRQ_TIM1_TRG_COM_TIM11_PRIORITY    7
#endif

#if !defined(UM32_IRQ_TIM1_CC_PRIORITY) || defined(__DOXYGEN__)
#define UM32_IRQ_TIM1_CC_PRIORITY               7
#endif

#if !defined(UM32_IRQ_TIM2_PRIORITY) || defined(__DOXYGEN__)
#define UM32_IRQ_TIM2_PRIORITY                  7
#endif

#if !defined(UM32_IRQ_TIM3_PRIORITY) || defined(__DOXYGEN__)
#define UM32_IRQ_TIM3_PRIORITY                  7
#endif

#if !defined(UM32_IRQ_TIM4_PRIORITY) || defined(__DOXYGEN__)
#define UM32_IRQ_TIM4_PRIORITY                  7
#endif

#if !defined(UM32_IRQ_TIM5_PRIORITY) || defined(__DOXYGEN__)
#define UM32_IRQ_TIM5_PRIORITY                  7
#endif

#if !defined(UM32_IRQ_TIM6_PRIORITY) || defined(__DOXYGEN__)
#define UM32_IRQ_TIM6_PRIORITY                  7
#endif

#if !defined(UM32_IRQ_TIM7_PRIORITY) || defined(__DOXYGEN__)
#define UM32_IRQ_TIM7_PRIORITY                  7
#endif

#if !defined(UM32_IRQ_TIM8_BRK_TIM12_PRIORITY) || defined(__DOXYGEN__)
#define UM32_IRQ_TIM8_BRK_TIM12_PRIORITY        7
#endif

#if !defined(UM32_IRQ_TIM8_UP_TIM13_PRIORITY) || defined(__DOXYGEN__)
#define UM32_IRQ_TIM8_UP_TIM13_PRIORITY        7
#endif

#if !defined(UM32_IRQ_TIM8_TRG_COM_TIM14_PRIORITY) || defined(__DOXYGEN__)
#define UM32_IRQ_TIM8_TRG_COM_TIM14_PRIORITY    7
#endif

#if !defined(UM32_IRQ_TIM8_CC_PRIORITY) || defined(__DOXYGEN__)
#define UM32_IRQ_TIM8_CC_PRIORITY               7
#endif
/** @} */

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#ifdef __cplusplus
extern "C" {
#endif
  void irqInit(void);
  void irqDeinit(void);
#ifdef __cplusplus
}
#endif

#endif /* UM32_ISR_H */

/** @} */
