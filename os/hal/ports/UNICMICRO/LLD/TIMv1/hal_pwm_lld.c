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
 * @file    TIMv1/hal_pwm_lld.c
 * @brief   UM324xF Classic HAL PWM subsystem low level driver source.
 *
 * @addtogroup PWM
 * @{
 */

#include "hal.h"

#if (HAL_USE_PWM == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

#if UM32_PWM_USE_TIM1 || defined(__DOXYGEN__)
PWMDriver PWMD1;
#endif
#if UM32_PWM_USE_TIM2 || defined(__DOXYGEN__)
PWMDriver PWMD2;
#endif
#if UM32_PWM_USE_TIM3 || defined(__DOXYGEN__)
PWMDriver PWMD3;
#endif
#if UM32_PWM_USE_TIM4 || defined(__DOXYGEN__)
PWMDriver PWMD4;
#endif
#if UM32_PWM_USE_TIM5 || defined(__DOXYGEN__)
PWMDriver PWMD5;
#endif
#if UM32_PWM_USE_TIM8 || defined(__DOXYGEN__)
PWMDriver PWMD8;
#endif
#if UM32_PWM_USE_TIM9 || defined(__DOXYGEN__)
PWMDriver PWMD9;
#endif
#if UM32_PWM_USE_TIM10 || defined(__DOXYGEN__)
PWMDriver PWMD10;
#endif
#if UM32_PWM_USE_TIM11 || defined(__DOXYGEN__)
PWMDriver PWMD11;
#endif
#if UM32_PWM_USE_TIM12 || defined(__DOXYGEN__)
PWMDriver PWMD12;
#endif
#if UM32_PWM_USE_TIM13 || defined(__DOXYGEN__)
PWMDriver PWMD13;
#endif
#if UM32_PWM_USE_TIM14 || defined(__DOXYGEN__)
PWMDriver PWMD14;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level PWM driver initialization.
 *
 * @notapi
 */
void pwm_lld_init(void) {

#if UM32_PWM_USE_TIM1
  pwmObjectInit(&PWMD1);
  PWMD1.channels = UM32_TIM1_CHANNELS;
  PWMD1.has_bdtr = true;
  PWMD1.tim      = TIM1;
#endif
#if UM32_PWM_USE_TIM2
  pwmObjectInit(&PWMD2);
  PWMD2.channels = UM32_TIM2_CHANNELS;
  PWMD2.has_bdtr = false;
  PWMD2.tim      = TIM2;
#endif
#if UM32_PWM_USE_TIM3
  pwmObjectInit(&PWMD3);
  PWMD3.channels = UM32_TIM3_CHANNELS;
  PWMD3.has_bdtr = false;
  PWMD3.tim      = TIM3;
#endif
#if UM32_PWM_USE_TIM4
  pwmObjectInit(&PWMD4);
  PWMD4.channels = UM32_TIM4_CHANNELS;
  PWMD4.has_bdtr = false;
  PWMD4.tim      = TIM4;
#endif
#if UM32_PWM_USE_TIM5
  pwmObjectInit(&PWMD5);
  PWMD5.channels = UM32_TIM5_CHANNELS;
  PWMD5.has_bdtr = false;
  PWMD5.tim      = TIM5;
#endif
#if UM32_PWM_USE_TIM8
  pwmObjectInit(&PWMD8);
  PWMD8.channels = UM32_TIM8_CHANNELS;
  PWMD8.has_bdtr = true;
  PWMD8.tim      = TIM8;
#endif
#if UM32_PWM_USE_TIM9
  pwmObjectInit(&PWMD9);
  PWMD9.channels = UM32_TIM9_CHANNELS;
  PWMD9.has_bdtr = false;
  PWMD9.tim      = TIM9;
#endif
#if UM32_PWM_USE_TIM10
  pwmObjectInit(&PWMD10);
  PWMD10.channels = UM32_TIM10_CHANNELS;
  PWMD10.has_bdtr = false;
  PWMD10.tim      = TIM10;
#endif
#if UM32_PWM_USE_TIM11
  pwmObjectInit(&PWMD11);
  PWMD11.channels = UM32_TIM11_CHANNELS;
  PWMD11.has_bdtr = false;
  PWMD11.tim      = TIM11;
#endif
#if UM32_PWM_USE_TIM12
  pwmObjectInit(&PWMD12);
  PWMD12.channels = UM32_TIM12_CHANNELS;
  PWMD12.has_bdtr = false;
  PWMD12.tim      = TIM12;
#endif
#if UM32_PWM_USE_TIM13
  pwmObjectInit(&PWMD13);
  PWMD13.channels = UM32_TIM13_CHANNELS;
  PWMD13.has_bdtr = false;
  PWMD13.tim      = TIM13;
#endif
#if UM32_PWM_USE_TIM14
  pwmObjectInit(&PWMD14);
  PWMD14.channels = UM32_TIM14_CHANNELS;
  PWMD14.has_bdtr = false;
  PWMD14.tim      = TIM14;
#endif
}

/**
 * @brief   Configures and activates the PWM peripheral.
 *
 * @param[in] pwmp      pointer to a @p PWMDriver object
 *
 * @notapi
 */
void pwm_lld_start(PWMDriver *pwmp) {
  uint32_t modes[4];
  uint32_t psc = 0U;
  uint32_t ccer;
  bool ok;

  if (pwmp->state == PWM_STOP) {
    if (false) {
    }
#if UM32_PWM_USE_TIM1
    else if (&PWMD1 == pwmp) {
      rcmEnableTIM1();
      rcmResetTIM1();
      pwmp->clock = UM32_TIMCLK2;
    }
#endif
#if UM32_PWM_USE_TIM2
    else if (&PWMD2 == pwmp) {
      rcmEnableTIM2();
      rcmResetTIM2();
      pwmp->clock = UM32_TIMCLK1;
    }
#endif
#if UM32_PWM_USE_TIM3
    else if (&PWMD3 == pwmp) {
      rcmEnableTIM3();
      rcmResetTIM3();
      pwmp->clock = UM32_TIMCLK1;
    }
#endif
#if UM32_PWM_USE_TIM4
    else if (&PWMD4 == pwmp) {
      rcmEnableTIM4();
      rcmResetTIM4();
      pwmp->clock = UM32_TIMCLK1;
    }
#endif
#if UM32_PWM_USE_TIM5
    else if (&PWMD5 == pwmp) {
      rcmEnableTIM5();
      rcmResetTIM5();
      pwmp->clock = UM32_TIMCLK1;
    }
#endif
#if UM32_PWM_USE_TIM8
    else if (&PWMD8 == pwmp) {
      rcmEnableTIM8();
      rcmResetTIM8();
      pwmp->clock = UM32_TIMCLK2;
    }
#endif
#if UM32_PWM_USE_TIM9
    else if (&PWMD9 == pwmp) {
      rcmEnableTIM9();
      rcmResetTIM9();
      pwmp->clock = UM32_TIMCLK2;
    }
#endif
#if UM32_PWM_USE_TIM10
    else if (&PWMD10 == pwmp) {
      rcmEnableTIM10();
      rcmResetTIM10();
      pwmp->clock = UM32_TIMCLK2;
    }
#endif
#if UM32_PWM_USE_TIM11
    else if (&PWMD11 == pwmp) {
      rcmEnableTIM11();
      rcmResetTIM11();
      pwmp->clock = UM32_TIMCLK2;
    }
#endif
#if UM32_PWM_USE_TIM12
    else if (&PWMD12 == pwmp) {
      rcmEnableTIM12();
      rcmResetTIM12();
      pwmp->clock = UM32_TIMCLK1;
    }
#endif
#if UM32_PWM_USE_TIM13
    else if (&PWMD13 == pwmp) {
      rcmEnableTIM13();
      rcmResetTIM13();
      pwmp->clock = UM32_TIMCLK1;
    }
#endif
#if UM32_PWM_USE_TIM14
    else if (&PWMD14 == pwmp) {
      rcmEnableTIM14();
      rcmResetTIM14();
      pwmp->clock = UM32_TIMCLK1;
    }
#endif
    else {
      osalDbgAssert(false, "invalid PWM instance");
    }
  }

  ok = um32_tim_calc_psc(pwmp->clock, pwmp->config->frequency, &psc);
  osalDbgAssert(ok && (pwmp->period > 0U), "invalid PWM configuration");

  modes[0] = pwmp->config->channels[0].mode;
  modes[1] = pwmp->config->channels[1].mode;
  modes[2] = pwmp->config->channels[2].mode;
  modes[3] = pwmp->config->channels[3].mode;
  ccer = um32_tim_pwm_build_ccer(modes, pwmp->has_bdtr,
                                 PWM_OUTPUT_MASK,
                                 PWM_OUTPUT_ACTIVE_HIGH,
                                 PWM_OUTPUT_ACTIVE_LOW);

  um32_tim_pwm_configure_hw(pwmp->tim, pwmp->has_bdtr, psc, pwmp->period,
                            pwmp->config->cr2, pwmp->config->bdtr,
                            pwmp->config->dier, 0U, ccer);
}

/**
 * @brief   Deactivates the PWM peripheral.
 *
 * @param[in] pwmp      pointer to a @p PWMDriver object
 *
 * @notapi
 */
void pwm_lld_stop(PWMDriver *pwmp) {

  if (pwmp->state == PWM_READY) {
    um32_tim_stop_hw(pwmp->tim, pwmp->has_bdtr);

    if (false) {
    }
#if UM32_PWM_USE_TIM1
    else if (&PWMD1 == pwmp) {
      rcmDisableTIM1();
    }
#endif
#if UM32_PWM_USE_TIM2
    else if (&PWMD2 == pwmp) {
      rcmDisableTIM2();
    }
#endif
#if UM32_PWM_USE_TIM3
    else if (&PWMD3 == pwmp) {
      rcmDisableTIM3();
    }
#endif
#if UM32_PWM_USE_TIM4
    else if (&PWMD4 == pwmp) {
      rcmDisableTIM4();
    }
#endif
#if UM32_PWM_USE_TIM5
    else if (&PWMD5 == pwmp) {
      rcmDisableTIM5();
    }
#endif
#if UM32_PWM_USE_TIM8
    else if (&PWMD8 == pwmp) {
      rcmDisableTIM8();
    }
#endif
#if UM32_PWM_USE_TIM9
    else if (&PWMD9 == pwmp) {
      rcmDisableTIM9();
    }
#endif
#if UM32_PWM_USE_TIM10
    else if (&PWMD10 == pwmp) {
      rcmDisableTIM10();
    }
#endif
#if UM32_PWM_USE_TIM11
    else if (&PWMD11 == pwmp) {
      rcmDisableTIM11();
    }
#endif
#if UM32_PWM_USE_TIM12
    else if (&PWMD12 == pwmp) {
      rcmDisableTIM12();
    }
#endif
#if UM32_PWM_USE_TIM13
    else if (&PWMD13 == pwmp) {
      rcmDisableTIM13();
    }
#endif
#if UM32_PWM_USE_TIM14
    else if (&PWMD14 == pwmp) {
      rcmDisableTIM14();
    }
#endif
    else {
      osalDbgAssert(false, "invalid PWM instance");
    }
  }
}

/**
 * @brief   Enables a PWM channel.
 */
void pwm_lld_enable_channel(PWMDriver *pwmp,
                            pwmchannel_t channel,
                            pwmcnt_t width) {

  *um32_tim_ccrp(pwmp->tim, (uint32_t)channel) = (uint32_t)width;
}

/**
 * @brief   Disables a PWM channel and its notification.
 */
void pwm_lld_disable_channel(PWMDriver *pwmp, pwmchannel_t channel) {

  *um32_tim_ccrp(pwmp->tim, (uint32_t)channel) = 0U;
  pwmp->tim->DIER &= ~(2UL << (uint32_t)channel);
}

/**
 * @brief   Enables the periodic activation edge notification.
 */
void pwm_lld_enable_periodic_notification(PWMDriver *pwmp) {
  uint32_t dier = pwmp->tim->DIER;

  if ((dier & TIM_DIER_UIE) == 0U) {
    pwmp->tim->SR   = ~TIM_SR_UIF;
    pwmp->tim->DIER = dier | TIM_DIER_UIE | UM32_TIM_DIER_CCOF_DISABLE_ALL;
  }
}

/**
 * @brief   Disables the periodic activation edge notification.
 */
void pwm_lld_disable_periodic_notification(PWMDriver *pwmp) {

  pwmp->tim->DIER &= ~TIM_DIER_UIE;
}

/**
 * @brief   Enables a channel de-activation edge notification.
 */
void pwm_lld_enable_channel_notification(PWMDriver *pwmp,
                                         pwmchannel_t channel) {
  uint32_t bit  = 2UL << (uint32_t)channel;
  uint32_t dier = pwmp->tim->DIER;

  if ((dier & bit) == 0U) {
    pwmp->tim->SR   = ~bit;
    pwmp->tim->DIER = dier | bit | UM32_TIM_DIER_CCOF_DISABLE_ALL;
  }
}

/**
 * @brief   Disables a channel de-activation edge notification.
 */
void pwm_lld_disable_channel_notification(PWMDriver *pwmp,
                                          pwmchannel_t channel) {

  pwmp->tim->DIER &= ~(2UL << (uint32_t)channel);
}

/**
 * @brief   Shared PWM IRQ handler.
 */
void pwm_lld_serve_interrupt(PWMDriver *pwmp) {
  uint32_t sr;

  sr  = pwmp->tim->SR;
  sr &= pwmp->tim->DIER & UM32_TIM_DIER_IRQ_MASK;
  pwmp->tim->SR = ~(sr | UM32_TIM_SR_CCOF_MASK);
  if (((sr & TIM_SR_CC1IF) != 0U) &&
      (pwmp->config->channels[0].callback != NULL)) {
    pwmp->config->channels[0].callback(pwmp);
  }
  if (((sr & TIM_SR_CC2IF) != 0U) &&
      (pwmp->config->channels[1].callback != NULL)) {
    pwmp->config->channels[1].callback(pwmp);
  }
  if (((sr & TIM_SR_CC3IF) != 0U) &&
      (pwmp->config->channels[2].callback != NULL)) {
    pwmp->config->channels[2].callback(pwmp);
  }
  if (((sr & TIM_SR_CC4IF) != 0U) &&
      (pwmp->config->channels[3].callback != NULL)) {
    pwmp->config->channels[3].callback(pwmp);
  }
  if (((sr & TIM_SR_UIF) != 0U) && (pwmp->config->callback != NULL)) {
    pwmp->config->callback(pwmp);
  }
}

#endif /* HAL_USE_PWM == TRUE */

/** @} */
