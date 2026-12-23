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
 * @file    UM324xF/um32_isr.c
 * @brief   UM324xF Classic HAL ISR handler code.
 *
 * @addtogroup HAL
 * @{
 */

#include "hal.h"

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if (defined(UM32_TIM1_IS_USED) || defined(UM32_TIM9_IS_USED)) &&           \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_IRQ_TIM1_BRK_TIM9_PRIORITY)
#error "Invalid IRQ priority assigned to TIM1_BRK_TIM9"
#endif

#if (defined(UM32_TIM1_IS_USED) || defined(UM32_TIM10_IS_USED)) &&          \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_IRQ_TIM1_UP_TIM10_PRIORITY)
#error "Invalid IRQ priority assigned to TIM1_UP_TIM10"
#endif

#if (defined(UM32_TIM1_IS_USED) || defined(UM32_TIM11_IS_USED)) &&          \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_IRQ_TIM1_TRG_COM_TIM11_PRIORITY)
#error "Invalid IRQ priority assigned to TIM1_TRG_COM_TIM11"
#endif

#if defined(UM32_TIM1_IS_USED) &&                                           \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_IRQ_TIM1_CC_PRIORITY)
#error "Invalid IRQ priority assigned to TIM1_CC"
#endif

#if defined(UM32_TIM2_IS_USED) && !UM32_ST_USE_TIM2 &&                      \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_IRQ_TIM2_PRIORITY)
#error "Invalid IRQ priority assigned to TIM2"
#endif

#if defined(UM32_TIM3_IS_USED) && !UM32_ST_USE_TIM3 &&                      \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_IRQ_TIM3_PRIORITY)
#error "Invalid IRQ priority assigned to TIM3"
#endif

#if defined(UM32_TIM4_IS_USED) && !UM32_ST_USE_TIM4 &&                      \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_IRQ_TIM4_PRIORITY)
#error "Invalid IRQ priority assigned to TIM4"
#endif

#if defined(UM32_TIM5_IS_USED) && !UM32_ST_USE_TIM5 &&                      \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_IRQ_TIM5_PRIORITY)
#error "Invalid IRQ priority assigned to TIM5"
#endif

#if defined(UM32_TIM6_IS_USED) &&                                           \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_IRQ_TIM6_PRIORITY)
#error "Invalid IRQ priority assigned to TIM6"
#endif

#if defined(UM32_TIM7_IS_USED) &&                                           \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_IRQ_TIM7_PRIORITY)
#error "Invalid IRQ priority assigned to TIM7"
#endif

#if (defined(UM32_TIM8_IS_USED) || defined(UM32_TIM12_IS_USED)) &&          \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_IRQ_TIM8_BRK_TIM12_PRIORITY)
#error "Invalid IRQ priority assigned to TIM8_BRK_TIM12"
#endif

#if (defined(UM32_TIM8_IS_USED) || defined(UM32_TIM13_IS_USED)) &&          \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_IRQ_TIM8_UP_TIM13_PRIORITY)
#error "Invalid IRQ priority assigned to TIM8_UP_TIM13"
#endif

#if (defined(UM32_TIM8_IS_USED) || defined(UM32_TIM14_IS_USED)) &&          \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_IRQ_TIM8_TRG_COM_TIM14_PRIORITY)
#error "Invalid IRQ priority assigned to TIM8_TRG_COM_TIM14"
#endif

