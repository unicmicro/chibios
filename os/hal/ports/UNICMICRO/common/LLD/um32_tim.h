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
 * @file    common/LLD/um32_tim.h
 * @brief   UM324xF TIMv1 register helpers shared by HAL and XHAL.
 * @details Handles UM324xF timer silicon specifics across GPT, PWM and ICU:
 *          - @p CNT, @p ARR and @p CCR1..CCR4 are 32 bits wide on all 14
 *            timer instances (@p PSC is 16 bits);
 *          - @p TIM_DIER bits 19:16 (@p CC1OF_DISABLE..CC4OF_DISABLE) are
 *            inverted-sense over-capture interrupt disables that reset to 0
 *            (enabled), so they must be set to 1 to prevent unhandled IRQs;
 *          - @p TIM_EGR is write-only and must be written with @p =, never
 *            read-modify-written;
 *          - @p TIM_SMCR.TS is only writable while @p SMS == 0, and
 *            @p TIM_CCMRx.CCxS is only writable while @p CCxE == 0.
 *
 * @addtogroup TIMv1
 * @{
 */

#ifndef UM32_TIM_H
#define UM32_TIM_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @name    UM324xF TIM register masks and helper macros
 * @{
 */
#define UM32_TIM_DIER_IRQ_MASK              (TIM_DIER_UIE   |               \
                                             TIM_DIER_CC1IE |               \
                                             TIM_DIER_CC2IE |               \
                                             TIM_DIER_CC3IE |               \
                                             TIM_DIER_CC4IE |               \
                                             TIM_DIER_COMIE |               \
                                             TIM_DIER_TIE   |               \
                                             TIM_DIER_BIE)

#define UM32_TIM_DIER_CCOF_DISABLE_ALL      (TIM_DIER_CC1OF_DISABLE |       \
                                             TIM_DIER_CC2OF_DISABLE |       \
                                             TIM_DIER_CC3OF_DISABLE |       \
                                             TIM_DIER_CC4OF_DISABLE)

#define UM32_TIM_SR_CCOF_MASK               (TIM_SR_CC1OF |                 \
                                             TIM_SR_CC2OF |                 \
                                             TIM_SR_CC3OF |                 \
                                             TIM_SR_CC4OF)

#define UM32_TIM_CCMR1_OC1M_PWM1            (6UL << TIM_CCMR1_OC1M_Pos)
#define UM32_TIM_CCMR1_OC2M_PWM1            (6UL << TIM_CCMR1_OC2M_Pos)
#define UM32_TIM_CCMR2_OC3M_PWM1            (6UL << TIM_CCMR2_OC3M_Pos)
#define UM32_TIM_CCMR2_OC4M_PWM1            (6UL << TIM_CCMR2_OC4M_Pos)

#define UM32_TIM_CCMR1_CC1S_TI1             (1UL << TIM_CCMR1_CC1S_Pos)
#define UM32_TIM_CCMR1_CC1S_TI2             (2UL << TIM_CCMR1_CC1S_Pos)
#define UM32_TIM_CCMR1_CC2S_TI2             (1UL << TIM_CCMR1_CC2S_Pos)
#define UM32_TIM_CCMR1_CC2S_TI1             (2UL << TIM_CCMR1_CC2S_Pos)

#define UM32_TIM_SMCR_SMS_RESET             (4UL << TIM_SMCR_SMS_Pos)
#define UM32_TIM_SMCR_TS_TI1FP1             (5UL << TIM_SMCR_TS_Pos)
#define UM32_TIM_SMCR_TS_TI2FP2             (6UL << TIM_SMCR_TS_Pos)
/** @} */

/**
 * @name    Complementary PWM output mode constants (TIM1 and TIM8)
 * @{
 */
#define PWM_COMPLEMENTARY_OUTPUT_MASK           0xF0U
#define PWM_COMPLEMENTARY_OUTPUT_DISABLED       0x00U
#define PWM_COMPLEMENTARY_OUTPUT_ACTIVE_HIGH    0x10U
#define PWM_COMPLEMENTARY_OUTPUT_ACTIVE_LOW     0x20U
/** @} */

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Returns a pointer to @p CCR1..CCR4 for channel @p 0..3.
 */
static inline volatile uint32_t *um32_tim_ccrp(TIM_TypeDef *tim,
                                               uint32_t channel) {

  switch (channel) {
  case 0U:
    return &tim->CCR1;
  case 1U:
    return &tim->CCR2;
  case 2U:
    return &tim->CCR3;
  default:
    return &tim->CCR4;
  }
}

/**
 * @brief   Validates and computes a 16-bit timer prescaler for @p freq.
 */
