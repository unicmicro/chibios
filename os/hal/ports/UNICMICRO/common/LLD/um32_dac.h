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
 * @file    common/LLD/um32_dac.h
 * @brief   UM324xF DAC low-level helpers shared between HAL and XHAL.
 *
 * @addtogroup DAC
 * @{
 */

#ifndef UM32_DAC_H
#define UM32_DAC_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @name    UM324xF DAC hardware trigger encodings (TSEL field)
 * @{
 */
#define UM32_DAC_TRIG_TIM6                  0U
#define UM32_DAC_TRIG_TIM8                  1U
#define UM32_DAC_TRIG_TIM7                  2U
#define UM32_DAC_TRIG_TIM5                  3U
#define UM32_DAC_TRIG_TIM2                  4U
#define UM32_DAC_TRIG_TIM4                  5U
#define UM32_DAC_TRIG_EXT                   6U
#define UM32_DAC_TRIG_SW                    7U

#define DAC_TRG_MASK                        7U
#define DAC_TRG(n)                          ((uint32_t)(n) & DAC_TRG_MASK)
/** @} */

/**
 * @name    UM324xF DAC channel register layout constants
 * @{
 */
#define UM32_DAC_CH1_DATA_OFFSET            0U
#define UM32_DAC_CH2_DATA_OFFSET            3U
#define UM32_DAC_CH1_SHIFT                  0U
#define UM32_DAC_CH2_SHIFT                  16U
#define UM32_DAC_CH1_PRESERVE_MASK          0xFFFF0000U
#define UM32_DAC_CH2_PRESERVE_MASK          0x0000FFFFU
#define UM32_DAC_SINGLE_CFG_MASK            (DAC_CTRL_BUF0  |               \
                                             DAC_CTRL_WAVE0 |               \
                                             DAC_CTRL_MAMP0 |               \
                                             DAC_CTRL_DAC1_VREF_MODE)
#define UM32_DAC_DUAL_CFG_MASK              (UM32_DAC_SINGLE_CFG_MASK |     \
                                             (UM32_DAC_SINGLE_CFG_MASK <<   \
                                              UM32_DAC_CH2_SHIFT))
/** @} */

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Type of a DAC channel index.
 */
typedef uint32_t dacchannel_t;

/**
 * @brief   Type representing a DAC sample.
 */
typedef uint16_t dacsample_t;

/**
 * @brief   Samples alignment and size mode.
 */
typedef enum {
  DAC_DHRM_12BIT_RIGHT = 0,
  DAC_DHRM_12BIT_LEFT = 1,
  DAC_DHRM_8BIT_RIGHT = 2
#if (UM32_DAC_DUAL_MODE == TRUE) || defined(__DOXYGEN__)
  ,
  DAC_DHRM_12BIT_RIGHT_DUAL = 3,
  DAC_DHRM_12BIT_LEFT_DUAL = 4,
  DAC_DHRM_8BIT_RIGHT_DUAL = 5
#endif
} dacdhrmode_t;

/**
 * @brief   DAC channel hardware parameters structure.
 */
typedef struct {
  /**
   * @brief   Pointer to the DAC registers block.
   */
  DAC_TypeDef               *dac;
  /**
   * @brief   Word offset from @p DHR12R0 to channel @p DHR12Rx.
   */
  uint32_t                  dataoffset;
  /**
   * @brief   Bit shift in @p DAC_CTRL (0 or 16).
   */
  uint32_t                  regshift;
  /**
   * @brief   Mask preserving the opposite channel in @p DAC_CTRL.
   */
  uint32_t                  regmask;
  /**
   * @brief   DMA1 stream selector.
   */
  uint32_t                  dmastream;
  /**
   * @brief   DMA1 hardware handshake peripheral ID (5 or 6).
   */
  uint32_t                  dmaperiph;
  /**
   * @brief   DesignWare DMA channel priority (0..7).
   */
  uint32_t                  dmaprio;
  /**
   * @brief   DMA channel NVIC IRQ priority.
   */
  uint32_t                  dmairqprio;
} dacparams_t;

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Writes a single sample into the selected channel DHR register.
 *
 * @param[in] paramsp   pointer to channel hardware parameters
 * @param[in] datamode  data holding register alignment mode
 * @param[in] channel   channel index (0, or 1 in dual mode)
 * @param[in] sample    sample value
 * @return              @p true if @p datamode is valid.
 *
 * @notapi
 */
