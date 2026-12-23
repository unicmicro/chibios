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
 * @file    TIMv1/hal_icu_lld.c
 * @brief   UM324xF XHAL ICU subsystem low level driver source.
 *
 * @addtogroup HAL_ICU
 * @{
 */

#include "hal.h"

#if (HAL_USE_ICU == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

static const hal_icu_config_t icu_default_config = {
  .mode           = ICU_INPUT_ACTIVE_HIGH,
  .frequency      = 1000000U,
  .enabled_events = 0U,
  .channel        = ICU_CHANNEL_1,
  .dier           = 0U,
  .arr            = 0xFFFFFFFFUL
};

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

#if UM32_ICU_USE_TIM1 || defined(__DOXYGEN__)
hal_icu_driver_c ICUD1;
#endif
#if UM32_ICU_USE_TIM2 || defined(__DOXYGEN__)
hal_icu_driver_c ICUD2;
#endif
#if UM32_ICU_USE_TIM3 || defined(__DOXYGEN__)
hal_icu_driver_c ICUD3;
#endif
#if UM32_ICU_USE_TIM4 || defined(__DOXYGEN__)
hal_icu_driver_c ICUD4;
#endif
#if UM32_ICU_USE_TIM5 || defined(__DOXYGEN__)
hal_icu_driver_c ICUD5;
#endif
#if UM32_ICU_USE_TIM8 || defined(__DOXYGEN__)
hal_icu_driver_c ICUD8;
#endif
#if UM32_ICU_USE_TIM9 || defined(__DOXYGEN__)
hal_icu_driver_c ICUD9;
#endif
#if UM32_ICU_USE_TIM10 || defined(__DOXYGEN__)
hal_icu_driver_c ICUD10;
#endif
#if UM32_ICU_USE_TIM11 || defined(__DOXYGEN__)
hal_icu_driver_c ICUD11;
#endif
#if UM32_ICU_USE_TIM12 || defined(__DOXYGEN__)
hal_icu_driver_c ICUD12;
#endif
#if UM32_ICU_USE_TIM13 || defined(__DOXYGEN__)
hal_icu_driver_c ICUD13;
#endif
#if UM32_ICU_USE_TIM14 || defined(__DOXYGEN__)
hal_icu_driver_c ICUD14;
#endif

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Validates an XHAL ICU configuration structure.
 */
static bool icu_lld_validate_config(const hal_icu_config_t *cfg) {

  return (bool)(((cfg->mode == ICU_INPUT_ACTIVE_HIGH) ||
                 (cfg->mode == ICU_INPUT_ACTIVE_LOW)) &&
                ((cfg->channel == ICU_CHANNEL_1) ||
                 (cfg->channel == ICU_CHANNEL_2)) &&
                (cfg->frequency != 0U));
}

/**
 * @brief   Maps XHAL ICU event flags to @p TIM_DIER interrupt bits.
 */
static uint32_t icu_lld_events_to_dier(const hal_icu_config_t *cfg,
                                       icu_events_t events) {
  uint32_t dier = 0U;

  if ((events & ICU_EVENT_OVERFLOW) != 0U) {
    dier |= TIM_DIER_UIE;
  }

  if (cfg->channel == ICU_CHANNEL_1) {
    if ((events & ICU_EVENT_PERIOD) != 0U) {
      dier |= TIM_DIER_CC1IE;
    }
    if ((events & ICU_EVENT_WIDTH) != 0U) {
      dier |= TIM_DIER_CC2IE;
    }
  }
  else {
    if ((events & ICU_EVENT_WIDTH) != 0U) {
      dier |= TIM_DIER_CC1IE;
    }
    if ((events & ICU_EVENT_PERIOD) != 0U) {
      dier |= TIM_DIER_CC2IE;
    }
  }

  return dier;
}

/**
 * @brief   Polls for the next period capture edge or counter overflow.
 */
static bool icu_lld_wait_edge(hal_icu_driver_c *icup) {
  const hal_icu_config_t *cfg = (const hal_icu_config_t *)icup->config;
  uint32_t sr;
  bool result;

  chSysUnlock();

  if (cfg->channel == ICU_CHANNEL_1) {
    while (((sr = icup->tim->SR) & (TIM_SR_CC1IF | TIM_SR_UIF)) == 0U) {
    }
  }
  else {
    while (((sr = icup->tim->SR) & (TIM_SR_CC2IF | TIM_SR_UIF)) == 0U) {
    }
  }

  result = (bool)((sr & TIM_SR_UIF) != 0U);

  chSysLock();

  icup->tim->SR = ~(TIM_SR_CC1IF | TIM_SR_CC2IF |
                    TIM_SR_UIF | UM32_TIM_SR_CCOF_MASK);

  return result;
}

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level ICU driver initialization.
 *
 * @notapi
 */
void icu_lld_init(void) {

#if UM32_ICU_USE_TIM1
  icuObjectInit(&ICUD1);
  ICUD1.tim = TIM1;
#endif
#if UM32_ICU_USE_TIM2
  icuObjectInit(&ICUD2);
  ICUD2.tim = TIM2;
#endif
#if UM32_ICU_USE_TIM3
  icuObjectInit(&ICUD3);
  ICUD3.tim = TIM3;
#endif
#if UM32_ICU_USE_TIM4
  icuObjectInit(&ICUD4);
  ICUD4.tim = TIM4;
#endif
#if UM32_ICU_USE_TIM5
  icuObjectInit(&ICUD5);
  ICUD5.tim = TIM5;
#endif
#if UM32_ICU_USE_TIM8
  icuObjectInit(&ICUD8);
  ICUD8.tim = TIM8;
#endif
#if UM32_ICU_USE_TIM9
  icuObjectInit(&ICUD9);
  ICUD9.tim = TIM9;
#endif
#if UM32_ICU_USE_TIM10
  icuObjectInit(&ICUD10);
  ICUD10.tim = TIM10;
#endif
#if UM32_ICU_USE_TIM11
  icuObjectInit(&ICUD11);
  ICUD11.tim = TIM11;
#endif
#if UM32_ICU_USE_TIM12
  icuObjectInit(&ICUD12);
  ICUD12.tim = TIM12;
#endif
#if UM32_ICU_USE_TIM13
  icuObjectInit(&ICUD13);
  ICUD13.tim = TIM13;
#endif
#if UM32_ICU_USE_TIM14
  icuObjectInit(&ICUD14);
  ICUD14.tim = TIM14;
#endif
}

/**
 * @brief   Configures and activates the ICU peripheral.
 */
msg_t icu_lld_start(hal_icu_driver_c *icup) {
  const hal_icu_config_t *cfg;
  uint32_t psc = 0U;
  uint32_t irq_dier;

  cfg = (const hal_icu_config_t *)icup->config;
  if (cfg == NULL) {
    cfg = icu_lld_selcfg(icup, 0U);
  }
  if ((cfg == NULL) || !icu_lld_validate_config(cfg)) {
    return HAL_RET_CONFIG_ERROR;
  }

  icup->config         = cfg;
  icup->enabled_events = cfg->enabled_events;

  if (false) {
  }
#if UM32_ICU_USE_TIM1
  else if (&ICUD1 == icup) {
    rcmEnableTIM1();
    rcmResetTIM1();
    icup->clock = UM32_TIMCLK2;
  }
#endif
#if UM32_ICU_USE_TIM2
  else if (&ICUD2 == icup) {
    rcmEnableTIM2();
    rcmResetTIM2();
    icup->clock = UM32_TIMCLK1;
  }
#endif
#if UM32_ICU_USE_TIM3
  else if (&ICUD3 == icup) {
    rcmEnableTIM3();
    rcmResetTIM3();
    icup->clock = UM32_TIMCLK1;
  }
#endif
#if UM32_ICU_USE_TIM4
  else if (&ICUD4 == icup) {
    rcmEnableTIM4();
    rcmResetTIM4();
    icup->clock = UM32_TIMCLK1;
  }
#endif
#if UM32_ICU_USE_TIM5
  else if (&ICUD5 == icup) {
    rcmEnableTIM5();
    rcmResetTIM5();
    icup->clock = UM32_TIMCLK1;
  }
#endif
#if UM32_ICU_USE_TIM8
  else if (&ICUD8 == icup) {
    rcmEnableTIM8();
    rcmResetTIM8();
    icup->clock = UM32_TIMCLK2;
  }
#endif
#if UM32_ICU_USE_TIM9
  else if (&ICUD9 == icup) {
    rcmEnableTIM9();
    rcmResetTIM9();
    icup->clock = UM32_TIMCLK2;
  }
#endif
#if UM32_ICU_USE_TIM10
  else if (&ICUD10 == icup) {
    rcmEnableTIM10();
    rcmResetTIM10();
    icup->clock = UM32_TIMCLK2;
  }
#endif
#if UM32_ICU_USE_TIM11
  else if (&ICUD11 == icup) {
    rcmEnableTIM11();
    rcmResetTIM11();
    icup->clock = UM32_TIMCLK2;
  }
#endif
#if UM32_ICU_USE_TIM12
  else if (&ICUD12 == icup) {
    rcmEnableTIM12();
    rcmResetTIM12();
    icup->clock = UM32_TIMCLK1;
  }
#endif
#if UM32_ICU_USE_TIM13
  else if (&ICUD13 == icup) {
    rcmEnableTIM13();
    rcmResetTIM13();
    icup->clock = UM32_TIMCLK1;
  }
#endif
#if UM32_ICU_USE_TIM14
  else if (&ICUD14 == icup) {
    rcmEnableTIM14();
    rcmResetTIM14();
    icup->clock = UM32_TIMCLK1;
  }
#endif
  else {
    chDbgAssert(false, "invalid ICU instance");
    return HAL_RET_NO_RESOURCE;
  }

  if (!um32_tim_calc_psc(icup->clock, cfg->frequency, &psc)) {
    icu_lld_stop(icup);
    return HAL_RET_CONFIG_ERROR;
  }

  irq_dier = icu_lld_events_to_dier(cfg, icup->enabled_events);
  um32_tim_icu_configure_hw(icup->tim, psc, cfg->arr, cfg->dier, irq_dier,
                            (bool)(cfg->channel == ICU_CHANNEL_2),
                            (bool)(cfg->mode == ICU_INPUT_ACTIVE_LOW),
                            &icup->wccrp, &icup->pccrp);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the ICU peripheral.
 */
void icu_lld_stop(hal_icu_driver_c *icup) {

  um32_tim_stop_hw(icup->tim, false);

  if (false) {
  }
#if UM32_ICU_USE_TIM1
  else if (&ICUD1 == icup) {
    rcmDisableTIM1();
  }
#endif
#if UM32_ICU_USE_TIM2
  else if (&ICUD2 == icup) {
    rcmDisableTIM2();
  }
#endif
#if UM32_ICU_USE_TIM3
  else if (&ICUD3 == icup) {
    rcmDisableTIM3();
  }
#endif
#if UM32_ICU_USE_TIM4
  else if (&ICUD4 == icup) {
    rcmDisableTIM4();
  }
#endif
#if UM32_ICU_USE_TIM5
  else if (&ICUD5 == icup) {
    rcmDisableTIM5();
  }
#endif
#if UM32_ICU_USE_TIM8
  else if (&ICUD8 == icup) {
    rcmDisableTIM8();
  }
#endif
#if UM32_ICU_USE_TIM9
  else if (&ICUD9 == icup) {
    rcmDisableTIM9();
  }
#endif
#if UM32_ICU_USE_TIM10
  else if (&ICUD10 == icup) {
    rcmDisableTIM10();
  }
#endif
#if UM32_ICU_USE_TIM11
  else if (&ICUD11 == icup) {
    rcmDisableTIM11();
  }
#endif
#if UM32_ICU_USE_TIM12
  else if (&ICUD12 == icup) {
    rcmDisableTIM12();
  }
#endif
#if UM32_ICU_USE_TIM13
  else if (&ICUD13 == icup) {
    rcmDisableTIM13();
  }
#endif
#if UM32_ICU_USE_TIM14
  else if (&ICUD14 == icup) {
    rcmDisableTIM14();
  }
#endif
  else {
    chDbgAssert(false, "invalid ICU instance");
  }
}

/**
 * @brief   Validates and applies an ICU configuration.
 */
const hal_icu_config_t *icu_lld_setcfg(hal_icu_driver_c *icup,
                                       const hal_icu_config_t *config) {

  if (config == NULL) {
    return icu_lld_selcfg(icup, 0U);
  }

  if (!icu_lld_validate_config(config)) {
    return NULL;
  }

  return config;
}

/**
 * @brief   Selects a pre-defined ICU configuration.
 */
const hal_icu_config_t *icu_lld_selcfg(hal_icu_driver_c *icup,
                                       unsigned cfgnum) {
#if ICU_USE_CONFIGURATIONS == TRUE
  extern const icu_configurations_t icu_configurations;

  if (cfgnum >= icu_configurations.cfgsnum) {
    return NULL;
  }

  return icu_lld_setcfg(icup, &icu_configurations.cfgs[cfgnum]);
#else

  (void)icup;

  if (cfgnum != 0U) {
    return NULL;
  }

  return &icu_default_config;
#endif
}

/**
 * @brief   Low level callback configuration hook.
 */
void icu_lld_set_callback(hal_icu_driver_c *icup, drv_cb_t cb) {

  (void)icup;
  (void)cb;
}

/**
 * @brief   Starts the input capture.
 */
void icu_lld_start_capture(hal_icu_driver_c *icup) {

  icup->tim->EGR = TIM_EGR_UG;
  icup->tim->SR  = 0U;
  icup->tim->CR1 = TIM_CR1_URS | TIM_CR1_CEN;
}

/**
 * @brief   Waits for a completed capture.
 */
bool icu_lld_wait_capture(hal_icu_driver_c *icup) {

  if (icup->state == ICU_WAITING) {
    if (icu_lld_wait_edge(icup)) {
      return true;
    }
  }

  return icu_lld_wait_edge(icup);
}

/**
 * @brief   Stops the input capture.
 */
void icu_lld_stop_capture(hal_icu_driver_c *icup) {

  icup->tim->CR1  = 0U;
  icup->tim->DIER = (icup->tim->DIER & ~UM32_TIM_DIER_IRQ_MASK) |
                    UM32_TIM_DIER_CCOF_DISABLE_ALL;
  icup->tim->SR   = 0U;
}

/**
 * @brief   Enables ICU event notifications.
 */
void icu_lld_enable_events(hal_icu_driver_c *icup, icu_events_t events) {
  const hal_icu_config_t *cfg = (const hal_icu_config_t *)icup->config;
  uint32_t dier;

  dier = icu_lld_events_to_dier(cfg, events);
  if (dier != 0U) {
    if ((icup->tim->DIER & UM32_TIM_DIER_IRQ_MASK) == 0U) {
      icup->tim->SR = 0U;
    }
    icup->tim->DIER |= dier | UM32_TIM_DIER_CCOF_DISABLE_ALL;
  }
}

/**
 * @brief   Disables ICU event notifications.
 */
void icu_lld_disable_events(hal_icu_driver_c *icup, icu_events_t events) {
  const hal_icu_config_t *cfg = (const hal_icu_config_t *)icup->config;

  icup->tim->DIER &= ~icu_lld_events_to_dier(cfg, events);
}

/**
 * @brief   Shared ICU IRQ handler.
 */
void icu_lld_serve_interrupt(hal_icu_driver_c *icup) {
  const hal_icu_config_t *cfg = (const hal_icu_config_t *)icup->config;
  icu_events_t events = 0U;
  uint32_t sr;

  sr  = icup->tim->SR;
  sr &= icup->tim->DIER & UM32_TIM_DIER_IRQ_MASK;
  icup->tim->SR = ~(sr | UM32_TIM_SR_CCOF_MASK);

  if (cfg == NULL) {
    return;
  }

  if ((icup->state != ICU_WAITING) && (icup->state != ICU_ACTIVE)) {
    return;
  }

  if (cfg->channel == ICU_CHANNEL_1) {
    if (((sr & TIM_SR_CC2IF) != 0U) && (icup->state == ICU_ACTIVE)) {
      icup->width = icu_lld_get_width(icup);
      events |= ICU_EVENT_WIDTH;
    }
    if ((sr & TIM_SR_CC1IF) != 0U) {
      icup->period = icu_lld_get_period(icup);
      if (icup->state == ICU_ACTIVE) {
        events |= ICU_EVENT_PERIOD;
      }
      icup->state = ICU_ACTIVE;
    }
  }
  else {
    if (((sr & TIM_SR_CC1IF) != 0U) && (icup->state == ICU_ACTIVE)) {
      icup->width = icu_lld_get_width(icup);
      events |= ICU_EVENT_WIDTH;
    }
    if ((sr & TIM_SR_CC2IF) != 0U) {
      icup->period = icu_lld_get_period(icup);
      if (icup->state == ICU_ACTIVE) {
        events |= ICU_EVENT_PERIOD;
      }
      icup->state = ICU_ACTIVE;
    }
  }

  if ((sr & TIM_SR_UIF) != 0U) {
    events |= ICU_EVENT_OVERFLOW;
    icup->state = ICU_WAITING;
  }

  if (events != 0U) {
    _icu_isr_invoke_cb(icup, events);
  }
}

#endif /* HAL_USE_ICU == TRUE */

/** @} */
