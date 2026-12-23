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
 * @file    TIMv1/hal_gpt_lld.c
 * @brief   UM324xF XHAL GPT subsystem low level driver source.
 *
 * @addtogroup HAL_GPT
 * @{
 */

#include "hal.h"

#if (HAL_USE_GPT == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

static const hal_gpt_config_t gpt_default_config = {
  .frequency      = GPT_DEFAULT_FREQUENCY,
  .cr2            = 0U,
  .dier           = 0U
};

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

#if UM32_GPT_USE_TIM1 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD1;
#endif
#if UM32_GPT_USE_TIM2 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD2;
#endif
#if UM32_GPT_USE_TIM3 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD3;
#endif
#if UM32_GPT_USE_TIM4 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD4;
#endif
#if UM32_GPT_USE_TIM5 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD5;
#endif
#if UM32_GPT_USE_TIM6 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD6;
#endif
#if UM32_GPT_USE_TIM7 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD7;
#endif
#if UM32_GPT_USE_TIM8 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD8;
#endif
#if UM32_GPT_USE_TIM9 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD9;
#endif
#if UM32_GPT_USE_TIM10 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD10;
#endif
#if UM32_GPT_USE_TIM11 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD11;
#endif
#if UM32_GPT_USE_TIM12 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD12;
#endif
#if UM32_GPT_USE_TIM13 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD13;
#endif
#if UM32_GPT_USE_TIM14 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD14;
#endif

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level GPT driver initialization.
 *
 * @notapi
 */
void gpt_lld_init(void) {

#if UM32_GPT_USE_TIM1
  GPTD1.tim = TIM1;
  gptObjectInit(&GPTD1);
#endif
#if UM32_GPT_USE_TIM2
  GPTD2.tim = TIM2;
  gptObjectInit(&GPTD2);
#endif
#if UM32_GPT_USE_TIM3
  GPTD3.tim = TIM3;
  gptObjectInit(&GPTD3);
#endif
#if UM32_GPT_USE_TIM4
  GPTD4.tim = TIM4;
  gptObjectInit(&GPTD4);
#endif
#if UM32_GPT_USE_TIM5
  GPTD5.tim = TIM5;
  gptObjectInit(&GPTD5);
#endif
#if UM32_GPT_USE_TIM6
  GPTD6.tim = TIM6;
  gptObjectInit(&GPTD6);
#endif
#if UM32_GPT_USE_TIM7
  GPTD7.tim = TIM7;
  gptObjectInit(&GPTD7);
#endif
#if UM32_GPT_USE_TIM8
  GPTD8.tim = TIM8;
  gptObjectInit(&GPTD8);
#endif
#if UM32_GPT_USE_TIM9
  GPTD9.tim = TIM9;
  gptObjectInit(&GPTD9);
#endif
#if UM32_GPT_USE_TIM10
  GPTD10.tim = TIM10;
  gptObjectInit(&GPTD10);
#endif
#if UM32_GPT_USE_TIM11
  GPTD11.tim = TIM11;
  gptObjectInit(&GPTD11);
#endif
#if UM32_GPT_USE_TIM12
  GPTD12.tim = TIM12;
  gptObjectInit(&GPTD12);
#endif
#if UM32_GPT_USE_TIM13
  GPTD13.tim = TIM13;
  gptObjectInit(&GPTD13);
#endif
#if UM32_GPT_USE_TIM14
  GPTD14.tim = TIM14;
  gptObjectInit(&GPTD14);
#endif
}

/**
 * @brief   Configures and activates the GPT peripheral.
 */
msg_t gpt_lld_start(hal_gpt_driver_c *gptp) {
  const hal_gpt_config_t *cfg;
  uint32_t psc = 0U;

  cfg = (const hal_gpt_config_t *)gptp->config;
  if (cfg == NULL) {
    cfg = gpt_lld_selcfg(gptp, 0U);
  }
  if ((cfg == NULL) || (cfg->frequency == 0U)) {
    return HAL_RET_CONFIG_ERROR;
  }

  gptp->config = cfg;

  if (false) {
  }
#if UM32_GPT_USE_TIM1
  else if (&GPTD1 == gptp) {
    rcmEnableTIM1();
    rcmResetTIM1();
    gptp->clock = UM32_TIMCLK2;
  }
#endif
#if UM32_GPT_USE_TIM2
  else if (&GPTD2 == gptp) {
    rcmEnableTIM2();
    rcmResetTIM2();
    gptp->clock = UM32_TIMCLK1;
  }
#endif
#if UM32_GPT_USE_TIM3
  else if (&GPTD3 == gptp) {
    rcmEnableTIM3();
    rcmResetTIM3();
    gptp->clock = UM32_TIMCLK1;
  }
#endif
#if UM32_GPT_USE_TIM4
  else if (&GPTD4 == gptp) {
    rcmEnableTIM4();
    rcmResetTIM4();
    gptp->clock = UM32_TIMCLK1;
  }
#endif
#if UM32_GPT_USE_TIM5
  else if (&GPTD5 == gptp) {
    rcmEnableTIM5();
    rcmResetTIM5();
    gptp->clock = UM32_TIMCLK1;
  }
#endif
#if UM32_GPT_USE_TIM6
  else if (&GPTD6 == gptp) {
    rcmEnableTIM6();
    rcmResetTIM6();
    gptp->clock = UM32_PCLK1;
  }
#endif
#if UM32_GPT_USE_TIM7
  else if (&GPTD7 == gptp) {
    rcmEnableTIM7();
    rcmResetTIM7();
    gptp->clock = UM32_PCLK1;
  }
#endif
#if UM32_GPT_USE_TIM8
  else if (&GPTD8 == gptp) {
    rcmEnableTIM8();
    rcmResetTIM8();
    gptp->clock = UM32_TIMCLK2;
  }
#endif
#if UM32_GPT_USE_TIM9
  else if (&GPTD9 == gptp) {
    rcmEnableTIM9();
    rcmResetTIM9();
    gptp->clock = UM32_TIMCLK2;
  }
#endif
#if UM32_GPT_USE_TIM10
  else if (&GPTD10 == gptp) {
    rcmEnableTIM10();
    rcmResetTIM10();
    gptp->clock = UM32_TIMCLK2;
  }
#endif
#if UM32_GPT_USE_TIM11
  else if (&GPTD11 == gptp) {
    rcmEnableTIM11();
    rcmResetTIM11();
    gptp->clock = UM32_TIMCLK2;
  }
#endif
#if UM32_GPT_USE_TIM12
  else if (&GPTD12 == gptp) {
    rcmEnableTIM12();
    rcmResetTIM12();
    gptp->clock = UM32_TIMCLK1;
  }
#endif
#if UM32_GPT_USE_TIM13
  else if (&GPTD13 == gptp) {
    rcmEnableTIM13();
    rcmResetTIM13();
    gptp->clock = UM32_TIMCLK1;
  }
#endif
#if UM32_GPT_USE_TIM14
  else if (&GPTD14 == gptp) {
    rcmEnableTIM14();
    rcmResetTIM14();
    gptp->clock = UM32_TIMCLK1;
  }
#endif
  else {
    chDbgAssert(false, "invalid GPT instance");
    return HAL_RET_NO_RESOURCE;
  }

  if (!um32_tim_calc_psc(gptp->clock, cfg->frequency, &psc)) {
    gpt_lld_stop(gptp);
    return HAL_RET_CONFIG_ERROR;
  }

  um32_tim_gpt_configure_hw(gptp->tim, psc, cfg->cr2, cfg->dier);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the GPT peripheral.
 */
void gpt_lld_stop(hal_gpt_driver_c *gptp) {

  um32_tim_stop_hw(gptp->tim, false);

  if (false) {
  }
#if UM32_GPT_USE_TIM1
  else if (&GPTD1 == gptp) {
    rcmDisableTIM1();
  }
#endif
#if UM32_GPT_USE_TIM2
  else if (&GPTD2 == gptp) {
    rcmDisableTIM2();
  }
#endif
#if UM32_GPT_USE_TIM3
  else if (&GPTD3 == gptp) {
    rcmDisableTIM3();
  }
#endif
#if UM32_GPT_USE_TIM4
  else if (&GPTD4 == gptp) {
    rcmDisableTIM4();
  }
#endif
#if UM32_GPT_USE_TIM5
  else if (&GPTD5 == gptp) {
    rcmDisableTIM5();
  }
#endif
#if UM32_GPT_USE_TIM6
  else if (&GPTD6 == gptp) {
    rcmDisableTIM6();
  }
#endif
#if UM32_GPT_USE_TIM7
  else if (&GPTD7 == gptp) {
    rcmDisableTIM7();
  }
#endif
#if UM32_GPT_USE_TIM8
  else if (&GPTD8 == gptp) {
    rcmDisableTIM8();
  }
#endif
#if UM32_GPT_USE_TIM9
  else if (&GPTD9 == gptp) {
    rcmDisableTIM9();
  }
#endif
#if UM32_GPT_USE_TIM10
  else if (&GPTD10 == gptp) {
    rcmDisableTIM10();
  }
#endif
#if UM32_GPT_USE_TIM11
  else if (&GPTD11 == gptp) {
    rcmDisableTIM11();
  }
#endif
#if UM32_GPT_USE_TIM12
  else if (&GPTD12 == gptp) {
    rcmDisableTIM12();
  }
#endif
#if UM32_GPT_USE_TIM13
  else if (&GPTD13 == gptp) {
    rcmDisableTIM13();
  }
#endif
#if UM32_GPT_USE_TIM14
  else if (&GPTD14 == gptp) {
    rcmDisableTIM14();
  }
#endif
  else {
    chDbgAssert(false, "invalid GPT instance");
  }
}

/**
 * @brief   Applies a GPT configuration.
 */
const hal_gpt_config_t *gpt_lld_setcfg(hal_gpt_driver_c *gptp,
                                       const hal_gpt_config_t *config) {

  if (config == NULL) {
    return gpt_lld_selcfg(gptp, 0U);
  }

  if (config->frequency == 0U) {
    return NULL;
  }

  return config;
}

/**
 * @brief   Selects a pre-defined GPT configuration.
 */
const hal_gpt_config_t *gpt_lld_selcfg(hal_gpt_driver_c *gptp,
                                       unsigned cfgnum) {
#if GPT_USE_CONFIGURATIONS == TRUE
  extern const gpt_configurations_t gpt_configurations;

  (void)gptp;

  if (cfgnum < gpt_configurations.cfgsnum) {
    return &gpt_configurations.cfgs[cfgnum];
  }

  return NULL;
#else

  (void)gptp;

  if (cfgnum != 0U) {
    return NULL;
  }

  return &gpt_default_config;
#endif
}

/**
 * @brief   Updates UIE dynamically when callback changes in continuous mode.
 */
void gpt_lld_set_callback(hal_gpt_driver_c *gptp, drv_cb_t cb) {

  if (gptp->state == GPT_CONTINUOUS) {
    if (cb != NULL) {
      gptp->tim->DIER |= TIM_DIER_UIE | UM32_TIM_DIER_CCOF_DISABLE_ALL;
    }
    else {
      gptp->tim->DIER &= ~TIM_DIER_UIE;
    }
  }
}

/**
 * @brief   Starts the GPT timer.
 */
msg_t gpt_lld_start_timer(hal_gpt_driver_c *gptp, gptcnt_t interval) {
  bool enable_uie;

  if (interval < 2U) {
    return HAL_RET_INV_ARG;
  }

  enable_uie = (bool)((gptp->state == GPT_ONESHOT) ||
                      (drvGetCallbackX(gptp) != NULL));
  um32_tim_gpt_start_timer_hw(gptp->tim, (uint32_t)interval, enable_uie);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Changes the interval of a running GPT timer.
 */
msg_t gpt_lld_change_interval(hal_gpt_driver_c *gptp, gptcnt_t interval) {

  if (interval < 2U) {
    return HAL_RET_INV_ARG;
  }

  gptp->tim->ARR = (uint32_t)(interval - 1U);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Stops the GPT timer.
 */
void gpt_lld_stop_timer(hal_gpt_driver_c *gptp) {

  um32_tim_gpt_stop_timer_hw(gptp->tim);
}

/**
 * @brief   Starts the timer in one-shot mode and polls for completion.
 */
msg_t gpt_lld_polled_delay(hal_gpt_driver_c *gptp, gptcnt_t interval) {

  if (interval < 2U) {
    return HAL_RET_INV_ARG;
  }

  um32_tim_gpt_polled_delay_hw(gptp->tim, (uint32_t)interval);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Shared GPT IRQ handler.
 */
void gpt_lld_serve_interrupt(hal_gpt_driver_c *gptp) {
  uint32_t sr;

  sr  = gptp->tim->SR;
  sr &= gptp->tim->DIER & UM32_TIM_DIER_IRQ_MASK;
  gptp->tim->SR = ~(sr | UM32_TIM_SR_CCOF_MASK);
  if ((sr & TIM_SR_UIF) != 0U) {
    _gpt_isr_invoke_cb(gptp);
  }
}

#endif /* HAL_USE_GPT == TRUE */

/** @} */