#if defined(UM32_TIM8_IS_USED) &&                                           \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_IRQ_TIM8_CC_PRIORITY)
#error "Invalid IRQ priority assigned to TIM8_CC"
#endif

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if (HAL_USE_PAL && (PAL_USE_WAIT || PAL_USE_CALLBACKS)) || defined(__DOXYGEN__)
/**
 * @brief   EXTI[0] interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_EXTI0_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  _pal_lld_serve_interrupt(0x0001U);

  OSAL_IRQ_EPILOGUE();
}

/**
 * @brief   EXTI[1] interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_EXTI1_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  _pal_lld_serve_interrupt(0x0002U);

  OSAL_IRQ_EPILOGUE();
}

/**
 * @brief   EXTI[2] interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_EXTI2_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  _pal_lld_serve_interrupt(0x0004U);

  OSAL_IRQ_EPILOGUE();
}

/**
 * @brief   EXTI[3] interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_EXTI3_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  _pal_lld_serve_interrupt(0x0008U);

  OSAL_IRQ_EPILOGUE();
}

/**
 * @brief   EXTI[4] interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_EXTI4_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  _pal_lld_serve_interrupt(0x0010U);

  OSAL_IRQ_EPILOGUE();
}

/**
 * @brief   EXTI[9:5] interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_EXTI9_5_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  _pal_lld_serve_interrupt(0x03E0U);

  OSAL_IRQ_EPILOGUE();
}

/**
 * @brief   EXTI[15:10] interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_EXTI15_10_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  _pal_lld_serve_interrupt(0xFC00U);

  OSAL_IRQ_EPILOGUE();
}
#endif /* HAL_USE_PAL && (PAL_USE_WAIT || PAL_USE_CALLBACKS) */

#if defined(UM32_TIM1_IS_USED) || defined(UM32_TIM9_IS_USED) ||             \
    defined(__DOXYGEN__)
