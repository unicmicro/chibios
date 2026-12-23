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
 * @file    TIMv1/hal_icu_lld.h
 * @brief   UM324xF Classic HAL ICU subsystem low level driver header.
 *
 * @addtogroup ICU
 * @{
 */

#ifndef HAL_ICU_LLD_H
#define HAL_ICU_LLD_H

#include "um32_tim.h"

#if (HAL_USE_ICU == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    UM324xF ICU configuration options
 * @{
 */
#if !defined(UM32_ICU_USE_TIM1) || defined(__DOXYGEN__)
#define UM32_ICU_USE_TIM1                   FALSE
#endif
#if !defined(UM32_ICU_USE_TIM2) || defined(__DOXYGEN__)
#define UM32_ICU_USE_TIM2                   FALSE
#endif
#if !defined(UM32_ICU_USE_TIM3) || defined(__DOXYGEN__)
#define UM32_ICU_USE_TIM3                   FALSE
#endif
#if !defined(UM32_ICU_USE_TIM4) || defined(__DOXYGEN__)
#define UM32_ICU_USE_TIM4                   FALSE
#endif
#if !defined(UM32_ICU_USE_TIM5) || defined(__DOXYGEN__)
#define UM32_ICU_USE_TIM5                   FALSE
#endif
#if !defined(UM32_ICU_USE_TIM8) || defined(__DOXYGEN__)
#define UM32_ICU_USE_TIM8                   FALSE
#endif
#if !defined(UM32_ICU_USE_TIM9) || defined(__DOXYGEN__)
#define UM32_ICU_USE_TIM9                   FALSE
#endif
#if !defined(UM32_ICU_USE_TIM10) || defined(__DOXYGEN__)
#define UM32_ICU_USE_TIM10                  FALSE
#endif
#if !defined(UM32_ICU_USE_TIM11) || defined(__DOXYGEN__)
#define UM32_ICU_USE_TIM11                  FALSE
#endif
#if !defined(UM32_ICU_USE_TIM12) || defined(__DOXYGEN__)
#define UM32_ICU_USE_TIM12                  FALSE
#endif
#if !defined(UM32_ICU_USE_TIM13) || defined(__DOXYGEN__)
#define UM32_ICU_USE_TIM13                  FALSE
#endif
#if !defined(UM32_ICU_USE_TIM14) || defined(__DOXYGEN__)
#define UM32_ICU_USE_TIM14                  FALSE
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if !UM32_ICU_USE_TIM1  && !UM32_ICU_USE_TIM2  &&                           \
    !UM32_ICU_USE_TIM3  && !UM32_ICU_USE_TIM4  &&                           \
    !UM32_ICU_USE_TIM5  && !UM32_ICU_USE_TIM8  &&                           \
    !UM32_ICU_USE_TIM9  && !UM32_ICU_USE_TIM10 &&                           \
    !UM32_ICU_USE_TIM11 && !UM32_ICU_USE_TIM12 &&                           \
    !UM32_ICU_USE_TIM13 && !UM32_ICU_USE_TIM14
#error "ICU driver activated but no TIM peripheral assigned"
#endif

#if UM32_ICU_USE_TIM1
#if defined(UM32_TIM1_IS_USED)
#error "ICUD1 requires TIM1 but the timer is already used"
#else
#define UM32_TIM1_IS_USED
#endif
#endif

#if UM32_ICU_USE_TIM2
#if defined(UM32_TIM2_IS_USED)
#error "ICUD2 requires TIM2 but the timer is already used"
#else
#define UM32_TIM2_IS_USED
#endif
#endif

#if UM32_ICU_USE_TIM3
#if defined(UM32_TIM3_IS_USED)
#error "ICUD3 requires TIM3 but the timer is already used"
#else
#define UM32_TIM3_IS_USED
#endif
#endif

#if UM32_ICU_USE_TIM4
#if defined(UM32_TIM4_IS_USED)
#error "ICUD4 requires TIM4 but the timer is already used"
#else
#define UM32_TIM4_IS_USED
#endif
#endif

#if UM32_ICU_USE_TIM5
#if defined(UM32_TIM5_IS_USED)
#error "ICUD5 requires TIM5 but the timer is already used"
#else
#define UM32_TIM5_IS_USED
#endif
#endif

#if UM32_ICU_USE_TIM8
#if defined(UM32_TIM8_IS_USED)
#error "ICUD8 requires TIM8 but the timer is already used"
#else
#define UM32_TIM8_IS_USED
#endif
#endif

#if UM32_ICU_USE_TIM9
#if defined(UM32_TIM9_IS_USED)
#error "ICUD9 requires TIM9 but the timer is already used"
#else
#define UM32_TIM9_IS_USED
#endif
#endif

#if UM32_ICU_USE_TIM10
#if defined(UM32_TIM10_IS_USED)
#error "ICUD10 requires TIM10 but the timer is already used"
#else
#define UM32_TIM10_IS_USED
#endif
#endif

#if UM32_ICU_USE_TIM11
#if defined(UM32_TIM11_IS_USED)
#error "ICUD11 requires TIM11 but the timer is already used"
#else
#define UM32_TIM11_IS_USED
#endif
#endif

#if UM32_ICU_USE_TIM12
#if defined(UM32_TIM12_IS_USED)
#error "ICUD12 requires TIM12 but the timer is already used"
#else
#define UM32_TIM12_IS_USED
#endif
#endif

#if UM32_ICU_USE_TIM13
#if defined(UM32_TIM13_IS_USED)
#error "ICUD13 requires TIM13 but the timer is already used"
#else
#define UM32_TIM13_IS_USED
#endif
#endif

#if UM32_ICU_USE_TIM14
#if defined(UM32_TIM14_IS_USED)
#error "ICUD14 requires TIM14 but the timer is already used"
#else
#define UM32_TIM14_IS_USED
#endif
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   ICU driver mode.
 */
typedef enum {
  ICU_INPUT_ACTIVE_HIGH = 0,
  ICU_INPUT_ACTIVE_LOW  = 1
} icumode_t;

/**
 * @brief   ICU frequency type.
 */
typedef uint32_t icufreq_t;

/**
 * @brief   ICU channel type.
 */
typedef enum {
  ICU_CHANNEL_1 = 0,
  ICU_CHANNEL_2 = 1
} icuchannel_t;

/**
 * @brief   ICU counter type.
 */
typedef uint32_t icucnt_t;

/**
 * @brief   Driver configuration structure.
 */
typedef struct {
  /**
   * @brief   Driver mode.
   */
  icumode_t                 mode;
  /**
   * @brief   Timer clock in Hz.
   */
  icufreq_t                 frequency;
  /**
   * @brief   Callback for pulse width measurement.
   */
  icucallback_t             width_cb;
  /**
   * @brief   Callback for cycle period measurement.
   */
  icucallback_t             period_cb;
  /**
   * @brief   Callback for timer overflow.
   */
  icucallback_t             overflow_cb;
  /* End of the mandatory fields.*/
  /**
   * @brief   Timer input channel to be used (CH1 or CH2).
   */
  icuchannel_t              channel;
  /**
   * @brief   TIM DIER register initialization data (DMA bits only).
   */
  uint32_t                  dier;
  /**
   * @brief   TIM ARR register initialization data (0 defaults to 0xFFFFFFFFU).
   */
  uint32_t                  arr;
} ICUConfig;

/**
 * @brief   Structure representing an ICU driver.
 */
struct ICUDriver {
  /**
   * @brief   Driver state.
   */
  icustate_t                state;
  /**
   * @brief   Current configuration data.
   */
  const ICUConfig           *config;
#if defined(ICU_DRIVER_EXT_FIELDS)
  ICU_DRIVER_EXT_FIELDS
#endif
  /* End of the mandatory fields.*/
  /**
   * @brief   Timer base clock.
   */
  uint32_t                  clock;
  /**
   * @brief   Pointer to the TIMx registers block.
   */
  TIM_TypeDef               *tim;
  /**
   * @brief   CCR register used for width capture.
   */
  volatile uint32_t         *wccrp;
  /**
   * @brief   CCR register used for period capture.
   */
  volatile uint32_t         *pccrp;
};

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Returns the width of the latest pulse.
 */
#define icu_lld_get_width(icup) ((icucnt_t)(*((icup)->wccrp) + 1U))

/**
 * @brief   Returns the width of the latest cycle.
 */
#define icu_lld_get_period(icup) ((icucnt_t)(*((icup)->pccrp) + 1U))

/**
 * @brief   Check on notifications status.
 */
#define icu_lld_are_notifications_enabled(icup)                             \
  (bool)(((icup)->tim->DIER & UM32_TIM_DIER_IRQ_MASK) != 0U)

/**
 * @brief   Returns the TIM associated with an ICU.
 */
#define icu_lld_get_timer(icup) ((icup)->tim)

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if UM32_ICU_USE_TIM1 && !defined(__DOXYGEN__)
extern ICUDriver ICUD1;
#endif
#if UM32_ICU_USE_TIM2 && !defined(__DOXYGEN__)
extern ICUDriver ICUD2;
#endif
#if UM32_ICU_USE_TIM3 && !defined(__DOXYGEN__)
extern ICUDriver ICUD3;
#endif
#if UM32_ICU_USE_TIM4 && !defined(__DOXYGEN__)
extern ICUDriver ICUD4;
#endif
#if UM32_ICU_USE_TIM5 && !defined(__DOXYGEN__)
extern ICUDriver ICUD5;
#endif
#if UM32_ICU_USE_TIM8 && !defined(__DOXYGEN__)
extern ICUDriver ICUD8;
#endif
#if UM32_ICU_USE_TIM9 && !defined(__DOXYGEN__)
extern ICUDriver ICUD9;
#endif
#if UM32_ICU_USE_TIM10 && !defined(__DOXYGEN__)
extern ICUDriver ICUD10;
#endif
#if UM32_ICU_USE_TIM11 && !defined(__DOXYGEN__)
extern ICUDriver ICUD11;
#endif
#if UM32_ICU_USE_TIM12 && !defined(__DOXYGEN__)
extern ICUDriver ICUD12;
#endif
#if UM32_ICU_USE_TIM13 && !defined(__DOXYGEN__)
extern ICUDriver ICUD13;
#endif
#if UM32_ICU_USE_TIM14 && !defined(__DOXYGEN__)
extern ICUDriver ICUD14;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void icu_lld_init(void);
  void icu_lld_start(ICUDriver *icup);
  void icu_lld_stop(ICUDriver *icup);
  void icu_lld_start_capture(ICUDriver *icup);
  bool icu_lld_wait_capture(ICUDriver *icup);
  void icu_lld_stop_capture(ICUDriver *icup);
  void icu_lld_enable_notifications(ICUDriver *icup);
  void icu_lld_disable_notifications(ICUDriver *icup);
  void icu_lld_serve_interrupt(ICUDriver *icup);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_ICU == TRUE */

#endif /* HAL_ICU_LLD_H */

/** @} */
