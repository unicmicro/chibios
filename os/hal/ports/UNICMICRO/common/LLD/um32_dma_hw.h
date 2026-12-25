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
 * @file    common/LLD/um32_dma_hw.h
 * @brief   UM324xF DesignWare AHB DMA register helpers shared by HAL and XHAL.
 *
 * @addtogroup UM32_DMA
 * @{
 */

#ifndef UM32_DMA_HW_H
#define UM32_DMA_HW_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Maximum number of source items in a single DesignWare DMA block.
 */
#define UM32_DMA_MAX_TRANSFER               4095U

/**
 * @brief   Bounded poll budget waiting for @p CH_EN to read back zero.
 */
#define UM32_DMA_DISABLE_POLLS              65536U

/**
 * @brief   Total number of DMA streams across DMA1 and DMA2.
 */
#define UM32_DMA_STREAMS                    (UM32_DMA_CONTROLLERS *         \
                                             UM32_DMA_CHANNELS)

/**
 * @brief   Bitmasks of streams belonging to DMA1 and DMA2.
 */
#define UM32_DMA1_STREAMS_MASK              0x000000FFUL
#define UM32_DMA2_STREAMS_MASK              0x0000FF00UL
#define UM32_DMA_ALL_STREAMS_MASK           0x0000FFFFUL

/**
 * @name    Special stream identifiers for dynamic channel allocation
 * @{
 */
#define UM32_DMA_STREAM_ID_ANY              (UM32_DMA_STREAMS + 0U)
#define UM32_DMA_STREAM_ID_ANY_DMA1         (UM32_DMA_STREAMS + 1U)
#define UM32_DMA_STREAM_ID_ANY_DMA2         (UM32_DMA_STREAMS + 2U)
/** @} */

/**
 * @brief   Returns a unique stream identifier for a controller and channel.
 *
 * @param[in] dma       DMA controller number (1..2)
 * @param[in] ch        channel index within controller (0..7)
 * @return              Unique stream identifier (0..15).
 */
#define UM32_DMA_STREAM_ID(dma, ch)                                         \
  ((((dma) - 1U) * UM32_DMA_CHANNELS) + (ch))

/**
 * @brief   Returns the allocation bitmask of a DMA stream.
 */
#define UM32_DMA_STREAM_ID_MSK(dma, ch)                                     \
  (1UL << UM32_DMA_STREAM_ID(dma, ch))

/**
 * @brief   Checks whether a DMA priority is within the hardware 0..7 range.
 */
#define UM32_DMA_IS_VALID_PRIORITY(prio)                                    \
  (((prio) >= 0U) && ((prio) <= 7U))

/**
 * @brief   Checks whether a stream identifier is valid for DMA1.
 */
#define UM32_DMA_IS_VALID_DMA1_STREAM(id)                                   \
  ((((id) >= 0U) && ((id) < UM32_DMA_CHANNELS)) ||                          \
   ((id) == UM32_DMA_STREAM_ID_ANY_DMA1))

/**
 * @brief   Checks whether a stream identifier is valid for DMA2.
 */
#define UM32_DMA_IS_VALID_DMA2_STREAM(id)                                   \
  ((((id) >= UM32_DMA_CHANNELS) && ((id) < UM32_DMA_STREAMS)) ||            \
   ((id) == UM32_DMA_STREAM_ID_ANY_DMA2))

/**
 * @name    Flags passed to DMA ISR callbacks
 * @{
 */
#define UM32_DMA_ISR_TFR                    (1UL << 0U)
#define UM32_DMA_ISR_BLOCK                  (1UL << 1U)
#define UM32_DMA_ISR_SRCTRAN                (1UL << 2U)
#define UM32_DMA_ISR_DSTTRAN                (1UL << 3U)
#define UM32_DMA_ISR_ERR                    (1UL << 4U)
/** @} */

/**
 * @name    Channel CTL register bit encodings
 * @{
 */
#define UM32_DMA_CTL_INT_EN                 DMA_CTL_INT_EN

