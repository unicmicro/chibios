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
 * @file    common/LLD/um32_i2c.h
 * @brief   UM324xF DesignWare I2C master helpers shared by HAL and XHAL.
 * @details Handles UM324xF silicon specifics across both HAL models:
 *          - 4-entry TX command and RX data FIFOs;
 *          - @p EN resets to @p 0x00000004 (@p TX_CMD_BLOCK set), which must
 *            be cleared before master transfers can start;
 *          - @p SMBUSINTMASK resets to @p 0x000001FF (all 9 SMBus sources
 *            unmasked, cleared via write-1-to-clear @p CLRSMBUSISR) and
 *            @p INTMASK bit 14 resets to @p 1;
 *          - @p CLRTXABRT must be read explicitly after @p TX_ABRT to release
 *            the TX FIFO from its flush state (@p CLR alone is insufficient);
 *          - DesignWare @p IC_TX_ABRT_SOURCE resides at offset @p 0x80
 *            (@p RESERVED2 in the vendor header).
 *
 * @addtogroup I2C
 * @{
 */

#ifndef UM32_I2C_H
#define UM32_I2C_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Depth of the UM324xF I2C TX command and RX data FIFOs.
 */
#define UM32_I2C_FIFO_DEPTH                 4U

/**
 * @brief   Bounded poll iterations for @p ENSR.IC_EN state transitions.
 */
#define UM32_I2C_ENABLE_POLLS               512U

/**
 * @brief   Bounded poll iterations for @p EN.ABORT self-clear.
 */
#define UM32_I2C_ABORT_POLLS                8192U

/**
 * @name    I2C timing limits and protocol constants
 * @{
 */
#define UM32_I2C_SS_MAX_BAUDRATE            100000U
#define UM32_I2C_FS_MAX_BAUDRATE            400000U
#define UM32_I2C_MAX_BAUDRATE               1000000U

#define UM32_I2C_SCL_COUNT_MAX              0xFFFFU
#define UM32_I2C_SS_HCNT_MAX                65525U
#define UM32_I2C_SPKLEN_MAX                 0xFFU
#define UM32_I2C_SDAHOLD_MAX                0xFFFFU

#define UM32_I2C_SPIKE_NS                   50U
#define UM32_I2C_SS_FS_SDA_HOLD_NS          300U
#define UM32_I2C_FSP_SDA_HOLD_NS            120U

#define UM32_I2C_SS_MIN_LOW_NS              (4700U + 300U)
#define UM32_I2C_SS_MIN_HIGH_NS             4000U
#define UM32_I2C_FS_MIN_LOW_NS              (1300U + 300U)
#define UM32_I2C_FS_MIN_HIGH_NS             600U
#define UM32_I2C_FSP_MIN_LOW_NS             (500U + 120U)
#define UM32_I2C_FSP_MIN_HIGH_NS            260U
/** @} */

/**
 * @name    I2C status, interrupt and abort masks
 * @{
 */
#define UM32_I2C_SMBUS_ALL_MASK             0x000001FFUL
#define UM32_I2C_TX_ABRT_SOURCE_OFFSET      0x80U
#define UM32_I2C_ABRT_NOACK_MASK            0x0000001FUL
#define UM32_I2C_ABRT_ARB_LOST              0x00001000UL
#define UM32_I2C_ABRT_USER_ABRT             0x00010000UL

#define UM32_I2C_OVERRUN_RAW                (I2C_RAWISR_RX_OVER |           \
                                             I2C_RAWISR_RX_UNDER |          \
                                             I2C_RAWISR_TX_OVER)

#define UM32_I2C_ERROR_RAW                  (I2C_RAWISR_TX_ABRT |           \
                                             UM32_I2C_OVERRUN_RAW)

#define UM32_I2C_ERROR_INTMASK              (I2C_INTMASK_TX_ABRT |          \
                                             I2C_INTMASK_TX_OVER |          \
                                             I2C_INTMASK_RX_OVER |          \
                                             I2C_INTMASK_RX_UNDER)

#define UM32_I2C_TRANSFER_INTMASK           (I2C_INTMASK_STOP_DET |         \
                                             I2C_INTMASK_TX_EMPTY |         \
                                             UM32_I2C_ERROR_INTMASK)
/** @} */

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Snapshot of enable-gated I2C configuration registers.
 */
