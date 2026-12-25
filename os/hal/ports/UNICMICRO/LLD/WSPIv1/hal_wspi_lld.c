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
 * @brief   UM324xF Classic HAL WSPI subsystem low level driver source.
 *
 * @addtogroup WSPI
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
WSPIDriver WSPID1;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Shared QSPI interrupt service routine.
 *
 * @param[in] wspip     pointer to the @p WSPIDriver object
 */
static void wspi_lld_serve_interrupt(WSPIDriver *wspip) {
  um32_qspi_evt_t evt;

  if (wspip->state == WSPI_STOP) {
    return;
  }

  evt = um32_qspi_step_isr(wspip->qspi, &wspip->op,
                           &wspip->txbuf, &wspip->rxbuf, &wspip->rem);
  if (evt == UM32_QSPI_EVT_COMPLETE) {
    _wspi_isr_code(wspip);
  }
  else if (evt == UM32_QSPI_EVT_ERROR) {
    _wspi_error_code(wspip);
  }
}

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
OSAL_IRQ_HANDLER(UM32_QSPI_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  wspi_lld_serve_interrupt(&WSPID1);

  OSAL_IRQ_EPILOGUE();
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
 * @param[in] wspip     pointer to the @p WSPIDriver object
 *
 * @notapi
 */
void wspi_lld_start(WSPIDriver *wspip) {
  uint32_t prescaler;

  prescaler = wspip->config->prescaler;
  if (prescaler == 0U) {
    prescaler = (uint32_t)UM32_WSPI_QSPI1_PRESCALER_VALUE;
  }
  osalDbgAssert(um32_qspi_is_valid_prescaler(prescaler),
                "invalid QSPI prescaler");

  if (wspip->state == WSPI_STOP) {
#if UM32_WSPI_USE_QSPI1 == TRUE
    if (&WSPID1 == wspip) {
      rcmEnableQSPI();
      rcmResetQSPI();
      nvicClearPending(UM32_QSPI_NUMBER);
      nvicEnableVector(UM32_QSPI_NUMBER, UM32_WSPI_QSPI1_IRQ_PRIORITY);
    }
#endif
  }

  wspip->txbuf = NULL;
  wspip->rxbuf = NULL;
  wspip->rem   = 0U;
  wspip->op    = UM32_QSPI_OP_NONE;

  um32_qspi_start_hw(wspip->qspi,
                     prescaler,
                     wspip->config->cr,
                     wspip->config->ddlr,
                     wspip->config->rdcr,
                     wspip->config->dscr);
}

/**
 * @brief   Deactivates the WSPI peripheral.
 *
 * @param[in] wspip     pointer to the @p WSPIDriver object
 *
 * @notapi
 */
void wspi_lld_stop(WSPIDriver *wspip) {

  if (wspip->state == WSPI_READY) {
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
  }
}

/**
 * @brief   Sends a command without data phase.
 *
 * @param[in] wspip     pointer to the @p WSPIDriver object
 * @param[in] cmdp      pointer to the command descriptor
 *
 * @notapi
 */
void wspi_lld_command(WSPIDriver *wspip, const wspi_command_t *cmdp) {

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
 * @param[in] wspip     pointer to the @p WSPIDriver object
 * @param[in] cmdp      pointer to the command descriptor
 * @param[in] n         number of bytes to send
 * @param[in] txbuf     the pointer to the transmit buffer
 *
 * @notapi
 */
void wspi_lld_send(WSPIDriver *wspip, const wspi_command_t *cmdp,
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
 * @param[in] wspip     pointer to the @p WSPIDriver object
 * @param[in] cmdp      pointer to the command descriptor
 * @param[in] n         number of bytes to receive
 * @param[out] rxbuf    the pointer to the receive buffer
 *
 * @notapi
 */
void wspi_lld_receive(WSPIDriver *wspip, const wspi_command_t *cmdp,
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
 * @param[in] wspip     pointer to the @p WSPIDriver object
 * @param[in] cmdp      pointer to the command descriptor
 * @param[out] addrp    pointer to the memory start address of the mapped
 *                      flash or @p NULL
 *
 * @notapi
 */
void wspi_lld_map_flash(WSPIDriver *wspip,
                        const wspi_command_t *cmdp,
                        uint8_t **addrp) {
  bool ok;

  wspip->op    = UM32_QSPI_OP_NONE;
  wspip->txbuf = NULL;
  wspip->rxbuf = NULL;
  wspip->rem   = 0U;

  ok = um32_qspi_setup_read(wspip->qspi, cmdp->cfg, cmdp->cmd,
                            cmdp->alt, cmdp->dummy, true);
  osalDbgAssert(ok, "unsupported QSPI memory-map configuration");

  if (addrp != NULL) {
    *addrp = ok ? (uint8_t *)(uintptr_t)UM32_WSPI_MEMMAP_BASE : NULL;
  }
}

/**
 * @brief   Unmaps from memory space a WSPI flash device.
 *
 * @param[in] wspip     pointer to the @p WSPIDriver object
 *
 * @notapi
 */
void wspi_lld_unmap_flash(WSPIDriver *wspip) {

  um32_qspi_unmap_hw(wspip->qspi);
}
#endif /* WSPI_SUPPORTS_MEMMAP == TRUE */

#endif /* HAL_USE_WSPI == TRUE */

/** @} */
