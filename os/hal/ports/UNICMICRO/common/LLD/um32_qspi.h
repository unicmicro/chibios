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
 * @file    common/LLD/um32_qspi.h
 * @brief   UM324xF QSPI low level register helpers shared by HAL and XHAL.
 *
 * @addtogroup WSPI
 * @{
 */

#ifndef UM32_QSPI_H
#define UM32_QSPI_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @name    WSPI transfer options
 * @{
 */
#define WSPI_CFG_CMD_MODE_MASK              (7U << 0U)
#define WSPI_CFG_CMD_MODE_NONE              (0U << 0U)
#define WSPI_CFG_CMD_MODE_ONE_LINE          (1U << 0U)
#define WSPI_CFG_CMD_MODE_TWO_LINES         (2U << 0U)
#define WSPI_CFG_CMD_MODE_FOUR_LINES        (3U << 0U)
#define WSPI_CFG_CMD_MODE_EIGHT_LINES       (4U << 0U)

#define WSPI_CFG_CMD_DTR                    (1U << 3U)

#define WSPI_CFG_CMD_SIZE_MASK              (3U << 4U)
#define WSPI_CFG_CMD_SIZE_8                 (0U << 4U)
#define WSPI_CFG_CMD_SIZE_16                (1U << 4U)
#define WSPI_CFG_CMD_SIZE_24                (2U << 4U)
#define WSPI_CFG_CMD_SIZE_32                (3U << 4U)

#define WSPI_CFG_ADDR_MODE_MASK             (7U << 8U)
#define WSPI_CFG_ADDR_MODE_NONE             (0U << 8U)
#define WSPI_CFG_ADDR_MODE_ONE_LINE         (1U << 8U)
#define WSPI_CFG_ADDR_MODE_TWO_LINES        (2U << 8U)
#define WSPI_CFG_ADDR_MODE_FOUR_LINES       (3U << 8U)
#define WSPI_CFG_ADDR_MODE_EIGHT_LINES      (4U << 8U)

#define WSPI_CFG_ADDR_DTR                   (1U << 11U)

#define WSPI_CFG_ADDR_SIZE_MASK             (3U << 12U)
#define WSPI_CFG_ADDR_SIZE_8                (0U << 12U)
#define WSPI_CFG_ADDR_SIZE_16               (1U << 12U)
#define WSPI_CFG_ADDR_SIZE_24               (2U << 12U)
#define WSPI_CFG_ADDR_SIZE_32               (3U << 12U)

#define WSPI_CFG_ALT_MODE_MASK              (7U << 16U)
#define WSPI_CFG_ALT_MODE_NONE              (0U << 16U)
#define WSPI_CFG_ALT_MODE_ONE_LINE          (1U << 16U)
#define WSPI_CFG_ALT_MODE_TWO_LINES         (2U << 16U)
#define WSPI_CFG_ALT_MODE_FOUR_LINES        (3U << 16U)
#define WSPI_CFG_ALT_MODE_EIGHT_LINES       (4U << 16U)

#define WSPI_CFG_ALT_DTR                    (1U << 19U)

#define WSPI_CFG_ALT_SIZE_MASK              (3U << 20U)
#define WSPI_CFG_ALT_SIZE_8                 (0U << 20U)
#define WSPI_CFG_ALT_SIZE_16                (1U << 20U)
#define WSPI_CFG_ALT_SIZE_24                (2U << 20U)
#define WSPI_CFG_ALT_SIZE_32                (3U << 20U)

#define WSPI_CFG_DATA_MODE_MASK             (7U << 24U)
#define WSPI_CFG_DATA_MODE_NONE             (0U << 24U)
#define WSPI_CFG_DATA_MODE_ONE_LINE         (1U << 24U)
#define WSPI_CFG_DATA_MODE_TWO_LINES        (2U << 24U)
#define WSPI_CFG_DATA_MODE_FOUR_LINES       (3U << 24U)
#define WSPI_CFG_DATA_MODE_EIGHT_LINES      (4U << 24U)

#define WSPI_CFG_DATA_DTR                   (1U << 27U)

#define WSPI_CFG_DQS_ENABLE                 (1U << 29U)

#define WSPI_CFG_SIOO                       (1U << 31U)

#define WSPI_CFG_ALL_DTR                    (WSPI_CFG_CMD_DTR   |           \
                                             WSPI_CFG_ADDR_DTR  |           \
                                             WSPI_CFG_ALT_DTR   |           \
                                             WSPI_CFG_DATA_DTR)
/** @} */

/**
 * @name    UM324xF QSPI register configuration helpers
 * @{
 */
#define UM32_WSPI_CR_CPOL                   QSPI_CR_CPOL
#define UM32_WSPI_CR_CPHA                   QSPI_CR_CPHA

#define UM32_WSPI_DDLR(cssot, cseot, csda)                                  \
  ((((uint32_t)(cssot) & 0xFFU) << QSPI_DDLR_CSSOT_Pos) |                   \
   (((uint32_t)(cseot) & 0xFFU) << QSPI_DDLR_CSEOT_Pos) |                   \
   (((uint32_t)(csda) & 0xFFU) << QSPI_DDLR_CSDA_Pos))

#define UM32_WSPI_RDCR(dlyr, smes, dlyt)                                    \
  (UM32_QSPI_RDCR_RESERVED0 |                                               \
   (((uint32_t)(dlyr) & 0xFU) << QSPI_RDCR_DLYR_Pos) |                      \
   (((smes) != 0U) ? QSPI_RDCR_SMES : 0U) |                                 \
   (((uint32_t)(dlyt) & 0xFU) << QSPI_RDCR_DLYT_Pos))

#define UM32_WSPI_DSCR(page_bytes, block_log2)                              \
  ((((uint32_t)(page_bytes) & 0xFFFU) << QSPI_DSCR_PA_SIZE_Pos) |           \
   (((uint32_t)(block_log2) & 0x1FU) << QSPI_DSCR_BK_SIZE_Pos))
/** @} */

/**
 * @name    UM324xF QSPI internal constants
 * @{
 */
#define UM32_QSPI_RDCR_RESERVED0            0x00000001UL
#define UM32_QSPI_IFR_ALL_FLAGS             0x00003FFEUL
#define UM32_QSPI_IFR_IND_ERR_FLAGS         (QSPI_IFR_IND_RRF |             \
                                             QSPI_IFR_WPAF    |             \
                                             QSPI_IFR_AHB_AEF)
