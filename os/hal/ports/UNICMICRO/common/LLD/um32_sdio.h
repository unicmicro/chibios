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
 * @file    common/LLD/um32_sdio.h
 * @brief   UM324xF DesignWare DWC_mshc SDIO + IDMA register helpers.
 *
 * @addtogroup SDC
 * @{
 */

#ifndef UM32_SDIO_H
#define UM32_SDIO_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Standard 512-byte SD/MMC logical block size.
 */
#define UM32_SDIO_BLOCK_SIZE                512U

/**
 * @brief   DMA-capable SRAM1 base address and size (128 KiB).
 */
#define UM32_SDIO_SRAM1_BASE                0x20000000UL
#define UM32_SDIO_SRAM1_SIZE                (128UL * 1024UL)

/**
 * @brief   DWC_mshc @p RINTSTS bits 14 (Auto Command Done) and 15 (EBE).
 */
#define UM32_SDIO_RINT_ACD                  (1UL << 14U)
#define UM32_SDIO_RINT_EBE                  (1UL << 15U)

/**
 * @brief   Mask of all @p RINTSTS flags.
 */
#define UM32_SDIO_RINT_ALL                  0xFFFFFFFFUL

/**
 * @brief   Command-path error flags in @p RINTSTS.
 */
#define UM32_SDIO_RINT_CMD_ERRORS           (SDIO_RINTSTS_ACK_ERROR |       \
                                             SDIO_RINTSTS_ACK_CRC_ERROR |   \
                                             SDIO_RINTSTS_ACK_TIMEOUT |     \
                                             SDIO_RINTSTS_HARDLOCK_WRITE_ERROR)

/**
 * @brief   Data-path error flags in @p RINTSTS.
 */
#define UM32_SDIO_RINT_DATA_ERRORS          (SDIO_RINTSTS_DATA_CRC_ERROR |  \
                                             SDIO_RINTSTS_READ_DATA_TIMEOUT | \
                                             SDIO_RINTSTS_DATA_LOSS_TIMEOUT | \
                                             SDIO_RINTSTS_FIFO_UNDER_OVER_RUN | \
                                             SDIO_RINTSTS_START_BIT_ERROR_BUSY | \
                                             UM32_SDIO_RINT_EBE)

/**
 * @brief   Write-1-to-clear status flags in @p IDSTS.
 */
#define UM32_SDIO_IDSTS_ALL                 (SDIO_IDSTS_TI |                \
                                             SDIO_IDSTS_RI |                \
                                             SDIO_IDSTS_FBE |               \
                                             SDIO_IDSTS_DU |                \
                                             SDIO_IDSTS_CES |               \
                                             SDIO_IDSTS_NIS |               \
                                             SDIO_IDSTS_AIS)

/**
 * @brief   Abnormal IDMA error flags in @p IDSTS.
 */
#define UM32_SDIO_IDSTS_ERRORS              (SDIO_IDSTS_FBE |               \
                                             SDIO_IDSTS_DU |                \
                                             SDIO_IDSTS_CES)

/**
 * @brief   Dual-buffer IDMA descriptor control bits and buffer sizing.
 * @note    Sixteen dual-buffer descriptors cover 16 * 8 KiB = 128 KiB
 *          (256 blocks), spanning the entire DMA-capable SRAM1 in one pass.
 */
#define UM32_IDMA_DES0_DIC                  (1UL << 1U)
#define UM32_IDMA_DES0_LD                   (1UL << 2U)
#define UM32_IDMA_DES0_FS                   (1UL << 3U)
#define UM32_IDMA_DES0_OWN                  (1UL << 31U)

#define UM32_IDMA_BUF_MAX_BYTES             4096U
#define UM32_IDMA_DESC_MAX_BYTES            (2U * UM32_IDMA_BUF_MAX_BYTES)
#define UM32_IDMA_DESC_COUNT                16U
#define UM32_SDC_MAX_IDMA_BLOCKS            ((UM32_IDMA_DESC_COUNT *        \
                                              UM32_IDMA_DESC_MAX_BYTES) /   \
                                             UM32_SDIO_BLOCK_SIZE)

/**
 * @brief   Default @p SDIO_TIMEOUT register (max 24-bit data, 64-clk resp).
 */
#define UM32_SDIO_DEFAULT_TIMEOUT           0xFFFFFF40UL

