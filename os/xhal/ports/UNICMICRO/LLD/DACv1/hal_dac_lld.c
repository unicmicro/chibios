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
 * @file    DACv1/hal_dac_lld.c
 * @brief   UM324xF DAC subsystem low level driver source.
 *
 * @addtogroup DAC
 * @{
 */

#include "hal.h"

#if HAL_USE_DAC || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/** @brief DAC1 CH1 driver identifier.*/
#if UM32_DAC_USE_DAC1_CH1 || defined(__DOXYGEN__)
DACDriver DACD1;
#endif

/** @brief DAC1 CH2 driver identifier.*/
#if (UM32_DAC_USE_DAC1_CH2 && !UM32_DAC_DUAL_MODE) || defined(__DOXYGEN__)
DACDriver DACD2;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Default DAC configuration (12-bit right-aligned, output buffer on).
 */
static const DACConfig default_config = {
  .init     = 0U,
  .datamode = DAC_DHRM_12BIT_RIGHT,
#if UM32_DAC_DUAL_MODE == TRUE
  .cr       = DAC_CTRL_BUF0 | DAC_CTRL_BUF1
#else
  .cr       = DAC_CTRL_BUF0
#endif
};

#if UM32_DAC_USE_DAC1_CH1 == TRUE
static const dacparams_t dac1_ch1_params = {
  .dac        = DAC,
  .dataoffset = UM32_DAC_CH1_DATA_OFFSET,
  .regshift   = UM32_DAC_CH1_SHIFT,
  .regmask    = UM32_DAC_CH1_PRESERVE_MASK,
  .dmastream  = UM32_DAC_DAC1_CH1_DMA_STREAM,
  .dmaperiph  = UM32_DMA1_REQ_DAC1,
  .dmaprio    = UM32_DAC_DAC1_CH1_DMA_PRIORITY,
  .dmairqprio = UM32_DAC_DAC1_CH1_DMA_IRQ_PRIORITY
};
#endif

#if (UM32_DAC_USE_DAC1_CH2 == TRUE) && (UM32_DAC_DUAL_MODE == FALSE)
static const dacparams_t dac1_ch2_params = {
  .dac        = DAC,
  .dataoffset = UM32_DAC_CH2_DATA_OFFSET,
  .regshift   = UM32_DAC_CH2_SHIFT,
  .regmask    = UM32_DAC_CH2_PRESERVE_MASK,
  .dmastream  = UM32_DAC_DAC1_CH2_DMA_STREAM,
  .dmaperiph  = UM32_DMA1_REQ_DAC2,
  .dmaprio    = UM32_DAC_DAC1_CH2_DMA_PRIORITY,
  .dmairqprio = UM32_DAC_DAC1_CH2_DMA_IRQ_PRIORITY
};
#endif

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Arms one half-buffer block on the allocated DesignWare DMA stream.
 *
 * @param[in] dacp      pointer to the @p DACDriver object
 * @param[in] half      half index (0 or 1)
 */
static void dac_arm_dma_half(DACDriver *dacp, uint8_t half) {
  uint32_t sar;

  sar = (uint32_t)(uintptr_t)dacp->samples +
        ((half != 0U) ? dacp->half_bytes : 0U);
  um32_dma_setup_channel(dacp->dma,
                         sar,
                         dacp->dma_dar,
                         dacp->half_items,
                         dacp->dma_ctl,
                         dacp->dma_cfg,
                         dacp->dma_cfgh);
  um32_dma_set_irq_masks(dacp->dma, true, false, true);
  um32_dma_enable_channel(dacp->dma);
}

/**
 * @brief   DMA TX completion and error ISR callback.
 *
 * @param[in] p         pointer to the @p DACDriver object
 * @param[in] flags     active @p UM32_DMA_ISR_* flags
 */
static void dac_lld_serve_dma_interrupt(void *p, uint32_t flags) {
  DACDriver *dacp = (DACDriver *)p;
  uint32_t sequence;

  if ((dacp->state != HAL_DRV_STATE_ACTIVE) || (dacp->grpp == NULL)) {
    return;
  }
  sequence = dacp->sequence;

  if ((flags & UM32_DMA_ISR_ERR) != 0U) {
    _dac_isr_error_code(dacp, DAC_ERR_DMAFAILURE);
    return;
  }

  if (dacp->depth == 1U) {
    if ((flags & UM32_DMA_ISR_BLOCK) != 0U) {
      _dac_isr_full_code(dacp);
    }
    return;
  }

  if ((flags & UM32_DMA_ISR_TFR) != 0U) {
    if (dacp->half_index == 0U) {
      dacp->half_index = 1U;
      dac_arm_dma_half(dacp, 1U);
      _dac_isr_half_code(dacp);
    }
    else {
      dacp->half_index = 0U;
      dac_arm_dma_half(dacp, 0U);
      if ((dacp->state == HAL_DRV_STATE_ACTIVE) &&
          (dacp->sequence == sequence)) {
        _dac_isr_full_code(dacp);
      }
    }
  }
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

/**
 * @brief   DAC shared DMA-underrun interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_DAC_HANDLER) {
  uint32_t isr;
  uint32_t flags;
  uint32_t pending;
#if UM32_DAC_USE_DAC1_CH1
  uint32_t seq1;
#endif
#if UM32_DAC_USE_DAC1_CH2 && !UM32_DAC_DUAL_MODE
  uint32_t seq2;
#endif

  CH_IRQ_PROLOGUE();

  isr     = DAC->IS;
  flags   = isr & (DAC_IS_DMAIT0 | DAC_IS_DMAIT1);
  pending = flags & DAC->CTRL;
#if UM32_DAC_USE_DAC1_CH1
  seq1 = DACD1.sequence;
#endif
#if UM32_DAC_USE_DAC1_CH2 && !UM32_DAC_DUAL_MODE
  seq2 = DACD2.sequence;
#endif

  /* Clear only captured W1C flags.*/
  if (flags != 0U) {
    DAC->IS = flags;
  }

#if UM32_DAC_USE_DAC1_CH1
  if (((pending & DAC_IS_DMAIT0) != 0U) &&
      (DACD1.grpp != NULL) &&
      (DACD1.sequence == seq1)) {
    _dac_isr_error_code(&DACD1, DAC_ERR_UNDERFLOW);
  }
#endif

#if UM32_DAC_USE_DAC1_CH2 && !UM32_DAC_DUAL_MODE
  if (((pending & DAC_IS_DMAIT1) != 0U) &&
      (DACD2.grpp != NULL) &&
      (DACD2.sequence == seq2)) {
    _dac_isr_error_code(&DACD2, DAC_ERR_UNDERFLOW);
  }
#endif

  CH_IRQ_EPILOGUE();
}

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level DAC driver initialization.
 *
 * @notapi
 */
void dac_lld_init(void) {

#if UM32_DAC_USE_DAC1_CH1
  dacObjectInit(&DACD1);
  DACD1.params   = &dac1_ch1_params;
  DACD1.dma      = NULL;
  DACD1.sequence = 0U;
#endif

#if UM32_DAC_USE_DAC1_CH2 && !UM32_DAC_DUAL_MODE
  dacObjectInit(&DACD2);
  DACD2.params   = &dac1_ch2_params;
  DACD2.dma      = NULL;
  DACD2.sequence = 0U;
#endif
}

/**
 * @brief   Applies a configuration.
 *
 * @param[in,out] dacp          Pointer to the DAC driver instance.
 * @param[in]     config        Pointer to the configuration structure.
 * @return                      The accepted configuration or @p NULL.
 *
 * @notapi
 */
const DACConfig *dac_lld_setcfg(DACDriver *dacp, const DACConfig *config) {

  if (config == NULL) {
    return dac_lld_selcfg(dacp, 0U);
  }

  return config;
}

/**
 * @brief   Selects one of the predefined configurations.
 *
 * @param[in,out] dacp          Pointer to the DAC driver instance.
 * @param[in]     cfgnum        Configuration selector.
 * @return                      The selected configuration or @p NULL.
 *
 * @notapi
 */
const DACConfig *dac_lld_selcfg(DACDriver *dacp, unsigned cfgnum) {

  (void)dacp;

  if (cfgnum != 0U) {
    return NULL;
  }

  return &default_config;
}

/**
 * @brief   Associates a callback to the DAC instance.
 *
 * @param[in,out] dacp          Pointer to the DAC driver instance.
 * @param[in]     cb            Callback function pointer.
 *
 * @notapi
 */
void dac_lld_set_callback(DACDriver *dacp, drv_cb_t cb) {

  (void)dacp;
  (void)cb;
}

/**
 * @brief   Configures and activates the DAC peripheral.
 *
 * @param[in,out] dacp          Pointer to the DAC driver instance.
 * @return                      The operation status.
 *
 * @notapi
 */
msg_t dac_lld_start(DACDriver *dacp) {
  const DACConfig *cfg;
  uint32_t ctrl;
  msg_t msg;

  cfg = (const DACConfig *)dacp->config;
  if (cfg == NULL) {
    cfg = dac_lld_selcfg(dacp, 0U);
  }
  if (cfg == NULL) {
    return HAL_RET_CONFIG_ERROR;
  }
  dacp->config = cfg;

  chSysLock();
  if ((RCM->APB1CKENR & RCM_APB1CKENR_DACEN) == 0U) {
    rcmEnableDAC();
    rcmResetDAC();
  }
  nvicEnableVector(UM32_DAC_NUMBER, UM32_DAC_IRQ_PRIORITY);

#if UM32_DAC_DUAL_MODE == FALSE
  ctrl = dacp->params->dac->CTRL & dacp->params->regmask;
  ctrl |= (DAC_CTRL_DACEN0 |
           (cfg->cr & UM32_DAC_SINGLE_CFG_MASK)) <<
          dacp->params->regshift;
  dacp->params->dac->CTRL = ctrl;
  msg = dac_lld_put_channel(dacp, 0U, (dacsample_t)cfg->init);
#else
  ctrl = (cfg->cr & UM32_DAC_DUAL_CFG_MASK) |
         DAC_CTRL_DACEN0 | DAC_CTRL_DACEN1;
  dacp->params->dac->CTRL = ctrl;
  msg = dac_lld_put_channel(dacp, 0U, (dacsample_t)cfg->init);
  if (msg == HAL_RET_SUCCESS) {
    msg = dac_lld_put_channel(dacp, 1U, (dacsample_t)(cfg->init >> 16U));
  }
#endif
  chSysUnlock();

  return msg;
}

/**
 * @brief   Deactivates the DAC peripheral.
 *
 * @param[in,out] dacp          Pointer to the DAC driver instance.
 *
 * @notapi
 */
void dac_lld_stop(DACDriver *dacp) {

  if (dacp->state != HAL_DRV_STATE_STOP) {
    chSysLock();
    if (dacp->dma != NULL) {
      dac_lld_stop_conversion(dacp);
    }
#if UM32_DAC_DUAL_MODE == FALSE
    dacp->params->dac->CTRL &= dacp->params->regmask;
    if ((dacp->params->dac->CTRL & (DAC_CTRL_DACEN0 | DAC_CTRL_DACEN1)) == 0U) {
      nvicDisableVector(UM32_DAC_NUMBER);
      rcmDisableDAC();
    }
#else
    dacp->params->dac->CTRL = 0U;
    nvicDisableVector(UM32_DAC_NUMBER);
    rcmDisableDAC();
#endif
    chSysUnlock();
  }
}

/**
 * @brief   Outputs a value directly on a DAC channel.
 *
 * @param[in,out] dacp          Pointer to the DAC driver instance.
 * @param[in]     channel       DAC channel number.
 * @param[in]     sample        Value to be output.
 * @return                      The operation status.
 *
 * @notapi
 */
msg_t dac_lld_put_channel(DACDriver *dacp,
                          dacchannel_t channel,
                          dacsample_t sample) {
  const DACConfig *cfg = (const DACConfig *)dacp->config;

#if UM32_DAC_DUAL_MODE == TRUE
  if (dacp->grpp != NULL) {
    chDbgAssert((dacp->grpp->num_channels == 1U) && (channel == 1U),
                "channel busy");
  }
#endif

  if (!um32_dac_put_sample(dacp->params, cfg->datamode, channel, sample)) {
    return HAL_RET_CONFIG_ERROR;
  }

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Starts a DAC conversion.
 *
 * @param[in,out] dacp          Pointer to the DAC driver instance.
 * @return                      The operation status.
 *
 * @notapi
 */
msg_t dac_lld_start_conversion(DACDriver *dacp) {
  const DACConfig *cfg = (const DACConfig *)dacp->config;
  uint32_t dar;
  uint32_t width_ctl;
  uint32_t item_bytes;
  uint32_t expected_nch;
  uint32_t block_items;
  uint32_t ctrl;
  uint32_t trig;

  if (!um32_dac_dma_format(dacp->params, cfg->datamode,
                           &dar, &width_ctl, &item_bytes, &expected_nch)) {
    return HAL_RET_CONFIG_ERROR;
  }
  if (dacp->grpp->num_channels != expected_nch) {
    return HAL_RET_CONFIG_ERROR;
  }
  if ((dacp->grpp->trigger & ~DAC_TRG_MASK) != 0U) {
    return HAL_RET_CONFIG_ERROR;
  }

  block_items = (dacp->depth == 1U) ? 1U : (uint32_t)(dacp->depth / 2U);
  if ((block_items == 0U) || (block_items > UM32_DMA_MAX_TRANSFER)) {
    return HAL_RET_CONFIG_ERROR;
  }

  dacp->dma = dmaStreamAllocI(dacp->params->dmastream,
                              dacp->params->dmairqprio,
                              dac_lld_serve_dma_interrupt,
                              (void *)dacp);
  if (dacp->dma == NULL) {
    return HAL_RET_NO_RESOURCE;
  }

  dacp->sequence++;
  dacp->dma_dar    = dar;
  dacp->dma_ctl    = UM32_DMA_CTL_INT_EN | UM32_DMA_CTL_TT_M2P |
                     UM32_DMA_CTL_SINC_INC | UM32_DMA_CTL_DINC_FIX |
                     UM32_DMA_CTL_SRC_MSIZE_1 | UM32_DMA_CTL_DST_MSIZE_1 |
                     width_ctl;
  dacp->dma_cfg    = UM32_DMA_CFG_PRIOR(dacp->params->dmaprio) |
                     UM32_DMA_CFG_SRC_HS_SW | UM32_DMA_CFG_DST_HS_HW;
  dacp->dma_cfgh   = UM32_DMA_CFGH_DST_PER(dacp->params->dmaperiph);
  dacp->half_items = block_items;
  dacp->half_bytes = block_items * item_bytes;
  dacp->half_index = 0U;

  if (dacp->depth == 1U) {
    um32_dma_setup_channel(dacp->dma,
                           (uint32_t)(uintptr_t)dacp->samples,
                           dacp->dma_dar,
                           1U,
                           dacp->dma_ctl,
                           dacp->dma_cfg | UM32_DMA_CFG_CIRCULAR,
                           dacp->dma_cfgh);
    um32_dma_set_irq_masks(dacp->dma, false, true, true);
    um32_dma_enable_channel(dacp->dma);
  }
  else {
    dac_arm_dma_half(dacp, 0U);
  }

  /* Clear stale underrun flag and arm DAC trigger + DMA request.*/
  DAC->IS = (DAC_IS_DMAIT0 << dacp->params->regshift);
  trig = (dacp->grpp->trigger & DAC_TRG_MASK) << DAC_CTRL_TSEL0_Pos;

#if UM32_DAC_DUAL_MODE == FALSE
  ctrl = dacp->params->dac->CTRL & dacp->params->regmask;
  ctrl |= (DAC_CTRL_DMAIE0 | DAC_CTRL_DMAEN0 | trig | DAC_CTRL_TEN0 |
           DAC_CTRL_DACEN0 |
           (cfg->cr & UM32_DAC_SINGLE_CFG_MASK)) <<
          dacp->params->regshift;
#else
  ctrl = (cfg->cr & UM32_DAC_DUAL_CFG_MASK) |
         DAC_CTRL_DMAIE0 | DAC_CTRL_DMAEN0 | trig | DAC_CTRL_TEN0 |
         DAC_CTRL_DACEN0 | DAC_CTRL_DACEN1;
#endif
  dacp->params->dac->CTRL = ctrl;

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Stops an ongoing conversion.
 *
 * @param[in,out] dacp          Pointer to the DAC driver instance.
 *
 * @iclass
 */
void dac_lld_stop_conversion(DACDriver *dacp) {
  const DACConfig *cfg = (const DACConfig *)dacp->config;
  uint32_t ctrl;

  if (dacp->dma != NULL) {
    dmaStreamDisable(dacp->dma);
    dmaStreamFreeI(dacp->dma);
    dacp->dma = NULL;
  }

#if UM32_DAC_DUAL_MODE == FALSE
  ctrl = dacp->params->dac->CTRL & dacp->params->regmask;
  ctrl |= (DAC_CTRL_DACEN0 |
           (cfg->cr & UM32_DAC_SINGLE_CFG_MASK)) <<
          dacp->params->regshift;
#else
  ctrl = (cfg->cr & UM32_DAC_DUAL_CFG_MASK) |
         DAC_CTRL_DACEN0 | DAC_CTRL_DACEN1;
#endif
  dacp->params->dac->CTRL = ctrl;
  DAC->IS = (DAC_IS_DMAIT0 << dacp->params->regshift);
}

#endif /* HAL_USE_DAC */

/** @} */