#define UM32_DMA_CTL_TT_M2M                 (0UL << DMA_CTL_TT_FC_Pos)
#define UM32_DMA_CTL_TT_M2P                 (1UL << DMA_CTL_TT_FC_Pos)
#define UM32_DMA_CTL_TT_P2M                 (2UL << DMA_CTL_TT_FC_Pos)
#define UM32_DMA_CTL_TT_P2P                 (3UL << DMA_CTL_TT_FC_Pos)

#define UM32_DMA_CTL_SINC_INC               (0UL << DMA_CTL_SINC_Pos)
#define UM32_DMA_CTL_SINC_DEC               (1UL << DMA_CTL_SINC_Pos)
#define UM32_DMA_CTL_SINC_FIX               (2UL << DMA_CTL_SINC_Pos)

#define UM32_DMA_CTL_DINC_INC               (0UL << DMA_CTL_DINC_Pos)
#define UM32_DMA_CTL_DINC_DEC               (1UL << DMA_CTL_DINC_Pos)
#define UM32_DMA_CTL_DINC_FIX               (2UL << DMA_CTL_DINC_Pos)

#define UM32_DMA_CTL_SRC_WIDTH_BYTE         (0UL << DMA_CTL_SRC_TR_WIDTH_Pos)
#define UM32_DMA_CTL_SRC_WIDTH_HWORD        (1UL << DMA_CTL_SRC_TR_WIDTH_Pos)
#define UM32_DMA_CTL_SRC_WIDTH_WORD         (2UL << DMA_CTL_SRC_TR_WIDTH_Pos)

#define UM32_DMA_CTL_DST_WIDTH_BYTE         (0UL << DMA_CTL_DST_TR_WIDTH_Pos)
#define UM32_DMA_CTL_DST_WIDTH_HWORD        (1UL << DMA_CTL_DST_TR_WIDTH_Pos)
#define UM32_DMA_CTL_DST_WIDTH_WORD         (2UL << DMA_CTL_DST_TR_WIDTH_Pos)

#define UM32_DMA_CTL_SRC_MSIZE_1            (0UL << DMA_CTL_SRC_MSIZE_Pos)
#define UM32_DMA_CTL_SRC_MSIZE_4            (1UL << DMA_CTL_SRC_MSIZE_Pos)
#define UM32_DMA_CTL_SRC_MSIZE_8            (2UL << DMA_CTL_SRC_MSIZE_Pos)
#define UM32_DMA_CTL_SRC_MSIZE_16           (3UL << DMA_CTL_SRC_MSIZE_Pos)

#define UM32_DMA_CTL_DST_MSIZE_1            (0UL << DMA_CTL_DST_MSIZE_Pos)
#define UM32_DMA_CTL_DST_MSIZE_4            (1UL << DMA_CTL_DST_MSIZE_Pos)
#define UM32_DMA_CTL_DST_MSIZE_8            (2UL << DMA_CTL_DST_MSIZE_Pos)
#define UM32_DMA_CTL_DST_MSIZE_16           (3UL << DMA_CTL_DST_MSIZE_Pos)
/** @} */

/**
 * @name    Channel CFG and CFGH register bit encodings
 * @{
 */
#define UM32_DMA_CFG_PRIOR(n)                                               \
  (((uint32_t)(n) & 7U) << DMA_CFG_CH_PRIOR_Pos)
#define UM32_DMA_CFG_SRC_HS_HW              0x00000000UL
#define UM32_DMA_CFG_SRC_HS_SW              DMA_CFG_HS_SEL_SRC
#define UM32_DMA_CFG_DST_HS_HW              0x00000000UL
#define UM32_DMA_CFG_DST_HS_SW              DMA_CFG_HS_SEL_DST
#define UM32_DMA_CFG_CIRCULAR               (DMA_CFG_RELOAD_SRC |           \
                                             DMA_CFG_RELOAD_DST)
#define UM32_DMA_CFG_RESERVED               (1UL << 20U)

