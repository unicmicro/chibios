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
 * @brief   UM324xF Classic HAL ICU subsystem low level driver source.
 *
 * @addtogroup ICU
 * @{
 */

#include "hal.h"

#if (HAL_USE_ICU == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

#if UM32_ICU_USE_TIM1 || defined(__DOXYGEN__)
ICUDriver ICUD1;
#endif
#if UM32_ICU_USE_TIM2 || defined(__DOXYGEN__)
ICUDriver ICUD2;
#endif
#if UM32_ICU_USE_TIM3 || defined(__DOXYGEN__)
ICUDriver ICUD3;
#endif
#if UM32_ICU_USE_TIM4 || defined(__DOXYGEN__)
ICUDriver ICUD4;
#endif
#if UM32_ICU_USE_TIM5 || defined(__DOXYGEN__)
ICUDriver ICUD5;
#endif
#if UM32_ICU_USE_TIM8 || defined(__DOXYGEN__)
ICUDriver ICUD8;
#endif
#if UM32_ICU_USE_TIM9 || defined(__DOXYGEN__)
ICUDriver ICUD9;
#endif
#if UM32_ICU_USE_TIM10 || defined(__DOXYGEN__)
ICUDriver ICUD10;
#endif
#if UM32_ICU_USE_TIM11 || defined(__DOXYGEN__)
ICUDriver ICUD11;
#endif
#if UM32_ICU_USE_TIM12 || defined(__DOXYGEN__)
ICUDriver ICUD12;
#endif
#if UM32_ICU_USE_TIM13 || defined(__DOXYGEN__)
ICUDriver ICUD13;
#endif
#if UM32_ICU_USE_TIM14 || defined(__DOXYGEN__)
ICUDriver ICUD14;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Polls for the next period capture edge or counter overflow.
 */
static bool icu_lld_wait_edge(ICUDriver *icup) {
  uint32_t sr;
  bool result;

  osalSysUnlock();

  if (icup->config->channel == ICU_CHANNEL_1) {
    while (((sr = icup->tim->SR) & (TIM_SR_CC1IF | TIM_SR_UIF)) == 0U) {
    }
  }
  else {
    while (((sr = icup->tim->SR) & (TIM_SR_CC2IF | TIM_SR_UIF)) == 0U) {
    }
  }

  result = (bool)((sr & TIM_SR_UIF) != 0U);

  osalSysLock();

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
 *
 * @param[in] icup      pointer to the @p ICUDriver object
 *
 * @notapi
 */
void icu_lld_start(ICUDriver *icup) {
  uint32_t psc = 0U;
  bool ok;

  if (icup->state == ICU_STOP) {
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
      osalDbgAssert(false, "invalid ICU instance");
    }
  }

  ok = um32_tim_calc_psc(icup->clock, icup->config->frequency, &psc);
  osalDbgAssert(ok, "invalid ICU frequency");

  um32_tim_icu_configure_hw(icup->tim, psc, icup->config->arr,
                            icup->config->dier, 0U,
                            (bool)(icup->config->channel == ICU_CHANNEL_2),
                            (bool)(icup->config->mode == ICU_INPUT_ACTIVE_LOW),
                            &icup->wccrp, &icup->pccrp);
}

/**
 * @brief   Deactivates the ICU peripheral.
 *
 * @param[in] icup      pointer to the @p ICUDriver object
 *
 * @notapi
 */
void icu_lld_stop(ICUDriver *icup) {

  if (icup->state == ICU_READY) {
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
      osalDbgAssert(false, "invalid ICU instance");
    }
  }
}

/**
 * @brief   Starts the input capture.
 */
void icu_lld_start_capture(ICUDriver *icup) {

  icup->tim->EGR = TIM_EGR_UG;
  icup->tim->SR  = 0U;
  icup->tim->CR1 = TIM_CR1_URS | TIM_CR1_CEN;
}

/**
 * @brief   Waits for a completed capture.
 */
bool icu_lld_wait_capture(ICUDriver *icup) {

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
void icu_lld_stop_capture(ICUDriver *icup) {

  icup->tim->CR1  = 0U;
  icup->tim->DIER = (icup->tim->DIER & ~UM32_TIM_DIER_IRQ_MASK) |
                    UM32_TIM_DIER_CCOF_DISABLE_ALL;
  icup->tim->SR   = 0U;
}

/**
 * @brief   Enables notifications.
 */
void icu_lld_enable_notifications(ICUDriver *icup) {
  uint32_t dier = icup->tim->DIER;

  if ((dier & UM32_TIM_DIER_IRQ_MASK) == 0U) {
    icup->tim->SR = 0U;

    if (icup->config->channel == ICU_CHANNEL_1) {
      dier |= TIM_DIER_CC1IE;
      if (icup->config->width_cb != NULL) {
        dier |= TIM_DIER_CC2IE;
      }
    }
    else {
      dier |= TIM_DIER_CC2IE;
      if (icup->config->width_cb != NULL) {
        dier |= TIM_DIER_CC1IE;
      }
    }

    if (icup->config->overflow_cb != NULL) {
      dier |= TIM_DIER_UIE;
    }

    icup->tim->DIER = dier | UM32_TIM_DIER_CCOF_DISABLE_ALL;
  }
}

/**
 * @brief   Disables notifications.
 */
void icu_lld_disable_notifications(ICUDriver *icup) {

  icup->tim->DIER = (icup->tim->DIER & ~UM32_TIM_DIER_IRQ_MASK) |
                    UM32_TIM_DIER_CCOF_DISABLE_ALL;
}

/**
 * @brief   Shared ICU IRQ handler.
 */
void icu_lld_serve_interrupt(ICUDriver *icup) {
  uint32_t sr;

  sr  = icup->tim->SR;
  sr &= icup->tim->DIER & UM32_TIM_DIER_IRQ_MASK;
  icup->tim->SR = ~(sr | UM32_TIM_SR_CCOF_MASK);
  if (icup->config->channel == ICU_CHANNEL_1) {
    if ((sr & TIM_SR_CC2IF) != 0U) {
      _icu_isr_invoke_width_cb(icup);
    }
    if ((sr & TIM_SR_CC1IF) != 0U) {
      _icu_isr_invoke_period_cb(icup);
    }
  }
  else {
    if ((sr & TIM_SR_CC1IF) != 0U) {
      _icu_isr_invoke_width_cb(icup);
    }
    if ((sr & TIM_SR_CC2IF) != 0U) {
      _icu_isr_invoke_period_cb(icup);
    }
  }
  if ((sr & TIM_SR_UIF) != 0U) {
    _icu_isr_invoke_overflow_cb(icup);
  }
}

#endif /* HAL_USE_ICU == TRUE */

/** @} */
