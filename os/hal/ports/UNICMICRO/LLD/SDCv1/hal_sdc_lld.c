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
 * @file    SDCv1/hal_sdc_lld.c
 * @brief   UM324xF SDC subsystem low level driver source.
 *
 * @addtogroup SDC
 * @{
 */

#include <string.h>

#include "hal.h"

#if (HAL_USE_SDC == TRUE) || defined(__DOXYGEN__)

#include "um32_sdio.h"

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   SDCD1 driver identifier.
 */
#if UM32_SDC_USE_SDIO1 || defined(__DOXYGEN__)
SDCDriver SDCD1;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Default SDC configuration.
 */
static const SDCConfig sdc_default_cfg = {
  SDC_MODE_4BIT,
  0U
};

#if UM32_SDC_USE_SDIO1 || defined(__DOXYGEN__)
/**
 * @brief   Internal 512-byte SRAM1 block buffer and 16-entry IDMA ring.
 */
static uint8_t sdc1_block_buf[MMCSD_BLOCK_SIZE] __attribute__((aligned(8)));
static um32_idma_desc_t sdc1_idma_desc[UM32_IDMA_DESC_COUNT]
  __attribute__((aligned(8)));
#endif

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Waits for the SDIO data state machine and card DAT0 busy release.
 */
static bool sdc_wait_card_not_busy(SDCDriver *sdcp, uint32_t timeout_ms) {
  SDIO_TypeDef *sdio;
  systime_t start;
  sysinterval_t limit;

  sdio  = sdcp->sdio;
  start = osalOsGetSystemTimeX();
  limit = OSAL_MS2I(timeout_ms);

  while ((sdio->STATUS & (SDIO_STATUS_DATA_BUSY |
                          SDIO_STATUS_DATA_STATE_MACHINE_BUSY)) != 0U) {
    if ((sysinterval_t)(osalOsGetSystemTimeX() - start) < limit) {
      uint32_t spins;

      spins = 200U;
      while ((spins > 0U) &&
             ((sdio->STATUS & (SDIO_STATUS_DATA_BUSY |
                               SDIO_STATUS_DATA_STATE_MACHINE_BUSY)) != 0U)) {
        spins--;
      }
      if ((sdio->STATUS & (SDIO_STATUS_DATA_BUSY |
                           SDIO_STATUS_DATA_STATE_MACHINE_BUSY)) == 0U) {
        return HAL_SUCCESS;
      }
      osalThreadSleep(1);
    }
    else {
      sdcp->errors |= SDC_DATA_TIMEOUT;
      return HAL_FAILED;
    }
  }

  return HAL_SUCCESS;
}

/**
 * @brief   Waits for both wire transfer and IDMA completion via IRQ wakeup.
 */
static bool sdc_wait_transfer(SDCDriver *sdcp,
                              uint32_t rint_done_mask,
                              uint32_t idma_done_mask,
                              uint32_t timeout_ms) {
  SDIO_TypeDef *sdio;
  systime_t start;
  sysinterval_t limit;

  sdio  = sdcp->sdio;
  start = osalOsGetSystemTimeX();
  limit = OSAL_MS2I(timeout_ms);

  while (true) {
    uint32_t rint;
    uint32_t idsts;
    sysinterval_t elapsed;
    sysinterval_t rem;

    rint  = sdio->RINTSTS;
    idsts = sdio->IDSTS;

    if (((rint & UM32_SDIO_RINT_DATA_ERRORS) != 0U) ||
        ((idsts & UM32_SDIO_IDSTS_ERRORS) != 0U)) {
      sdcp->errors |= um32_sdio_map_errors(rint, idsts);
      return HAL_FAILED;
    }

    if (((rint & rint_done_mask) == rint_done_mask) &&
        ((idsts & idma_done_mask) == idma_done_mask)) {
      sdio->INTMASK = 0U;
      sdio->IDINTEN = 0U;
      sdio->RINTSTS = rint_done_mask;
      sdio->IDSTS   = UM32_SDIO_IDSTS_ALL;
      return HAL_SUCCESS;
    }

    elapsed = (sysinterval_t)(osalOsGetSystemTimeX() - start);
    if (elapsed >= limit) {
      sdio->INTMASK = 0U;
      sdio->IDINTEN = 0U;
      sdcp->errors |= SDC_DATA_TIMEOUT;
      return HAL_FAILED;
    }

    rem = limit - elapsed;

    osalSysLock();
    rint  = sdio->RINTSTS;
    idsts = sdio->IDSTS;
    if (((rint & UM32_SDIO_RINT_DATA_ERRORS) == 0U) &&
        ((idsts & UM32_SDIO_IDSTS_ERRORS) == 0U) &&
        !(((rint & rint_done_mask) == rint_done_mask) &&
          ((idsts & idma_done_mask) == idma_done_mask))) {
      if ((idsts & idma_done_mask) != idma_done_mask) {
        sdio->INTMASK = UM32_SDIO_RINT_DATA_ERRORS;
        sdio->IDINTEN = idma_done_mask |
                        SDIO_IDINTEN_FBE |
                        SDIO_IDINTEN_CES |
                        SDIO_IDINTEN_DU |
                        SDIO_IDINTEN_NIS |
                        SDIO_IDINTEN_AI;
      }
      else {
        sdio->IDINTEN = 0U;
        sdio->INTMASK = rint_done_mask | UM32_SDIO_RINT_DATA_ERRORS;
      }
      (void)osalThreadSuspendTimeoutS(&sdcp->thread, rem);
    }
    osalSysUnlock();
  }
}

/**
 * @brief   Reads one contiguous SRAM1 IDMA chunk of up to 256 blocks.
 */
static bool sdc_read_chunk(SDCDriver *sdcp,
                           uint32_t startblk,
                           uint8_t *buf,
                           uint32_t blocks) {
  uint32_t total_bytes;
  uint32_t addr;
  bool multi;
  uint32_t cmd_idx;
  uint32_t cmd_flags;
  uint32_t done_mask;

  total_bytes = blocks * MMCSD_BLOCK_SIZE;
  addr        = ((sdcp->cardmode & SDC_MODE_HIGH_CAPACITY) != 0U) ?
                startblk : (startblk * MMCSD_BLOCK_SIZE);
  multi       = (blocks > 1U);
  cmd_idx     = multi ? (uint32_t)MMCSD_CMD_READ_MULTIPLE_BLOCK
                      : (uint32_t)MMCSD_CMD_READ_SINGLE_BLOCK;
  cmd_flags   = cmd_idx |
                SDIO_CMD_REP_EXPECT |
                SDIO_CMD_CHECK_REP_CRC |
                SDIO_CMD_DATA_TRANSFER_EXPECTED |
                SDIO_CMD_WAIT_PRV_DATA_FINISH;
  done_mask   = SDIO_RINTSTS_DATA_FINISH;

  if (_sdc_wait_for_transfer_state(sdcp) != HAL_SUCCESS) {
    return HAL_FAILED;
  }
  if (sdc_wait_card_not_busy(sdcp, (uint32_t)UM32_SDC_READ_TIMEOUT_MS) !=
      HAL_SUCCESS) {
    return HAL_FAILED;
  }

  if (multi) {
    cmd_flags |= SDIO_CMD_SEND_AUTO_STOP;
    done_mask |= UM32_SDIO_RINT_ACD;
  }

  um32_sdio_setup_idma(sdcp->sdio,
                       sdc1_idma_desc,
                       (uintptr_t)buf,
                       MMCSD_BLOCK_SIZE,
                       total_bytes);

  if (um32_sdio_exec_cmd(sdcp->sdio,
                         cmd_flags,
                         addr,
                         true,
                         &sdcp->errors) != HAL_SUCCESS) {
    um32_sdio_abort_transfer(sdcp->sdio,
                             MMCSD_CMD_STOP_TRANSMISSION,
                             false,
                             &sdcp->errors);
    return HAL_FAILED;
  }
  if (MMCSD_R1_ERROR(sdcp->sdio->RESP0)) {
    um32_sdio_abort_transfer(sdcp->sdio,
                             MMCSD_CMD_STOP_TRANSMISSION,
                             multi,
                             &sdcp->errors);
    return HAL_FAILED;
  }

  if (sdc_wait_transfer(sdcp,
                        done_mask,
                        SDIO_IDSTS_RI,
                        (uint32_t)UM32_SDC_READ_TIMEOUT_MS) != HAL_SUCCESS) {
    um32_sdio_abort_transfer(sdcp->sdio,
                             MMCSD_CMD_STOP_TRANSMISSION,
                             multi,
                             &sdcp->errors);
    return HAL_FAILED;
  }

  __DSB();

  /* Reading the final block with CMD18 can latch sticky OUT_OF_RANGE.*/
  if (multi && (sdcp->capacity > 0U) &&
      ((startblk + blocks) >= sdcp->capacity)) {
    uint32_t dummy_resp;

    (void)sdc_lld_send_cmd_short_crc(sdcp,
                                     MMCSD_CMD_SEND_STATUS,
                                     sdcp->rca,
                                     &dummy_resp);
  }

  return HAL_SUCCESS;
}

/**
 * @brief   Writes one contiguous SRAM1 IDMA chunk of up to 256 blocks.
 */
static bool sdc_write_chunk(SDCDriver *sdcp,
                            uint32_t startblk,
                            const uint8_t *buf,
                            uint32_t blocks) {
  uint32_t total_bytes;
  uint32_t addr;
  bool multi;
  uint32_t cmd_idx;
  uint32_t cmd_flags;
  uint32_t done_mask;

  total_bytes = blocks * MMCSD_BLOCK_SIZE;
  addr        = ((sdcp->cardmode & SDC_MODE_HIGH_CAPACITY) != 0U) ?
                startblk : (startblk * MMCSD_BLOCK_SIZE);
  multi       = (blocks > 1U);
  cmd_idx     = multi ? (uint32_t)MMCSD_CMD_WRITE_MULTIPLE_BLOCK
                      : (uint32_t)MMCSD_CMD_WRITE_BLOCK;
  cmd_flags   = cmd_idx |
                SDIO_CMD_REP_EXPECT |
                SDIO_CMD_CHECK_REP_CRC |
                SDIO_CMD_DATA_TRANSFER_EXPECTED |
                SDIO_CMD_READ_WRITE |
                SDIO_CMD_WAIT_PRV_DATA_FINISH;
  done_mask   = SDIO_RINTSTS_DATA_FINISH;

  if (_sdc_wait_for_transfer_state(sdcp) != HAL_SUCCESS) {
    return HAL_FAILED;
  }
  if (sdc_wait_card_not_busy(sdcp, (uint32_t)UM32_SDC_WRITE_TIMEOUT_MS) !=
      HAL_SUCCESS) {
    return HAL_FAILED;
  }

  if (multi) {
    cmd_flags |= SDIO_CMD_SEND_AUTO_STOP;
    done_mask |= UM32_SDIO_RINT_ACD;
  }

  um32_sdio_setup_idma(sdcp->sdio,
                       sdc1_idma_desc,
                       (uintptr_t)buf,
                       MMCSD_BLOCK_SIZE,
                       total_bytes);

  if (um32_sdio_exec_cmd(sdcp->sdio,
                         cmd_flags,
                         addr,
                         true,
                         &sdcp->errors) != HAL_SUCCESS) {
    um32_sdio_abort_transfer(sdcp->sdio,
                             MMCSD_CMD_STOP_TRANSMISSION,
                             false,
                             &sdcp->errors);
    return HAL_FAILED;
  }
  if (MMCSD_R1_ERROR(sdcp->sdio->RESP0)) {
    um32_sdio_abort_transfer(sdcp->sdio,
                             MMCSD_CMD_STOP_TRANSMISSION,
                             multi,
                             &sdcp->errors);
    return HAL_FAILED;
  }

  if (sdc_wait_transfer(sdcp,
                        done_mask,
                        SDIO_IDSTS_TI,
                        (uint32_t)UM32_SDC_WRITE_TIMEOUT_MS) != HAL_SUCCESS) {
    um32_sdio_abort_transfer(sdcp->sdio,
                             MMCSD_CMD_STOP_TRANSMISSION,
                             multi,
                             &sdcp->errors);
    return HAL_FAILED;
  }

  return HAL_SUCCESS;
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if UM32_SDC_USE_SDIO1 || defined(__DOXYGEN__)
/**
 * @brief   SDIO host and IDMA interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_SDIO_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  osalSysLockFromISR();
  SDIO->INTMASK = 0U;
  SDIO->IDINTEN = 0U;
  osalThreadResumeI(&SDCD1.thread, MSG_OK);
  osalSysUnlockFromISR();

  OSAL_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level SDC driver initialization.
 *
 * @notapi
 */
void sdc_lld_init(void) {

#if UM32_SDC_USE_SDIO1
  sdcObjectInit(&SDCD1);
  SDCD1.thread  = NULL;
  SDCD1.sdio    = SDIO;
  SDCD1.clkfreq = UM32_SDIOCLK;
  SDCD1.buf     = sdc1_block_buf;
#endif
}

/**
 * @brief   Configures and activates the SDC peripheral.
 *
 * @param[in] sdcp      pointer to the @p SDCDriver object
 *
 * @notapi
 */
void sdc_lld_start(SDCDriver *sdcp) {

  if (sdcp->config == NULL) {
    sdcp->config = &sdc_default_cfg;
  }

  if (sdcp->state == BLK_STOP) {
#if UM32_SDC_USE_SDIO1
    if (&SDCD1 == sdcp) {
      rcmEnableSDIO();
      rcmResetSDIO();
      nvicEnableVector(UM32_SDIO_NUMBER, UM32_SDC_IRQ_PRIORITY);
    }
#endif
  }

  um32_sdio_hw_init(sdcp->sdio);
}

/**
 * @brief   Deactivates the SDC peripheral.
 *
 * @param[in] sdcp      pointer to the @p SDCDriver object
 *
 * @notapi
 */
void sdc_lld_stop(SDCDriver *sdcp) {

  if (sdcp->state != BLK_STOP) {
    um32_sdio_hw_deinit(sdcp->sdio);
#if UM32_SDC_USE_SDIO1
    if (&SDCD1 == sdcp) {
      nvicDisableVector(UM32_SDIO_NUMBER);
      rcmResetSDIO();
      rcmDisableSDIO();
    }
#endif
  }
}

/**
 * @brief   Starts the SDIO clock in card identification mode (<= 400 kHz).
 *
 * @param[in] sdcp      pointer to the @p SDCDriver object
 *
 * @notapi
 */
void sdc_lld_start_clk(SDCDriver *sdcp) {
  uint32_t init_div;

  init_div = (sdcp->clkfreq + (2U * 400000U) - 1U) / (2U * 400000U);
  sdcp->sdio->POWEN = SDIO_POWEN_POWER_ENABLE;
  sdcp->sdio->WIDTH = 0U;
  um32_sdio_apply_clkdiv(sdcp->sdio, init_div, false);
  osalThreadSleepMilliseconds(UM32_SDC_CLOCK_DELAY_MS);
}

/**
 * @brief   Sets the SDIO clock to data transfer mode (24 MHz divided by user
 *          slowdown).
 *
 * @param[in] sdcp      pointer to the @p SDCDriver object
 * @param[in] clk       requested clock speed class
 *
 * @notapi
 */
void sdc_lld_set_data_clk(SDCDriver *sdcp, sdcbusclk_t clk) {
  uint32_t div;

  (void)clk;

  div = 1U + ((sdcp->config != NULL) ? sdcp->config->slowdown : 0U);
  um32_sdio_apply_clkdiv(sdcp->sdio, div, (UM32_SDC_PWRSAV == TRUE));
}

/**
 * @brief   Stops the SDIO card clock.
 *
 * @param[in] sdcp      pointer to the @p SDCDriver object
 *
 * @notapi
 */
void sdc_lld_stop_clk(SDCDriver *sdcp) {

  sdcp->sdio->CLKENA = 0U;
  (void)um32_sdio_update_clock_regs(sdcp->sdio);
}

/**
 * @brief   Switches the host data bus width (1, 4, or 8 bits).
 *
 * @param[in] sdcp      pointer to the @p SDCDriver object
 * @param[in] mode      bus width mode
 *
 * @notapi
 */
void sdc_lld_set_bus_mode(SDCDriver *sdcp, sdcbusmode_t mode) {

  um32_sdio_set_bus_width(sdcp->sdio, mode);
}

/**
 * @brief   Sends an SDIO command with no response expected.
 *
 * @param[in] sdcp      pointer to the @p SDCDriver object
 * @param[in] cmd       card command index
 * @param[in] arg       command argument
 *
 * @notapi
 */
void sdc_lld_send_cmd_none(SDCDriver *sdcp, uint8_t cmd, uint32_t arg) {
  uint32_t cmd_flags;

  cmd_flags = (uint32_t)cmd & SDIO_CMD_CMD_INDEX;
  if (cmd == MMCSD_CMD_GO_IDLE_STATE) {
    cmd_flags |= SDIO_CMD_SEND_INI_SEQ;
  }
  else {
    cmd_flags |= SDIO_CMD_WAIT_PRV_DATA_FINISH;
  }

  (void)um32_sdio_exec_cmd(sdcp->sdio, cmd_flags, arg, false, &sdcp->errors);
}

/**
 * @brief   Sends an SDIO command with a 48-bit short response (no CRC check).
 *
 * @param[in] sdcp      pointer to the @p SDCDriver object
 * @param[in] cmd       card command index
 * @param[in] arg       command argument
 * @param[out] resp     one-word response buffer
 * @return              The operation status.
 * @retval HAL_SUCCESS  operation succeeded.
 * @retval HAL_FAILED   operation failed.
 *
 * @notapi
 */
bool sdc_lld_send_cmd_short(SDCDriver *sdcp,
                            uint8_t cmd,
                            uint32_t arg,
                            uint32_t *resp) {
  uint32_t cmd_flags;

  cmd_flags = ((uint32_t)cmd & SDIO_CMD_CMD_INDEX) |
              SDIO_CMD_REP_EXPECT |
              SDIO_CMD_WAIT_PRV_DATA_FINISH;
  if (um32_sdio_exec_cmd(sdcp->sdio,
                         cmd_flags,
                         arg,
                         false,
                         &sdcp->errors) != HAL_SUCCESS) {
    return HAL_FAILED;
  }

  *resp = sdcp->sdio->RESP0;
  return HAL_SUCCESS;
}

/**
 * @brief   Sends an SDIO command with a 48-bit short response and CRC check.
 *
 * @param[in] sdcp      pointer to the @p SDCDriver object
 * @param[in] cmd       card command index
 * @param[in] arg       command argument
 * @param[out] resp     one-word response buffer
 * @return              The operation status.
 * @retval HAL_SUCCESS  operation succeeded.
 * @retval HAL_FAILED   operation failed.
 *
 * @notapi
 */
bool sdc_lld_send_cmd_short_crc(SDCDriver *sdcp,
                                uint8_t cmd,
                                uint32_t arg,
                                uint32_t *resp) {
  uint32_t cmd_flags;

  cmd_flags = ((uint32_t)cmd & SDIO_CMD_CMD_INDEX) |
              SDIO_CMD_REP_EXPECT |
              SDIO_CMD_CHECK_REP_CRC;
  if (cmd == MMCSD_CMD_STOP_TRANSMISSION) {
    cmd_flags |= SDIO_CMD_STOP_ABORT_CMD;
  }
  else {
    cmd_flags |= SDIO_CMD_WAIT_PRV_DATA_FINISH;
  }

  if (um32_sdio_exec_cmd(sdcp->sdio,
                         cmd_flags,
                         arg,
                         true,
                         &sdcp->errors) != HAL_SUCCESS) {
    return HAL_FAILED;
  }

  *resp = sdcp->sdio->RESP0;
  return HAL_SUCCESS;
}

/**
 * @brief   Sends an SDIO command with a 136-bit long response and CRC check.
 *
 * @param[in] sdcp      pointer to the @p SDCDriver object
 * @param[in] cmd       card command index
 * @param[in] arg       command argument
 * @param[out] resp     four-word response buffer (LSB word first)
 * @return              The operation status.
 * @retval HAL_SUCCESS  operation succeeded.
 * @retval HAL_FAILED   operation failed.
 *
 * @notapi
 */
bool sdc_lld_send_cmd_long_crc(SDCDriver *sdcp,
                               uint8_t cmd,
                               uint32_t arg,
                               uint32_t *resp) {
  uint32_t cmd_flags;

  cmd_flags = ((uint32_t)cmd & SDIO_CMD_CMD_INDEX) |
              SDIO_CMD_REP_EXPECT |
              SDIO_CMD_REP_LONG |
              SDIO_CMD_CHECK_REP_CRC |
              SDIO_CMD_WAIT_PRV_DATA_FINISH;
  if (um32_sdio_exec_cmd(sdcp->sdio,
                         cmd_flags,
                         arg,
                         true,
                         &sdcp->errors) != HAL_SUCCESS) {
    return HAL_FAILED;
  }

  resp[0] = sdcp->sdio->RESP0;
  resp[1] = sdcp->sdio->RESP1;
  resp[2] = sdcp->sdio->RESP2;
  resp[3] = sdcp->sdio->RESP3;
  return HAL_SUCCESS;
}

/**
 * @brief   Reads special variable-length card registers over the data lines.
 *
 * @param[in] sdcp      pointer to the @p SDCDriver object
 * @param[out] buf      destination buffer
 * @param[in] bytes     number of bytes to read (4..512, multiple of 4)
 * @param[in] cmd       card command index
 * @param[in] arg       command argument
 * @return              The operation status.
 * @retval HAL_SUCCESS  operation succeeded.
 * @retval HAL_FAILED   operation failed.
 *
 * @notapi
 */
bool sdc_lld_read_special(SDCDriver *sdcp,
                          uint8_t *buf,
                          size_t bytes,
                          uint8_t cmd,
                          uint32_t arg) {
  uint8_t *dma_buf;
  bool use_internal;
  uint32_t cmd_flags;

  if ((bytes == 0U) || (bytes > MMCSD_BLOCK_SIZE) || ((bytes & 3U) != 0U)) {
    return HAL_FAILED;
  }

  if (_sdc_wait_for_transfer_state(sdcp) != HAL_SUCCESS) {
    return HAL_FAILED;
  }
  if (sdc_wait_card_not_busy(sdcp, (uint32_t)UM32_SDC_READ_TIMEOUT_MS) !=
      HAL_SUCCESS) {
    return HAL_FAILED;
  }

  use_internal = !um32_sdio_buf_is_dma_capable(buf, (uint32_t)bytes);
  dma_buf      = use_internal ? sdcp->buf : buf;
  cmd_flags    = ((uint32_t)cmd & SDIO_CMD_CMD_INDEX) |
                 SDIO_CMD_REP_EXPECT |
                 SDIO_CMD_CHECK_REP_CRC |
                 SDIO_CMD_DATA_TRANSFER_EXPECTED |
                 SDIO_CMD_WAIT_PRV_DATA_FINISH;

  um32_sdio_setup_idma(sdcp->sdio,
                       sdc1_idma_desc,
                       (uintptr_t)dma_buf,
                       (uint32_t)bytes,
                       (uint32_t)bytes);

  if ((um32_sdio_exec_cmd(sdcp->sdio,
                          cmd_flags,
                          arg,
                          true,
                          &sdcp->errors) != HAL_SUCCESS) ||
      MMCSD_R1_ERROR(sdcp->sdio->RESP0)) {
    um32_sdio_abort_transfer(sdcp->sdio,
                             MMCSD_CMD_STOP_TRANSMISSION,
                             false,
                             &sdcp->errors);
    return HAL_FAILED;
  }

  if (sdc_wait_transfer(sdcp,
                        SDIO_RINTSTS_DATA_FINISH,
                        SDIO_IDSTS_RI,
                        (uint32_t)UM32_SDC_READ_TIMEOUT_MS) != HAL_SUCCESS) {
    um32_sdio_abort_transfer(sdcp->sdio,
                             MMCSD_CMD_STOP_TRANSMISSION,
                             false,
                             &sdcp->errors);
    return HAL_FAILED;
  }

  __DSB();
  if (use_internal) {
    memcpy(buf, sdcp->buf, bytes);
  }

  return HAL_SUCCESS;
}

/**
 * @brief   Reads one or more 512-byte blocks.
 *
 * @param[in] sdcp      pointer to the @p SDCDriver object
 * @param[in] startblk  first block index to read
 * @param[out] buf      destination buffer
 * @param[in] blocks    number of blocks to read
 * @return              The operation status.
 * @retval HAL_SUCCESS  operation succeeded.
 * @retval HAL_FAILED   operation failed.
 *
 * @notapi
 */
bool sdc_lld_read(SDCDriver *sdcp,
                  uint32_t startblk,
                  uint8_t *buf,
                  uint32_t blocks) {

  if (blocks == 0U) {
    return HAL_SUCCESS;
  }

  if (!um32_sdio_buf_is_dma_capable(buf, blocks * MMCSD_BLOCK_SIZE)) {
#if !UM32_SDC_UNALIGNED_SUPPORT
    osalDbgAssert(false, "buffer not in aligned SRAM1");
    return HAL_FAILED;
#else
    while (blocks > 0U) {
      if (sdc_read_chunk(sdcp, startblk, sdcp->buf, 1U) != HAL_SUCCESS) {
        return HAL_FAILED;
      }
      memcpy(buf, sdcp->buf, MMCSD_BLOCK_SIZE);
      buf += MMCSD_BLOCK_SIZE;
      startblk++;
      blocks--;
    }
    return HAL_SUCCESS;
#endif
  }

  while (blocks > 0U) {
    uint32_t chunk;

    chunk = (blocks > UM32_SDC_MAX_IDMA_BLOCKS) ?
            UM32_SDC_MAX_IDMA_BLOCKS : blocks;
    if (sdc_read_chunk(sdcp, startblk, buf, chunk) != HAL_SUCCESS) {
      return HAL_FAILED;
    }
    buf      += chunk * MMCSD_BLOCK_SIZE;
    startblk += chunk;
    blocks   -= chunk;
  }

  return HAL_SUCCESS;
}

/**
 * @brief   Writes one or more 512-byte blocks.
 *
 * @param[in] sdcp      pointer to the @p SDCDriver object
 * @param[in] startblk  first block index to write
 * @param[in] buf       source buffer
 * @param[in] blocks    number of blocks to write
 * @return              The operation status.
 * @retval HAL_SUCCESS  operation succeeded.
 * @retval HAL_FAILED   operation failed.
 *
 * @notapi
 */
bool sdc_lld_write(SDCDriver *sdcp,
                   uint32_t startblk,
                   const uint8_t *buf,
                   uint32_t blocks) {

  if (blocks == 0U) {
    return HAL_SUCCESS;
  }

  if (!um32_sdio_buf_is_dma_capable(buf, blocks * MMCSD_BLOCK_SIZE)) {
#if !UM32_SDC_UNALIGNED_SUPPORT
    osalDbgAssert(false, "buffer not in aligned SRAM1");
    return HAL_FAILED;
#else
    while (blocks > 0U) {
      memcpy(sdcp->buf, buf, MMCSD_BLOCK_SIZE);
      if (sdc_write_chunk(sdcp, startblk, sdcp->buf, 1U) != HAL_SUCCESS) {
        return HAL_FAILED;
      }
      buf += MMCSD_BLOCK_SIZE;
      startblk++;
      blocks--;
    }
    return HAL_SUCCESS;
#endif
  }

  while (blocks > 0U) {
    uint32_t chunk;

    chunk = (blocks > UM32_SDC_MAX_IDMA_BLOCKS) ?
            UM32_SDC_MAX_IDMA_BLOCKS : blocks;
    if (sdc_write_chunk(sdcp, startblk, buf, chunk) != HAL_SUCCESS) {
      return HAL_FAILED;
    }
    buf      += chunk * MMCSD_BLOCK_SIZE;
    startblk += chunk;
    blocks   -= chunk;
  }

  return HAL_SUCCESS;
}

/**
 * @brief   Waits for card idle and programming completion.
 *
 * @param[in] sdcp      pointer to the @p SDCDriver object
 * @return              The operation status.
 * @retval HAL_SUCCESS  operation succeeded.
 * @retval HAL_FAILED   operation failed.
 *
 * @notapi
 */
bool sdc_lld_sync(SDCDriver *sdcp) {

  if (sdc_wait_card_not_busy(sdcp, (uint32_t)UM32_SDC_WRITE_TIMEOUT_MS) !=
      HAL_SUCCESS) {
    return HAL_FAILED;
  }

  return _sdc_wait_for_transfer_state(sdcp);
}

#endif /* HAL_USE_SDC == TRUE */

/** @} */