#define UM32_DMA_CFGH_SRC_PER(n)                                            \
  (((uint32_t)(n) & 0xFU) << DMA_CFGH_SRC_PER_Pos)
#define UM32_DMA_CFGH_DST_PER(n)                                            \
  (((uint32_t)(n) & 0xFU) << DMA_CFGH_DEST_PER_Pos)
#define UM32_DMA_CFGH_PROT_DEFAULT          DMA_CFGH_PROTCTL_0

#define UM32_DMA_CTL_RESET_VALUE            0x00304801UL
#define UM32_DMA_CTLH_RESET_VALUE           0x00000002UL
#define UM32_DMA_CFG_RESET_VALUE            0x00000E00UL
#define UM32_DMA_CFGH_RESET_VALUE           0x00000004UL
/** @} */

/**
 * @name    DMA1 peripheral handshake numbers (0..13)
 * @{
 */
#define UM32_DMA1_REQ_SPI2_RX               3U
#define UM32_DMA1_REQ_SPI2_TX               4U
#define UM32_DMA1_REQ_SPI3_RX               0U
#define UM32_DMA1_REQ_SPI3_RX_ALT           2U
#define UM32_DMA1_REQ_SPI3_TX               5U
#define UM32_DMA1_REQ_SPI3_TX_ALT           7U
#define UM32_DMA1_REQ_I2C1_RX               0U
#define UM32_DMA1_REQ_I2C1_TX               6U
#define UM32_DMA1_REQ_I2C2_RX               2U
#define UM32_DMA1_REQ_I2C2_RX_ALT           3U
#define UM32_DMA1_REQ_I2C3_RX               2U
#define UM32_DMA1_REQ_I2C3_TX               4U
#define UM32_DMA1_REQ_I2S1_RX               3U
#define UM32_DMA1_REQ_I2S1_TX               4U
#define UM32_DMA1_REQ_I2S2_RX               0U
#define UM32_DMA1_REQ_I2S2_RX_ALT           2U
#define UM32_DMA1_REQ_I2S2_TX               5U
#define UM32_DMA1_REQ_UART2_RX              5U
#define UM32_DMA1_REQ_UART2_TX              6U
#define UM32_DMA1_REQ_UART3_RX              1U
#define UM32_DMA1_REQ_UART3_TX              3U
#define UM32_DMA1_REQ_UART4_RX              2U
#define UM32_DMA1_REQ_UART4_TX              4U
#define UM32_DMA1_REQ_UART5_RX              0U
#define UM32_DMA1_REQ_UART5_TX              7U
#define UM32_DMA1_REQ_USART7_RX             10U
#define UM32_DMA1_REQ_USART7_TX             11U
#define UM32_DMA1_REQ_QSPI_RX               8U
#define UM32_DMA1_REQ_QSPI_TX               9U
#define UM32_DMA1_REQ_DAC1                  5U
#define UM32_DMA1_REQ_DAC2                  6U
/** @} */

/**
 * @name    DMA2 peripheral handshake numbers (0..13)
 * @{
 */
#define UM32_DMA2_REQ_ADC1                  0U
#define UM32_DMA2_REQ_ADC1_ALT              4U
#define UM32_DMA2_REQ_ADC2                  2U
#define UM32_DMA2_REQ_ADC2_ALT              3U
#define UM32_DMA2_REQ_SPI1_RX               0U
#define UM32_DMA2_REQ_SPI1_RX_ALT           2U
#define UM32_DMA2_REQ_SPI1_TX               3U
#define UM32_DMA2_REQ_SPI1_TX_ALT           5U
#define UM32_DMA2_REQ_SPI4_RX               8U
#define UM32_DMA2_REQ_SPI4_TX               9U
#define UM32_DMA2_REQ_UART1_RX              2U
#define UM32_DMA2_REQ_UART1_RX_ALT          5U
#define UM32_DMA2_REQ_UART1_TX              7U
#define UM32_DMA2_REQ_UART6_RX              1U
#define UM32_DMA2_REQ_UART6_RX_ALT          2U
#define UM32_DMA2_REQ_UART6_TX              6U
#define UM32_DMA2_REQ_UART6_TX_ALT          7U
#define UM32_DMA2_REQ_USART8_RX             10U
#define UM32_DMA2_REQ_USART8_TX             11U
#define UM32_DMA2_REQ_QSPI_TX               5U
#define UM32_DMA2_REQ_QSPI_RX               6U
#define UM32_DMA2_REQ_AES_OUT               5U
#define UM32_DMA2_REQ_SHA_IN                7U
/** @} */

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Type of a DMA ISR callback function.
 *
 * @param[in] p         parameter registered at stream allocation
 * @param[in] flags     active masked @p UM32_DMA_ISR_* flags
 */
