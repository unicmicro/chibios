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
 * @brief   UM324xF XHAL SDC subsystem low level driver source.
 *
 * @addtogroup SDC
 * @{
 */

#include <string.h>

#include "hal.h"

#if HAL_USE_SDC || defined(__DOXYGEN__)

#include "um32_sdio.h"

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

#define MMCSD_BLOCK_SIZE                    UM32_SDIO_BLOCK_SIZE
#define MMCSD_R1_ERROR_MASK                 0xFDFFE008U
#define MMCSD_STS_TRAN                      4U
#define MMCSD_STS_DATA                      5U
#define MMCSD_STS_RCV                       6U
#define MMCSD_STS_PRG                       7U
#define MMCSD_CMD_GO_IDLE_STATE             0U
#define MMCSD_CMD_STOP_TRANSMISSION         12U
#define MMCSD_CMD_SEND_STATUS               13U
#define MMCSD_CMD_READ_SINGLE_BLOCK         17U
#define MMCSD_CMD_READ_MULTIPLE_BLOCK       18U
#define MMCSD_CMD_WRITE_BLOCK               24U
#define MMCSD_CMD_WRITE_MULTIPLE_BLOCK      25U

#define MMCSD_R1_ERROR(resp)                (((resp) & MMCSD_R1_ERROR_MASK) != 0U)

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

#if UM32_SDC_USE_SDIO1 || defined(__DOXYGEN__)
/**
 * @brief   SDCD1 driver identifier.
 */
hal_sdc_driver_c SDCD1;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Default SDC configuration.
 */
static const hal_sdc_config_t sdc_default_cfg = {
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
 * @brief   Waits for the card to enter @p TRAN state, clearing any end-sector
 *          @p CMD18 sticky @p OUT_OF_RANGE flag first.
 */
static bool sdc_lld_wait_for_transfer_state(hal_sdc_driver_c *sdcp) {
  uint32_t resp[1];

  if (sdcp->clear_end_status) {
    sdcp->clear_end_status = false;
    (void)sdc_lld_send_cmd_short_crc(sdcp,
                                     MMCSD_CMD_SEND_STATUS,
                                     sdcp->rca,
                                     resp);
  }

  while (true) {
    if (sdc_lld_send_cmd_short_crc(sdcp,
                                   MMCSD_CMD_SEND_STATUS,
                                   sdcp->rca,
                                   resp)) {
      return HAL_FAILED;
    }
    if (MMCSD_R1_ERROR(resp[0])) {
      return HAL_FAILED;
    }
    switch ((resp[0] >> 9U) & 0xFU) {
    case MMCSD_STS_TRAN:
      return HAL_SUCCESS;
    case MMCSD_STS_DATA:
    case MMCSD_STS_RCV:
    case MMCSD_STS_PRG:
#if SDC_NICE_WAITING == TRUE
      chThdSleepMilliseconds(1);
#endif
      continue;
    default:
      return HAL_FAILED;
    }
  }
}

/**
 * @brief   Waits for the SDIO data state machine and card DAT0 busy release.
 */
static bool sdc_wait_card_not_busy(hal_sdc_driver_c *sdcp,
                                   uint32_t timeout_ms) {
  SDIO_TypeDef *sdio;
  systime_t start;
  sysinterval_t limit;

  sdio  = sdcp->sdio;
  start = chVTGetSystemTimeX();
  limit = TIME_MS2I(timeout_ms);

  while ((sdio->STATUS & (SDIO_STATUS_DATA_BUSY |
                          SDIO_STATUS_DATA_STATE_MACHINE_BUSY)) != 0U) {
    if (chVTTimeElapsedSinceX(start) < limit) {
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
      chThdSleep(1);
    }
    else {
      sdcp->errors |= SDC_DATA_TIMEOUT;
      return HAL_FAILED;
    }
  }

  return HAL_SUCCESS;
}

/**
 * @brief   Polls for special-read data and IDMA completion with bounded wait.
 */
static bool sdc_poll_special_transfer(hal_sdc_driver_c *sdcp,
                                      uint32_t timeout_ms) {
  SDIO_TypeDef *sdio;
  systime_t start;
  sysinterval_t limit;

  sdio  = sdcp->sdio;
  start = chVTGetSystemTimeX();
  limit = TIME_MS2I(timeout_ms);

  while (true) {
    uint32_t rint;
    uint32_t idsts;

    rint  = sdio->RINTSTS;
    idsts = sdio->IDSTS;

    if (((rint & UM32_SDIO_RINT_DATA_ERRORS) != 0U) ||
        ((idsts & UM32_SDIO_IDSTS_ERRORS) != 0U)) {
      sdcp->errors |= um32_sdio_map_errors(rint, idsts);
      return HAL_FAILED;
    }

    if (((rint & SDIO_RINTSTS_DATA_FINISH) != 0U) &&
        ((idsts & SDIO_IDSTS_RI) != 0U)) {
      sdio->RINTSTS = SDIO_RINTSTS_DATA_FINISH;
      sdio->IDSTS   = UM32_SDIO_IDSTS_ALL;
      return HAL_SUCCESS;
    }

    if (chVTTimeElapsedSinceX(start) >= limit) {
      sdcp->errors |= SDC_DATA_TIMEOUT;
      return HAL_FAILED;
    }
  }
}

/**
 * @brief   Arms an asynchronous IDMA read or write transfer of 1..256 blocks.
 */
static msg_t sdc_lld_start_transfer(hal_sdc_driver_c *sdcp,
                                    uint32_t startblk,
                                    const uint8_t *buf,
                                    uint32_t blocks,
                                    bool readop) {
  SDIO_TypeDef *sdio;
  uint32_t total_bytes;
  uint32_t addr;
  bool multi;
  uint32_t cmd_idx;
  uint32_t cmd_flags;
  uint32_t rint_done;
  uint32_t idma_done;
  uint32_t timeout_ms;

  total_bytes = blocks * MMCSD_BLOCK_SIZE;
  if ((blocks > UM32_SDC_MAX_IDMA_BLOCKS) ||
      !um32_sdio_buf_is_dma_capable(buf, total_bytes)) {
    return HAL_RET_CONFIG_ERROR;
  }

  timeout_ms = readop ? (uint32_t)UM32_SDC_READ_TIMEOUT_MS
                      : (uint32_t)UM32_SDC_WRITE_TIMEOUT_MS;
  if (sdc_lld_wait_for_transfer_state(sdcp) != HAL_SUCCESS) {
    return HAL_RET_HW_FAILURE;
  }
  if (sdc_wait_card_not_busy(sdcp, timeout_ms) != HAL_SUCCESS) {
    return HAL_RET_HW_FAILURE;
  }

  sdio      = sdcp->sdio;
  addr      = ((sdcp->cardmode & SDC_MODE_HIGH_CAPACITY) != 0U) ?
              startblk : (startblk * MMCSD_BLOCK_SIZE);
  multi     = (blocks > 1U);
  rint_done = SDIO_RINTSTS_DATA_FINISH;
  if (readop) {
    cmd_idx   = multi ? MMCSD_CMD_READ_MULTIPLE_BLOCK
                      : MMCSD_CMD_READ_SINGLE_BLOCK;
    cmd_flags = cmd_idx |
                SDIO_CMD_REP_EXPECT |
                SDIO_CMD_CHECK_REP_CRC |
                SDIO_CMD_DATA_TRANSFER_EXPECTED |
                SDIO_CMD_WAIT_PRV_DATA_FINISH;
    idma_done = SDIO_IDSTS_RI;
  }
  else {
    cmd_idx   = multi ? MMCSD_CMD_WRITE_MULTIPLE_BLOCK
                      : MMCSD_CMD_WRITE_BLOCK;
    cmd_flags = cmd_idx |
                SDIO_CMD_REP_EXPECT |
                SDIO_CMD_CHECK_REP_CRC |
                SDIO_CMD_DATA_TRANSFER_EXPECTED |
                SDIO_CMD_READ_WRITE |
                SDIO_CMD_WAIT_PRV_DATA_FINISH;
    idma_done = SDIO_IDSTS_TI;
  }
  if (multi) {
    cmd_flags |= SDIO_CMD_SEND_AUTO_STOP;
    rint_done |= UM32_SDIO_RINT_ACD;
  }

  sdcp->transfer_blocks  = blocks;
  sdcp->rint_done_mask   = rint_done;
  sdcp->idma_done_mask   = idma_done;
  sdcp->rint_latched     = 0U;
  sdcp->idma_latched     = 0U;
  sdcp->clear_end_status = readop && multi && (sdcp->capacity > 0U) &&
                           ((startblk + blocks) >= sdcp->capacity);

  um32_sdio_setup_idma(sdio,
                       sdc1_idma_desc,
                       (uintptr_t)buf,
                       MMCSD_BLOCK_SIZE,
                       total_bytes);

  if (um32_sdio_exec_cmd(sdio,
                         cmd_flags,
                         addr,
                         true,
                         &sdcp->errors) != HAL_SUCCESS) {
    sdcp->transfer_blocks  = 0U;
    sdcp->clear_end_status = false;
    um32_sdio_abort_transfer(sdio,
                             MMCSD_CMD_STOP_TRANSMISSION,
                             false,
                             &sdcp->errors);
    return HAL_RET_HW_FAILURE;
  }
  if (MMCSD_R1_ERROR(sdio->RESP0)) {
    sdcp->transfer_blocks  = 0U;
    sdcp->clear_end_status = false;
    um32_sdio_abort_transfer(sdio,
                             MMCSD_CMD_STOP_TRANSMISSION,
                             multi,
                             &sdcp->errors);
    return HAL_RET_HW_FAILURE;
  }

  chSysLock();
  sdio->INTMASK = rint_done | UM32_SDIO_RINT_DATA_ERRORS;
  sdio->IDINTEN = idma_done |
                  SDIO_IDINTEN_FBE |
                  SDIO_IDINTEN_CES |
                  SDIO_IDINTEN_DU |
                  SDIO_IDINTEN_NIS |
                  SDIO_IDINTEN_AI;
  chSysUnlock();

  return HAL_RET_SUCCESS;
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
CH_IRQ_HANDLER(UM32_SDIO_HANDLER) {

  CH_IRQ_PROLOGUE();

  sdc_lld_serve_interrupt(&SDCD1);

  CH_IRQ_EPILOGUE();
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
  SDCD1.buf              = sdc1_block_buf;
  SDCD1.sdio             = SDIO;
  SDCD1.clkfreq          = UM32_SDIOCLK;
  SDCD1.transfer_blocks  = 0U;
  SDCD1.rint_done_mask   = 0U;
  SDCD1.idma_done_mask   = 0U;
  SDCD1.rint_latched     = 0U;
  SDCD1.idma_latched     = 0U;
  SDCD1.clear_end_status = false;
#endif
}

/**
 * @brief   Configures and activates the SDC peripheral.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t sdc_lld_start(hal_sdc_driver_c *sdcp) {
  const hal_sdc_config_t *config;

  config = (const hal_sdc_config_t *)sdcp->config;
  if (config == NULL) {
    config = sdc_lld_selcfg(sdcp, 0U);
    if (config == NULL) {
      config = &sdc_default_cfg;
    }
    sdcp->config = config;
  }

#if UM32_SDC_USE_SDIO1
  if (&SDCD1 == sdcp) {
    chSysLock();
    rcmEnableSDIO();
    rcmResetSDIO();
    chSysUnlock();
    nvicEnableVector(UM32_SDIO_NUMBER, UM32_SDC_IRQ_PRIORITY);
  }
#endif

  sdcp->transfer_blocks  = 0U;
  sdcp->rint_done_mask   = 0U;
  sdcp->idma_done_mask   = 0U;
  sdcp->rint_latched     = 0U;
  sdcp->idma_latched     = 0U;
  sdcp->clear_end_status = false;
  um32_sdio_hw_init(sdcp->sdio);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the SDC peripheral.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 *
 * @notapi
 */
void sdc_lld_stop(hal_sdc_driver_c *sdcp) {

  if (sdcp->state != HAL_DRV_STATE_STOP) {
    um32_sdio_hw_deinit(sdcp->sdio);
    sdcp->transfer_blocks  = 0U;
    sdcp->clear_end_status = false;
#if UM32_SDC_USE_SDIO1
    if (&SDCD1 == sdcp) {
      nvicDisableVector(UM32_SDIO_NUMBER);
      chSysLock();
      rcmResetSDIO();
      rcmDisableSDIO();
      chSysUnlock();
    }
#endif
  }
}

/**
 * @brief   Associates a configuration to the SDC driver.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] config    pointer to the @p hal_sdc_config_t structure
 * @return              The applied configuration pointer.
 *
 * @notapi
 */
const hal_sdc_config_t *sdc_lld_setcfg(hal_sdc_driver_c *sdcp,
                                       const hal_sdc_config_t *config) {

  if (config == NULL) {
    return sdc_lld_selcfg(sdcp, 0U);
  }

  return config;
}

/**
 * @brief   Selects a pre-defined configuration for the SDC driver.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] cfgnum    configuration index
 * @return              The selected configuration pointer or @p NULL.
 *
 * @notapi
 */
const hal_sdc_config_t *sdc_lld_selcfg(hal_sdc_driver_c *sdcp,
                                       unsigned cfgnum) {

  (void)sdcp;

#if SDC_USE_CONFIGURATIONS == TRUE
  extern const sdc_configurations_t sdc_configurations;

  if (cfgnum < sdc_configurations.cfgsnum) {
    return &sdc_configurations.cfgs[cfgnum];
  }
#else
  (void)cfgnum;
#endif

  return NULL;
}

/**
 * @brief   Callback update hook.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] cb        callback pointer
 *
 * @notapi
 */
void sdc_lld_set_callback(hal_sdc_driver_c *sdcp, drv_cb_t cb) {

  (void)sdcp;
  (void)cb;
}

/**
 * @brief   Starts the SDIO clock in card identification mode (<= 400 kHz).
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 *
 * @notapi
 */
void sdc_lld_start_clk(hal_sdc_driver_c *sdcp) {
  uint32_t init_div;

  init_div = (sdcp->clkfreq + (2U * 400000U) - 1U) / (2U * 400000U);
  sdcp->sdio->POWEN = SDIO_POWEN_POWER_ENABLE;
  sdcp->sdio->WIDTH = 0U;
  um32_sdio_apply_clkdiv(sdcp->sdio, init_div, false);
  chThdSleepMilliseconds(UM32_SDC_CLOCK_DELAY_MS);
}

/**
 * @brief   Sets the SDIO clock to data transfer mode.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] clk       requested clock speed class
 *
 * @notapi
 */
void sdc_lld_set_data_clk(hal_sdc_driver_c *sdcp, sdcbusclk_t clk) {
  const hal_sdc_config_t *cfg;
  uint32_t div;

  (void)clk;

  cfg = (const hal_sdc_config_t *)sdcp->config;
  div = 1U + ((cfg != NULL) ? cfg->slowdown : 0U);
  um32_sdio_apply_clkdiv(sdcp->sdio, div, (UM32_SDC_PWRSAV == TRUE));
}

/**
 * @brief   Stops the SDIO card clock.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 *
 * @notapi
 */
void sdc_lld_stop_clk(hal_sdc_driver_c *sdcp) {

  sdcp->sdio->CLKENA = 0U;
  (void)um32_sdio_update_clock_regs(sdcp->sdio);
}

/**
 * @brief   Switches the host data bus width (1, 4, or 8 bits).
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] mode      bus width mode
 *
 * @notapi
 */
void sdc_lld_set_bus_mode(hal_sdc_driver_c *sdcp, sdcbusmode_t mode) {

  um32_sdio_set_bus_width(sdcp->sdio, mode);
}

/**
 * @brief   Sends an SDIO command with no response expected.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] cmd       card command index
 * @param[in] arg       command argument
 *
 * @notapi
 */
void sdc_lld_send_cmd_none(hal_sdc_driver_c *sdcp, uint8_t cmd, uint32_t arg) {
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
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] cmd       card command index
 * @param[in] arg       command argument
 * @param[out] resp     one-word response buffer
 * @return              The operation status.
 *
 * @notapi
 */
bool sdc_lld_send_cmd_short(hal_sdc_driver_c *sdcp,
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
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] cmd       card command index
 * @param[in] arg       command argument
 * @param[out] resp     one-word response buffer
 * @return              The operation status.
 *
 * @notapi
 */
bool sdc_lld_send_cmd_short_crc(hal_sdc_driver_c *sdcp,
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
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] cmd       card command index
 * @param[in] arg       command argument
 * @param[out] resp     four-word response buffer (LSB word first)
 * @return              The operation status.
 *
 * @notapi
 */
bool sdc_lld_send_cmd_long_crc(hal_sdc_driver_c *sdcp,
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
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[out] buf      destination buffer
 * @param[in] bytes     number of bytes to read (4..512, multiple of 4)
 * @param[in] cmd       card command index
 * @param[in] arg       command argument
 * @return              The operation status.
 *
 * @notapi
 */
bool sdc_lld_read_special(hal_sdc_driver_c *sdcp,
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

  if (sdc_lld_wait_for_transfer_state(sdcp) != HAL_SUCCESS) {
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

  if (sdc_poll_special_transfer(sdcp, (uint32_t)UM32_SDC_READ_TIMEOUT_MS) !=
      HAL_SUCCESS) {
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
 * @brief   Starts an asynchronous block read transfer.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] startblk  first block index to read
 * @param[out] buf      32-bit aligned SRAM1 destination buffer
 * @param[in] blocks    number of blocks to read (1..256)
 * @return              The operation status.
 *
 * @notapi
 */
msg_t sdc_lld_start_read(hal_sdc_driver_c *sdcp,
                         uint32_t startblk,
                         uint8_t *buf,
                         uint32_t blocks) {

  return sdc_lld_start_transfer(sdcp, startblk, buf, blocks, true);
}

/**
 * @brief   Starts an asynchronous block write transfer.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] startblk  first block index to write
 * @param[in] buf       32-bit aligned SRAM1 source buffer
 * @param[in] blocks    number of blocks to write (1..256)
 * @return              The operation status.
 *
 * @notapi
 */
msg_t sdc_lld_start_write(hal_sdc_driver_c *sdcp,
                          uint32_t startblk,
                          const uint8_t *buf,
                          uint32_t blocks) {

  return sdc_lld_start_transfer(sdcp, startblk, buf, blocks, false);
}

/**
 * @brief   Aborts an ongoing asynchronous block transfer.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t sdc_lld_stop_transfer(hal_sdc_driver_c *sdcp) {
  bool multi;

  multi = (sdcp->transfer_blocks > 1U);
  sdcp->transfer_blocks  = 0U;
  sdcp->clear_end_status = false;
  um32_sdio_abort_transfer(sdcp->sdio,
                           MMCSD_CMD_STOP_TRANSMISSION,
                           multi,
                           &sdcp->errors);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Waits for card idle and programming completion.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
bool sdc_lld_sync(hal_sdc_driver_c *sdcp) {

  if (sdc_wait_card_not_busy(sdcp, (uint32_t)UM32_SDC_WRITE_TIMEOUT_MS) !=
      HAL_SUCCESS) {
    return HAL_FAILED;
  }

  return sdc_lld_wait_for_transfer_state(sdcp);
}

/**
 * @brief   SDIO host and IDMA interrupt service routine.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 *
 * @notapi
 */
void sdc_lld_serve_interrupt(hal_sdc_driver_c *sdcp) {
  SDIO_TypeDef *sdio;

  sdio = sdcp->sdio;

  chSysLockFromISR();
  if ((sdcp->state == SDC_READING) || (sdcp->state == SDC_WRITING)) {
    uint32_t rint;
    uint32_t idsts;

    rint  = sdio->RINTSTS;
    idsts = sdio->IDSTS;

    sdio->RINTSTS = rint & (sdcp->rint_done_mask | UM32_SDIO_RINT_DATA_ERRORS);
    sdio->IDSTS   = idsts & UM32_SDIO_IDSTS_ALL;

    sdcp->rint_latched |= rint;
    sdcp->idma_latched |= idsts;

    if (((sdcp->rint_latched & UM32_SDIO_RINT_DATA_ERRORS) != 0U) ||
        ((sdcp->idma_latched & UM32_SDIO_IDSTS_ERRORS) != 0U)) {
      bool multi;

      multi = (sdcp->transfer_blocks > 1U);
      sdcp->transfer_blocks  = 0U;
      sdcp->clear_end_status = false;
      sdcp->errors |= um32_sdio_map_errors(sdcp->rint_latched,
                                           sdcp->idma_latched);
      um32_sdio_abort_transfer(sdio,
                               MMCSD_CMD_STOP_TRANSMISSION,
                               multi,
                               &sdcp->errors);
      _sdc_isr_error_code_i(sdcp);
    }
    else if (((sdcp->rint_latched & sdcp->rint_done_mask) ==
              sdcp->rint_done_mask) &&
             ((sdcp->idma_latched & sdcp->idma_done_mask) ==
              sdcp->idma_done_mask)) {
      sdio->INTMASK = 0U;
      sdio->IDINTEN = 0U;
      sdcp->transfer_blocks = 0U;
      __DSB();
      _sdc_isr_complete_code_i(sdcp);
    }
  }
  else {
    sdio->INTMASK = 0U;
    sdio->IDINTEN = 0U;
  }
  chSysUnlockFromISR();
}

#endif /* HAL_USE_SDC */

/** @} */
