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
 * @brief   UM324xF XHAL PWM subsystem low level driver source.
 *
 * @addtogroup HAL_PWM
 * @{
 */

#include "hal.h"

#if (HAL_USE_PWM == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

static const hal_pwm_config_t pwm_default_config = {
  .frequency      = 1000000U,
  .period         = 1000U,
  .enabled_events = 0U,
  .channels       = {
    { .mode = PWM_OUTPUT_DISABLED },
    { .mode = PWM_OUTPUT_DISABLED },
    { .mode = PWM_OUTPUT_DISABLED },
    { .mode = PWM_OUTPUT_DISABLED }
  },
  .cr2            = 0U,
  .bdtr           = 0U,
  .dier           = 0U
};

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

#if UM32_PWM_USE_TIM1 || defined(__DOXYGEN__)
hal_pwm_driver_c PWMD1;
#endif
#if UM32_PWM_USE_TIM2 || defined(__DOXYGEN__)
hal_pwm_driver_c PWMD2;
#endif
#if UM32_PWM_USE_TIM3 || defined(__DOXYGEN__)
hal_pwm_driver_c PWMD3;
#endif
#if UM32_PWM_USE_TIM4 || defined(__DOXYGEN__)
hal_pwm_driver_c PWMD4;
#endif
#if UM32_PWM_USE_TIM5 || defined(__DOXYGEN__)
hal_pwm_driver_c PWMD5;
#endif
#if UM32_PWM_USE_TIM8 || defined(__DOXYGEN__)
hal_pwm_driver_c PWMD8;
#endif
#if UM32_PWM_USE_TIM9 || defined(__DOXYGEN__)
hal_pwm_driver_c PWMD9;
#endif
#if UM32_PWM_USE_TIM10 || defined(__DOXYGEN__)
hal_pwm_driver_c PWMD10;
#endif
#if UM32_PWM_USE_TIM11 || defined(__DOXYGEN__)
hal_pwm_driver_c PWMD11;
#endif
#if UM32_PWM_USE_TIM12 || defined(__DOXYGEN__)
hal_pwm_driver_c PWMD12;
#endif
#if UM32_PWM_USE_TIM13 || defined(__DOXYGEN__)
hal_pwm_driver_c PWMD13;
#endif
#if UM32_PWM_USE_TIM14 || defined(__DOXYGEN__)
hal_pwm_driver_c PWMD14;
#endif

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Converts XHAL PWM event flags to @p TIM_DIER interrupt bits.
 */
static uint32_t pwm_lld_events_to_dier(pwm_events_t events) {
  uint32_t dier = 0U;

  if ((events & PWM_EVENT_PERIOD) != 0U) {
    dier |= TIM_DIER_UIE;
  }
  if ((events & PWM_EVENT_CHANNEL(0U)) != 0U) {
    dier |= TIM_DIER_CC1IE;
  }
  if ((events & PWM_EVENT_CHANNEL(1U)) != 0U) {
    dier |= TIM_DIER_CC2IE;
  }
  if ((events & PWM_EVENT_CHANNEL(2U)) != 0U) {
    dier |= TIM_DIER_CC3IE;
  }
  if ((events & PWM_EVENT_CHANNEL(3U)) != 0U) {
    dier |= TIM_DIER_CC4IE;
  }

  return dier;
}

/**
 * @brief   Converts XHAL PWM event flags to @p TIM_SR status bits.
 */
static uint32_t pwm_lld_events_to_sr(pwm_events_t events) {
  uint32_t sr = 0U;

  if ((events & PWM_EVENT_PERIOD) != 0U) {
    sr |= TIM_SR_UIF;
  }
  if ((events & PWM_EVENT_CHANNEL(0U)) != 0U) {
    sr |= TIM_SR_CC1IF;
  }
  if ((events & PWM_EVENT_CHANNEL(1U)) != 0U) {
    sr |= TIM_SR_CC2IF;
  }
  if ((events & PWM_EVENT_CHANNEL(2U)) != 0U) {
    sr |= TIM_SR_CC3IF;
  }
  if ((events & PWM_EVENT_CHANNEL(3U)) != 0U) {
    sr |= TIM_SR_CC4IF;
  }

  return sr;
}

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
 */
msg_t pwm_lld_start(hal_pwm_driver_c *pwmp) {
  const hal_pwm_config_t *cfg;
  uint32_t modes[4];
  uint32_t psc = 0U;
  uint32_t ccer, irq_dier;

  cfg = (const hal_pwm_config_t *)pwmp->config;
  if (cfg == NULL) {
    cfg = pwm_lld_selcfg(pwmp, 0U);
  }
  if ((cfg == NULL) || (cfg->frequency == 0U) || (cfg->period == 0U)) {
    return HAL_RET_CONFIG_ERROR;
  }

  pwmp->config         = cfg;
  pwmp->period         = cfg->period;
  pwmp->enabled_events = cfg->enabled_events;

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
    chDbgAssert(false, "invalid PWM instance");
    return HAL_RET_NO_RESOURCE;
  }

  if (!um32_tim_calc_psc(pwmp->clock, cfg->frequency, &psc)) {
    pwm_lld_stop(pwmp);
    return HAL_RET_CONFIG_ERROR;
  }

  modes[0] = cfg->channels[0].mode;
  modes[1] = cfg->channels[1].mode;
  modes[2] = cfg->channels[2].mode;
  modes[3] = cfg->channels[3].mode;
  ccer = um32_tim_pwm_build_ccer(modes, pwmp->has_bdtr,
                                 PWM_OUTPUT_MASK,
                                 PWM_OUTPUT_ACTIVE_HIGH,
                                 PWM_OUTPUT_ACTIVE_LOW);
  irq_dier = pwm_lld_events_to_dier(cfg->enabled_events);

  um32_tim_pwm_configure_hw(pwmp->tim, pwmp->has_bdtr, psc, cfg->period,
                            cfg->cr2, cfg->bdtr, cfg->dier, irq_dier, ccer);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the PWM peripheral.
 */
void pwm_lld_stop(hal_pwm_driver_c *pwmp) {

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
    chDbgAssert(false, "invalid PWM instance");
  }
}

