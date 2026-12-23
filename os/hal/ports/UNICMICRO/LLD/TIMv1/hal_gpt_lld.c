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
 * @brief   UM324xF Classic HAL GPT subsystem low level driver source.
 *
 * @addtogroup GPT
 * @{
 */

#include "hal.h"

#if (HAL_USE_GPT == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

#if UM32_GPT_USE_TIM1 || defined(__DOXYGEN__)
GPTDriver GPTD1;
#endif
#if UM32_GPT_USE_TIM2 || defined(__DOXYGEN__)
GPTDriver GPTD2;
#endif
#if UM32_GPT_USE_TIM3 || defined(__DOXYGEN__)
GPTDriver GPTD3;
#endif
#if UM32_GPT_USE_TIM4 || defined(__DOXYGEN__)
GPTDriver GPTD4;
#endif
#if UM32_GPT_USE_TIM5 || defined(__DOXYGEN__)
GPTDriver GPTD5;
#endif
#if UM32_GPT_USE_TIM6 || defined(__DOXYGEN__)
GPTDriver GPTD6;
#endif
#if UM32_GPT_USE_TIM7 || defined(__DOXYGEN__)
GPTDriver GPTD7;
#endif
#if UM32_GPT_USE_TIM8 || defined(__DOXYGEN__)
GPTDriver GPTD8;
#endif
#if UM32_GPT_USE_TIM9 || defined(__DOXYGEN__)
GPTDriver GPTD9;
#endif
#if UM32_GPT_USE_TIM10 || defined(__DOXYGEN__)
GPTDriver GPTD10;
#endif
#if UM32_GPT_USE_TIM11 || defined(__DOXYGEN__)
GPTDriver GPTD11;
#endif
#if UM32_GPT_USE_TIM12 || defined(__DOXYGEN__)
GPTDriver GPTD12;
#endif
#if UM32_GPT_USE_TIM13 || defined(__DOXYGEN__)
GPTDriver GPTD13;
#endif
#if UM32_GPT_USE_TIM14 || defined(__DOXYGEN__)
GPTDriver GPTD14;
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
 *
 * @param[in] gptp      pointer to the @p GPTDriver object
 *
 * @notapi
 */
void gpt_lld_start(GPTDriver *gptp) {
  uint32_t psc = 0U;
  bool ok;

  if (gptp->state == GPT_STOP) {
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
      osalDbgAssert(false, "invalid GPT instance");
    }
  }

  ok = um32_tim_calc_psc(gptp->clock, gptp->config->frequency, &psc);
  osalDbgAssert(ok, "invalid GPT frequency");

  um32_tim_gpt_configure_hw(gptp->tim, psc,
                            gptp->config->cr2, gptp->config->dier);
}

/**
 * @brief   Deactivates the GPT peripheral.
 *
 * @param[in] gptp      pointer to the @p GPTDriver object
 *
 * @notapi
 */
void gpt_lld_stop(GPTDriver *gptp) {

  if (gptp->state == GPT_READY) {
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
      osalDbgAssert(false, "invalid GPT instance");
    }
  }
}

/**
 * @brief   Starts the timer in continuous or one-shot mode.
 *
 * @param[in] gptp      pointer to the @p GPTDriver object
 * @param[in] interval  period in ticks
 *
 * @notapi
 */
void gpt_lld_start_timer(GPTDriver *gptp, gptcnt_t interval) {
  bool enable_uie;

  osalDbgAssert(interval > 1U, "invalid GPT interval");

  enable_uie = (bool)((gptp->state == GPT_ONESHOT) ||
                      (gptp->config->callback != NULL));
  um32_tim_gpt_start_timer_hw(gptp->tim, (uint32_t)interval, enable_uie);
}

/**
 * @brief   Stops the timer.
 *
 * @param[in] gptp      pointer to the @p GPTDriver object
 *
 * @notapi
 */
void gpt_lld_stop_timer(GPTDriver *gptp) {

  um32_tim_gpt_stop_timer_hw(gptp->tim);
}

/**
 * @brief   Starts the timer in one shot mode and waits for completion.
 *
 * @param[in] gptp      pointer to the @p GPTDriver object
 * @param[in] interval  time interval in ticks
 *
 * @notapi
 */
void gpt_lld_polled_delay(GPTDriver *gptp, gptcnt_t interval) {

  osalDbgAssert(interval > 1U, "invalid GPT interval");

  um32_tim_gpt_polled_delay_hw(gptp->tim, (uint32_t)interval);
}

/**
 * @brief   Shared IRQ handler.
 *
 * @param[in] gptp      pointer to a @p GPTDriver object
 *
 * @notapi
 */
void gpt_lld_serve_interrupt(GPTDriver *gptp) {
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
