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
 * @file    WDGv1/hal_wdg_lld.c
 * @brief   UM324xF WDG subsystem low level driver source.
 *
 * @addtogroup WDG
 * @{
 */

#include "hal.h"

#if (HAL_USE_WDG == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   WDGD1 (IWDT) driver identifier.
 */
#if UM32_WDG_USE_IWDT || defined(__DOXYGEN__)
WDGDriver WDGD1;
#endif

/**
 * @brief   WDGD2 (WWDT) driver identifier.
 */
#if UM32_WDG_USE_WWDT || defined(__DOXYGEN__)
WDGDriver WDGD2;
#endif

/*===========================================================================*/
/* Driver local variables.                                                   */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if UM32_WDG_USE_WWDT || defined(__DOXYGEN__)
#if !defined(UM32_WWDT_SUPPRESS_ISR)
#if !defined(UM32_WWDT_HANDLER)
#error "UM32_WWDT_HANDLER not defined"
#endif
/**
 * @brief   WWDT early-warning interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_WWDT_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  if (um32_wwdt_ack_ewi(WWDT)) {
    if ((WDGD2.state == WDG_READY) && (WDGD2.config != NULL) &&
        (WDGD2.config->ewi_cb != NULL)) {
      WDGD2.config->ewi_cb(&WDGD2);
    }
  }

  OSAL_IRQ_EPILOGUE();
}
#endif /* !defined(UM32_WWDT_SUPPRESS_ISR) */
#endif /* UM32_WDG_USE_WWDT */

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level WDG driver initialization.
 *
 * @notapi
 */
void wdg_lld_init(void) {

#if UM32_WDG_USE_IWDT
  WDGD1.state  = WDG_STOP;
  WDGD1.config = NULL;
  WDGD1.wdg    = IWDT;
  WDGD1.wwdt   = NULL;
#endif
#if UM32_WDG_USE_WWDT
  WDGD2.state  = WDG_STOP;
  WDGD2.config = NULL;
  WDGD2.wdg    = NULL;
  WDGD2.wwdt   = WWDT;
#endif
}

/**
 * @brief   Configures and activates the WDG peripheral.
 *
 * @param[in] wdgp      pointer to the @p WDGDriver object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t wdg_lld_start(WDGDriver *wdgp) {

#if UM32_WDG_USE_WWDT
  if (&WDGD2 == wdgp) {
    if (!um32_wwdt_is_valid_cfg(wdgp->config->wwdt_cfg)) {
      return HAL_RET_CONFIG_ERROR;
    }

    rcmEnableWWDT();
    rcmResetWWDT();
    nvicClearPending(UM32_WWDT_NUMBER);
    if (wdgp->config->ewi_cb != NULL) {
      nvicEnableVector(UM32_WWDT_NUMBER, UM32_WDG_WWDT_IRQ_PRIORITY);
    }
    else {
      nvicDisableVector(UM32_WWDT_NUMBER);
    }

    um32_wwdt_start_hw(wdgp->wwdt,
                       wdgp->config->wwdt_cfg,
                       wdgp->config->ewi_cb != NULL);
    return HAL_RET_SUCCESS;
  }
#endif

#if UM32_WDG_USE_IWDT
  if (&WDGD1 == wdgp) {
    pmuEnableIWDT();
    pmuResetIWDT();

    if (!um32_iwdt_configure_hw(wdgp->wdg,
                                wdgp->config->div,
                                wdgp->config->load,
                                wdgp->config->stall)) {
      pmuResetIWDT();
      pmuDisableIWDT();
      return HAL_RET_HW_FAILURE;
    }

    return HAL_RET_SUCCESS;
  }
#endif

  return HAL_RET_CONFIG_ERROR;
}

/**
 * @brief   Deactivates the WDG peripheral.
 *
 * @param[in] wdgp      pointer to the @p WDGDriver object
 *
 * @notapi
 */
void wdg_lld_stop(WDGDriver *wdgp) {

  if (wdgp->state == WDG_READY) {
#if UM32_WDG_USE_WWDT
    if (&WDGD2 == wdgp) {
      nvicDisableVector(UM32_WWDT_NUMBER);
      nvicClearPending(UM32_WWDT_NUMBER);
      rcmResetWWDT();
      rcmDisableWWDT();
      return;
    }
#endif
#if UM32_WDG_USE_IWDT
    if (&WDGD1 == wdgp) {
      um32_iwdt_disarm_hw(wdgp->wdg);
      pmuResetIWDT();
      pmuDisableIWDT();
    }
#endif
  }
}

/**
 * @brief   Reloads WDG's counter.
 *
 * @param[in] wdgp      pointer to the @p WDGDriver object
 *
 * @notapi
 */
void wdg_lld_reset(WDGDriver *wdgp) {

#if UM32_WDG_USE_WWDT
  if (&WDGD2 == wdgp) {
    um32_wwdt_reload_hw(wdgp->wwdt, wdgp->config->wwdt_check_window);
    return;
  }
#endif
#if UM32_WDG_USE_IWDT
  if (&WDGD1 == wdgp) {
    um32_iwdt_reload_hw(wdgp->wdg);
  }
#endif
}

#endif /* HAL_USE_WDG == TRUE */

/** @} */