static inline bool um32_dac_put_sample(const dacparams_t *paramsp,
                                       dacdhrmode_t datamode,
                                       dacchannel_t channel,
                                       dacsample_t sample) {
  DAC_TypeDef *dacp = paramsp->dac;

  switch (datamode) {
  case DAC_DHRM_12BIT_RIGHT:
#if UM32_DAC_DUAL_MODE == TRUE
  case DAC_DHRM_12BIT_RIGHT_DUAL:
#endif
    if (channel == 0U) {
#if UM32_DAC_DUAL_MODE == TRUE
      dacp->DHR12R0 = (uint32_t)sample & DAC_DHR12R0_DHR0_Msk;
#else
      *(&dacp->DHR12R0 + paramsp->dataoffset) =
        (uint32_t)sample & DAC_DHR12R0_DHR0_Msk;
#endif
    }
    else {
      dacp->DHR12R1 = (uint32_t)sample & DAC_DHR12R1_DHR1_Msk;
    }
    return true;

  case DAC_DHRM_12BIT_LEFT:
#if UM32_DAC_DUAL_MODE == TRUE
  case DAC_DHRM_12BIT_LEFT_DUAL:
#endif
    if (channel == 0U) {
#if UM32_DAC_DUAL_MODE == TRUE
      dacp->DHR12L0 = (uint32_t)sample & DAC_DHR12L0_DHR0_Msk;
#else
      *(&dacp->DHR12L0 + paramsp->dataoffset) =
        (uint32_t)sample & DAC_DHR12L0_DHR0_Msk;
#endif
    }
    else {
      dacp->DHR12L1 = (uint32_t)sample & DAC_DHR12L1_DHR1_Msk;
    }
    return true;

  case DAC_DHRM_8BIT_RIGHT:
#if UM32_DAC_DUAL_MODE == TRUE
  case DAC_DHRM_8BIT_RIGHT_DUAL:
#endif
    if (channel == 0U) {
#if UM32_DAC_DUAL_MODE == TRUE
      dacp->DHR8R0 = (uint32_t)sample & DAC_DHR8R0_DHR0_Msk;
#else
      *(&dacp->DHR8R0 + paramsp->dataoffset) =
        (uint32_t)sample & DAC_DHR8R0_DHR0_Msk;
#endif
    }
    else {
      dacp->DHR8R1 = (uint32_t)sample & DAC_DHR8R1_DHR1_Msk;
    }
    return true;

  default:
    return false;
  }
}

/**
 * @brief   Resolves DMA destination register, width flags, and item geometry.
 *
 * @param[in]  paramsp     pointer to channel hardware parameters
 * @param[in]  datamode    data holding register alignment mode
 * @param[out] darp        DMA destination register address
 * @param[out] widthp      DesignWare @p CTL source/destination width bits
 * @param[out] item_bytesp byte width of one DMA item
 * @param[out] nchp        expected @p num_channels in conversion group
 * @return                 @p true if @p datamode is valid.
 *
 * @notapi
 */
static inline bool um32_dac_dma_format(const dacparams_t *paramsp,
                                       dacdhrmode_t datamode,
                                       uint32_t *darp,
                                       uint32_t *widthp,
                                       uint32_t *item_bytesp,
                                       uint32_t *nchp) {
  DAC_TypeDef *dacp = paramsp->dac;

  switch (datamode) {
  case DAC_DHRM_12BIT_RIGHT:
    *darp        = (uint32_t)(uintptr_t)(&dacp->DHR12R0 + paramsp->dataoffset);
    *widthp      = UM32_DMA_CTL_SRC_WIDTH_HWORD | UM32_DMA_CTL_DST_WIDTH_HWORD;
    *item_bytesp = 2U;
    *nchp        = 1U;
    return true;

  case DAC_DHRM_12BIT_LEFT:
    *darp        = (uint32_t)(uintptr_t)(&dacp->DHR12L0 + paramsp->dataoffset);
    *widthp      = UM32_DMA_CTL_SRC_WIDTH_HWORD | UM32_DMA_CTL_DST_WIDTH_HWORD;
    *item_bytesp = 2U;
    *nchp        = 1U;
    return true;

  case DAC_DHRM_8BIT_RIGHT:
    *darp        = (uint32_t)(uintptr_t)(&dacp->DHR8R0 + paramsp->dataoffset);
    *widthp      = UM32_DMA_CTL_SRC_WIDTH_BYTE | UM32_DMA_CTL_DST_WIDTH_BYTE;
    *item_bytesp = 1U;
    *nchp        = 1U;
    return true;

#if UM32_DAC_DUAL_MODE == TRUE
  case DAC_DHRM_12BIT_RIGHT_DUAL:
    *darp        = (uint32_t)(uintptr_t)&dacp->DHR12RD;
    *widthp      = UM32_DMA_CTL_SRC_WIDTH_WORD | UM32_DMA_CTL_DST_WIDTH_WORD;
    *item_bytesp = 4U;
    *nchp        = 2U;
    return true;

  case DAC_DHRM_12BIT_LEFT_DUAL:
    *darp        = (uint32_t)(uintptr_t)&dacp->DHR12LD;
    *widthp      = UM32_DMA_CTL_SRC_WIDTH_WORD | UM32_DMA_CTL_DST_WIDTH_WORD;
    *item_bytesp = 4U;
    *nchp        = 2U;
    return true;

  case DAC_DHRM_8BIT_RIGHT_DUAL:
    *darp        = (uint32_t)(uintptr_t)&dacp->DHR8RD;
    *widthp      = UM32_DMA_CTL_SRC_WIDTH_HWORD | UM32_DMA_CTL_DST_WIDTH_HWORD;
    *item_bytesp = 2U;
    *nchp        = 1U;
    return true;
#endif

  default:
    return false;
  }
}

#endif /* UM32_DAC_H */

/** @} */