/**
 * @brief   Bounded register-handshake poll limit.
 */
#define UM32_SDIO_SPIN_LIMIT                200000U

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   DWC_mshc internal dual-buffer DMA descriptor structure.
 */
typedef struct {
  volatile uint32_t         des0;
  volatile uint32_t         des1;
  volatile uint32_t         des2;
  volatile uint32_t         des3;
} um32_idma_desc_t;

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Checks whether a buffer is 32-bit aligned inside DMA-capable SRAM1.
 *
 * @param[in] ptr         buffer start pointer
 * @param[in] size        buffer length in bytes
 * @return                @p true if directly accessible by SDIO IDMA.
 */
static inline bool um32_sdio_buf_is_dma_capable(const void *ptr,
                                                uint32_t size) {
  uintptr_t addr;

  addr = (uintptr_t)ptr;
  if (((addr & 3U) != 0U) || (addr < UM32_SDIO_SRAM1_BASE)) {
    return false;
  }

  return (size <= UM32_SDIO_SRAM1_SIZE) &&
         ((addr - UM32_SDIO_SRAM1_BASE) <= (UM32_SDIO_SRAM1_SIZE - size));
}

/**
 * @brief   Maps @p RINTSTS and @p IDSTS hardware flags to ChibiOS SDC errors.
 *
 * @param[in] rint        sampled @p SDIO_RINTSTS word
 * @param[in] idsts       sampled @p SDIO_IDSTS word
 * @return                Accumulated @p sdcflags_t mask.
 */
static inline sdcflags_t um32_sdio_map_errors(uint32_t rint, uint32_t idsts) {
  sdcflags_t errs;

  errs = SDC_NO_ERROR;
  if ((rint & SDIO_RINTSTS_ACK_CRC_ERROR) != 0U) {
    errs |= SDC_CMD_CRC_ERROR;
  }
  if ((rint & SDIO_RINTSTS_DATA_CRC_ERROR) != 0U) {
    errs |= SDC_DATA_CRC_ERROR;
  }
  if ((rint & SDIO_RINTSTS_ACK_TIMEOUT) != 0U) {
    errs |= SDC_COMMAND_TIMEOUT;
  }
  if ((rint & (SDIO_RINTSTS_READ_DATA_TIMEOUT |
               SDIO_RINTSTS_DATA_LOSS_TIMEOUT)) != 0U) {
    errs |= SDC_DATA_TIMEOUT;
  }
  if ((rint & SDIO_RINTSTS_FIFO_UNDER_OVER_RUN) != 0U) {
    errs |= SDC_RX_OVERRUN | SDC_TX_UNDERRUN;
  }
  if ((rint & SDIO_RINTSTS_START_BIT_ERROR_BUSY) != 0U) {
    errs |= SDC_STARTBIT_ERROR;
  }
  if (((rint & (SDIO_RINTSTS_ACK_ERROR |
                SDIO_RINTSTS_HARDLOCK_WRITE_ERROR |
                UM32_SDIO_RINT_EBE)) != 0U) ||
      ((idsts & UM32_SDIO_IDSTS_ERRORS) != 0U)) {
    errs |= SDC_UNHANDLED_ERROR;
  }

  return errs;
}

/**
 * @brief   Pulses self-clearing reset bits in @p SDIO_CTRL with bounded wait.
 *
 * @param[in] sdio        pointer to @p SDIO registers
 * @param[in] ctrl_mask   combination of @p HOST_RST, @p FIFO_RST, @p DMA_RST
 * @return                @p true if reset completed within the spin bound.
 */
static inline bool um32_sdio_reset_subsystems(SDIO_TypeDef *sdio,
                                              uint32_t ctrl_mask) {
  uint32_t spins;

  spins = UM32_SDIO_SPIN_LIMIT;
  sdio->CTRL |= ctrl_mask;
  while (((sdio->CTRL & ctrl_mask) != 0U) && (spins > 0U)) {
    spins--;
  }

  return (sdio->CTRL & ctrl_mask) == 0U;
}

/**
 * @brief   Pulses @p SDIO_BMOD_SWR to reset the IDMA state machine.
 *
 * @param[in] sdio        pointer to @p SDIO registers
 * @return                @p true if software reset completed within bound.
 */