#define UM32_QSPI_SPR_DEFAULT               0x00000080UL
#define UM32_QSPI_WRITE_SRAM_WORDS          128U
#define UM32_QSPI_IND_WATERMARK             64UL
#define UM32_QSPI_DUMMY_MAX                 31U
#define UM32_QSPI_STIG_DATA_MAX             8U
#define UM32_QSPI_IDLE_POLLS                100000U
#define UM32_QSPI_STIG_POLLS                200000U
/** @} */

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Active QSPI operation type.
 */
typedef enum {
  UM32_QSPI_OP_NONE = 0,
  UM32_QSPI_OP_STIG_OK = 1,
  UM32_QSPI_OP_STIG_ERR = 2,
  UM32_QSPI_OP_IND_READ = 3,
  UM32_QSPI_OP_IND_WRITE = 4
} um32_qspi_op_t;

/**
 * @brief   ISR step outcome.
 */
typedef enum {
  UM32_QSPI_EVT_NONE = 0,
  UM32_QSPI_EVT_COMPLETE = 1,
  UM32_QSPI_EVT_ERROR = 2
} um32_qspi_evt_t;

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Validates a QSPI serial clock prescaler (0 for default, or even
 *          2..32).
 *
 * @param[in] prescaler prescaler value to validate
 * @return              @p true if valid.
 */
static inline bool um32_qspi_is_valid_prescaler(uint32_t prescaler) {

  if (prescaler == 0U) {
    return true;
  }

  return (prescaler >= 2U) && (prescaler <= 32U) && ((prescaler & 1U) == 0U);
}

/**
 * @brief   Waits (bounded) for @p QSPI_CR.IDLES to assert and settles 8 NOPs.
 *
 * @param[in] qspip     pointer to the @p QSPI_TypeDef register block
 * @return              @p true if the controller is idle.
 */
static inline bool um32_qspi_wait_idle(const QSPI_TypeDef *qspip) {
  uint32_t polls = UM32_QSPI_IDLE_POLLS;
  uint32_t i;

  if ((qspip->CR & QSPI_CR_EN) == 0U) {
    return true;
  }

  while ((qspip->CR & QSPI_CR_IDLES) == 0U) {
    if (polls == 0U) {
      return false;
    }
    polls--;
  }

  for (i = 0U; i < 8U; i++) {
    __NOP();
  }

  return true;
}

/**
 * @brief   Maps a 3-bit WSPI line mode value (1..3) to QSPI 2-bit line code
 *          (0..2 for 1/2/4 lines).
 *
 * @param[in] mode      shifted 3-bit mode value (0..7)
 * @param[out] codep    pointer to the 2-bit hardware line encoding
 * @return              @p true if 1, 2, or 4 lines was specified.
 */
static inline bool um32_qspi_decode_lines(uint32_t mode, uint32_t *codep) {

  switch (mode) {
  case 1U:
    *codep = 0U;
    return true;
  case 2U:
    *codep = 1U;
    return true;
  case 3U:
    *codep = 2U;
    return true;
  default:
    return false;
  }
}

/**
 * @brief   Initializes the QSPI controller in indirect/STIG mode.
 *
 * @param[in] qspip         pointer to the @p QSPI_TypeDef register block
 * @param[in] prescaler     even clock divider 2..32
 * @param[in] cr_flags      clock polarity/phase flags (@p QSPI_CR_CPOL/CPHA)
 * @param[in] ddlr          chip-select timing register value
 * @param[in] rdcr          read data capture register value
 * @param[in] dscr          device geometry register value (0 for 256B/64KB)
 */