typedef struct {
  uint32_t                  cr;
  uint32_t                  ss_hcnt;
  uint32_t                  ss_lcnt;
  uint32_t                  fs_hcnt;
  uint32_t                  fs_lcnt;
  uint32_t                  spklen;
  uint32_t                  sdahold;
} um32_i2c_regs_t;

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Converts nanoseconds into ceiling @p PCLK1 clock cycles.
 */
static inline uint32_t um32_i2c_cycles_from_ns(uint32_t pclk1, uint32_t ns) {
  uint32_t mhz;

  mhz = (pclk1 + 999999U) / 1000000U;

  return ((mhz * ns) + 999U) / 1000U;
}

/**
 * @brief   Reads the DesignWare @p IC_TX_ABRT_SOURCE register at offset 0x80.
 */
static inline uint32_t um32_i2c_read_abrt_source(const I2C_TypeDef *i2c) {
  const volatile uint32_t *regp;

  regp = (const volatile uint32_t *)((uintptr_t)i2c +
                                     UM32_I2C_TX_ABRT_SOURCE_OFFSET);

  return *regp;
}

/**
 * @brief   Clears all latched I2C and SMBus interrupt flags and un-flushes TX.
 * @note    @p CLRTXABRT is read explicitly before @p CLR so the TX FIFO is
 *          released from any @p TX_ABRT flush state. @p CLRSMBUSISR is
 *          write-1-to-clear and must never be read.
 */
static inline void um32_i2c_clear_all_flags(I2C_TypeDef *i2c) {

  (void)i2c->CLRTXABRT;
  (void)i2c->CLR;
  i2c->CLRSMBUSISR = UM32_I2C_SMBUS_ALL_MASK;
}

/**
 * @brief   Decodes ChibiOS @p i2cflags_t errors from @p RAWISR and abort bits.
 * @note    Must be invoked before @p um32_i2c_clear_all_flags() because
 *          reading @p CLRTXABRT clears @p IC_TX_ABRT_SOURCE.
 */
static inline i2cflags_t um32_i2c_decode_errors(const I2C_TypeDef *i2c,
                                                uint32_t raw) {
  i2cflags_t errs = I2C_NO_ERROR;
  uint32_t abrt;

  if ((raw & I2C_RAWISR_TX_ABRT) != 0U) {
    abrt = um32_i2c_read_abrt_source(i2c);
    if ((abrt & UM32_I2C_ABRT_ARB_LOST) != 0U) {
      errs |= I2C_ARBITRATION_LOST;
    }
    if ((abrt & UM32_I2C_ABRT_NOACK_MASK) != 0U) {
      errs |= I2C_ACK_FAILURE;
    }
    if ((errs == I2C_NO_ERROR) && ((abrt & UM32_I2C_ABRT_USER_ABRT) == 0U)) {
      errs |= I2C_BUS_ERROR;
    }
  }

  if ((raw & UM32_I2C_OVERRUN_RAW) != 0U) {
    errs |= I2C_OVERRUN;
  }

  return errs;
}

/**
 * @brief   Polls @p ENSR.IC_EN until it matches @p expected (bounded).
 */
static inline bool um32_i2c_wait_enable_state(const I2C_TypeDef *i2c,
                                              uint32_t expected) {
  uint32_t i;

  for (i = 0U; i < UM32_I2C_ENABLE_POLLS; i++) {
    if ((i2c->ENSR & I2C_ENSR_IC_EN) == expected) {
      return true;
    }
  }

  return false;
}

/**
 * @brief   Aborts an open master transfer and disables the I2C controller.
 */
static inline bool um32_i2c_abort_and_disable_hw(I2C_TypeDef *i2c) {
  uint32_t i;

  i2c->INTMASK = 0U;
  i2c->EN = 0U;
  if (um32_i2c_wait_enable_state(i2c, 0U)) {
    um32_i2c_clear_all_flags(i2c);
    return true;
  }

  i2c->EN = I2C_EN_ENABLE | I2C_EN_ABORT;
  for (i = 0U; i < UM32_I2C_ABORT_POLLS; i++) {
    if ((i2c->EN & I2C_EN_ABORT) == 0U) {
      break;
    }
  }

  um32_i2c_clear_all_flags(i2c);
  i2c->EN = 0U;

  return um32_i2c_wait_enable_state(i2c, 0U);
}

/**
 * @brief   Snapshots the current enable-gated configuration registers.
 */