/**
 * @brief   TIM1-BRK and TIM9 shared interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_TIM1_BRK_TIM9_HANDLER) {

  OSAL_IRQ_PROLOGUE();

#if HAL_USE_GPT
#if UM32_GPT_USE_TIM9
  gpt_lld_serve_interrupt(&GPTD9);
#endif
#endif
#if HAL_USE_ICU
#if UM32_ICU_USE_TIM9
  icu_lld_serve_interrupt(&ICUD9);
#endif
#endif
#if HAL_USE_PWM
#if UM32_PWM_USE_TIM9
  pwm_lld_serve_interrupt(&PWMD9);
#endif
#endif

  OSAL_IRQ_EPILOGUE();
}
#endif

#if defined(UM32_TIM1_IS_USED) || defined(UM32_TIM10_IS_USED) ||            \
    defined(__DOXYGEN__)
/**
 * @brief   TIM1-UP and TIM10 shared interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_TIM1_UP_TIM10_HANDLER) {

  OSAL_IRQ_PROLOGUE();

#if HAL_USE_GPT
#if UM32_GPT_USE_TIM1
  gpt_lld_serve_interrupt(&GPTD1);
#endif
#if UM32_GPT_USE_TIM10
  gpt_lld_serve_interrupt(&GPTD10);
#endif
#endif
#if HAL_USE_ICU
#if UM32_ICU_USE_TIM1
  icu_lld_serve_interrupt(&ICUD1);
#endif
#if UM32_ICU_USE_TIM10
  icu_lld_serve_interrupt(&ICUD10);
#endif
#endif
#if HAL_USE_PWM
#if UM32_PWM_USE_TIM1
  pwm_lld_serve_interrupt(&PWMD1);
#endif
#if UM32_PWM_USE_TIM10
  pwm_lld_serve_interrupt(&PWMD10);
#endif
#endif

  OSAL_IRQ_EPILOGUE();
}
#endif

#if defined(UM32_TIM1_IS_USED) || defined(UM32_TIM11_IS_USED) ||            \
    defined(__DOXYGEN__)
/**
 * @brief   TIM1-TRG-COM and TIM11 shared interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_TIM1_TRG_COM_TIM11_HANDLER) {

  OSAL_IRQ_PROLOGUE();

#if HAL_USE_GPT
#if UM32_GPT_USE_TIM11
  gpt_lld_serve_interrupt(&GPTD11);
#endif
#endif
#if HAL_USE_ICU
#if UM32_ICU_USE_TIM11
  icu_lld_serve_interrupt(&ICUD11);
#endif
#endif
#if HAL_USE_PWM
#if UM32_PWM_USE_TIM11
  pwm_lld_serve_interrupt(&PWMD11);
#endif
#endif

  OSAL_IRQ_EPILOGUE();
}
#endif

#if defined(UM32_TIM1_IS_USED) || defined(__DOXYGEN__)
/**
 * @brief   TIM1-CC interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_TIM1_CC_HANDLER) {

  OSAL_IRQ_PROLOGUE();

#if HAL_USE_ICU
#if UM32_ICU_USE_TIM1
  icu_lld_serve_interrupt(&ICUD1);
#endif
#endif
#if HAL_USE_PWM
#if UM32_PWM_USE_TIM1
  pwm_lld_serve_interrupt(&PWMD1);
#endif
#endif

  OSAL_IRQ_EPILOGUE();
}
#endif

#if defined(UM32_TIM2_IS_USED) || defined(__DOXYGEN__)
/**
 * @brief   TIM2 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_TIM2_HANDLER) {

  OSAL_IRQ_PROLOGUE();

#if HAL_USE_GPT
#if UM32_GPT_USE_TIM2
  gpt_lld_serve_interrupt(&GPTD2);
#endif
#endif
#if HAL_USE_ICU
#if UM32_ICU_USE_TIM2
  icu_lld_serve_interrupt(&ICUD2);
#endif
#endif
#if HAL_USE_PWM
#if UM32_PWM_USE_TIM2
  pwm_lld_serve_interrupt(&PWMD2);
#endif
#endif
#if UM32_ST_USE_TIM2
  st_lld_serve_interrupt();
#endif

  OSAL_IRQ_EPILOGUE();
}
#endif

#if defined(UM32_TIM3_IS_USED) || defined(__DOXYGEN__)
/**
 * @brief   TIM3 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_TIM3_HANDLER) {

  OSAL_IRQ_PROLOGUE();

#if HAL_USE_GPT
#if UM32_GPT_USE_TIM3
  gpt_lld_serve_interrupt(&GPTD3);
#endif
#endif
#if HAL_USE_ICU
#if UM32_ICU_USE_TIM3
  icu_lld_serve_interrupt(&ICUD3);
#endif
#endif
#if HAL_USE_PWM
#if UM32_PWM_USE_TIM3
  pwm_lld_serve_interrupt(&PWMD3);
#endif
#endif
#if UM32_ST_USE_TIM3
  st_lld_serve_interrupt();
#endif

  OSAL_IRQ_EPILOGUE();
}
#endif

#if defined(UM32_TIM4_IS_USED) || defined(__DOXYGEN__)
/**
 * @brief   TIM4 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_TIM4_HANDLER) {

  OSAL_IRQ_PROLOGUE();

#if HAL_USE_GPT
#if UM32_GPT_USE_TIM4
  gpt_lld_serve_interrupt(&GPTD4);
#endif
#endif
#if HAL_USE_ICU
#if UM32_ICU_USE_TIM4
  icu_lld_serve_interrupt(&ICUD4);
#endif
#endif
#if HAL_USE_PWM
#if UM32_PWM_USE_TIM4
  pwm_lld_serve_interrupt(&PWMD4);
#endif
#endif
#if UM32_ST_USE_TIM4
  st_lld_serve_interrupt();
#endif

  OSAL_IRQ_EPILOGUE();
}
#endif

#if defined(UM32_TIM5_IS_USED) || defined(__DOXYGEN__)
/**
 * @brief   TIM5 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_TIM5_HANDLER) {

  OSAL_IRQ_PROLOGUE();

#if HAL_USE_GPT
#if UM32_GPT_USE_TIM5
  gpt_lld_serve_interrupt(&GPTD5);
#endif
#endif
#if HAL_USE_ICU
#if UM32_ICU_USE_TIM5
  icu_lld_serve_interrupt(&ICUD5);
#endif
#endif
#if HAL_USE_PWM
#if UM32_PWM_USE_TIM5
  pwm_lld_serve_interrupt(&PWMD5);
#endif
#endif
#if UM32_ST_USE_TIM5
  st_lld_serve_interrupt();
#endif

  OSAL_IRQ_EPILOGUE();
}
#endif

#if defined(UM32_TIM6_IS_USED) || defined(__DOXYGEN__)
/**
 * @brief   TIM6 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_TIM6_HANDLER) {

  OSAL_IRQ_PROLOGUE();

#if HAL_USE_GPT
#if UM32_GPT_USE_TIM6
  gpt_lld_serve_interrupt(&GPTD6);
#endif
#endif

  OSAL_IRQ_EPILOGUE();
}
#endif

#if defined(UM32_TIM7_IS_USED) || defined(__DOXYGEN__)
/**
 * @brief   TIM7 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_TIM7_HANDLER) {

  OSAL_IRQ_PROLOGUE();

#if HAL_USE_GPT
#if UM32_GPT_USE_TIM7
  gpt_lld_serve_interrupt(&GPTD7);
#endif
#endif

  OSAL_IRQ_EPILOGUE();
}
#endif

#if defined(UM32_TIM8_IS_USED) || defined(UM32_TIM12_IS_USED) ||            \
    defined(__DOXYGEN__)
/**
 * @brief   TIM8-BRK and TIM12 shared interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_TIM8_BRK_TIM12_HANDLER) {

  OSAL_IRQ_PROLOGUE();

#if HAL_USE_GPT
#if UM32_GPT_USE_TIM12
  gpt_lld_serve_interrupt(&GPTD12);
#endif
#endif
#if HAL_USE_ICU
#if UM32_ICU_USE_TIM12
  icu_lld_serve_interrupt(&ICUD12);
#endif
#endif
#if HAL_USE_PWM
#if UM32_PWM_USE_TIM12
  pwm_lld_serve_interrupt(&PWMD12);
#endif
#endif

  OSAL_IRQ_EPILOGUE();
}
#endif

#if defined(UM32_TIM8_IS_USED) || defined(UM32_TIM13_IS_USED) ||            \
    defined(__DOXYGEN__)
/**
 * @brief   TIM8-UP and TIM13 shared interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_TIM8_UP_TIM13_HANDLER) {

  OSAL_IRQ_PROLOGUE();

#if HAL_USE_GPT
#if UM32_GPT_USE_TIM8
  gpt_lld_serve_interrupt(&GPTD8);
#endif
#if UM32_GPT_USE_TIM13
  gpt_lld_serve_interrupt(&GPTD13);
#endif
#endif
#if HAL_USE_ICU
#if UM32_ICU_USE_TIM8
  icu_lld_serve_interrupt(&ICUD8);
#endif
#if UM32_ICU_USE_TIM13
  icu_lld_serve_interrupt(&ICUD13);
#endif
#endif
#if HAL_USE_PWM
#if UM32_PWM_USE_TIM8
  pwm_lld_serve_interrupt(&PWMD8);
#endif
#if UM32_PWM_USE_TIM13
  pwm_lld_serve_interrupt(&PWMD13);
#endif
#endif

  OSAL_IRQ_EPILOGUE();
}
#endif

#if defined(UM32_TIM8_IS_USED) || defined(UM32_TIM14_IS_USED) ||            \
    defined(__DOXYGEN__)
/**
 * @brief   TIM8-TRG-COM and TIM14 shared interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_TIM8_TRG_COM_TIM14_HANDLER) {

  OSAL_IRQ_PROLOGUE();

#if HAL_USE_GPT
#if UM32_GPT_USE_TIM14
  gpt_lld_serve_interrupt(&GPTD14);
#endif
#endif
#if HAL_USE_ICU
#if UM32_ICU_USE_TIM14
  icu_lld_serve_interrupt(&ICUD14);
#endif
#endif
#if HAL_USE_PWM
#if UM32_PWM_USE_TIM14
  pwm_lld_serve_interrupt(&PWMD14);
#endif
#endif

  OSAL_IRQ_EPILOGUE();
}
#endif

#if defined(UM32_TIM8_IS_USED) || defined(__DOXYGEN__)
/**
 * @brief   TIM8-CC interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_TIM8_CC_HANDLER) {

  OSAL_IRQ_PROLOGUE();

#if HAL_USE_ICU
#if UM32_ICU_USE_TIM8
  icu_lld_serve_interrupt(&ICUD8);
#endif
#endif
#if HAL_USE_PWM
#if UM32_PWM_USE_TIM8
  pwm_lld_serve_interrupt(&PWMD8);
#endif
#endif

  OSAL_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Enables IRQ sources.
 *
 * @notapi
 */