static inline bool um32_tim_calc_psc(uint32_t clock,
                                     uint32_t freq,
                                     uint32_t *pscp) {
  uint32_t psc;

  if ((freq == 0U) || (freq > clock)) {
    return false;
  }

  psc = (clock / freq) - 1U;
  if ((psc > 0xFFFFU) || (((psc + 1U) * freq) != clock)) {
    return false;
  }

  *pscp = psc;

  return true;
}

/**
 * @brief   Stops and silences a timer peripheral.
 */
static inline void um32_tim_stop_hw(TIM_TypeDef *tim, bool has_bdtr) {

  tim->CR1  = 0U;
  tim->DIER = UM32_TIM_DIER_CCOF_DISABLE_ALL;
  tim->SR   = 0U;
  if (has_bdtr) {
    tim->BDTR = 0U;
  }
}

/**
 * @brief   Configures a timer in idle GPT mode and latches @p PSC.
 */
static inline void um32_tim_gpt_configure_hw(TIM_TypeDef *tim,
                                             uint32_t psc,
                                             uint32_t cr2,
                                             uint32_t dier) {

  tim->CR1  = 0U;
  tim->CR2  = cr2;
  tim->PSC  = psc;
  tim->EGR  = TIM_EGR_UG;
  tim->SR   = 0U;
  tim->DIER = (dier & ~UM32_TIM_DIER_IRQ_MASK) |
              UM32_TIM_DIER_CCOF_DISABLE_ALL;
}

/**
 * @brief   Starts a GPT counter for @p interval ticks.
 */
static inline void um32_tim_gpt_start_timer_hw(TIM_TypeDef *tim,
                                               uint32_t interval,
                                               bool enable_uie) {

  tim->CR1 = 0U;
  tim->ARR = interval - 1U;
  tim->EGR = TIM_EGR_UG;
  tim->CNT = 0U;
  tim->SR  = 0U;
  if (enable_uie) {
    tim->DIER |= TIM_DIER_UIE | UM32_TIM_DIER_CCOF_DISABLE_ALL;
  }
  tim->CR1 = TIM_CR1_ARPE | TIM_CR1_URS | TIM_CR1_CEN;
}

/**
 * @brief   Stops a running GPT counter and masks its interrupt sources.
 */
static inline void um32_tim_gpt_stop_timer_hw(TIM_TypeDef *tim) {

  tim->CR1  = 0U;
  tim->SR   = 0U;
  tim->DIER = (tim->DIER & ~UM32_TIM_DIER_IRQ_MASK) |
              UM32_TIM_DIER_CCOF_DISABLE_ALL;
}

/**
 * @brief   Executes a synchronous one-pulse polled delay on a GPT timer.
 */
static inline void um32_tim_gpt_polled_delay_hw(TIM_TypeDef *tim,
                                                uint32_t interval) {

  tim->CR1 = TIM_CR1_UDIS;
  tim->ARR = interval - 1U;
  tim->EGR = TIM_EGR_UG;
  tim->CNT = 0U;
  tim->SR  = 0U;
  tim->CR1 = TIM_CR1_OPM | TIM_CR1_URS | TIM_CR1_CEN;
  while ((tim->SR & TIM_SR_UIF) == 0U) {
  }
  tim->SR = 0U;
}

/**
 * @brief   Builds @p TIM_CCER for 4 PWM channels (and optional CH1N..CH3N).
 */
static inline uint32_t um32_tim_pwm_build_ccer(const uint32_t modes[4],
                                               bool has_bdtr,
                                               uint32_t std_mask,
                                               uint32_t active_high,
                                               uint32_t active_low) {
  static const uint32_t cce[4]  = {
    TIM_CCER_CC1E, TIM_CCER_CC2E, TIM_CCER_CC3E, TIM_CCER_CC4E
  };
  static const uint32_t ccp[4]  = {
    TIM_CCER_CC1P, TIM_CCER_CC2P, TIM_CCER_CC3P, TIM_CCER_CC4P
  };
  static const uint32_t ccne[3] = {
    TIM_CCER_CC1NE, TIM_CCER_CC2NE, TIM_CCER_CC3NE
  };
  static const uint32_t ccnp[3] = {
    TIM_CCER_CC1NP, TIM_CCER_CC2NP, TIM_CCER_CC3NP
  };
  uint32_t ccer = 0U;
  unsigned i;

  for (i = 0U; i < 4U; i++) {
    uint32_t m = modes[i] & std_mask;

    if (m == active_low) {
      ccer |= ccp[i] | cce[i];
    }
    else if (m == active_high) {
      ccer |= cce[i];
    }
    else {
      /* Channel output disabled.*/
    }
  }

  if (has_bdtr) {
    for (i = 0U; i < 3U; i++) {
      uint32_t cm = modes[i] & PWM_COMPLEMENTARY_OUTPUT_MASK;

      if (cm == PWM_COMPLEMENTARY_OUTPUT_ACTIVE_LOW) {
        ccer |= ccnp[i] | ccne[i];
      }
      else if (cm == PWM_COMPLEMENTARY_OUTPUT_ACTIVE_HIGH) {
        ccer |= ccne[i];
      }
      else {
        /* Complementary output disabled.*/
      }
    }
  }

  return ccer;
}

