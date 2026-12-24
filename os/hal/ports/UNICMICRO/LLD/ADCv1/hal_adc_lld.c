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
 * @file    ADCv1/hal_adc_lld.c
 * @brief   UM324xF Classic HAL ADC subsystem low level driver source.
 *
 * @addtogroup ADC
 * @{
 */

#include "hal.h"

#if (HAL_USE_ADC == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/** @brief ADC1 driver identifier.*/
#if (UM32_ADC_USE_ADC1 == TRUE) || defined(__DOXYGEN__)
ADCDriver ADCD1;
#endif

/** @brief ADC2 driver identifier.*/
#if (UM32_ADC_USE_ADC2 == TRUE) || defined(__DOXYGEN__)
ADCDriver ADCD2;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Shared ADC IRQ service routine.
 *
 * @param[in] adcp      pointer to the @p ADCDriver object
 */
static void adc_lld_serve_interrupt(ADCDriver *adcp) {
  uint32_t mis = adcp->adc->MINTSTAT;

  if (mis == 0U) {
    return;
  }
  adcp->adc->INTSTAT = mis;

  if ((adcp->state != ADC_ACTIVE) || (adcp->grpp == NULL)) {
    return;
  }

  if ((mis & UM32_ADC_INTSTAT_AWD_MASK) != 0U) {
    _adc_isr_error_code(adcp, ADC_ERR_AWD);
    return;
  }

  if ((mis & ADC_INTSTAT_EORC) != 0U) {
    size_t nch = (size_t)adcp->grpp->num_channels;
    adcsample_t *dst = adcp->samples + (adcp->current_row * nch);
    size_t i;

    for (i = 0U; i < nch; i++) {
      dst[i] = (adcsample_t)(adcp->adc->CHDAT[adcp->seq_ch[i]] &
                             UM32_ADC_SAMPLE_MASK);
    }

    adcp->current_row++;
    if (adcp->current_row >= adcp->depth) {
      adcp->current_row = 0U;
      _adc_isr_full_code(adcp);
    }
    else if (adcp->grpp->circular && (adcp->depth > 1U) &&
             (adcp->current_row == (adcp->depth / 2U))) {
      _adc_isr_half_code(adcp);
    }
  }
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if (UM32_ADC_USE_ADC1 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   ADC1 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_ADC1_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  adc_lld_serve_interrupt(&ADCD1);

  OSAL_IRQ_EPILOGUE();
}
#endif

#if (UM32_ADC_USE_ADC2 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   ADC2 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_ADC2_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  adc_lld_serve_interrupt(&ADCD2);

  OSAL_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level ADC driver initialization.
 *
 * @notapi
 */
void adc_lld_init(void) {

#if UM32_ADC_USE_ADC1 == TRUE
  adcObjectInit(&ADCD1);
  ADCD1.adc = ADC1;
  ADCD1.current_row = 0U;
#endif

#if UM32_ADC_USE_ADC2 == TRUE
  adcObjectInit(&ADCD2);
  ADCD2.adc = ADC2;
  ADCD2.current_row = 0U;
#endif
}

/**
 * @brief   Configures and activates the ADC peripheral.
 *
 * @param[in] adcp      pointer to the @p ADCDriver object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t adc_lld_start(ADCDriver *adcp) {
  uint32_t clkctrl = 0U;
  uint32_t anctrl = 0U;

  if (adcp->config != NULL) {
    clkctrl = adcp->config->clkctrl;
    anctrl  = adcp->config->anctrl;
    if (!um32_adc_validate_cfg(clkctrl, anctrl)) {
      return HAL_RET_CONFIG_ERROR;
    }
  }

  if (adcp->state == ADC_STOP) {
#if UM32_ADC_USE_ADC1 == TRUE
    if (&ADCD1 == adcp) {
      rcmEnableADC1();
      rcmResetADC1();
      nvicEnableVector(UM32_ADC1_NUMBER, UM32_ADC_ADC1_IRQ_PRIORITY);
    }
#endif
#if UM32_ADC_USE_ADC2 == TRUE
    if (&ADCD2 == adcp) {
      rcmEnableADC2();
      rcmResetADC2();
      nvicEnableVector(UM32_ADC2_NUMBER, UM32_ADC_ADC2_IRQ_PRIORITY);
    }
#endif
  }

  um32_adc_hw_init(adcp->adc, clkctrl, anctrl);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the ADC peripheral.
 *
 * @param[in] adcp      pointer to the @p ADCDriver object
 *
 * @notapi
 */
void adc_lld_stop(ADCDriver *adcp) {

  if (adcp->state == ADC_READY) {
    um32_adc_hw_deinit(adcp->adc);

#if UM32_ADC_USE_ADC1 == TRUE
    if (&ADCD1 == adcp) {
      nvicDisableVector(UM32_ADC1_NUMBER);
      rcmDisableADC1();
    }
#endif
#if UM32_ADC_USE_ADC2 == TRUE
    if (&ADCD2 == adcp) {
      nvicDisableVector(UM32_ADC2_NUMBER);
      rcmDisableADC2();
    }
#endif
  }
}

/**
 * @brief   Starts an ADC conversion.
 *
 * @param[in] adcp      pointer to the @p ADCDriver object
 *
 * @notapi
 */
void adc_lld_start_conversion(ADCDriver *adcp) {
  const ADCConversionGroup *grpp = adcp->grpp;
  uint32_t clkctrl = 0U;
  uint32_t anctrl = 0U;

  osalDbgAssert(um32_adc_validate_group((uint32_t)grpp->num_channels,
                                        grpp->dgctrl,
                                        grpp->chavgcfg0,
                                        grpp->chavgcfg1,
                                        grpp->rglchcfg0,
                                        grpp->rglchcfg1,
                                        grpp->rglchcfg2,
                                        grpp->rglchcfg3,
                                        grpp->wdgen,
                                        grpp->wdgcond),
                "invalid conversion group");

  if (adcp->config != NULL) {
    clkctrl = adcp->config->clkctrl;
    anctrl  = adcp->config->anctrl;
  }

  adcp->current_row = 0U;
  um32_adc_hw_start_conversion(adcp->adc, clkctrl, anctrl,
                               grpp->circular, adcp->depth,
                               (uint32_t)grpp->num_channels,
                               grpp->dgctrl,
                               grpp->chavgcfg0, grpp->chavgcfg1,
                               grpp->rglchcfg0, grpp->rglchcfg1,
                               grpp->rglchcfg2, grpp->rglchcfg3,
                               grpp->wdgen, grpp->wdgcond,
                               adcp->seq_ch);
}

/**
 * @brief   Stops an ongoing conversion.
 *
 * @param[in] adcp      pointer to the @p ADCDriver object
 *
 * @notapi
 */
void adc_lld_stop_conversion(ADCDriver *adcp) {

  um32_adc_hw_stop_conversion(adcp->adc);
  adcp->current_row = 0U;
}

#endif /* HAL_USE_ADC == TRUE */

/** @} */