typedef void (*um32_dmaisr_t)(void *p, uint32_t flags);

/**
 * @brief   UM324xF DMA stream descriptor structure.
 */
typedef struct {
  DMA_TypeDef               *dma;           /**< @brief DMA controller.     */
  DMA_Channel_TypeDef       *channel;       /**< @brief Channel registers.  */
  uint32_t                  chmask;         /**< @brief Channel bit (0..7). */
  uint8_t                   ch;             /**< @brief Channel index 0..7. */
  uint8_t                   selfindex;      /**< @brief Stream index 0..15. */
  uint8_t                   vector;         /**< @brief NVIC IRQ number.    */
} um32_dma_stream_t;

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Encodes a write-enable set value for DesignWare mask/enable regs.
 */
static inline uint32_t um32_dma_we_set(uint32_t chmask) {

  return (chmask << 8U) | chmask;
}

/**
 * @brief   Encodes a write-enable clear value for DesignWare mask/enable regs.
 */
static inline uint32_t um32_dma_we_clear(uint32_t chmask) {

  return chmask << 8U;
}

/**
 * @brief   Returns @p true while a DMA channel is enabled in @p CHENREG.
 */
static inline bool um32_dma_is_enabled(const um32_dma_stream_t *dmastp) {

  return (dmastp->dma->CHENREG & dmastp->chmask) != 0U;
}

/**
 * @brief   Enables a configured DMA channel.
 */
static inline void um32_dma_enable_channel(const um32_dma_stream_t *dmastp) {

  dmastp->dma->CHENREG = um32_dma_we_set(dmastp->chmask);
}

/**
 * @brief   Disables a DMA channel and waits (bounded) for @p CH_EN == 0.
 *
 * @param[in] dmastp    pointer to the @p um32_dma_stream_t descriptor
 * @return              @p true if @p CH_EN cleared within the poll budget.
 */
static inline bool um32_dma_disable_and_wait(const um32_dma_stream_t *dmastp) {
  uint32_t polls = UM32_DMA_DISABLE_POLLS;

  if ((dmastp->dma->CHENREG & dmastp->chmask) != 0U) {
    dmastp->dma->CHENREG = um32_dma_we_clear(dmastp->chmask);
    while ((dmastp->dma->CHENREG & dmastp->chmask) != 0U) {
      if (polls == 0U) {
        return false;
      }
      polls--;
    }
  }

  return true;
}

/**
 * @brief   Clears all pending raw interrupt flags of a DMA channel.
 */
static inline void um32_dma_clear_interrupts(const um32_dma_stream_t *dmastp) {
  DMA_TypeDef *dmap = dmastp->dma;
  uint32_t m = dmastp->chmask;

  dmap->CLEARTFR     = m;
  dmap->CLEARBLOCK   = m;
  dmap->CLEARSRCTRAN = m;
  dmap->CLEARDSTTRAN = m;
  dmap->CLEARERR     = m;
}

/**
 * @brief   Masks all five interrupt sources of a DMA channel.
 */
static inline void um32_dma_mask_all_interrupts(const um32_dma_stream_t *dmastp) {
  DMA_TypeDef *dmap = dmastp->dma;
  uint32_t we_clr = um32_dma_we_clear(dmastp->chmask);

  dmap->MASKTFR     = we_clr;
  dmap->MASKBLOCK   = we_clr;
  dmap->MASKSRCTRAN = we_clr;
  dmap->MASKDSTTRAN = we_clr;
  dmap->MASKERR     = we_clr;
}