/**
 * @brief   Configures and starts a timer in edge-aligned PWM1 mode.
 */
static inline void um32_tim_pwm_configure_hw(TIM_TypeDef *tim,
                                             bool has_bdtr,
                                             uint32_t psc,
                                             uint32_t period,
                                             uint32_t cr2,
                                             uint32_t bdtr,
                                             uint32_t dier,
                                             uint32_t irq_dier,
                                             uint32_t ccer) {

  tim->CR1   = 0U;
  tim->CCER  = 0U;
  tim->CCR1  = 0U;
  tim->CCR2  = 0U;
  tim->CCR3  = 0U;
  tim->CCR4  = 0U;
  tim->CNT   = 0U;
  tim->CCMR1 = UM32_TIM_CCMR1_OC1M_PWM1 | TIM_CCMR1_OC1PE |
               UM32_TIM_CCMR1_OC2M_PWM1 | TIM_CCMR1_OC2PE;
  tim->CCMR2 = UM32_TIM_CCMR2_OC3M_PWM1 | TIM_CCMR2_OC3PE |
               UM32_TIM_CCMR2_OC4M_PWM1 | TIM_CCMR2_OC4PE;
  tim->PSC   = psc;
  tim->ARR   = period - 1U;
  tim->CR2   = cr2;
  tim->CCER  = ccer;
  tim->EGR   = TIM_EGR_UG;
  tim->SR    = 0U;
  tim->DIER  = (dier & ~UM32_TIM_DIER_IRQ_MASK) |
               UM32_TIM_DIER_CCOF_DISABLE_ALL |
               irq_dier;
  if (has_bdtr) {
    tim->BDTR = bdtr | TIM_BDTR_MOE;
  }
  tim->CR1 = TIM_CR1_ARPE | TIM_CR1_URS | TIM_CR1_CEN;
}

/**
 * @brief   Configures a timer in PWM-input dual-edge ICU capture mode.
 * @note    Respects UM324xF state guards: @p CCxS written while @p CCER == 0,
 *          and @p SMCR.TS written while @p SMS == 0 before enabling reset mode.
 */
static inline void um32_tim_icu_configure_hw(TIM_TypeDef *tim,
                                             uint32_t psc,
                                             uint32_t arr,
                                             uint32_t dier,
                                             uint32_t irq_dier,
                                             bool use_ch2,
                                             bool active_low,
                                             volatile uint32_t **wccrpp,
                                             volatile uint32_t **pccrpp) {
  uint32_t ts;

  tim->CR1  = 0U;
  tim->CCER = 0U;
  tim->SMCR = 0U;
  tim->CCR1 = 0U;
  tim->CCR2 = 0U;
  tim->CNT  = 0U;
  tim->PSC  = psc;
  tim->ARR  = (arr == 0U) ? 0xFFFFFFFFUL : arr;

  if (!use_ch2) {
    tim->CCMR1 = UM32_TIM_CCMR1_CC1S_TI1 | UM32_TIM_CCMR1_CC2S_TI1;
    ts = UM32_TIM_SMCR_TS_TI1FP1;
    tim->SMCR = ts;
    tim->SMCR = ts | UM32_TIM_SMCR_SMS_RESET;
    if (!active_low) {
      tim->CCER = TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC2P;
    }
    else {
      tim->CCER = TIM_CCER_CC1E | TIM_CCER_CC1P | TIM_CCER_CC2E;
    }
    *wccrpp = &tim->CCR2;
    *pccrpp = &tim->CCR1;
  }
  else {
    tim->CCMR1 = UM32_TIM_CCMR1_CC1S_TI2 | UM32_TIM_CCMR1_CC2S_TI2;
    ts = UM32_TIM_SMCR_TS_TI2FP2;
    tim->SMCR = ts;
    tim->SMCR = ts | UM32_TIM_SMCR_SMS_RESET;
    if (!active_low) {
      tim->CCER = TIM_CCER_CC1E | TIM_CCER_CC1P | TIM_CCER_CC2E;
    }
    else {
      tim->CCER = TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC2P;
    }
    *wccrpp = &tim->CCR1;
    *pccrpp = &tim->CCR2;
  }

  tim->EGR  = TIM_EGR_UG;
  tim->SR   = 0U;
  tim->DIER = (dier & ~UM32_TIM_DIER_IRQ_MASK) |
              UM32_TIM_DIER_CCOF_DISABLE_ALL |
              irq_dier;
}

#endif /* UM32_TIM_H */

/** @} */