static inline void um32_qspi_start_hw(QSPI_TypeDef *qspip,
                                      uint32_t prescaler,
                                      uint32_t cr_flags,
                                      uint32_t ddlr,
                                      uint32_t rdcr,
                                      uint32_t dscr) {
  uint32_t baud;
  uint32_t geom;

  QSPICACHE->CR &= ~(QSPICACHE_CR_CACHE_EN | QSPICACHE_CR_CACHE_CLR);

  qspip->CR &= ~(QSPI_CR_EN | QSPI_CR_DAC_EN | QSPI_CR_LIM_EN |
                 QSPI_CR_DMA_EN | QSPI_CR_XIPNX | QSPI_CR_XIPIM);
  qspip->IMR = 0U;
  qspip->IRTR = QSPI_IRTR_RDDIS;
  qspip->IRTR = QSPI_IRTR_RDCS | QSPI_IRTR_SRAMFS;
  qspip->IWTR = QSPI_IWTR_WR_DIS;
  qspip->IWTR = QSPI_IWTR_WRCS;
  qspip->IFR = UM32_QSPI_IFR_ALL_FLAGS;

  qspip->SPR = UM32_QSPI_SPR_DEFAULT;
  qspip->IATR = QSPI_MEM_BASE;
  qspip->ITARR = 4UL << QSPI_ITARR_RNGW_Pos;
  qspip->IRTWR = 0U;
  qspip->IWTWR = 0xFFFFFFFFUL;
  qspip->DMACR = 0U;
  qspip->WPCR = 0U;
  qspip->WCR = (0x05UL << QSPI_WCR_OPCODE_Pos) |
               (1UL << QSPI_WCR_PCNT_Pos) |
               QSPI_WCR_PDIS;
  qspip->DRIR = 0x00000003UL;
  qspip->DWIR = 0x00000002UL | QSPI_DWIR_WELD;
  qspip->DDLR = ddlr;
  qspip->RDCR = (rdcr & (QSPI_RDCR_DLYR | QSPI_RDCR_SMES | QSPI_RDCR_DLYT)) |
                UM32_QSPI_RDCR_RESERVED0;

  if ((dscr & QSPI_DSCR_PA_SIZE_Msk) == 0U) {
    geom = (256UL << QSPI_DSCR_PA_SIZE_Pos) |
           (16UL << QSPI_DSCR_BK_SIZE_Pos);
  }
  else {
    geom = dscr & (QSPI_DSCR_PA_SIZE | QSPI_DSCR_BK_SIZE);
  }
  qspip->DSCR = geom | (2UL << QSPI_DSCR_AD_SIZE_Pos);

  baud = ((prescaler / 2U) - 1U) & 0xFU;
  qspip->CR = (baud << QSPI_CR_BAUD_Pos) |
              (cr_flags & (QSPI_CR_CPOL | QSPI_CR_CPHA)) |
              QSPI_CR_EN;
  (void)um32_qspi_wait_idle(qspip);
}

/**
 * @brief   Cancels active operations and disables the QSPI controller.
 *
 * @param[in] qspip     pointer to the @p QSPI_TypeDef register block
 */
static inline void um32_qspi_stop_hw(QSPI_TypeDef *qspip) {

  QSPICACHE->CR &= ~(QSPICACHE_CR_CACHE_EN | QSPICACHE_CR_CACHE_CLR);

  qspip->IMR = 0U;
  qspip->IRTR = QSPI_IRTR_RDDIS;
  qspip->IRTR = QSPI_IRTR_RDCS | QSPI_IRTR_SRAMFS;
  qspip->IWTR = QSPI_IWTR_WR_DIS;
  qspip->IWTR = QSPI_IWTR_WRCS;
  qspip->IRTWR = 0U;
  qspip->IWTWR = 0xFFFFFFFFUL;
  qspip->CR &= ~(QSPI_CR_EN | QSPI_CR_DAC_EN | QSPI_CR_LIM_EN |
                 QSPI_CR_DMA_EN | QSPI_CR_XIPNX | QSPI_CR_XIPIM);
  qspip->IFR = UM32_QSPI_IFR_ALL_FLAGS;
}

/**
 * @brief   Executes a STIG command (0..8 data bytes, optional address/alt).
 *
 * @param[in] qspip     pointer to the @p QSPI_TypeDef register block
 * @param[in] cfg       transfer configuration mask
 * @param[in] cmd       8-bit instruction opcode
 * @param[in] addr      address phase value
 * @param[in] alt       8-bit alternate/mode byte value
 * @param[in] dummy     number of dummy clock cycles (0..31)
 * @param[in] n         number of data bytes (0..8)
 * @param[in] txbuf     transmit buffer or @p NULL
 * @param[out] rxbuf    receive buffer or @p NULL
 * @return              @p true if the STIG command completed within budget.
 */
