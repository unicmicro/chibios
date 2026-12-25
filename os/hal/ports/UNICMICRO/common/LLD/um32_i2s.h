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
 * @file    common/LLD/um32_i2s.h
 * @brief   UM324xF I2S low-level register helpers shared by HAL and XHAL.
 *
 * @addtogroup I2S
 * @{
 */

#ifndef UM32_I2S_H
#define UM32_I2S_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Hardware depth of TXFIFO and RXFIFO in 32-bit words.
 */
#define UM32_I2S_FIFO_DEPTH                 8U

/**
 * @brief   RCM protection unlock key used when updating @p RCM->CFGR0.
 */
#define UM32_I2S_RCM_UNLOCK_KEY             0xA5A55A5AUL

/**
 * @name    I2S_GCR configuration options
 * @{
 */
#define UM32_I2S_GCR_SLAVE                  0x00000000UL
#define UM32_I2S_GCR_MASTER                 I2S_GCR_MST_MODE
#define UM32_I2S_GCR_UNDERRUN_ZERO          0x00000000UL
#define UM32_I2S_GCR_UNDERRUN_HOLD          I2S_GCR_FILLDATASEL
#define UM32_I2S_GCR_CFG_MASK               (I2S_GCR_MST_MODE |               \
                                             I2S_GCR_FILLDATASEL)
/** @} */

/**
 * @name    I2S_DFR standard, data length, channel length and frame flags
 * @{
 */
#define UM32_I2S_DFR_STD_PHILIPS            0x00000000UL
#define UM32_I2S_DFR_STD_MSB                I2S_DFR_I2S_STD_0
#define UM32_I2S_DFR_STD_LSB                I2S_DFR_I2S_STD_1
#define UM32_I2S_DFR_STD_PCM                I2S_DFR_I2S_STD

#define UM32_I2S_DFR_DATALEN_8B             0x00000000UL
#define UM32_I2S_DFR_DATALEN_16B            I2S_DFR_DATA_LENSEL_0
#define UM32_I2S_DFR_DATALEN_24B            I2S_DFR_DATA_LENSEL_1
#define UM32_I2S_DFR_DATALEN_32B            I2S_DFR_DATA_LENSEL

#define UM32_I2S_DFR_CHLEN_16B              0x00000000UL
#define UM32_I2S_DFR_CHLEN_32B              I2S_DFR_CHANLEN32

#define UM32_I2S_DFR_MONO                   0x00000000UL
#define UM32_I2S_DFR_STEREO                 I2S_DFR_STER_MONO

#define UM32_I2S_DFR_WSPOL_LOW              0x00000000UL
#define UM32_I2S_DFR_WSPOL_HIGH             I2S_DFR_WSPOL

#define UM32_I2S_DFR_SCK_FALLING            0x00000000UL
#define UM32_I2S_DFR_SCK_RISING             I2S_DFR_SCK_EDGESEL

#define UM32_I2S_DFR_LEFT_FIRST             0x00000000UL
#define UM32_I2S_DFR_RIGHT_FIRST            I2S_DFR_RIGHT_FIRST

#define UM32_I2S_DFR_MONO_LEFT              0x00000000UL
#define UM32_I2S_DFR_MONO_RIGHT             I2S_DFR_RIGHT_MONO

#define UM32_I2S_DFR_PCM_SHORT              0x00000000UL
#define UM32_I2S_DFR_PCM_LONG               I2S_DFR_PCM_SYNC

#define UM32_I2S_DFR_CFG_MASK               (I2S_DFR_I2S_STD |                \
                                             I2S_DFR_DATA_LENSEL |            \
                                             I2S_DFR_CHANLEN32 |              \
                                             I2S_DFR_STER_MONO |              \
                                             I2S_DFR_WSPOL |                  \
                                             I2S_DFR_SCK_EDGESEL |            \
                                             I2S_DFR_RIGHT_FIRST |            \
                                             I2S_DFR_RIGHT_MONO |             \
                                             I2S_DFR_PCM_SYNC)
/** @} */

/**
 * @name    Optional RCM I2S_MCLK source and prescaler configuration
 * @{
 */
#define UM32_I2S_MCLK_KEEP                  0x00000000UL
#define UM32_I2S_MCLK_APPLY                 (1UL << 0U)
#define UM32_I2S_MCLK_CFGR0_MASK            (RCM_CFGR0_I2S_SRC |              \
                                             RCM_CFGR0_I2S_DIV)

