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
 * @file    TIMv1/hal_pwm_lld.h
 * @brief   UM324xF Classic HAL PWM subsystem low level driver header.
 *
 * @addtogroup PWM
 * @{
 */

#ifndef HAL_PWM_LLD_H
#define HAL_PWM_LLD_H

#include "um32_tim.h"

#if (HAL_USE_PWM == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Number of PWM channels per PWM driver.
 */
#define PWM_CHANNELS                        UM32_TIM_MAX_CHANNELS

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    UM324xF PWM configuration options
 * @{
 */
#if !defined(UM32_PWM_USE_TIM1) || defined(__DOXYGEN__)
#define UM32_PWM_USE_TIM1                   FALSE
#endif
#if !defined(UM32_PWM_USE_TIM2) || defined(__DOXYGEN__)
#define UM32_PWM_USE_TIM2                   FALSE
#endif
#if !defined(UM32_PWM_USE_TIM3) || defined(__DOXYGEN__)
#define UM32_PWM_USE_TIM3                   FALSE
#endif
#if !defined(UM32_PWM_USE_TIM4) || defined(__DOXYGEN__)
#define UM32_PWM_USE_TIM4                   FALSE
#endif
#if !defined(UM32_PWM_USE_TIM5) || defined(__DOXYGEN__)
#define UM32_PWM_USE_TIM5                   FALSE
#endif
#if !defined(UM32_PWM_USE_TIM8) || defined(__DOXYGEN__)
#define UM32_PWM_USE_TIM8                   FALSE
#endif
#if !defined(UM32_PWM_USE_TIM9) || defined(__DOXYGEN__)
#define UM32_PWM_USE_TIM9                   FALSE
#endif
#if !defined(UM32_PWM_USE_TIM10) || defined(__DOXYGEN__)
#define UM32_PWM_USE_TIM10                  FALSE
#endif
#if !defined(UM32_PWM_USE_TIM11) || defined(__DOXYGEN__)
#define UM32_PWM_USE_TIM11                  FALSE
#endif
#if !defined(UM32_PWM_USE_TIM12) || defined(__DOXYGEN__)
#define UM32_PWM_USE_TIM12                  FALSE
#endif
#if !defined(UM32_PWM_USE_TIM13) || defined(__DOXYGEN__)
#define UM32_PWM_USE_TIM13                  FALSE
#endif
#if !defined(UM32_PWM_USE_TIM14) || defined(__DOXYGEN__)
#define UM32_PWM_USE_TIM14                  FALSE
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if !UM32_PWM_USE_TIM1  && !UM32_PWM_USE_TIM2  &&                           \
    !UM32_PWM_USE_TIM3  && !UM32_PWM_USE_TIM4  &&                           \
    !UM32_PWM_USE_TIM5  && !UM32_PWM_USE_TIM8  &&                           \
    !UM32_PWM_USE_TIM9  && !UM32_PWM_USE_TIM10 &&                           \
    !UM32_PWM_USE_TIM11 && !UM32_PWM_USE_TIM12 &&                           \
    !UM32_PWM_USE_TIM13 && !UM32_PWM_USE_TIM14
#error "PWM driver activated but no TIM peripheral assigned"
#endif

#if UM32_PWM_USE_TIM1
#if defined(UM32_TIM1_IS_USED)
#error "PWMD1 requires TIM1 but the timer is already used"
#else
#define UM32_TIM1_IS_USED
#endif
#endif

#if UM32_PWM_USE_TIM2
#if defined(UM32_TIM2_IS_USED)
#error "PWMD2 requires TIM2 but the timer is already used"
#else
#define UM32_TIM2_IS_USED
#endif
#endif

#if UM32_PWM_USE_TIM3
#if defined(UM32_TIM3_IS_USED)
#error "PWMD3 requires TIM3 but the timer is already used"
#else
#define UM32_TIM3_IS_USED
#endif
#endif

#if UM32_PWM_USE_TIM4
#if defined(UM32_TIM4_IS_USED)
#error "PWMD4 requires TIM4 but the timer is already used"
#else
#define UM32_TIM4_IS_USED
#endif
#endif

#if UM32_PWM_USE_TIM5
#if defined(UM32_TIM5_IS_USED)
#error "PWMD5 requires TIM5 but the timer is already used"
#else
#define UM32_TIM5_IS_USED
#endif
#endif

#if UM32_PWM_USE_TIM8
#if defined(UM32_TIM8_IS_USED)
#error "PWMD8 requires TIM8 but the timer is already used"
#else
#define UM32_TIM8_IS_USED
#endif
#endif

#if UM32_PWM_USE_TIM9
#if defined(UM32_TIM9_IS_USED)
#error "PWMD9 requires TIM9 but the timer is already used"
#else
#define UM32_TIM9_IS_USED
#endif
#endif

#if UM32_PWM_USE_TIM10
#if defined(UM32_TIM10_IS_USED)
#error "PWMD10 requires TIM10 but the timer is already used"
#else
#define UM32_TIM10_IS_USED
#endif
#endif

#if UM32_PWM_USE_TIM11
#if defined(UM32_TIM11_IS_USED)
#error "PWMD11 requires TIM11 but the timer is already used"
#else
#define UM32_TIM11_IS_USED
#endif
#endif

#if UM32_PWM_USE_TIM12
#if defined(UM32_TIM12_IS_USED)
#error "PWMD12 requires TIM12 but the timer is already used"
#else
#define UM32_TIM12_IS_USED
#endif
#endif

#if UM32_PWM_USE_TIM13
#if defined(UM32_TIM13_IS_USED)
#error "PWMD13 requires TIM13 but the timer is already used"
#else
#define UM32_TIM13_IS_USED
#endif
#endif

#if UM32_PWM_USE_TIM14
#if defined(UM32_TIM14_IS_USED)
#error "PWMD14 requires TIM14 but the timer is already used"
#else
#define UM32_TIM14_IS_USED
#endif
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Type of a PWM mode.
 */
typedef uint32_t pwmmode_t;

/**
 * @brief   Type of a PWM channel.
 */
typedef uint8_t pwmchannel_t;

/**
 * @brief   Type of a channels mask.
 */
typedef uint32_t pwmchnmsk_t;

/**
 * @brief   Type of a PWM counter.
 */
typedef uint32_t pwmcnt_t;

/**
 * @brief   Type of a PWM driver channel configuration structure.
 */
typedef struct {
  /**
   * @brief   Channel active logic level.
   */
  pwmmode_t                 mode;
  /**
   * @brief   Channel callback pointer.
   */
  pwmcallback_t             callback;
} PWMChannelConfig;

/**
 * @brief   Type of a PWM driver configuration structure.
 */
typedef struct {
  /**
   * @brief   Timer clock in Hz.
   */
  uint32_t                  frequency;
  /**
   * @brief   PWM period in ticks.
   */
  pwmcnt_t                  period;
  /**
   * @brief   Periodic callback pointer.
   */
  pwmcallback_t             callback;
  /**
   * @brief   Channels configurations.
   */
  PWMChannelConfig          channels[PWM_CHANNELS];
  /* End of the mandatory fields.*/
  /**
   * @brief   TIM CR2 register initialization data.
   */
  uint32_t                  cr2;
  /**
   * @brief   TIM BDTR register initialization data (TIM1 and TIM8 only).
   */
  uint32_t                  bdtr;
  /**
   * @brief   TIM DIER register initialization data (DMA bits only).
   */
  uint32_t                  dier;
} PWMConfig;

/**
 * @brief   Structure representing a PWM driver.
 */
struct PWMDriver {
  /**
   * @brief   Driver state.
   */
  pwmstate_t                state;
  /**
   * @brief   Current driver configuration data.
   */
  const PWMConfig           *config;
  /**
   * @brief   Current PWM period in ticks.
   */
  pwmcnt_t                  period;
  /**
   * @brief   Mask of the enabled channels.
   */
  pwmchnmsk_t               enabled;
  /**
   * @brief   Number of channels in this instance.
   */
  pwmchannel_t              channels;
#if defined(PWM_DRIVER_EXT_FIELDS)
  PWM_DRIVER_EXT_FIELDS
#endif
  /* End of the mandatory fields.*/
  /**
   * @brief   Timer base clock.
   */
  uint32_t                  clock;
  /**
   * @brief   Presence of BDTR register.
   */
  bool                      has_bdtr;
  /**
   * @brief   Pointer to the TIMx registers block.
   */
  TIM_TypeDef               *tim;
};

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Changes the period of the PWM peripheral.
 */
#define pwm_lld_change_period(pwmp, period)                                 \
  ((pwmp)->tim->ARR = (uint32_t)((period) - 1U))

/**
 * @brief   Returns the TIM associated with a PWM.
 */
#define pwm_lld_get_timer(pwmp) ((pwmp)->tim)

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if UM32_PWM_USE_TIM1 && !defined(__DOXYGEN__)
extern PWMDriver PWMD1;
#endif
#if UM32_PWM_USE_TIM2 && !defined(__DOXYGEN__)
extern PWMDriver PWMD2;
#endif
#if UM32_PWM_USE_TIM3 && !defined(__DOXYGEN__)
extern PWMDriver PWMD3;
#endif
#if UM32_PWM_USE_TIM4 && !defined(__DOXYGEN__)
extern PWMDriver PWMD4;
#endif
#if UM32_PWM_USE_TIM5 && !defined(__DOXYGEN__)
extern PWMDriver PWMD5;
#endif
#if UM32_PWM_USE_TIM8 && !defined(__DOXYGEN__)
extern PWMDriver PWMD8;
#endif
#if UM32_PWM_USE_TIM9 && !defined(__DOXYGEN__)
extern PWMDriver PWMD9;
#endif
#if UM32_PWM_USE_TIM10 && !defined(__DOXYGEN__)
extern PWMDriver PWMD10;
#endif
#if UM32_PWM_USE_TIM11 && !defined(__DOXYGEN__)
extern PWMDriver PWMD11;
#endif
#if UM32_PWM_USE_TIM12 && !defined(__DOXYGEN__)
extern PWMDriver PWMD12;
#endif
#if UM32_PWM_USE_TIM13 && !defined(__DOXYGEN__)
extern PWMDriver PWMD13;
#endif
#if UM32_PWM_USE_TIM14 && !defined(__DOXYGEN__)
extern PWMDriver PWMD14;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void pwm_lld_init(void);
  void pwm_lld_start(PWMDriver *pwmp);
  void pwm_lld_stop(PWMDriver *pwmp);
  void pwm_lld_enable_channel(PWMDriver *pwmp,
                              pwmchannel_t channel,
                              pwmcnt_t width);
  void pwm_lld_disable_channel(PWMDriver *pwmp, pwmchannel_t channel);
  void pwm_lld_enable_periodic_notification(PWMDriver *pwmp);
  void pwm_lld_disable_periodic_notification(PWMDriver *pwmp);
  void pwm_lld_enable_channel_notification(PWMDriver *pwmp,
                                           pwmchannel_t channel);
  void pwm_lld_disable_channel_notification(PWMDriver *pwmp,
                                            pwmchannel_t channel);
  void pwm_lld_serve_interrupt(PWMDriver *pwmp);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_PWM == TRUE */

#endif /* HAL_PWM_LLD_H */

/** @} */