/**
 * @brief   Configures transfer-complete, block, and error IRQ masks.
 */
static inline void um32_dma_set_irq_masks(const um32_dma_stream_t *dmastp,
                                          bool tfr,
                                          bool block,
                                          bool err) {
  DMA_TypeDef *dmap = dmastp->dma;
  uint32_t m = dmastp->chmask;

  dmap->MASKTFR   = tfr   ? um32_dma_we_set(m) : um32_dma_we_clear(m);
  dmap->MASKBLOCK = block ? um32_dma_we_set(m) : um32_dma_we_clear(m);
  dmap->MASKERR   = err   ? um32_dma_we_set(m) : um32_dma_we_clear(m);
}

/**
 * @brief   Stops a DMA channel, masks its IRQs, and restores reset values.
 */
static inline void um32_dma_reset_channel(const um32_dma_stream_t *dmastp) {
  DMA_Channel_TypeDef *chp = dmastp->channel;

  (void)um32_dma_disable_and_wait(dmastp);
  um32_dma_mask_all_interrupts(dmastp);
  um32_dma_clear_interrupts(dmastp);

  chp->SAR  = 0U;
  chp->DAR  = 0U;
  chp->CTL  = UM32_DMA_CTL_RESET_VALUE;
  chp->CTLH = UM32_DMA_CTLH_RESET_VALUE;
  chp->CFG  = UM32_DMA_CFG_RESET_VALUE | UM32_DMA_CFG_PRIOR(dmastp->ch);
  chp->CFGH = UM32_DMA_CFGH_RESET_VALUE;
}

/**
 * @brief   Programs a disabled DesignWare DMA channel.
 *
 * @param[in] dmastp    pointer to the @p um32_dma_stream_t descriptor
 * @param[in] sar       source address
 * @param[in] dar       destination address
 * @param[in] block_ts  number of source items (1..4095)
 * @param[in] ctl       @p CTL register value
 * @param[in] cfg       @p CFG register value (@p UM32_DMA_CFG_RESERVED added)
 * @param[in] cfgh      @p CFGH register value (@p PROTCTL default added)
 */
static inline void um32_dma_setup_channel(const um32_dma_stream_t *dmastp,
                                          uint32_t sar,
                                          uint32_t dar,
                                          uint32_t block_ts,
                                          uint32_t ctl,
                                          uint32_t cfg,
                                          uint32_t cfgh) {
  DMA_Channel_TypeDef *chp = dmastp->channel;

  (void)um32_dma_disable_and_wait(dmastp);
  um32_dma_clear_interrupts(dmastp);

  chp->SAR  = sar;
  chp->DAR  = dar;
  chp->CTLH = block_ts & DMA_CTLH_BLOCK_TS_Msk;
  chp->CTL  = ctl;
  chp->CFG  = cfg | UM32_DMA_CFG_RESERVED;
  chp->CFGH = cfgh | UM32_DMA_CFGH_PROT_DEFAULT;
}

/**
 * @brief   Returns the number of source items already fetched by a channel.
 */
static inline uint32_t um32_dma_get_done_count(const um32_dma_stream_t *dmastp) {

  return dmastp->channel->CTLH & DMA_CTLH_BLOCK_TS_Msk;
}

/**
 * @brief   Returns remaining source items for a block originally of @p total.
 */
static inline size_t um32_dma_get_remaining(const um32_dma_stream_t *dmastp,
                                            size_t total) {
  uint32_t done;

  if ((dmastp->dma->RAWTFR & dmastp->chmask) != 0U) {
    return 0U;
  }

  done = um32_dma_get_done_count(dmastp);
  if ((size_t)done >= total) {
    return 0U;
  }

  return total - (size_t)done;
}

#endif /* UM32_DMA_HW_H */

/** @} */