#define UM32_I2S_MCLK_EXTERNAL              (UM32_I2S_MCLK_APPLY |            \
                                             RCM_CFGR0_I2S_SRC)
#define UM32_I2S_MCLK_PLL1_DIV_1            (UM32_I2S_MCLK_APPLY |            \
                                             0x00000000UL)
#define UM32_I2S_MCLK_PLL1_DIV_2            (UM32_I2S_MCLK_APPLY |            \
                                             RCM_CFGR0_I2S_DIV_3)
#define UM32_I2S_MCLK_PLL1_DIV_4            (UM32_I2S_MCLK_APPLY |            \
                                             RCM_CFGR0_I2S_DIV_3 |            \
                                             RCM_CFGR0_I2S_DIV_0)
#define UM32_I2S_MCLK_PLL1_DIV_8            (UM32_I2S_MCLK_APPLY |            \
                                             RCM_CFGR0_I2S_DIV_3 |            \
                                             RCM_CFGR0_I2S_DIV_1)
#define UM32_I2S_MCLK_PLL1_DIV_16           (UM32_I2S_MCLK_APPLY |            \
                                             RCM_CFGR0_I2S_DIV_3 |            \
                                             RCM_CFGR0_I2S_DIV_1 |            \
                                             RCM_CFGR0_I2S_DIV_0)
#define UM32_I2S_MCLK_PLL1_DIV_32           (UM32_I2S_MCLK_APPLY |            \
                                             RCM_CFGR0_I2S_DIV_3 |            \
                                             RCM_CFGR0_I2S_DIV_2)
#define UM32_I2S_MCLK_PLL1_DIV_64           (UM32_I2S_MCLK_APPLY |            \
                                             RCM_CFGR0_I2S_DIV_3 |            \
                                             RCM_CFGR0_I2S_DIV_2 |            \
                                             RCM_CFGR0_I2S_DIV_0)
#define UM32_I2S_MCLK_PLL1_DIV_128          (UM32_I2S_MCLK_APPLY |            \
                                             RCM_CFGR0_I2S_DIV_3 |            \
                                             RCM_CFGR0_I2S_DIV_2 |            \
                                             RCM_CFGR0_I2S_DIV_1)
#define UM32_I2S_MCLK_PLL1_DIV_256          (UM32_I2S_MCLK_APPLY |            \
                                             RCM_CFGR0_I2S_DIV)
/** @} */

/**
 * @name    Interrupt status and clear masks
 * @{
 */
#define UM32_I2S_ICR_ALL                    (I2S_ICR_TX_INTCLR |              \
                                             I2S_ICR_RX_INTCLR |              \
                                             I2S_ICR_RXOERR_INTCLR |          \
                                             I2S_ICR_UNDERRUN_INTCLR |        \
                                             I2S_ICR_FRAME_ERR_INTCLR)

#define UM32_I2S_STEP_NONE                  0U
#define UM32_I2S_STEP_HALF                  (1U << 0U)
#define UM32_I2S_STEP_FULL                  (1U << 1U)
/** @} */

/*===========================================================================*/
/* Inline helper functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Returns the number of samples packed in each 32-bit FIFO word.
 *
 * @param[in] dfr       configured @p I2S_DFR register value
 * @return              Number of samples per FIFO word (1 or 2).
 *
 * @notapi
 */
static inline size_t um32_i2s_samples_per_word(uint32_t dfr) {
  uint32_t datalen = (dfr & I2S_DFR_DATA_LENSEL) >> I2S_DFR_DATA_LENSEL_Pos;

  if (((dfr & I2S_DFR_CHANLEN32) == 0U) &&
      (datalen <= 1U) &&
      (((dfr & I2S_DFR_STER_MONO) != 0U) ||
       ((dfr & I2S_DFR_I2S_STD) == UM32_I2S_DFR_STD_PCM))) {
    return 2U;
  }

  return 1U;
}

/**
 * @brief   Validates an I2S configuration triplet.
 *
 * @param[in] gcr       requested @p I2S_GCR option flags
 * @param[in] dfr       requested @p I2S_DFR format flags
 * @param[in] mclk_cfg  optional @p RCM_CFGR0 @p I2S_MCLK setting
 * @param[in] size      sample count of TX/RX circular buffers
 * @param[in] has_buf   @p true when at least one of TX or RX buffer is non-NULL
 * @return              @p true if the configuration is valid.
 *
 * @notapi
 */