static inline void um32_i2c_read_regs(const I2C_TypeDef *i2c,
                                      um32_i2c_regs_t *regs) {

  regs->cr      = i2c->CR;
  regs->ss_hcnt = i2c->SSSCLHCNT;
  regs->ss_lcnt = i2c->SSSCLLCNT;
  regs->fs_hcnt = i2c->FSSCLHCNT;
  regs->fs_lcnt = i2c->FSSCLLCNT;
  regs->spklen  = i2c->FSSPKLEN;
  regs->sdahold = i2c->SDAHOLD;
}

/**
 * @brief   Programs enable-gated configuration registers and masks all IRQs.
 * @pre     The controller must be confirmed disabled (@p ENSR.IC_EN == 0).
 */
static inline void um32_i2c_write_regs(I2C_TypeDef *i2c,
                                       const um32_i2c_regs_t *regs) {

  i2c->SMBUSINTMASK = 0U;
  i2c->CLRSMBUSISR  = UM32_I2C_SMBUS_ALL_MASK;
  i2c->INTMASK      = 0U;
  i2c->DMACR        = 0U;
  i2c->FSSPKLEN     = regs->spklen;
  i2c->SDAHOLD      = regs->sdahold;
  i2c->SSSCLHCNT    = regs->ss_hcnt;
  i2c->SSSCLLCNT    = regs->ss_lcnt;
  i2c->FSSCLHCNT    = regs->fs_hcnt;
  i2c->FSSCLLCNT    = regs->fs_lcnt;
  i2c->CR           = regs->cr;
  i2c->RXTL         = 0U;
  i2c->TXTL         = 0U;
}

/**
 * @brief   Derives and validates UM324xF I2C timing and control registers.
 */
static inline bool um32_i2c_derive_regs(uint32_t pclk1,
                                        uint32_t baudrate,
                                        bool addr10,
                                        um32_i2c_regs_t *regs) {
  uint32_t spklen, sdahold, min_low_ns, min_high_ns;
  uint32_t total, lcnt, hcnt, min_lcnt, min_hcnt;
  uint32_t cr;

  if ((baudrate == 0U) || (baudrate > UM32_I2C_MAX_BAUDRATE) ||
      (pclk1 < 1000000U)) {
    return false;
  }

  spklen = um32_i2c_cycles_from_ns(pclk1, UM32_I2C_SPIKE_NS);
  if (spklen == 0U) {
    spklen = 1U;
  }
  if (spklen > UM32_I2C_SPKLEN_MAX) {
    spklen = UM32_I2C_SPKLEN_MAX;
  }

  if (baudrate <= UM32_I2C_SS_MAX_BAUDRATE) {
    min_low_ns  = UM32_I2C_SS_MIN_LOW_NS;
    min_high_ns = UM32_I2C_SS_MIN_HIGH_NS;
    sdahold     = um32_i2c_cycles_from_ns(pclk1, UM32_I2C_SS_FS_SDA_HOLD_NS);
  }
  else if (baudrate <= UM32_I2C_FS_MAX_BAUDRATE) {
    min_low_ns  = UM32_I2C_FS_MIN_LOW_NS;
    min_high_ns = UM32_I2C_FS_MIN_HIGH_NS;
    sdahold     = um32_i2c_cycles_from_ns(pclk1, UM32_I2C_SS_FS_SDA_HOLD_NS);
  }
  else {
    min_low_ns  = UM32_I2C_FSP_MIN_LOW_NS;
    min_high_ns = UM32_I2C_FSP_MIN_HIGH_NS;
    sdahold     = um32_i2c_cycles_from_ns(pclk1, UM32_I2C_FSP_SDA_HOLD_NS);
  }

  if (sdahold == 0U) {
    sdahold = 1U;
  }
  if (sdahold > UM32_I2C_SDAHOLD_MAX) {
    return false;
  }

  min_lcnt = spklen + 8U;
  min_hcnt = spklen + 6U;
  total    = (pclk1 + baudrate - 1U) / baudrate;

  lcnt = um32_i2c_cycles_from_ns(pclk1, min_low_ns);
  if (lcnt < min_lcnt) {
    lcnt = min_lcnt;
  }
  if (total <= lcnt) {
    return false;
  }

  hcnt = total - lcnt;
  if ((hcnt < um32_i2c_cycles_from_ns(pclk1, min_high_ns)) ||
      (hcnt < min_hcnt)) {
    return false;
  }

  if ((lcnt > UM32_I2C_SCL_COUNT_MAX) || (hcnt > UM32_I2C_SCL_COUNT_MAX)) {
    return false;
  }

  if ((lcnt <= 2U) || (sdahold > (lcnt - 2U))) {
    return false;
  }

  cr = I2C_CR_MASTER_MODE | I2C_CR_SLAVE_DISABLE |
       I2C_CR_RESTART_EN | I2C_CR_TX_EMPTY_CTRL;
  if (addr10) {
    cr |= I2C_CR_10ADDR_MASTER;
  }

  if (baudrate <= UM32_I2C_SS_MAX_BAUDRATE) {
    if (hcnt > UM32_I2C_SS_HCNT_MAX) {
      return false;
    }
    cr |= I2C_CR_SPEED_0;
    regs->ss_hcnt = hcnt;
    regs->ss_lcnt = lcnt;
    regs->fs_hcnt = 0x0006U;
    regs->fs_lcnt = 0x000DU;
  }
  else {
    cr |= I2C_CR_SPEED_1;
    regs->ss_hcnt = 0x0028U;
    regs->ss_lcnt = 0x002FU;
    regs->fs_hcnt = hcnt;
    regs->fs_lcnt = lcnt;
  }

  regs->cr      = cr;
  regs->spklen  = spklen;
  regs->sdahold = sdahold;

  return true;
}