static inline bool um32_qspi_exec_stig(QSPI_TypeDef *qspip,
                                       uint32_t cfg,
                                       uint32_t cmd,
                                       uint32_t addr,
                                       uint32_t alt,
                                       uint32_t dummy,
                                       size_t n,
                                       const uint8_t *txbuf,
                                       uint8_t *rxbuf) {
  uint32_t cmd_lines;
  uint32_t addr_mode;
  uint32_t data_mode;
  uint32_t phases = 0U;
  uint32_t ad_num = 0U;
  uint32_t data_size = 0U;
  uint32_t dtrm;
  uint32_t cr_base;
  uint32_t polls;
  size_t i;

  if (((cfg & WSPI_CFG_CMD_SIZE_MASK) != WSPI_CFG_CMD_SIZE_8) ||
      (dummy > UM32_QSPI_DUMMY_MAX) ||
      (n > UM32_QSPI_STIG_DATA_MAX)) {
    return false;
  }

  if (!um32_qspi_decode_lines((cfg & WSPI_CFG_CMD_MODE_MASK) >> 0U,
                              &cmd_lines)) {
    return false;
  }

  addr_mode = (cfg & WSPI_CFG_ADDR_MODE_MASK) >> 8U;
  if (addr_mode != 0U) {
    uint32_t addr_lines;

    if (!um32_qspi_decode_lines(addr_mode, &addr_lines) ||
        (addr_lines != cmd_lines)) {
      return false;
    }
    phases |= QSPI_FCR_ADDR_EN;
    ad_num = ((cfg & WSPI_CFG_ADDR_SIZE_MASK) >> 12U) << QSPI_FCR_AD_NUM_Pos;
  }

  if ((cfg & WSPI_CFG_ALT_MODE_MASK) != WSPI_CFG_ALT_MODE_NONE) {
    uint32_t alt_lines;

    if (((cfg & WSPI_CFG_ALT_SIZE_MASK) != WSPI_CFG_ALT_SIZE_8) ||
        !um32_qspi_decode_lines((cfg & WSPI_CFG_ALT_MODE_MASK) >> 16U,
                                &alt_lines)) {
      return false;
    }
    phases |= QSPI_FCR_MODB_EN;
  }

  data_mode = (cfg & WSPI_CFG_DATA_MODE_MASK) >> 24U;
  if (n > 0U) {
    uint32_t data_lines;

    if (!um32_qspi_decode_lines(data_mode, &data_lines) ||
        (data_lines != cmd_lines)) {
      return false;
    }
  }

  if (!um32_qspi_wait_idle(qspip)) {
    return false;
  }

  polls = UM32_QSPI_STIG_POLLS;
  while ((qspip->FCR & QSPI_FCR_CMDS) != 0U) {
    if (polls == 0U) {
      return false;
    }
    polls--;
  }

  dtrm = ((cfg & WSPI_CFG_CMD_DTR) != 0U) ? QSPI_CR_DTRM : 0U;
  cr_base = qspip->CR & (QSPI_CR_BAUD | QSPI_CR_CPOL | QSPI_CR_CPHA);
  qspip->CR = cr_base;
  qspip->DRIR = (qspip->DRIR & ~QSPI_DRIR_IMODE) |
                (cmd_lines << QSPI_DRIR_IMODE_Pos);
  if ((phases & QSPI_FCR_MODB_EN) != 0U) {
    qspip->MBR = alt & 0xFFU;
  }
  qspip->CR = cr_base | dtrm | QSPI_CR_EN;
  if (!um32_qspi_wait_idle(qspip)) {
    return false;
  }

  if ((phases & QSPI_FCR_ADDR_EN) != 0U) {
    qspip->FCAR = addr;
  }

  if ((txbuf != NULL) && (n > 0U)) {
    uint32_t low = 0U;
    uint32_t high = 0U;

    for (i = 0U; i < n; i++) {
      if (i < 4U) {
        low |= (uint32_t)txbuf[i] << (8U * (uint32_t)i);
      }
      else {
        high |= (uint32_t)txbuf[i] << (8U * (uint32_t)(i - 4U));
      }
    }
    qspip->FCWLR = low;
    qspip->FCWHR = high;
    phases |= QSPI_FCR_WR_EN;
    data_size = ((uint32_t)n - 1U) << QSPI_FCR_WD_NUM_Pos;
  }
  else if ((rxbuf != NULL) && (n > 0U)) {
    phases |= QSPI_FCR_RD_EN;
    data_size = ((uint32_t)n - 1U) << QSPI_FCR_RD_NUM_Pos;
  }

  qspip->FCR = ((cmd & 0xFFU) << QSPI_FCR_OPCODE_Pos) |
               phases |
               ad_num |
               (dummy << QSPI_FCR_DUM_NUM_Pos) |
               data_size |
               QSPI_FCR_CMDT;

  polls = UM32_QSPI_STIG_POLLS;
  while ((qspip->FCR & QSPI_FCR_CMDS) != 0U) {
    if (polls == 0U) {
      return false;
    }
    polls--;
  }

  if (!um32_qspi_wait_idle(qspip)) {
    return false;
  }

  if ((rxbuf != NULL) && (n > 0U)) {
    uint32_t low = qspip->FCRLR;
    uint32_t high = (n > 4U) ? qspip->FCRHR : 0U;

    for (i = 0U; i < n; i++) {
      if (i < 4U) {
        rxbuf[i] = (uint8_t)(low >> (8U * (uint32_t)i));
      }
      else {
        rxbuf[i] = (uint8_t)(high >> (8U * (uint32_t)(i - 4U)));
      }
    }
  }

  return true;
}