static inline bool um32_sdio_reset_idma(SDIO_TypeDef *sdio) {
  uint32_t spins;

  spins = UM32_SDIO_SPIN_LIMIT;
  sdio->BMOD = SDIO_BMOD_SWR;
  while (((sdio->BMOD & SDIO_BMOD_SWR) != 0U) && (spins > 0U)) {
    spins--;
  }

  return (sdio->BMOD & SDIO_BMOD_SWR) == 0U;
}

/**
 * @brief   Latches shadowed clock registers via @p SDIO_CMD_UPDATE_CLK.
 *
 * @param[in] sdio        pointer to @p SDIO registers
 * @return                @p true if accepted by hardware within bound.
 */
static inline bool um32_sdio_update_clock_regs(SDIO_TypeDef *sdio) {
  uint32_t spins;

  spins = UM32_SDIO_SPIN_LIMIT;
  sdio->CMD = SDIO_CMD_START_CMD |
              SDIO_CMD_UPDATE_CLK |
              SDIO_CMD_WAIT_PRV_DATA_FINISH;
  while (((sdio->CMD & SDIO_CMD_START_CMD) != 0U) && (spins > 0U)) {
    spins--;
  }

  return (sdio->CMD & SDIO_CMD_START_CMD) == 0U;
}

/**
 * @brief   Applies a new card clock divider using the glitch-free 3-step flow.
 *
 * @param[in] sdio        pointer to @p SDIO registers
 * @param[in] div         @p CLK_DIV0 value (0 = bypass, 1..255 = /2..510)
 * @param[in] low_power   enable idle clock gating when @p true
 */
static inline void um32_sdio_apply_clkdiv(SDIO_TypeDef *sdio,
                                          uint32_t div,
                                          bool low_power) {
  uint32_t clkena;

  clkena = SDIO_CLKENA_CLK_EN;
  if (div > 0xFFU) {
    div = 0xFFU;
  }
  if (low_power) {
    clkena |= SDIO_CLKENA_CLK_LOW_POWER;
  }

  sdio->CLKENA = 0U;
  (void)um32_sdio_update_clock_regs(sdio);

  sdio->CLKDIV = div;
  (void)um32_sdio_update_clock_regs(sdio);

  sdio->CLKENA = clkena;
  (void)um32_sdio_update_clock_regs(sdio);
}

/**
 * @brief   Programs @p SDIO_WIDTH for 1-bit, 4-bit, or 8-bit bus width.
 *
 * @param[in] sdio        pointer to @p SDIO registers
 * @param[in] mode        desired bus width
 */
static inline void um32_sdio_set_bus_width(SDIO_TypeDef *sdio,
                                           sdcbusmode_t mode) {

  switch (mode) {
  case SDC_MODE_1BIT:
    sdio->WIDTH = 0U;
    break;
  case SDC_MODE_4BIT:
    sdio->WIDTH = SDIO_WIDTH_WIDTH0;
    break;
  case SDC_MODE_8BIT:
    sdio->WIDTH = SDIO_WIDTH_WIDTH1;
    break;
  default:
    sdio->WIDTH = 0U;
    break;
  }
}

/**
 * @brief   Executes a command and polls @p RINTSTS for command completion.
 *
 * @param[in] sdio        pointer to @p SDIO registers
 * @param[in] cmd_reg     command flags excluding @p START_CMD
 * @param[in] arg         32-bit command argument
 * @param[in] check_crc   whether response CRC errors fail the command
 * @param[out] errsp      pointer accumulating @p sdcflags_t on failure
 * @return                @p false on success (@p HAL_SUCCESS), @p true on error.
 */
