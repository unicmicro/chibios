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
 * @brief   UM324xF XHAL ADC subsystem low level driver source.
 *
 * @addtogroup HAL_ADC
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
hal_adc_driver_c ADCD1;
#endif

/** @brief ADC2 driver identifier.*/
#if (UM32_ADC_USE_ADC2 == TRUE) || defined(__DOXYGEN__)
hal_adc_driver_c ADCD2;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Conversion groups of the default configuration.
 * @details A single conversion group sampling @p ADC_CHANNEL_IN0 with 8x
 *          hardware averaging.
 */
static const adc_conversion_groups_t adc_default_groups = {
  .grpsnum      = 1U,
  .grps         = {
    {
      .num_channels = 1U,
      .dgctrl       = 0U,
      .chavgcfg0    = ADC_CHAVGCFG0_CH(ADC_CHANNEL_IN0, ADC_AVG_8),
      .chavgcfg1    = 0U,
      .rglchcfg0    = ADC_RGLCHCFG0_CH1(ADC_CHANNEL_IN0),
      .rglchcfg1    = 0U,
      .rglchcfg2    = 0U,
      .rglchcfg3    = 0U,
      .wdgen        = 0U,
      .wdgcond      = 0U
    }
  }
};

/**
 * @brief   Driver default configuration.
 */
static const hal_adc_config_t adc_default_config = {
  .grps         = &adc_default_groups,
  .clkctrl      = 0U,
  .anctrl       = 0U
};

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Validates an XHAL ADC configuration and all its conversion groups.
 *
 * @param[in] config    pointer to the @p hal_adc_config_t structure
 * @return              Configuration validity.
 */
static bool adc_lld_validate_config(const hal_adc_config_t *config) {
  unsigned i;

  if (!um32_adc_validate_cfg(config->clkctrl, config->anctrl)) {
    return false;
  }

  if (config->grps == NULL) {
    return true;
  }

  for (i = 0U; i < config->grps->grpsnum; i++) {
    const adc_conversion_group_t *grpp = &config->grps->grps[i];

    if (!um32_adc_validate_group((uint32_t)grpp->num_channels,
                                 grpp->dgctrl,
                                 grpp->chavgcfg0,
                                 grpp->chavgcfg1,
                                 grpp->rglchcfg0,
                                 grpp->rglchcfg1,
                                 grpp->rglchcfg2,
                                 grpp->rglchcfg3,
                                 grpp->wdgen,
                                 grpp->wdgcond)) {
      return false;
    }
  }

  return true;
}

/**
 * @brief   Shared ADC IRQ service routine.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 */
static void adc_lld_serve_interrupt(hal_adc_driver_c *adcp) {
  uint32_t mis = adcp->adc->MINTSTAT;

  if (mis == 0U) {
    return;
  }
  adcp->adc->INTSTAT = mis;

  chSysLockFromISR();
  if (((adcp->state != ADC_ACTIVE_LINEAR) &&
       (adcp->state != ADC_ACTIVE_CIRCULAR)) ||
      (adcp->grpp == NULL)) {
    chSysUnlockFromISR();
    return;
  }

  if ((mis & UM32_ADC_INTSTAT_AWD_MASK) != 0U) {
    _adc_isr_error_code_i(adcp, ADC_ERR_AWD);
    chSysUnlockFromISR();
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
      _adc_isr_full_code_i(adcp);
    }
    else if ((adcp->state == ADC_ACTIVE_CIRCULAR) &&
             (adcp->depth > 1U) &&
             (adcp->current_row == (adcp->depth / 2U))) {
      _adc_isr_half_code_i(adcp);
    }
  }
  chSysUnlockFromISR();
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
CH_IRQ_HANDLER(UM32_ADC1_HANDLER) {

  CH_IRQ_PROLOGUE();

  adc_lld_serve_interrupt(&ADCD1);

  CH_IRQ_EPILOGUE();
}
#endif