/**
 * @brief   Pushes pending indirect write bytes into the QSPI AHB SRAM window.
 *
 * @param[in] qspip         pointer to the @p QSPI_TypeDef register block
 * @param[in,out] txbufp    pointer to current transmit buffer cursor
 * @param[in,out] remp      pointer to remaining byte counter
 */
static inline void um32_qspi_push_ind_write(QSPI_TypeDef *qspip,
                                            const uint8_t **txbufp,
                                            size_t *remp) {
  volatile uint32_t *fifop = (volatile uint32_t *)(uintptr_t)QSPI_MEM_BASE;
  const uint8_t *src = *txbufp;
  size_t rem = *remp;
  uint32_t used;
  uint32_t avail;

  used = (qspip->SFLR & QSPI_SFLR_IND_WSFL) >> QSPI_SFLR_IND_WSFL_Pos;
  if (used >= UM32_QSPI_WRITE_SRAM_WORDS) {
    return;
  }
  avail = UM32_QSPI_WRITE_SRAM_WORDS - used;

  while ((avail > 0U) && (rem > 0U)) {
    uint32_t w = 0U;

    if (rem >= 4U) {
      w = ((uint32_t)src[0])       |
          ((uint32_t)src[1] << 8U) |
          ((uint32_t)src[2] << 16U) |
          ((uint32_t)src[3] << 24U);
      src += 4U;
      rem -= 4U;
    }
    else {
      size_t i;

      for (i = 0U; i < rem; i++) {
        w |= (uint32_t)src[i] << (8U * (uint32_t)i);
      }
      src += rem;
      rem = 0U;
    }

    *fifop = w;
    avail--;
  }

  *txbufp = src;
  *remp = rem;
}

/**
 * @brief   Drains available indirect read words from the QSPI AHB SRAM window.
 *
 * @param[in] qspip         pointer to the @p QSPI_TypeDef register block
 * @param[in,out] rxbufp    pointer to current receive buffer cursor
 * @param[in,out] remp      pointer to remaining byte counter
 */
static inline void um32_qspi_pop_ind_read(QSPI_TypeDef *qspip,
                                          uint8_t **rxbufp,
                                          size_t *remp) {
  volatile const uint32_t *fifop =
    (volatile const uint32_t *)(uintptr_t)QSPI_MEM_BASE;
  uint8_t *dst = *rxbufp;
  size_t rem = *remp;
  uint32_t words;

  words = (qspip->SFLR & QSPI_SFLR_IND_RSFL) >> QSPI_SFLR_IND_RSFL_Pos;
  while ((words > 0U) && (rem > 0U)) {
    while ((words > 0U) && (rem > 0U)) {
      uint32_t w = *fifop;

      if (rem >= 4U) {
        dst[0] = (uint8_t)(w);
        dst[1] = (uint8_t)(w >> 8U);
        dst[2] = (uint8_t)(w >> 16U);
        dst[3] = (uint8_t)(w >> 24U);
        dst += 4U;
        rem -= 4U;
      }
      else {
        size_t i;

        for (i = 0U; i < rem; i++) {
          dst[i] = (uint8_t)(w >> (8U * (uint32_t)i));
        }
        dst += rem;
        rem = 0U;
      }
      words--;
    }

    words = (qspip->SFLR & QSPI_SFLR_IND_RSFL) >> QSPI_SFLR_IND_RSFL_Pos;
  }

  *rxbufp = dst;
  *remp = rem;
}

/**
 * @brief   Configures read registers for indirect or direct memory-mapped read.
 *
 * @param[in] qspip     pointer to the @p QSPI_TypeDef register block
 * @param[in] cfg       transfer configuration mask
 * @param[in] cmd       8-bit instruction opcode
 * @param[in] alt       8-bit alternate/mode byte value
 * @param[in] dummy     number of dummy clock cycles (0..31)
 * @param[in] memmap    @p true to enable direct memory-mapped access + cache
 * @return              @p true if the configuration is supported by hardware.
 */