void irqInit(void) {

#if defined(UM32_TIM1_IS_USED) || defined(UM32_TIM9_IS_USED)
  nvicEnableVector(UM32_TIM1_BRK_TIM9_NUMBER,
                   UM32_IRQ_TIM1_BRK_TIM9_PRIORITY);
#endif
#if defined(UM32_TIM1_IS_USED) || defined(UM32_TIM10_IS_USED)
  nvicEnableVector(UM32_TIM1_UP_TIM10_NUMBER,
                   UM32_IRQ_TIM1_UP_TIM10_PRIORITY);
#endif
#if defined(UM32_TIM1_IS_USED) || defined(UM32_TIM11_IS_USED)
  nvicEnableVector(UM32_TIM1_TRG_COM_TIM11_NUMBER,
                   UM32_IRQ_TIM1_TRG_COM_TIM11_PRIORITY);
#endif
#if defined(UM32_TIM1_IS_USED)
  nvicEnableVector(UM32_TIM1_CC_NUMBER, UM32_IRQ_TIM1_CC_PRIORITY);
#endif
#if defined(UM32_TIM2_IS_USED)
#if UM32_ST_USE_TIM2
  nvicEnableVector(UM32_TIM2_NUMBER, UM32_ST_IRQ_PRIORITY);
#else
  nvicEnableVector(UM32_TIM2_NUMBER, UM32_IRQ_TIM2_PRIORITY);
#endif
#endif
#if defined(UM32_TIM3_IS_USED)
#if UM32_ST_USE_TIM3
  nvicEnableVector(UM32_TIM3_NUMBER, UM32_ST_IRQ_PRIORITY);
#else
  nvicEnableVector(UM32_TIM3_NUMBER, UM32_IRQ_TIM3_PRIORITY);
#endif
#endif
#if defined(UM32_TIM4_IS_USED)
#if UM32_ST_USE_TIM4
  nvicEnableVector(UM32_TIM4_NUMBER, UM32_ST_IRQ_PRIORITY);
#else
  nvicEnableVector(UM32_TIM4_NUMBER, UM32_IRQ_TIM4_PRIORITY);
#endif
#endif
#if defined(UM32_TIM5_IS_USED)
#if UM32_ST_USE_TIM5
  nvicEnableVector(UM32_TIM5_NUMBER, UM32_ST_IRQ_PRIORITY);
#else
  nvicEnableVector(UM32_TIM5_NUMBER, UM32_IRQ_TIM5_PRIORITY);
#endif
#endif
#if defined(UM32_TIM6_IS_USED)
  nvicEnableVector(UM32_TIM6_NUMBER, UM32_IRQ_TIM6_PRIORITY);
#endif
#if defined(UM32_TIM7_IS_USED)
  nvicEnableVector(UM32_TIM7_NUMBER, UM32_IRQ_TIM7_PRIORITY);
#endif
#if defined(UM32_TIM8_IS_USED) || defined(UM32_TIM12_IS_USED)
  nvicEnableVector(UM32_TIM8_BRK_TIM12_NUMBER,
                   UM32_IRQ_TIM8_BRK_TIM12_PRIORITY);
#endif
#if defined(UM32_TIM8_IS_USED) || defined(UM32_TIM13_IS_USED)
  nvicEnableVector(UM32_TIM8_UP_TIM13_NUMBER,
                   UM32_IRQ_TIM8_UP_TIM13_PRIORITY);
#endif
#if defined(UM32_TIM8_IS_USED) || defined(UM32_TIM14_IS_USED)
  nvicEnableVector(UM32_TIM8_TRG_COM_TIM14_NUMBER,
                   UM32_IRQ_TIM8_TRG_COM_TIM14_PRIORITY);
#endif
#if defined(UM32_TIM8_IS_USED)
  nvicEnableVector(UM32_TIM8_CC_NUMBER, UM32_IRQ_TIM8_CC_PRIORITY);
#endif
#if HAL_USE_PAL && (PAL_USE_WAIT || PAL_USE_CALLBACKS)
  nvicEnableVector(UM32_EXTI0_NUMBER, UM32_IRQ_EXTI_PRIORITY);
  nvicEnableVector(UM32_EXTI1_NUMBER, UM32_IRQ_EXTI_PRIORITY);
  nvicEnableVector(UM32_EXTI2_NUMBER, UM32_IRQ_EXTI_PRIORITY);
  nvicEnableVector(UM32_EXTI3_NUMBER, UM32_IRQ_EXTI_PRIORITY);
  nvicEnableVector(UM32_EXTI4_NUMBER, UM32_IRQ_EXTI_PRIORITY);
  nvicEnableVector(UM32_EXTI9_5_NUMBER, UM32_IRQ_EXTI_PRIORITY);
  nvicEnableVector(UM32_EXTI15_10_NUMBER, UM32_IRQ_EXTI_PRIORITY);
#endif
}