/**
 * @brief   Validates and applies a PWM configuration.
 */
const hal_pwm_config_t *pwm_lld_setcfg(hal_pwm_driver_c *pwmp,
                                       const hal_pwm_config_t *config) {

  if (config == NULL) {
    return pwm_lld_selcfg(pwmp, 0U);
  }

  if ((config->frequency == 0U) || (config->period == 0U)) {
    return NULL;
  }

  return config;
}

/**
 * @brief   Selects a pre-defined PWM configuration.
 */
const hal_pwm_config_t *pwm_lld_selcfg(hal_pwm_driver_c *pwmp,
                                       unsigned cfgnum) {
#if PWM_USE_CONFIGURATIONS == TRUE
  extern const pwm_configurations_t pwm_configurations;

  if (cfgnum >= pwm_configurations.cfgsnum) {
    return NULL;
  }

  return pwm_lld_setcfg(pwmp, &pwm_configurations.cfgs[cfgnum]);
#else

  (void)pwmp;

  if (cfgnum != 0U) {
    return NULL;
  }

  return &pwm_default_config;
#endif
}

/**
 * @brief   Low level callback configuration hook.
 */
void pwm_lld_set_callback(hal_pwm_driver_c *pwmp, drv_cb_t cb) {

  (void)pwmp;
  (void)cb;
}

/**
 * @brief   Enables a PWM channel.
 */
void pwm_lld_enable_channel(hal_pwm_driver_c *pwmp,
                            pwmchannel_t channel,
                            pwmcnt_t width) {

  *um32_tim_ccrp(pwmp->tim, (uint32_t)channel) = (uint32_t)width;
}

/**
 * @brief   Disables a PWM channel and its notification.
 */
void pwm_lld_disable_channel(hal_pwm_driver_c *pwmp, pwmchannel_t channel) {

  *um32_tim_ccrp(pwmp->tim, (uint32_t)channel) = 0U;
  pwm_lld_disable_events(pwmp, PWM_EVENT_CHANNEL(channel));
}

/**
 * @brief   Enables PWM event notifications.
 */
void pwm_lld_enable_events(hal_pwm_driver_c *pwmp, pwm_events_t events) {
  uint32_t sr, dier;

  chDbgAssert((events & ~PWM_EVENT_ALL) == 0U, "unsupported events");

  sr   = pwm_lld_events_to_sr(events);
  dier = pwm_lld_events_to_dier(events);
  if (dier != 0U) {
    pwmp->tim->SR    = ~sr;
    pwmp->tim->DIER |= dier | UM32_TIM_DIER_CCOF_DISABLE_ALL;
  }
}

/**
 * @brief   Disables PWM event notifications.
 */
void pwm_lld_disable_events(hal_pwm_driver_c *pwmp, pwm_events_t events) {
  uint32_t dier;

  dier = pwm_lld_events_to_dier(events);
  pwmp->tim->DIER &= ~dier;
}

/**
 * @brief   Shared PWM IRQ handler.
 */
void pwm_lld_serve_interrupt(hal_pwm_driver_c *pwmp) {
  pwm_events_t events = 0U;
  uint32_t sr;

  sr  = pwmp->tim->SR;
  sr &= pwmp->tim->DIER & UM32_TIM_DIER_IRQ_MASK;
  pwmp->tim->SR = ~(sr | UM32_TIM_SR_CCOF_MASK);

  if ((sr & TIM_SR_CC1IF) != 0U) {
    events |= PWM_EVENT_CHANNEL(0U);
  }
  if ((sr & TIM_SR_CC2IF) != 0U) {
    events |= PWM_EVENT_CHANNEL(1U);
  }
  if ((sr & TIM_SR_CC3IF) != 0U) {
    events |= PWM_EVENT_CHANNEL(2U);
  }
  if ((sr & TIM_SR_CC4IF) != 0U) {
    events |= PWM_EVENT_CHANNEL(3U);
  }
  if ((sr & TIM_SR_UIF) != 0U) {
    events |= PWM_EVENT_PERIOD;
  }

  if (events != 0U) {
    _pwm_isr_invoke_cb(pwmp, events);
  }
}

#endif /* HAL_USE_PWM == TRUE */

/** @} */