static inline bool um32_qspi_setup_read(QSPI_TypeDef *qspip,
                                        uint32_t cfg,
                                        uint32_t cmd,
                                        uint32_t alt,
                                        uint32_t dummy,
                                        bool memmap) {
  uint32_t cmd_mode;
  uint32_t imode = 0U;
  uint32_t ad_lines;
  uint32_t d_lines;
  uint32_t ad_size;
  uint32_t mb_en = 0U;
  uint32_t ddrm = 0U;
  uint32_t cr_extra = 0U;
  uint32_t cr_base;

  if (((cfg & WSPI_CFG_CMD_SIZE_MASK) != WSPI_CFG_CMD_SIZE_8) ||
      (dummy > UM32_QSPI_DUMMY_MAX)) {
    return false;
  }

  cmd_mode = (cfg & WSPI_CFG_CMD_MODE_MASK) >> 0U;
  if (cmd_mode == 0U) {
    cr_extra |= QSPI_CR_XIPIM;
    imode = 0U;
  }
  else {
    if (!um32_qspi_decode_lines(cmd_mode, &imode)) {
      return false;
    }
    if (memmap && ((cfg & WSPI_CFG_SIOO) != 0U)) {
      cr_extra |= QSPI_CR_XIPNX;
    }
  }

  if (!um32_qspi_decode_lines((cfg & WSPI_CFG_ADDR_MODE_MASK) >> 8U,
                              &ad_lines) ||
      !um32_qspi_decode_lines((cfg & WSPI_CFG_DATA_MODE_MASK) >> 24U,
                              &d_lines)) {
    return false;
  }

  if ((imode != 0U) && ((ad_lines != imode) || (d_lines != imode))) {
    return false;
  }

  if ((cfg & WSPI_CFG_ALT_MODE_MASK) != WSPI_CFG_ALT_MODE_NONE) {
    uint32_t alt_lines;

    if (((cfg & WSPI_CFG_ALT_SIZE_MASK) != WSPI_CFG_ALT_SIZE_8) ||
        !um32_qspi_decode_lines((cfg & WSPI_CFG_ALT_MODE_MASK) >> 16U,
                                &alt_lines)) {
      return false;
    }
    mb_en = QSPI_DRIR_MB_EN;
  }

  if ((cfg & WSPI_CFG_CMD_DTR) != 0U) {
    cr_extra |= QSPI_CR_DTRM;
  }
  else if ((cfg & (WSPI_CFG_ADDR_DTR | WSPI_CFG_DATA_DTR)) != 0U) {
    ddrm = QSPI_DRIR_DDRM;
  }

  if (!um32_qspi_wait_idle(qspip)) {
    return false;
  }

  QSPICACHE->CR &= ~(QSPICACHE_CR_CACHE_EN | QSPICACHE_CR_CACHE_CLR);

  cr_base = qspip->CR & (QSPI_CR_BAUD | QSPI_CR_CPOL | QSPI_CR_CPHA);
  qspip->CR = cr_base;

  ad_size = (cfg & WSPI_CFG_ADDR_SIZE_MASK) >> 12U;
  qspip->DSCR = (qspip->DSCR & ~QSPI_DSCR_AD_SIZE) |
                (ad_size << QSPI_DSCR_AD_SIZE_Pos);
  if (mb_en != 0U) {
    qspip->MBR = alt & 0xFFU;
  }
  qspip->DRIR = ((cmd & 0xFFU) << QSPI_DRIR_RINST_Pos) |
                (imode << QSPI_DRIR_IMODE_Pos) |
                ddrm |
                (ad_lines << QSPI_DRIR_AD_MODE_Pos) |
                (d_lines << QSPI_DRIR_DMODE_Pos) |
                mb_en |
                (dummy << QSPI_DRIR_DCYC_Pos);

  if (memmap) {
    cr_extra |= QSPI_CR_DAC_EN;
  }
  qspip->CR = cr_base | cr_extra | QSPI_CR_EN;
  if (!um32_qspi_wait_idle(qspip)) {
    return false;
  }

  if (memmap) {
    QSPICACHE->CR |= (QSPICACHE_CR_CACHE_EN | QSPICACHE_CR_CACHE_CLR);
  }

  return true;
}

/**
 * @brief   Starts an asynchronous indirect read transfer.
 *
 * @param[in] qspip         pointer to the @p QSPI_TypeDef register block
 * @param[in] cfg           transfer configuration mask
 * @param[in] cmd           8-bit instruction opcode
 * @param[in] addr          flash start offset
 * @param[in] alt           8-bit alternate/mode byte value
 * @param[in] dummy         number of dummy clock cycles (0..31)
 * @param[in] n             number of bytes to read (>= 1)
 * @return                  @p true if the indirect read was started.
 */