static inline bool um32_i2s_validate_cfg(uint32_t gcr,
                                         uint32_t dfr,
                                         uint32_t mclk_cfg,
                                         size_t size,
                                         bool has_buf) {
  uint32_t datalen = (dfr & I2S_DFR_DATA_LENSEL) >> I2S_DFR_DATA_LENSEL_Pos;
  size_t spw;

  if (!has_buf) {
    return false;
  }
  if ((gcr & ~UM32_I2S_GCR_CFG_MASK) != 0U) {
    return false;
  }
  if ((dfr & ~UM32_I2S_DFR_CFG_MASK) != 0U) {
    return false;
  }
  if (((dfr & I2S_DFR_CHANLEN32) == 0U) && (datalen >= 2U)) {
    return false;
  }
  if ((mclk_cfg & ~(UM32_I2S_MCLK_APPLY | UM32_I2S_MCLK_CFGR0_MASK)) != 0U) {
    return false;
  }

  spw = um32_i2s_samples_per_word(dfr);
  if ((size < (2U * spw)) || ((size & 1U) != 0U)) {
    return false;
  }
  if ((spw == 2U) && ((size & 3U) != 0U)) {
    return false;
  }

  return true;
}

/**
 * @brief   Configures the I2S peripheral format and optional MCLK divider.
 *
 * @param[in] i2s       pointer to the @p I2S_TypeDef block
 * @param[in] gcr       configured @p I2S_GCR format flags
 * @param[in] dfr       configured @p I2S_DFR format flags
 * @param[in] mclk_cfg  optional @p RCM_CFGR0 @p I2S_MCLK setting
 *
 * @notapi
 */
static inline void um32_i2s_configure_hw(I2S_TypeDef *i2s,
                                         uint32_t gcr,
                                         uint32_t dfr,
                                         uint32_t mclk_cfg) {
  uint32_t i;

  if ((mclk_cfg & UM32_I2S_MCLK_APPLY) != 0U) {
    RCM->RCMPR = UM32_I2S_RCM_UNLOCK_KEY;
    RCM->CFGR0 = (RCM->CFGR0 & ~UM32_I2S_MCLK_CFGR0_MASK) |
                 (mclk_cfg & UM32_I2S_MCLK_CFGR0_MASK);
  }

  i2s->IER = 0U;
  i2s->GCR = 0U;
  for (i = 0U; i < UM32_I2S_FIFO_DEPTH; i++) {
    if ((i2s->CSR & I2S_CSR_RXFIFO_EMPTY) != 0U) {
      break;
    }
    (void)i2s->RD;
  }
  i2s->DFR = dfr & UM32_I2S_DFR_CFG_MASK;
  i2s->GCR = (gcr & UM32_I2S_GCR_CFG_MASK) | I2S_GCR_TXFIFO_WTMK;
  i2s->ICR = UM32_I2S_ICR_ALL;
}

/**
 * @brief   Halts an ongoing I2S stream and closes all I2S interrupts.
 *
 * @param[in] i2s       pointer to the @p I2S_TypeDef block
 *
 * @notapi
 */
static inline void um32_i2s_stop_exchange_hw(I2S_TypeDef *i2s) {
  uint32_t i;

  i2s->IER = 0U;
  i2s->GCR &= ~(I2S_GCR_INTEN | I2S_GCR_TXEN |
                I2S_GCR_RXEN | I2S_GCR_I2S_EN);
  for (i = 0U; i < UM32_I2S_FIFO_DEPTH; i++) {
    if ((i2s->CSR & I2S_CSR_RXFIFO_EMPTY) != 0U) {
      break;
    }
    (void)i2s->RD;
  }
  i2s->ICR = UM32_I2S_ICR_ALL;
}

/**
 * @brief   Pushes one 32-bit word from the TX sample buffer into @p I2S->WR.
 *
 * @param[in] i2s           pointer to the @p I2S_TypeDef block
 * @param[in] dfr           configured @p I2S_DFR value
 * @param[in] tx_buffer     source sample buffer
 * @param[in] size          total buffer length in samples
 * @param[in,out] tx_idxp   current TX sample index
 * @return                  Bitmask of @p UM32_I2S_STEP_HALF / @p FULL crossed.
 *
 * @notapi
 */
