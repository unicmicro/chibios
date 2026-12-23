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
 * @file    DMAv1/um32_dma.c
 * @brief   UM324xF Classic HAL DMA helper driver code.
 *
 * @addtogroup UM32_DMA
 * @details DesignWare AHB DMA allocator and per-channel IRQ dispatcher for
 *          DMA1 (channels 0..7) and DMA2 (channels 0..7).
 * @{
 */

#include "hal.h"

/* The following macro is only defined if some driver requiring DMA services
   has been enabled or requested by the application.*/
#if defined(UM32_DMA_REQUIRED) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

#define UM32_DMA1_DESC(ch)                                                  \
  {DMA1, &DMA1->CH[ch], (1UL << (ch)), (ch), (ch), UM32_DMA1_CH##ch##_NUMBER}

#define UM32_DMA2_DESC(ch)                                                  \
  {DMA2, &DMA2->CH[ch], (1UL << (ch)), (ch), (uint8_t)(8U + (ch)),          \
   UM32_DMA2_CH##ch##_NUMBER}

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   DMA stream descriptors.
 */
const um32_dma_stream_t _um32_dma_streams[UM32_DMA_STREAMS] = {
  UM32_DMA1_DESC(0),
  UM32_DMA1_DESC(1),
  UM32_DMA1_DESC(2),
  UM32_DMA1_DESC(3),
  UM32_DMA1_DESC(4),
  UM32_DMA1_DESC(5),
  UM32_DMA1_DESC(6),
  UM32_DMA1_DESC(7),
  UM32_DMA2_DESC(0),
  UM32_DMA2_DESC(1),
  UM32_DMA2_DESC(2),
  UM32_DMA2_DESC(3),
  UM32_DMA2_DESC(4),
  UM32_DMA2_DESC(5),
  UM32_DMA2_DESC(6),
  UM32_DMA2_DESC(7)
};

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Global DMA allocator state.
 */
static struct {
  /**
   * @brief   Mask of currently allocated streams (bits 0..15).
   */
  uint32_t                  allocated_mask;
  /**
   * @brief   Per-stream IRQ callback table.
   */
  struct {
    um32_dmaisr_t           func;
    void                    *param;
  } streams[UM32_DMA_STREAMS];
} dma;

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Shared per-stream ISR service routine.
 *
 * @param[in] id        stream identifier (0..15)
 */
static void dma_serve_interrupt(uint32_t id) {
  const um32_dma_stream_t *dmastp = UM32_DMA_STREAM(id);
  DMA_TypeDef *dmap = dmastp->dma;
  uint32_t m = dmastp->chmask;
  uint32_t flags = 0U;
  um32_dmaisr_t func;
  void *param;

  osalSysLockFromISR();

  if ((dmap->STATUSTFR & m) != 0U) {
    dmap->CLEARTFR = m;
    flags |= UM32_DMA_ISR_TFR;
  }
  if ((dmap->STATUSBLOCK & m) != 0U) {
    dmap->CLEARBLOCK = m;
    flags |= UM32_DMA_ISR_BLOCK;
  }
  if ((dmap->STATUSSRCTRAN & m) != 0U) {
    dmap->CLEARSRCTRAN = m;
    flags |= UM32_DMA_ISR_SRCTRAN;
  }
  if ((dmap->STATUSDSTTRAN & m) != 0U) {
    dmap->CLEARDSTTRAN = m;
    flags |= UM32_DMA_ISR_DSTTRAN;
  }
  if ((dmap->STATUSERR & m) != 0U) {
    dmap->CLEARERR = m;
    flags |= UM32_DMA_ISR_ERR;
  }

  func  = dma.streams[id].func;
  param = dma.streams[id].param;

  osalSysUnlockFromISR();

  if ((flags != 0U) && (func != NULL)) {
    func(param, flags);
  }
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#define UM32_DMA_DEFINE_ISR(vec, id)                                        \
  OSAL_IRQ_HANDLER(vec) {                                                   \
                                                                            \
    OSAL_IRQ_PROLOGUE();                                                    \
                                                                            \
    dma_serve_interrupt(id);                                                \
                                                                            \
    OSAL_IRQ_EPILOGUE();                                                    \
  }

UM32_DMA_DEFINE_ISR(UM32_DMA1_CH0_HANDLER, 0U)
UM32_DMA_DEFINE_ISR(UM32_DMA1_CH1_HANDLER, 1U)
UM32_DMA_DEFINE_ISR(UM32_DMA1_CH2_HANDLER, 2U)
UM32_DMA_DEFINE_ISR(UM32_DMA1_CH3_HANDLER, 3U)
UM32_DMA_DEFINE_ISR(UM32_DMA1_CH4_HANDLER, 4U)
UM32_DMA_DEFINE_ISR(UM32_DMA1_CH5_HANDLER, 5U)
UM32_DMA_DEFINE_ISR(UM32_DMA1_CH6_HANDLER, 6U)
UM32_DMA_DEFINE_ISR(UM32_DMA1_CH7_HANDLER, 7U)
UM32_DMA_DEFINE_ISR(UM32_DMA2_CH0_HANDLER, 8U)
UM32_DMA_DEFINE_ISR(UM32_DMA2_CH1_HANDLER, 9U)
UM32_DMA_DEFINE_ISR(UM32_DMA2_CH2_HANDLER, 10U)
UM32_DMA_DEFINE_ISR(UM32_DMA2_CH3_HANDLER, 11U)
UM32_DMA_DEFINE_ISR(UM32_DMA2_CH4_HANDLER, 12U)
UM32_DMA_DEFINE_ISR(UM32_DMA2_CH5_HANDLER, 13U)
UM32_DMA_DEFINE_ISR(UM32_DMA2_CH6_HANDLER, 14U)
UM32_DMA_DEFINE_ISR(UM32_DMA2_CH7_HANDLER, 15U)

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   DMA helper initialization.
 *
 * @init
 */
void dmaInit(void) {
  unsigned i;

  dma.allocated_mask = 0U;
  for (i = 0U; i < UM32_DMA_STREAMS; i++) {
    dma.streams[i].func  = NULL;
    dma.streams[i].param = NULL;
  }
}

/**
 * @brief   Allocates a DMA stream.
 * @details Enables the controller AHB0 clock and global @p DMA_EN bit when
 *          the first stream of that controller is allocated, resets the
 *          channel registers, and enables its dedicated NVIC vector when an
 *          ISR callback is provided.
 *
 * @param[in] id        numeric stream identifier (0..15) or one of
 *                      @p UM32_DMA_STREAM_ID_ANY,
 *                      @p UM32_DMA_STREAM_ID_ANY_DMA1,
 *                      @p UM32_DMA_STREAM_ID_ANY_DMA2
 * @param[in] priority  IRQ priority for the stream NVIC vector
 * @param[in] func      DMA callback function pointer, can be @p NULL
 * @param[in] param     parameter passed to the callback function
 * @return              Pointer to the allocated @p um32_dma_stream_t.
 * @retval NULL         if no matching stream is free.
 *
 * @iclass
 */
const um32_dma_stream_t *dmaStreamAllocI(uint32_t id,
                                         uint32_t priority,
                                         um32_dmaisr_t func,
                                         void *param) {
  uint32_t i, startid, endid;

  osalDbgCheckClassI();

  if (id < UM32_DMA_STREAMS) {
    startid = id;
    endid   = id;
  }
  else if (id == UM32_DMA_STREAM_ID_ANY) {
    startid = 0U;
    endid   = UM32_DMA_STREAMS - 1U;
  }
  else if (id == UM32_DMA_STREAM_ID_ANY_DMA1) {
    startid = 0U;
    endid   = UM32_DMA_CHANNELS - 1U;
  }
  else if (id == UM32_DMA_STREAM_ID_ANY_DMA2) {
    startid = UM32_DMA_CHANNELS;
    endid   = UM32_DMA_STREAMS - 1U;
  }
  else {
    osalDbgCheck(false);
    return NULL;
  }

  for (i = startid; i <= endid; i++) {
    uint32_t mask = 1UL << i;

    if ((dma.allocated_mask & mask) == 0U) {
      const um32_dma_stream_t *dmastp = UM32_DMA_STREAM(i);

      /* Enabling controller clock and global enable on first stream use.*/
      if ((i < UM32_DMA_CHANNELS) &&
          ((dma.allocated_mask & UM32_DMA1_STREAMS_MASK) == 0U)) {
        rcmEnableDMA1();
        DMA1->CFGREG = DMA_CFGREG_DMA_EN;
      }
      else if ((i >= UM32_DMA_CHANNELS) &&
               ((dma.allocated_mask & UM32_DMA2_STREAMS_MASK) == 0U)) {
        rcmEnableDMA2();
        DMA2->CFGREG = DMA_CFGREG_DMA_EN;
      }

      dma.allocated_mask |= mask;
      dma.streams[i].func  = func;
      dma.streams[i].param = param;

      um32_dma_reset_channel(dmastp);

      if (func != NULL) {
        nvicEnableVector(dmastp->vector, priority);
      }

      return dmastp;
    }
  }

  return NULL;
}

/**
 * @brief   Allocates a DMA stream.
 *
 * @param[in] id        numeric stream identifier (0..15) or wildcard
 * @param[in] priority  IRQ priority for the stream NVIC vector
 * @param[in] func      DMA callback function pointer, can be @p NULL
 * @param[in] param     parameter passed to the callback function
 * @return              Pointer to the allocated @p um32_dma_stream_t.
 * @retval NULL         if no matching stream is free.
 *
 * @api
 */
const um32_dma_stream_t *dmaStreamAlloc(uint32_t id,
                                        uint32_t priority,
                                        um32_dmaisr_t func,
                                        void *param) {
  const um32_dma_stream_t *dmastp;

  osalSysLock();
  dmastp = dmaStreamAllocI(id, priority, func, param);
  osalSysUnlock();

  return dmastp;
}

/**
 * @brief   Releases a DMA stream.
 *
 * @param[in] dmastp    pointer to the allocated @p um32_dma_stream_t
 *
 * @iclass
 */
void dmaStreamFreeI(const um32_dma_stream_t *dmastp) {
  uint32_t id;
  uint32_t mask;

  osalDbgCheckClassI();
  osalDbgCheck(dmastp != NULL);

  id   = dmastp->selfindex;
  mask = 1UL << id;
  osalDbgAssert((dma.allocated_mask & mask) != 0U, "not allocated");

  nvicDisableVector(dmastp->vector);
  um32_dma_reset_channel(dmastp);

  dma.allocated_mask     &= ~mask;
  dma.streams[id].func    = NULL;
  dma.streams[id].param   = NULL;

  /* Gating off controller clock when its last stream is released.*/
  if ((id < UM32_DMA_CHANNELS) &&
      ((dma.allocated_mask & UM32_DMA1_STREAMS_MASK) == 0U)) {
    DMA1->CFGREG = 0U;
    rcmDisableDMA1();
  }
  else if ((id >= UM32_DMA_CHANNELS) &&
           ((dma.allocated_mask & UM32_DMA2_STREAMS_MASK) == 0U)) {
    DMA2->CFGREG = 0U;
    rcmDisableDMA2();
  }
}

/**
 * @brief   Releases a DMA stream.
 *
 * @param[in] dmastp    pointer to the allocated @p um32_dma_stream_t
 *
 * @api
 */
void dmaStreamFree(const um32_dma_stream_t *dmastp) {

  osalSysLock();
  dmaStreamFreeI(dmastp);
  osalSysUnlock();
}

#endif /* UM32_DMA_REQUIRED */

/** @} */