#if (UM32_ADC_USE_ADC2 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   ADC2 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_ADC2_HANDLER) {

  CH_IRQ_PROLOGUE();

  adc_lld_serve_interrupt(&ADCD2);

  CH_IRQ_EPILOGUE();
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
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t adc_lld_start(hal_adc_driver_c *adcp) {
  const hal_adc_config_t *cfg = (const hal_adc_config_t *)adcp->config;

  if (adcp->state == HAL_DRV_STATE_STARTING) {
    if (false) {
    }
#if UM32_ADC_USE_ADC1 == TRUE
    else if (&ADCD1 == adcp) {
      rcmEnableADC1();
      rcmResetADC1();
      nvicEnableVector(UM32_ADC1_NUMBER, UM32_ADC_ADC1_IRQ_PRIORITY);
    }
#endif
#if UM32_ADC_USE_ADC2 == TRUE
    else if (&ADCD2 == adcp) {
      rcmEnableADC2();
      rcmResetADC2();
      nvicEnableVector(UM32_ADC2_NUMBER, UM32_ADC_ADC2_IRQ_PRIORITY);
    }
#endif
    else {
      chDbgAssert(false, "invalid ADC instance");
      return HAL_RET_NO_RESOURCE;
    }
  }

  um32_adc_hw_init(adcp->adc, cfg->clkctrl, cfg->anctrl);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the ADC peripheral.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 *
 * @notapi
 */
void adc_lld_stop(hal_adc_driver_c *adcp) {

  if (adcp->state == HAL_DRV_STATE_STOPPING) {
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
 * @brief   ADC configuration validation and selection.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 * @param[in] config    pointer to the @p hal_adc_config_t structure
 * @return              A pointer to the current configuration structure.
 * @retval NULL         if the configuration failed.
 *
 * @notapi
 */
const hal_adc_config_t *adc_lld_setcfg(hal_adc_driver_c *adcp,
                                       const hal_adc_config_t *config) {

  if (config == NULL) {
    config = &adc_default_config;
  }

  if (!adc_lld_validate_config(config)) {
    return NULL;
  }

  if (adcp->state == HAL_DRV_STATE_READY) {
    um32_adc_hw_init(adcp->adc, config->clkctrl, config->anctrl);
  }

  return config;
}

/**
 * @brief   Selects one of the pre-defined ADC configurations.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 * @param[in] cfgnum    driver configuration number
 * @return              The configuration pointer.
 *
 * @notapi
 */
const hal_adc_config_t *adc_lld_selcfg(hal_adc_driver_c *adcp,
                                       unsigned cfgnum) {
#if ADC_USE_CONFIGURATIONS == TRUE
  extern const adc_configurations_t adc_configurations;

  if (cfgnum >= adc_configurations.cfgsnum) {
    return NULL;
  }

  return adc_lld_setcfg(adcp, &adc_configurations.cfgs[cfgnum]);
#else

  if (cfgnum > 0U) {
    return NULL;
  }

  return adc_lld_setcfg(adcp, NULL);
#endif
}

/**
 * @brief   ADC callback setting.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 * @param[in] cb        callback function to be associated
 *
 * @notapi
 */
void adc_lld_set_callback(hal_adc_driver_c *adcp, drv_cb_t cb) {

  (void)adcp;
  (void)cb;
}

/**
 * @brief   Starts an ADC conversion.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 * @param[in] grpnum    conversion group number
 * @param[out] samples  samples buffer
 * @param[in] depth     buffer depth
 * @return              The operation status.
 *
 * @notapi
 */
msg_t adc_lld_start_conversion(hal_adc_driver_c *adcp, unsigned grpnum,
                               adcsample_t *samples, size_t depth) {
  const hal_adc_config_t *cfg = (const hal_adc_config_t *)adcp->config;
  const adc_conversion_group_t *grpp;
  bool circular = (adcp->state == ADC_ACTIVE_CIRCULAR);

  (void)samples;

  if ((cfg == NULL) || (cfg->grps == NULL) ||
      (grpnum >= cfg->grps->grpsnum)) {
    return HAL_RET_CONFIG_ERROR;
  }

  if (circular && (depth > 1U) && ((depth & 1U) != 0U)) {
    return HAL_RET_CONFIG_ERROR;
  }

  grpp = &cfg->grps->grps[grpnum];
  adcp->grpp = grpp;
  adcp->current_row = 0U;

  um32_adc_hw_start_conversion(adcp->adc, cfg->clkctrl, cfg->anctrl,
                               circular, depth,
                               (uint32_t)grpp->num_channels,
                               grpp->dgctrl,
                               grpp->chavgcfg0, grpp->chavgcfg1,
                               grpp->rglchcfg0, grpp->rglchcfg1,
                               grpp->rglchcfg2, grpp->rglchcfg3,
                               grpp->wdgen, grpp->wdgcond,
                               adcp->seq_ch);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Stops an ongoing conversion.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 *
 * @notapi
 */
void adc_lld_stop_conversion(hal_adc_driver_c *adcp) {

  um32_adc_hw_stop_conversion(adcp->adc);
  adcp->current_row = 0U;
}

#endif /* HAL_USE_ADC == TRUE */

/** @} */