static inline bool um32_sdio_exec_cmd(SDIO_TypeDef *sdio,
                                      uint32_t cmd_reg,
                                      uint32_t arg,
                                      bool check_crc,
                                      volatile sdcflags_t *errsp) {
  uint32_t spins;
  uint32_t rint;
  uint32_t err_mask;

  spins = UM32_SDIO_SPIN_LIMIT;
  while (((sdio->CMD & SDIO_CMD_START_CMD) != 0U) && (spins > 0U)) {
    spins--;
  }
  if ((sdio->CMD & SDIO_CMD_START_CMD) != 0U) {
    *errsp |= SDC_COMMAND_TIMEOUT;
    return HAL_FAILED;
  }

  sdio->RINTSTS = SDIO_RINTSTS_CMD_FINISH | UM32_SDIO_RINT_CMD_ERRORS;
  sdio->CMDARG  = arg;
  sdio->CMD     = cmd_reg | SDIO_CMD_USE_HOLD_REG | SDIO_CMD_START_CMD;

  spins = UM32_SDIO_SPIN_LIMIT;
  while (spins > 0U) {
    rint = sdio->RINTSTS;
    if ((rint & (SDIO_RINTSTS_CMD_FINISH |
                 SDIO_RINTSTS_HARDLOCK_WRITE_ERROR)) != 0U) {
      break;
    }
    spins--;
  }

  rint = sdio->RINTSTS;
  if ((rint & SDIO_RINTSTS_CMD_FINISH) == 0U) {
    sdio->RINTSTS = UM32_SDIO_RINT_CMD_ERRORS;
    *errsp |= um32_sdio_map_errors(rint | SDIO_RINTSTS_ACK_TIMEOUT, 0U);
    return HAL_FAILED;
  }

  err_mask = SDIO_RINTSTS_ACK_TIMEOUT |
             SDIO_RINTSTS_ACK_ERROR |
             SDIO_RINTSTS_HARDLOCK_WRITE_ERROR;
  if (check_crc) {
    err_mask |= SDIO_RINTSTS_ACK_CRC_ERROR;
  }

  sdio->RINTSTS = SDIO_RINTSTS_CMD_FINISH | UM32_SDIO_RINT_CMD_ERRORS;
  if ((rint & err_mask) != 0U) {
    *errsp |= um32_sdio_map_errors(rint, 0U);
    return HAL_FAILED;
  }

  return HAL_SUCCESS;
}

/**
 * @brief   Configures FIFO thresholds and builds the IDMA descriptor chain.
 *
 * @param[in] sdio        pointer to @p SDIO registers
 * @param[out] descp      descriptor table in SRAM1
 * @param[in] buf_addr    SRAM1 buffer start address (32-bit aligned)
 * @param[in] block_size  transfer block size in bytes
 * @param[in] total_bytes total transfer byte count (<= 128 KiB)
 */
static inline void um32_sdio_setup_idma(SDIO_TypeDef *sdio,
                                        um32_idma_desc_t *descp,
                                        uintptr_t buf_addr,
                                        uint32_t block_size,
                                        uint32_t total_bytes) {
  uint32_t offset;
  uint32_t idx;

  offset = 0U;
  idx    = 0U;

  (void)um32_sdio_reset_subsystems(sdio,
                                   SDIO_CTRL_FIFO_RST | SDIO_CTRL_DMA_RST);
  (void)um32_sdio_reset_idma(sdio);

  sdio->INTMASK = 0U;
  sdio->IDINTEN = 0U;
  sdio->RINTSTS = UM32_SDIO_RINT_ALL;
  sdio->IDSTS   = UM32_SDIO_IDSTS_ALL;

  sdio->TIMEOUT = UM32_SDIO_DEFAULT_TIMEOUT;
  sdio->BLKSIZ  = block_size;
  sdio->BYTCNT  = total_bytes;
  if (total_bytes >= 32U) {
    /* Burst = 8 words (32 B), RX watermark = 7, TX watermark = 8.*/
    sdio->FIFOTH = (2UL << SDIO_FIFOTH_MULTI_TRANSACTION_SIZE_Pos) |
                   (7UL << SDIO_FIFOTH_RX_WMARK_Pos) |
                   (8UL << SDIO_FIFOTH_TX_WMARK_Pos);
  }
  else {
    /* Sub-32-byte special transfers use single-word threshold.*/
    sdio->FIFOTH = (0UL << SDIO_FIFOTH_MULTI_TRANSACTION_SIZE_Pos) |
                   (0UL << SDIO_FIFOTH_RX_WMARK_Pos) |
                   (1UL << SDIO_FIFOTH_TX_WMARK_Pos);
  }

  while (offset < total_bytes) {
    uint32_t rem;
    uint32_t take;
    uint32_t bs1;
    uint32_t bs2;
    bool is_last;

    rem     = total_bytes - offset;
    take    = (rem > UM32_IDMA_DESC_MAX_BYTES) ? UM32_IDMA_DESC_MAX_BYTES : rem;
    bs1     = (take > UM32_IDMA_BUF_MAX_BYTES) ? UM32_IDMA_BUF_MAX_BYTES : take;
    bs2     = take - bs1;
    is_last = (take == rem);

    descp[idx].des1 = (bs2 << 13U) | bs1;
    descp[idx].des2 = (uint32_t)(buf_addr + offset);
    descp[idx].des3 = (bs2 > 0U) ? (uint32_t)(buf_addr + offset + bs1) : 0U;
    descp[idx].des0 = UM32_IDMA_DES0_OWN |
                      ((idx == 0U) ? UM32_IDMA_DES0_FS : 0U) |
                      (is_last ? UM32_IDMA_DES0_LD : UM32_IDMA_DES0_DIC);
    offset += take;
    idx++;
  }

  __DSB();

  sdio->DBADDR = (uint32_t)(uintptr_t)descp;
  sdio->CTRL  |= SDIO_CTRL_INT_EN | SDIO_CTRL_USE_INTERNAL_DMAC;
  sdio->BMOD   = SDIO_BMOD_DE | SDIO_BMOD_FB;
  sdio->PLDMND = 1U;
}