/**
 * @brief   Disables IRQ sources.
 *
 * @notapi
 */
void irqDeinit(void) {

#if defined(UM32_TIM1_IS_USED) || defined(UM32_TIM9_IS_USED)
  nvicDisableVector(UM32_TIM1_BRK_TIM9_NUMBER);
#endif
#if defined(UM32_TIM1_IS_USED) || defined(UM32_TIM10_IS_USED)
  nvicDisableVector(UM32_TIM1_UP_TIM10_NUMBER);
#endif
#if defined(UM32_TIM1_IS_USED) || defined(UM32_TIM11_IS_USED)
  nvicDisableVector(UM32_TIM1_TRG_COM_TIM11_NUMBER);
#endif
#if defined(UM32_TIM1_IS_USED)
  nvicDisableVector(UM32_TIM1_CC_NUMBER);
#endif
#if defined(UM32_TIM2_IS_USED)
  nvicDisableVector(UM32_TIM2_NUMBER);
#endif
#if defined(UM32_TIM3_IS_USED)
  nvicDisableVector(UM32_TIM3_NUMBER);
#endif
#if defined(UM32_TIM4_IS_USED)
  nvicDisableVector(UM32_TIM4_NUMBER);
#endif
#if defined(UM32_TIM5_IS_USED)
  nvicDisableVector(UM32_TIM5_NUMBER);
#endif
#if defined(UM32_TIM6_IS_USED)
  nvicDisableVector(UM32_TIM6_NUMBER);
#endif
#if defined(UM32_TIM7_IS_USED)
  nvicDisableVector(UM32_TIM7_NUMBER);
#endif
#if defined(UM32_TIM8_IS_USED) || defined(UM32_TIM12_IS_USED)
  nvicDisableVector(UM32_TIM8_BRK_TIM12_NUMBER);
#endif
#if defined(UM32_TIM8_IS_USED) || defined(UM32_TIM13_IS_USED)
  nvicDisableVector(UM32_TIM8_UP_TIM13_NUMBER);
#endif
#if defined(UM32_TIM8_IS_USED) || defined(UM32_TIM14_IS_USED)
  nvicDisableVector(UM32_TIM8_TRG_COM_TIM14_NUMBER);
#endif
#if defined(UM32_TIM8_IS_USED)
  nvicDisableVector(UM32_TIM8_CC_NUMBER);
#endif
#if HAL_USE_PAL && (PAL_USE_WAIT || PAL_USE_CALLBACKS)
  nvicDisableVector(UM32_EXTI0_NUMBER);
  nvicDisableVector(UM32_EXTI1_NUMBER);
  nvicDisableVector(UM32_EXTI2_NUMBER);
  nvicDisableVector(UM32_EXTI3_NUMBER);
  nvicDisableVector(UM32_EXTI4_NUMBER);
  nvicDisableVector(UM32_EXTI9_5_NUMBER);
  nvicDisableVector(UM32_EXTI15_10_NUMBER);
#endif
}

/** @} */