/**
 * @brief   Pushes up to 4 TX data bytes into @p DATACMD.
 */
static inline void um32_i2c_push_tx_batch(I2C_TypeDef *i2c,
                                          const uint8_t **txptrp,
                                          size_t *txbytesp,
                                          size_t rxreq,
                                          bool *stop_expectedp) {
  uint32_t cmd;
  unsigned i;

  for (i = 0U; i < UM32_I2C_FIFO_DEPTH; i++) {
    if ((*txbytesp == 0U) || ((i2c->SR & I2C_SR_TFNF) == 0U)) {
      break;
    }

    cmd = (uint32_t)(**txptrp);
    if ((*txbytesp == 1U) && (rxreq == 0U)) {
      cmd |= I2C_DATACMD_STOP;
      *stop_expectedp = true;
    }
    i2c->DATACMD = cmd;

    (*txptrp)++;
    (*txbytesp)--;
  }
}

/**
 * @brief   Queues a batch of up to 4 RX read commands and retargets @p RXTL.
 */
static inline void um32_i2c_push_rx_requests(I2C_TypeDef *i2c,
                                             size_t *rxreqp,
                                             bool *send_restartp,
                                             bool *stop_expectedp) {
  uint32_t batch, cmd;

  batch = (*rxreqp < UM32_I2C_FIFO_DEPTH) ?
          (uint32_t)(*rxreqp) : UM32_I2C_FIFO_DEPTH;
  cmd   = I2C_DATACMD_CMD;

  if (*send_restartp) {
    cmd |= I2C_DATACMD_RESTART;
    *send_restartp = false;
  }

  i2c->RXTL = (batch > 1U) ? (batch - 1U) : 0U;

  while (batch > 0U) {
    if (*rxreqp == 1U) {
      cmd |= I2C_DATACMD_STOP;
      *stop_expectedp = true;
    }
    i2c->DATACMD = cmd;

    batch--;
    (*rxreqp)--;
    cmd = I2C_DATACMD_CMD;
  }

  i2c->INTMASK = (i2c->INTMASK & ~I2C_INTMASK_TX_EMPTY) | I2C_INTMASK_RX_FULL;
}

/**
 * @brief   Drains up to 4 received bytes from @p DATACMD into @p rxptr.
 */
static inline void um32_i2c_drain_rx_fifo(I2C_TypeDef *i2c,
                                          uint8_t **rxptrp,
                                          size_t *rxremp) {
  uint8_t b;
  unsigned i;

  for (i = 0U; i < UM32_I2C_FIFO_DEPTH; i++) {
    if ((i2c->SR & I2C_SR_RFNE) == 0U) {
      break;
    }

    b = (uint8_t)i2c->DATACMD;
    if ((*rxremp > 0U) && (*rxptrp != NULL)) {
      **rxptrp = b;
      (*rxptrp)++;
      (*rxremp)--;
    }
  }
}

/**
 * @brief   Evaluates live hardware evidence that own closing STOP completed.
 */
static inline bool um32_i2c_own_stop_completed(const I2C_TypeDef *i2c,
                                               bool stop_expected) {

  return stop_expected &&
         (i2c->TXFLR == 0U) &&
         ((i2c->RAWISR & I2C_RAWISR_TX_EMPTY) != 0U);
}

#endif /* UM32_I2C_H */

/** @} */