/**
 * @brief   Stops IDMA/FIFO data path and optionally issues @p CMD12 abort.
 *
 * @param[in] sdio        pointer to @p SDIO registers
 * @param[in] stop_cmd    @p CMD12 index (`12U`) when @p send_stop is @p true
 * @param[in] send_stop   send @p CMD12 stop/abort command if @p true
 * @param[out] errsp      error flags accumulator
 */
static inline void um32_sdio_abort_transfer(SDIO_TypeDef *sdio,
                                            uint32_t stop_cmd,
                                            bool send_stop,
                                            volatile sdcflags_t *errsp) {

  sdio->INTMASK = 0U;
  sdio->IDINTEN = 0U;
  sdio->BMOD   &= ~SDIO_BMOD_DE;
  sdio->CTRL   &= ~SDIO_CTRL_USE_INTERNAL_DMAC;
  (void)um32_sdio_reset_subsystems(sdio,
                                   SDIO_CTRL_FIFO_RST | SDIO_CTRL_DMA_RST);

  if (send_stop) {
    (void)um32_sdio_exec_cmd(sdio,
                             (stop_cmd & SDIO_CMD_CMD_INDEX) |
                             SDIO_CMD_REP_EXPECT |
                             SDIO_CMD_CHECK_REP_CRC |
                             SDIO_CMD_STOP_ABORT_CMD,
                             0U,
                             true,
                             errsp);
    (void)sdio->RESP0;
  }

  sdio->RINTSTS = UM32_SDIO_RINT_ALL;
  sdio->IDSTS   = UM32_SDIO_IDSTS_ALL;
}

/**
 * @brief   Initializes the @p SDIO host controller to an idle powered state.
 *
 * @param[in] sdio        pointer to @p SDIO registers
 */
static inline void um32_sdio_hw_init(SDIO_TypeDef *sdio) {

  (void)um32_sdio_reset_subsystems(sdio,
                                   SDIO_CTRL_HOST_RST |
                                   SDIO_CTRL_FIFO_RST |
                                   SDIO_CTRL_DMA_RST);
  (void)um32_sdio_reset_idma(sdio);

  sdio->POWEN   = SDIO_POWEN_POWER_ENABLE;
  sdio->INTMASK = 0U;
  sdio->IDINTEN = 0U;
  sdio->RINTSTS = UM32_SDIO_RINT_ALL;
  sdio->IDSTS   = UM32_SDIO_IDSTS_ALL;
  sdio->TIMEOUT = UM32_SDIO_DEFAULT_TIMEOUT;
  sdio->WIDTH   = 0U;
  sdio->CLKENA  = 0U;
  (void)um32_sdio_update_clock_regs(sdio);
}

/**
 * @brief   Disables interrupts, clocks and card power on the @p SDIO host.
 *
 * @param[in] sdio        pointer to @p SDIO registers
 */
static inline void um32_sdio_hw_deinit(SDIO_TypeDef *sdio) {

  sdio->INTMASK = 0U;
  sdio->IDINTEN = 0U;
  sdio->BMOD    = 0U;
  sdio->CTRL    = 0U;
  sdio->CLKENA  = 0U;
  (void)um32_sdio_update_clock_regs(sdio);
  sdio->POWEN   = 0U;
  sdio->RINTSTS = UM32_SDIO_RINT_ALL;
  sdio->IDSTS   = UM32_SDIO_IDSTS_ALL;
}

#endif /* UM32_SDIO_H */

/** @} */