static inline bool um32_qspi_start_ind_read(QSPI_TypeDef *qspip,
                                            uint32_t cfg,
                                            uint32_t cmd,
                                            uint32_t addr,
                                            uint32_t alt,
                                            uint32_t dummy,
                                            size_t n) {

  if (!um32_qspi_setup_read(qspip, cfg, cmd, alt, dummy, false)) {
    return false;
  }

  qspip->IMR = 0U;
  qspip->IRTR = QSPI_IRTR_RDCS | QSPI_IRTR_SRAMFS;
  qspip->IFR = UM32_QSPI_IFR_ALL_FLAGS;
  qspip->IRTWR = UM32_QSPI_IND_WATERMARK;
  qspip->IRTSAR = addr;
  qspip->IRTNR = (uint32_t)n;
  qspip->IMR = QSPI_IMR_IND_CF | QSPI_IMR_IND_TWF | UM32_QSPI_IFR_IND_ERR_FLAGS;
  qspip->IRTR = QSPI_IRTR_RDST;

  return true;
}

/**
 * @brief   Starts an asynchronous indirect write transfer.
 *
 * @param[in] qspip         pointer to the @p QSPI_TypeDef register block
 * @param[in] cfg           transfer configuration mask
 * @param[in] cmd           8-bit instruction opcode
 * @param[in] addr          flash start offset
 * @param[in] dummy         number of dummy clock cycles (0..31)
 * @param[in] n             number of bytes to write (>= 1)
 * @param[in,out] txbufp    pointer to transmit buffer cursor
 * @param[in,out] remp      pointer to remaining byte counter
 * @return                  @p true if the indirect write was started.
 */
static inline bool um32_qspi_start_ind_write(QSPI_TypeDef *qspip,
                                             uint32_t cfg,
                                             uint32_t cmd,
                                             uint32_t addr,
                                             uint32_t dummy,
                                             size_t n,
                                             const uint8_t **txbufp,
                                             size_t *remp) {
  uint32_t imode;
  uint32_t ad_lines;
  uint32_t d_lines;
  uint32_t ad_size;
  uint32_t dtrm;
  uint32_t cr_base;

  if (((cfg & WSPI_CFG_CMD_SIZE_MASK) != WSPI_CFG_CMD_SIZE_8) ||
      ((cfg & WSPI_CFG_ALT_MODE_MASK) != WSPI_CFG_ALT_MODE_NONE) ||
      (dummy > UM32_QSPI_DUMMY_MAX)) {
    return false;
  }

  if (!um32_qspi_decode_lines((cfg & WSPI_CFG_CMD_MODE_MASK) >> 0U,
                              &imode) ||
      !um32_qspi_decode_lines((cfg & WSPI_CFG_ADDR_MODE_MASK) >> 8U,
                              &ad_lines) ||
      !um32_qspi_decode_lines((cfg & WSPI_CFG_DATA_MODE_MASK) >> 24U,
                              &d_lines)) {
    return false;
  }

  if ((imode != 0U) && ((ad_lines != imode) || (d_lines != imode))) {
    return false;
  }

  if (!um32_qspi_wait_idle(qspip)) {
    return false;
  }

  dtrm = ((cfg & WSPI_CFG_CMD_DTR) != 0U) ? QSPI_CR_DTRM : 0U;
  cr_base = qspip->CR & (QSPI_CR_BAUD | QSPI_CR_CPOL | QSPI_CR_CPHA);
  qspip->CR = cr_base;

  ad_size = (cfg & WSPI_CFG_ADDR_SIZE_MASK) >> 12U;
  qspip->DSCR = (qspip->DSCR & ~QSPI_DSCR_AD_SIZE) |
                (ad_size << QSPI_DSCR_AD_SIZE_Pos);
  qspip->DRIR = (qspip->DRIR & ~QSPI_DRIR_IMODE) |
                (imode << QSPI_DRIR_IMODE_Pos);
  qspip->DWIR = ((cmd & 0xFFU) << QSPI_DWIR_WINST_Pos) |
                QSPI_DWIR_WELD |
                (ad_lines << QSPI_DWIR_AD_MODE_Pos) |
                (d_lines << QSPI_DWIR_DMODE_Pos) |
                (dummy << QSPI_DWIR_DCYC_Pos);
  qspip->CR = cr_base | dtrm | QSPI_CR_EN;
  if (!um32_qspi_wait_idle(qspip)) {
    return false;
  }

  qspip->IMR = 0U;
  qspip->IWTR = QSPI_IWTR_WRCS;
  qspip->IFR = UM32_QSPI_IFR_ALL_FLAGS;
  qspip->IWTSAR = addr;
  qspip->IWTNR = (uint32_t)n;
  if (n > (size_t)(UM32_QSPI_WRITE_SRAM_WORDS * 4U)) {
    qspip->IWTWR = UM32_QSPI_IND_WATERMARK;
  }
  else {
    qspip->IWTWR = 0xFFFFFFFFUL;
  }

  qspip->IWTR = QSPI_IWTR_WR_ST;
  um32_qspi_push_ind_write(qspip, txbufp, remp);

  if (*remp > 0U) {
    qspip->IMR = QSPI_IMR_IND_CF | QSPI_IMR_IND_TWF |
                 UM32_QSPI_IFR_IND_ERR_FLAGS;
  }
  else {
    qspip->IWTWR = 0xFFFFFFFFUL;
    qspip->IMR = QSPI_IMR_IND_CF | UM32_QSPI_IFR_IND_ERR_FLAGS;
  }

  return true;
}

