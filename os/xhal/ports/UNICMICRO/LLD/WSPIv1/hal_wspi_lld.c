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
 * @file    WSPIv1/hal_wspi_lld.c
 * @brief   UM324xF XHAL WSPI subsystem low level driver source.
 *
 * @addtogroup HAL_WSPI
 * @{
 */

#include "hal.h"

#if (HAL_USE_WSPI == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/** @brief QSPI1 driver identifier.*/
#if (UM32_WSPI_USE_QSPI1 == TRUE) || defined(__DOXYGEN__)
hal_wspi_driver_c WSPID1;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Driver default configuration.
 */
static const hal_wspi_config_t wspi_default_config = {
  .prescaler                = (uint32_t)UM32_WSPI_QSPI1_PRESCALER_VALUE,
  .cr                       = 0U,
  .ddlr                     = 0U,
  .rdcr                     = UM32_QSPI_RDCR_RESERVED0,
  .dscr                     = 0U
};

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if (UM32_WSPI_USE_QSPI1 == TRUE) || defined(__DOXYGEN__)
#if !defined(UM32_QSPI_SUPPRESS_ISR)
#if !defined(UM32_QSPI_HANDLER)
#error "UM32_QSPI_HANDLER not defined"
#endif
/**
 * @brief   QSPI interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_QSPI_HANDLER) {

  CH_IRQ_PROLOGUE();

  wspi_lld_serve_interrupt(&WSPID1);

  CH_IRQ_EPILOGUE();
}
#endif /* !defined(UM32_QSPI_SUPPRESS_ISR) */
#endif /* UM32_WSPI_USE_QSPI1 == TRUE */

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level WSPI driver initialization.
 *
 * @notapi
 */
void wspi_lld_init(void) {

#if UM32_WSPI_USE_QSPI1 == TRUE
  wspiObjectInit(&WSPID1);
  WSPID1.qspi  = QSPI;
  WSPID1.txbuf = NULL;
  WSPID1.rxbuf = NULL;
  WSPID1.rem   = 0U;
  WSPID1.op    = UM32_QSPI_OP_NONE;
#endif
}

/**
 * @brief   Configures and activates the WSPI peripheral.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t wspi_lld_start(hal_wspi_driver_c *wspip) {
  const hal_wspi_config_t *cfg;
  uint32_t prescaler;

  if (wspip->config == NULL) {
    wspip->config = wspi_lld_selcfg(wspip, 0U);
    if (wspip->config == NULL) {
      return HAL_RET_CONFIG_ERROR;
    }
  }

  cfg = __wspi_getconf(wspip);
  prescaler = cfg->prescaler;
  if (prescaler == 0U) {
    prescaler = (uint32_t)UM32_WSPI_QSPI1_PRESCALER_VALUE;
  }
  if (!um32_qspi_is_valid_prescaler(prescaler)) {
    return HAL_RET_CONFIG_ERROR;
  }

  chSysLock();
#if UM32_WSPI_USE_QSPI1 == TRUE
  if (&WSPID1 == wspip) {
    rcmEnableQSPI();
    rcmResetQSPI();
    nvicClearPending(UM32_QSPI_NUMBER);
    nvicEnableVector(UM32_QSPI_NUMBER, UM32_WSPI_QSPI1_IRQ_PRIORITY);
  }
#endif

  wspip->txbuf = NULL;
  wspip->rxbuf = NULL;
  wspip->rem   = 0U;
  wspip->op    = UM32_QSPI_OP_NONE;

  um32_qspi_start_hw(wspip->qspi,
                     prescaler,
                     cfg->cr,
                     cfg->ddlr,
                     cfg->rdcr,
                     cfg->dscr);
  chSysUnlock();

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the WSPI peripheral.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 *
 * @notapi
 */
void wspi_lld_stop(hal_wspi_driver_c *wspip) {

  chSysLock();
  wspip->op    = UM32_QSPI_OP_NONE;
  wspip->txbuf = NULL;
  wspip->rxbuf = NULL;
  wspip->rem   = 0U;
  um32_qspi_stop_hw(wspip->qspi);

#if UM32_WSPI_USE_QSPI1 == TRUE
  if (&WSPID1 == wspip) {
    nvicDisableVector(UM32_QSPI_NUMBER);
    nvicClearPending(UM32_QSPI_NUMBER);
    rcmDisableQSPI();
  }
#endif
  chSysUnlock();
}

/**
 * @brief   Applies a WSPI configuration.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 * @param[in] config    pointer to the configuration structure
 * @return              The current configuration pointer, or @p NULL on error.
 *
 * @notapi
 */
const hal_wspi_config_t *wspi_lld_setcfg(hal_wspi_driver_c *wspip,
                                         const hal_wspi_config_t *config) {

  (void)wspip;

  if (config == NULL) {
    return &wspi_default_config;
  }

  if (!um32_qspi_is_valid_prescaler(config->prescaler)) {
    return NULL;
  }

  return config;
}

/**
 * @brief   Selects one of the pre-defined WSPI configurations.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 * @param[in] cfgnum    driver configuration number
 * @return              The configuration pointer, or @p NULL if invalid.
 *
 * @notapi
 */
const hal_wspi_config_t *wspi_lld_selcfg(hal_wspi_driver_c *wspip,
                                         unsigned cfgnum) {

  if (cfgnum > 0U) {
    return NULL;
  }

  return wspi_lld_setcfg(wspip, NULL);
}

/**
 * @brief   Serves the QSPI interrupt.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 *
 * @notapi
 */
void wspi_lld_serve_interrupt(hal_wspi_driver_c *wspip) {
  um32_qspi_evt_t evt;

  if ((wspip->state == HAL_DRV_STATE_STOP) ||
      (wspip->state == HAL_DRV_STATE_STOPPING)) {
    return;
  }

  evt = um32_qspi_step_isr(wspip->qspi, &wspip->op,
                           &wspip->txbuf, &wspip->rxbuf, &wspip->rem);
  if (evt == UM32_QSPI_EVT_COMPLETE) {
    _wspi_isr_complete_code(wspip);
  }
  else if (evt == UM32_QSPI_EVT_ERROR) {
    _wspi_isr_error_code(wspip);
  }
}

/**
 * @brief   Sends a command without data phase.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 * @param[in] cmdp      pointer to the command descriptor
 *
 * @notapi
 */
void wspi_lld_command(hal_wspi_driver_c *wspip, const wspi_command_t *cmdp) {

  if (um32_qspi_exec_stig(wspip->qspi, cmdp->cfg, cmdp->cmd,
                          cmdp->addr, cmdp->alt, cmdp->dummy,
                          0U, NULL, NULL)) {
    wspip->op = UM32_QSPI_OP_STIG_OK;
  }
  else {
    wspip->op = UM32_QSPI_OP_STIG_ERR;
  }
  nvicSetPending(UM32_QSPI_NUMBER);
}

/**
 * @brief   Sends a command with data over the WSPI bus.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 * @param[in] cmdp      pointer to the command descriptor
 * @param[in] n         number of bytes to send
 * @param[in] txbuf     the pointer to the transmit buffer
 *
 * @notapi
 */
void wspi_lld_send(hal_wspi_driver_c *wspip, const wspi_command_t *cmdp,
                   size_t n, const uint8_t *txbuf) {

  if ((cmdp->cfg & WSPI_CFG_ADDR_MODE_MASK) == WSPI_CFG_ADDR_MODE_NONE) {
    if (um32_qspi_exec_stig(wspip->qspi, cmdp->cfg, cmdp->cmd,
                            0U, cmdp->alt, cmdp->dummy,
                            n, txbuf, NULL)) {
      wspip->op = UM32_QSPI_OP_STIG_OK;
    }
    else {
      wspip->op = UM32_QSPI_OP_STIG_ERR;
    }
    nvicSetPending(UM32_QSPI_NUMBER);
    return;
  }

  wspip->txbuf = txbuf;
  wspip->rxbuf = NULL;
  wspip->rem   = n;
  wspip->op    = UM32_QSPI_OP_IND_WRITE;

  if (!um32_qspi_start_ind_write(wspip->qspi, cmdp->cfg, cmdp->cmd,
                                 cmdp->addr, cmdp->dummy, n,
                                 &wspip->txbuf, &wspip->rem)) {
    wspip->txbuf = NULL;
    wspip->rem   = 0U;
    wspip->op    = UM32_QSPI_OP_STIG_ERR;
    nvicSetPending(UM32_QSPI_NUMBER);
  }
}

/**
 * @brief   Sends a command then receives data over the WSPI bus.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 * @param[in] cmdp      pointer to the command descriptor
 * @param[in] n         number of bytes to receive
 * @param[out] rxbuf    the pointer to the receive buffer
 *
 * @notapi
 */
void wspi_lld_receive(hal_wspi_driver_c *wspip, const wspi_command_t *cmdp,
                      size_t n, uint8_t *rxbuf) {

  if ((cmdp->cfg & WSPI_CFG_ADDR_MODE_MASK) == WSPI_CFG_ADDR_MODE_NONE) {
    if (um32_qspi_exec_stig(wspip->qspi, cmdp->cfg, cmdp->cmd,
                            0U, cmdp->alt, cmdp->dummy,
                            n, NULL, rxbuf)) {
      wspip->op = UM32_QSPI_OP_STIG_OK;
    }
    else {
      wspip->op = UM32_QSPI_OP_STIG_ERR;
    }
    nvicSetPending(UM32_QSPI_NUMBER);
    return;
  }

  wspip->txbuf = NULL;
  wspip->rxbuf = rxbuf;
  wspip->rem   = n;
  wspip->op    = UM32_QSPI_OP_IND_READ;

  if (!um32_qspi_start_ind_read(wspip->qspi, cmdp->cfg, cmdp->cmd,
                                cmdp->addr, cmdp->alt, cmdp->dummy, n)) {
    wspip->rxbuf = NULL;
    wspip->rem   = 0U;
    wspip->op    = UM32_QSPI_OP_STIG_ERR;
    nvicSetPending(UM32_QSPI_NUMBER);
  }
}

#if (WSPI_SUPPORTS_MEMMAP == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   Maps in memory space a WSPI flash device.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 * @param[in] cmdp      pointer to the command descriptor
 * @param[out] addrp    pointer to the mapped flash base address or @p NULL
 *
 * @notapi
 */
void wspi_lld_map_flash(hal_wspi_driver_c *wspip,
                        const wspi_command_t *cmdp,
                        uint8_t **addrp) {
  bool ok;

  wspip->op    = UM32_QSPI_OP_NONE;
  wspip->txbuf = NULL;
  wspip->rxbuf = NULL;
  wspip->rem   = 0U;

  ok = um32_qspi_setup_read(wspip->qspi, cmdp->cfg, cmdp->cmd,
                            cmdp->alt, cmdp->dummy, true);
  chDbgAssert(ok, "unsupported QSPI memory-map configuration");

  if (addrp != NULL) {
    *addrp = ok ? (uint8_t *)(uintptr_t)UM32_WSPI_MEMMAP_BASE : NULL;
  }
}

/**
 * @brief   Unmaps from memory space a WSPI flash device.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 *
 * @notapi
 */
void wspi_lld_unmap_flash(hal_wspi_driver_c *wspip) {

  um32_qspi_unmap_hw(wspip->qspi);
}
#endif /* WSPI_SUPPORTS_MEMMAP == TRUE */

#endif /* HAL_USE_WSPI == TRUE */

/** @} */
