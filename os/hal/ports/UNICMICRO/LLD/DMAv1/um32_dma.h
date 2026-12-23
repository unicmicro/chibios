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
 * @file    DMAv1/um32_dma.h
 * @brief   UM324xF Classic HAL DMA helper driver header.
 *
 * @addtogroup UM32_DMA
 * @{
 */

#ifndef UM32_DMA_H
#define UM32_DMA_H

#include "um32_dma_hw.h"

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @name    DMA stream descriptors
 * @{
 */
#define UM32_DMA_STREAM(id)                 (&_um32_dma_streams[id])

#define UM32_DMA1_STREAM0                   UM32_DMA_STREAM(0)
#define UM32_DMA1_STREAM1                   UM32_DMA_STREAM(1)
#define UM32_DMA1_STREAM2                   UM32_DMA_STREAM(2)
#define UM32_DMA1_STREAM3                   UM32_DMA_STREAM(3)
#define UM32_DMA1_STREAM4                   UM32_DMA_STREAM(4)
#define UM32_DMA1_STREAM5                   UM32_DMA_STREAM(5)
#define UM32_DMA1_STREAM6                   UM32_DMA_STREAM(6)
#define UM32_DMA1_STREAM7                   UM32_DMA_STREAM(7)
#define UM32_DMA2_STREAM0                   UM32_DMA_STREAM(8)
#define UM32_DMA2_STREAM1                   UM32_DMA_STREAM(9)
#define UM32_DMA2_STREAM2                   UM32_DMA_STREAM(10)
#define UM32_DMA2_STREAM3                   UM32_DMA_STREAM(11)
#define UM32_DMA2_STREAM4                   UM32_DMA_STREAM(12)
#define UM32_DMA2_STREAM5                   UM32_DMA_STREAM(13)
#define UM32_DMA2_STREAM6                   UM32_DMA_STREAM(14)
#define UM32_DMA2_STREAM7                   UM32_DMA_STREAM(15)
/** @} */

/**
 * @name    Macro Functions
 * @{
 */
/**
 * @brief   Enables a configured DMA stream.
 */
#define dmaStreamEnable(dmastp)             um32_dma_enable_channel(dmastp)

/**
 * @brief   Disables a DMA stream, masks its IRQs, and clears pending flags.
 */
#define dmaStreamDisable(dmastp)                                            \
  do {                                                                      \
    (void)um32_dma_disable_and_wait(dmastp);                                \
    um32_dma_mask_all_interrupts(dmastp);                                   \
    um32_dma_clear_interrupts(dmastp);                                      \
  } while (false)

/**
 * @brief   Clears all pending interrupt flags on a DMA stream.
 */
#define dmaStreamClearInterrupt(dmastp)     um32_dma_clear_interrupts(dmastp)

/**
 * @brief   Starts a memory-to-memory DMA block copy (1..4095 items).
 *
 * @param[in] dmastp    pointer to an allocated @p um32_dma_stream_t
 * @param[in] ctl       extra @p CTL flags (width, burst, @p UM32_DMA_CTL_INT_EN)
 * @param[in] src       source memory address
 * @param[in] dst       destination memory address
 * @param[in] n         number of source items (1..4095)
 */
#define dmaStartMemCopy(dmastp, ctl, src, dst, n)                           \
  do {                                                                      \
    bool _irq = (((uint32_t)(ctl) & UM32_DMA_CTL_INT_EN) != 0U);            \
    um32_dma_setup_channel((dmastp), (uint32_t)(src), (uint32_t)(dst),      \
                           (uint32_t)(n),                                   \
                           (uint32_t)(ctl) | UM32_DMA_CTL_TT_M2M |          \
                           UM32_DMA_CTL_SINC_INC | UM32_DMA_CTL_DINC_INC,   \
                           UM32_DMA_CFG_PRIOR(0U), 0U);                     \
    um32_dma_set_irq_masks((dmastp), _irq, false, _irq);                    \
    um32_dma_enable_channel(dmastp);                                        \
  } while (false)

/**
 * @brief   Polled wait for a single-block DMA transfer completion.
 */
#define dmaWaitCompletion(dmastp)                                           \
  do {                                                                      \
    while (um32_dma_is_enabled(dmastp)) {                                   \
    }                                                                       \
    dmaStreamDisable(dmastp);                                               \
  } while (false)
/** @} */

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if !defined(__DOXYGEN__)
extern const um32_dma_stream_t _um32_dma_streams[UM32_DMA_STREAMS];
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void dmaInit(void);
  const um32_dma_stream_t *dmaStreamAllocI(uint32_t id,
                                           uint32_t priority,
                                           um32_dmaisr_t func,
                                           void *param);
  const um32_dma_stream_t *dmaStreamAlloc(uint32_t id,
                                          uint32_t priority,
                                          um32_dmaisr_t func,
                                          void *param);
  void dmaStreamFreeI(const um32_dma_stream_t *dmastp);
  void dmaStreamFree(const um32_dma_stream_t *dmastp);
#ifdef __cplusplus
}
#endif

#endif /* UM32_DMA_H */

/** @} */
