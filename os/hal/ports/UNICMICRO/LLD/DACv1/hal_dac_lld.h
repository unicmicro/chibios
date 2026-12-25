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
 * @file    DACv1/hal_dac_lld.h
 * @brief   UM324xF DAC subsystem low level driver header.
 *
 * @addtogroup DAC
 * @{
 */

#ifndef HAL_DAC_LLD_H
#define HAL_DAC_LLD_H

#if (HAL_USE_DAC == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   This LLD supports the enhanced status-returning DAC API.
 */
#define DAC_LLD_ENHANCED_API

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    UM324xF configuration options
 * @{
 */
/**
 * @brief   Enables the DAC dual mode on @p DACD1.
 * @note    In dual mode @p DACD2 cannot be used independently.
 */
#if !defined(UM32_DAC_DUAL_MODE) || defined(__DOXYGEN__)
#define UM32_DAC_DUAL_MODE                  FALSE
#endif

/**
 * @brief   DAC1 CH1 (@p DACD1, PA4) driver enable switch.
 */
#if !defined(UM32_DAC_USE_DAC1_CH1) || defined(__DOXYGEN__)
#define UM32_DAC_USE_DAC1_CH1               FALSE
#endif

/**
 * @brief   DAC1 CH2 (@p DACD2, PA5) driver enable switch.
 */
#if !defined(UM32_DAC_USE_DAC1_CH2) || defined(__DOXYGEN__)
#define UM32_DAC_USE_DAC1_CH2               FALSE
#endif

/**
 * @brief   DAC shared underrun NVIC interrupt priority level setting.
 */
#if !defined(UM32_DAC_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_DAC_IRQ_PRIORITY               10
#endif

/**
 * @brief   DAC1 CH1 DMA1 stream selector.
 */
#if !defined(UM32_DAC_DAC1_CH1_DMA_STREAM) || defined(__DOXYGEN__)
#define UM32_DAC_DAC1_CH1_DMA_STREAM        UM32_DMA_STREAM_ID_ANY_DMA1
#endif

/**
 * @brief   DAC1 CH2 DMA1 stream selector.
 */
#if !defined(UM32_DAC_DAC1_CH2_DMA_STREAM) || defined(__DOXYGEN__)
#define UM32_DAC_DAC1_CH2_DMA_STREAM        UM32_DMA_STREAM_ID_ANY_DMA1
#endif

/**
 * @brief   DAC1 CH1 DesignWare DMA channel priority (0..7).
 */
#if !defined(UM32_DAC_DAC1_CH1_DMA_PRIORITY) || defined(__DOXYGEN__)
#define UM32_DAC_DAC1_CH1_DMA_PRIORITY      2
#endif

/**
 * @brief   DAC1 CH2 DesignWare DMA channel priority (0..7).
 */
#if !defined(UM32_DAC_DAC1_CH2_DMA_PRIORITY) || defined(__DOXYGEN__)
#define UM32_DAC_DAC1_CH2_DMA_PRIORITY      2
#endif

/**
 * @brief   DAC1 CH1 DMA NVIC interrupt priority.
 */
#if !defined(UM32_DAC_DAC1_CH1_DMA_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_DAC_DAC1_CH1_DMA_IRQ_PRIORITY  10
#endif

/**
 * @brief   DAC1 CH2 DMA NVIC interrupt priority.
 */
#if !defined(UM32_DAC_DAC1_CH2_DMA_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_DAC_DAC1_CH2_DMA_IRQ_PRIORITY  10
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if (UM32_DAC_USE_DAC1_CH1 || UM32_DAC_USE_DAC1_CH2) && !UM32_HAS_DAC1
#error "DAC1 not present in the selected device"
#endif

#if UM32_DAC_USE_DAC1_CH2 && UM32_DAC_DUAL_MODE
#error "DAC1 CH2 cannot be used independently in dual mode"
#endif

#if !UM32_DAC_USE_DAC1_CH1 && !UM32_DAC_USE_DAC1_CH2
#error "DAC driver activated but no DAC channel assigned"
#endif

#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_DAC_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to UM32_DAC_IRQ_PRIORITY"
#endif

#if UM32_DAC_USE_DAC1_CH1 &&                                                \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_DAC_DAC1_CH1_DMA_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to DAC1 CH1 DMA"
#endif

#if UM32_DAC_USE_DAC1_CH2 &&                                                \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_DAC_DAC1_CH2_DMA_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to DAC1 CH2 DMA"
#endif

#if UM32_DAC_USE_DAC1_CH1 &&                                                \
    !UM32_DMA_IS_VALID_DMA1_STREAM(UM32_DAC_DAC1_CH1_DMA_STREAM)
#error "Invalid DMA1 stream assigned to DAC1 CH1"
#endif

#if UM32_DAC_USE_DAC1_CH2 &&                                                \
    !UM32_DMA_IS_VALID_DMA1_STREAM(UM32_DAC_DAC1_CH2_DMA_STREAM)
#error "Invalid DMA1 stream assigned to DAC1 CH2"
#endif

#if UM32_DAC_USE_DAC1_CH1 &&                                                \
    !UM32_DMA_IS_VALID_PRIORITY(UM32_DAC_DAC1_CH1_DMA_PRIORITY)
#error "Invalid DMA priority assigned to DAC1 CH1"
#endif

#if UM32_DAC_USE_DAC1_CH2 &&                                                \
    !UM32_DMA_IS_VALID_PRIORITY(UM32_DAC_DAC1_CH2_DMA_PRIORITY)
#error "Invalid DMA priority assigned to DAC1 CH2"
#endif

#if !defined(UM32_DMA_REQUIRED)
#define UM32_DMA_REQUIRED
#endif

/**
 * @brief   Max DAC channels per driver instance.
 */
#if UM32_DAC_DUAL_MODE == TRUE
#define DAC_MAX_CHANNELS                    2U
#else
#define DAC_MAX_CHANNELS                    1U
#endif

#include "um32_dac.h"

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Possible DAC failure causes.
 */
typedef enum {
  DAC_ERR_DMAFAILURE = 0,                   /**< DMA operations failure.    */
  DAC_ERR_UNDERFLOW = 1                     /**< DAC underrun condition.    */
} dacerror_t;

/**
 * @brief   Low level fields of the DAC driver structure.
 */
#define dac_lld_driver_fields                                               \
  /* DAC channel parameters.*/                                              \
  const dacparams_t         *params;                                        \
  /* Associated DMA1 stream.*/                                              \
  const um32_dma_stream_t   *dma;                                           \
  /* Cached DMA destination register address.*/                             \
  uint32_t                  dma_dar;                                        \
  /* Cached DMA CTL value.*/                                                \
  uint32_t                  dma_ctl;                                        \
  /* Cached DMA CFG value.*/                                                \
  uint32_t                  dma_cfg;                                        \
  /* Cached DMA CFGH value.*/                                               \
  uint32_t                  dma_cfgh;                                       \
  /* Items per half-buffer block (when depth > 1).*/                        \
  uint32_t                  half_items;                                     \
  /* Byte offset of the second half-buffer.*/                               \
  uint32_t                  half_bytes;                                     \
  /* Active half-buffer index (0 or 1).*/                                   \
  uint8_t                   half_index;                                     \
  /* Conversion sequence counter.*/                                         \
  uint32_t                  sequence;

/**
 * @brief   Low level fields of the DAC configuration structure.
 * @note    @p cr holds @p DAC_CTRL option bits (@p DAC_CTRL_BUF0,
 *          @p DAC_CTRL_WAVE0, @p DAC_CTRL_MAMP0, @p DAC_CTRL_DAC1_VREF_MODE)
 *          at channel-0 bit positions (and channel-1 in upper 16 bits in
 *          dual mode). Note that on UM324xF @p DAC_CTRL_BUF0 = 1 enables the
 *          output buffer.
 */
#define dac_lld_config_fields                                               \
  /* Initial output on DAC channel(s).*/                                    \
  uint32_t                  init;                                           \
  /* DAC data holding register mode.*/                                      \
  dacdhrmode_t              datamode;                                       \
  /* DAC_CTRL channel configuration flags.*/                                \
  uint32_t                  cr;

/**
 * @brief   Low level fields of the DAC group configuration structure.
 */
#define dac_lld_conversion_group_fields                                     \
  /* Trigger source encoding (0..7, see UM32_DAC_TRIG_*).*/                 \
  uint32_t                  trigger;

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Shift of initialization value for channel 2 in dual mode.
 */
#define DAC_VALUE_DUAL(n)                   ((uint32_t)(n) << 16U)

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if UM32_DAC_USE_DAC1_CH1 && !defined(__DOXYGEN__)
extern DACDriver DACD1;
#endif

#if UM32_DAC_USE_DAC1_CH2 && !UM32_DAC_DUAL_MODE && !defined(__DOXYGEN__)
extern DACDriver DACD2;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void dac_lld_init(void);
  msg_t dac_lld_start(DACDriver *dacp);
  void dac_lld_stop(DACDriver *dacp);
  msg_t dac_lld_put_channel(DACDriver *dacp,
                            dacchannel_t channel,
                            dacsample_t sample);
  msg_t dac_lld_start_conversion(DACDriver *dacp);
  void dac_lld_stop_conversion(DACDriver *dacp);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_DAC == TRUE */

#endif /* HAL_DAC_LLD_H */

/** @} */