static inline uint32_t um32_i2s_push_tx_word(I2S_TypeDef *i2s,
                                             uint32_t dfr,
                                             const void *tx_buffer,
                                             size_t size,
                                             size_t *tx_idxp) {
  uint32_t datalen = (dfr & I2S_DFR_DATA_LENSEL) >> I2S_DFR_DATA_LENSEL_Pos;
  size_t spw = um32_i2s_samples_per_word(dfr);
  size_t half = size >> 1U;
  size_t prev = *tx_idxp;
  size_t next;
  uint32_t word;
  uint32_t ev = UM32_I2S_STEP_NONE;

  if (datalen == 0U) {
    const uint8_t *p8 = (const uint8_t *)tx_buffer;

    if (spw == 2U) {
      word = ((uint32_t)p8[prev] << 8U) |
             ((uint32_t)p8[prev + 1U] << 24U);
    }
    else if ((dfr & I2S_DFR_CHANLEN32) != 0U) {
      word = (uint32_t)p8[prev] << 24U;
    }
    else {
      word = (uint32_t)p8[prev] << 8U;
    }
  }
  else if (datalen == 1U) {
    const uint16_t *p16 = (const uint16_t *)tx_buffer;

    if (spw == 2U) {
      word = (uint32_t)p16[prev] | ((uint32_t)p16[prev + 1U] << 16U);
    }
    else if ((dfr & I2S_DFR_CHANLEN32) != 0U) {
      word = (uint32_t)p16[prev] << 16U;
    }
    else {
      word = (uint32_t)p16[prev];
    }
  }
  else {
    const uint32_t *p32 = (const uint32_t *)tx_buffer;

    word = p32[prev];
  }

  i2s->WR = word;
  next = prev + spw;
  if ((prev < half) && (next >= half)) {
    ev |= UM32_I2S_STEP_HALF;
  }
  if (next >= size) {
    next = 0U;
    ev |= UM32_I2S_STEP_FULL;
  }
  *tx_idxp = next;

  return ev;
}

/**
 * @brief   Pops one 32-bit word from @p I2S->RD into the RX sample buffer.
 *
 * @param[in] i2s           pointer to the @p I2S_TypeDef block
 * @param[in] dfr           configured @p I2S_DFR value
 * @param[out] rx_buffer    destination sample buffer
 * @param[in] size          total buffer length in samples
 * @param[in,out] rx_idxp   current RX sample index
 * @return                  Bitmask of @p UM32_I2S_STEP_HALF / @p FULL crossed.
 *
 * @notapi
 */
static inline uint32_t um32_i2s_pop_rx_word(I2S_TypeDef *i2s,
                                            uint32_t dfr,
                                            void *rx_buffer,
                                            size_t size,
                                            size_t *rx_idxp) {
  uint32_t datalen = (dfr & I2S_DFR_DATA_LENSEL) >> I2S_DFR_DATA_LENSEL_Pos;
  size_t spw = um32_i2s_samples_per_word(dfr);
  size_t half = size >> 1U;
  size_t prev = *rx_idxp;
  size_t next;
  uint32_t word = i2s->RD;
  uint32_t ev = UM32_I2S_STEP_NONE;

  if (datalen == 0U) {
    uint8_t *p8 = (uint8_t *)rx_buffer;

    if (spw == 2U) {
      if ((dfr & I2S_DFR_I2S_STD) == UM32_I2S_DFR_STD_LSB) {
        p8[prev]      = (uint8_t)word;
        p8[prev + 1U] = (uint8_t)(word >> 16U);
      }
      else {
        p8[prev]      = (uint8_t)(word >> 8U);
        p8[prev + 1U] = (uint8_t)(word >> 24U);
      }
    }
    else {
      p8[prev] = (uint8_t)(word >> 24U);
    }
  }
  else if (datalen == 1U) {
    uint16_t *p16 = (uint16_t *)rx_buffer;

    if (spw == 2U) {
      p16[prev]      = (uint16_t)word;
      p16[prev + 1U] = (uint16_t)(word >> 16U);
    }
    else {
      p16[prev] = (uint16_t)(word >> 16U);
    }
  }
  else {
    uint32_t *p32 = (uint32_t *)rx_buffer;

    p32[prev] = word;
  }

  next = prev + spw;
  if ((prev < half) && (next >= half)) {
    ev |= UM32_I2S_STEP_HALF;
  }
  if (next >= size) {
    next = 0U;
    ev |= UM32_I2S_STEP_FULL;
  }
  *rx_idxp = next;

  return ev;
}

#endif /* UM32_I2S_H */

/** @} */