/**
 * @brief   Leaves direct memory-mapped mode and flushes/disables QSPICACHE.
 *
 * @param[in] qspip     pointer to the @p QSPI_TypeDef register block
 */
static inline void um32_qspi_unmap_hw(QSPI_TypeDef *qspip) {

  QSPICACHE->CR &= ~(QSPICACHE_CR_CACHE_EN | QSPICACHE_CR_CACHE_CLR);
  (void)um32_qspi_wait_idle(qspip);
  qspip->CR &= ~(QSPI_CR_DAC_EN | QSPI_CR_XIPNX | QSPI_CR_XIPIM);
  (void)um32_qspi_wait_idle(qspip);
}

/**
 * @brief   Advances an active QSPI operation from ISR context.
 *
 * @param[in] qspip         pointer to the @p QSPI_TypeDef register block
 * @param[in,out] opp       pointer to active operation state
 * @param[in,out] txbufp    pointer to transmit buffer cursor
 * @param[in,out] rxbufp    pointer to receive buffer cursor
 * @param[in,out] remp      pointer to remaining byte counter
 * @return                  ISR event to report to the upper WSPI layer.
 */
static inline um32_qspi_evt_t um32_qspi_step_isr(QSPI_TypeDef *qspip,
                                                 um32_qspi_op_t *opp,
                                                 const uint8_t **txbufp,
                                                 uint8_t **rxbufp,
                                                 size_t *remp) {
  uint32_t ifr;

  if (*opp == UM32_QSPI_OP_STIG_OK) {
    *opp = UM32_QSPI_OP_NONE;
    return UM32_QSPI_EVT_COMPLETE;
  }

  if (*opp == UM32_QSPI_OP_STIG_ERR) {
    *opp = UM32_QSPI_OP_NONE;
    return UM32_QSPI_EVT_ERROR;
  }

  ifr = qspip->IFR;
  if ((ifr & UM32_QSPI_IFR_ALL_FLAGS) != 0U) {
    qspip->IFR = ifr & UM32_QSPI_IFR_ALL_FLAGS;
  }

  if (*opp == UM32_QSPI_OP_NONE) {
    return UM32_QSPI_EVT_NONE;
  }

  if ((ifr & UM32_QSPI_IFR_IND_ERR_FLAGS) != 0U) {
    qspip->IMR = 0U;
    qspip->IRTR = QSPI_IRTR_RDDIS;
    qspip->IRTR = QSPI_IRTR_RDCS | QSPI_IRTR_SRAMFS;
    qspip->IWTR = QSPI_IWTR_WR_DIS;
    qspip->IWTR = QSPI_IWTR_WRCS;
    qspip->IRTWR = 0U;
    qspip->IWTWR = 0xFFFFFFFFUL;
    *opp = UM32_QSPI_OP_NONE;
    return UM32_QSPI_EVT_ERROR;
  }

  if (*opp == UM32_QSPI_OP_IND_READ) {
    um32_qspi_pop_ind_read(qspip, rxbufp, remp);
    if ((qspip->IRTR & QSPI_IRTR_SRAMFS) != 0U) {
      qspip->IRTR = QSPI_IRTR_SRAMFS;
    }

    if ((*remp == 0U) &&
        (((qspip->IRTR & QSPI_IRTR_RDCS) != 0U) ||
         ((ifr & QSPI_IFR_IND_CF) != 0U))) {
      qspip->IRTR = QSPI_IRTR_RDCS | QSPI_IRTR_SRAMFS;
      qspip->IRTWR = 0U;
      qspip->IMR = 0U;
      *opp = UM32_QSPI_OP_NONE;
      return UM32_QSPI_EVT_COMPLETE;
    }

    return UM32_QSPI_EVT_NONE;
  }

  if (*opp == UM32_QSPI_OP_IND_WRITE) {
    if (*remp > 0U) {
      um32_qspi_push_ind_write(qspip, txbufp, remp);
      if (*remp == 0U) {
        qspip->IWTWR = 0xFFFFFFFFUL;
        qspip->IMR &= ~QSPI_IMR_IND_TWF;
      }
    }

    if ((*remp == 0U) &&
        (((qspip->IWTR & QSPI_IWTR_WRCS) != 0U) ||
         ((ifr & QSPI_IFR_IND_CF) != 0U))) {
      (void)um32_qspi_wait_idle(qspip);
      qspip->IWTR = QSPI_IWTR_WRCS;
      qspip->IWTWR = 0xFFFFFFFFUL;
      qspip->IMR = 0U;
      *opp = UM32_QSPI_OP_NONE;
      return UM32_QSPI_EVT_COMPLETE;
    }
  }

  return UM32_QSPI_EVT_NONE;
}

#endif /* UM32_QSPI_H */

/** @} */
