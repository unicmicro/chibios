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

#if HAL_USE_WDG || defined(__DOXYGEN__)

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
/* Driver local variables and types.                                         */
/*===========================================================================*/

#if UM32_WDG_USE_IWDT || defined(__DOXYGEN__)
/**
 * @brief   Default IWDT configuration (~0.5 s at 32 kHz LSCLK).
 */
static const WDGConfig default_iwdt_cfg = {
  .load              = UM32_IWDT_LOAD_DEFAULT,
  .div               = UM32_IWDT_DIV_1,
  .stall             = true,
  .wwdt_cfg          = 0U,
  .wwdt_check_window = false,
  .ewi_cb            = NULL
};
#endif

#if UM32_WDG_USE_WWDT || defined(__DOXYGEN__)
/**
 * @brief   Default WWDT configuration (max timeout, safe window guard).
 */
static const WDGConfig default_wwdt_cfg = {
  .load              = 0U,
  .div               = 0U,
  .stall             = false,
  .wwdt_cfg          = UM32_WWDT_CFG_DEFAULT,
  .wwdt_check_window = true,
  .ewi_cb            = NULL
};
#endif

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
CH_IRQ_HANDLER(UM32_WWDT_HANDLER) {

  CH_IRQ_PROLOGUE();

  if (um32_wwdt_ack_ewi(WWDT)) {
    const WDGConfig *cfg = (const WDGConfig *)WDGD2.config;

    if ((WDGD2.state == HAL_DRV_STATE_READY) && (cfg != NULL) &&
        (cfg->ewi_cb != NULL)) {
      cfg->ewi_cb(&WDGD2);
    }
  }

  CH_IRQ_EPILOGUE();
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
  wdgObjectInit(&WDGD1);
  WDGD1.wdg  = IWDT;
  WDGD1.wwdt = NULL;
#endif
#if UM32_WDG_USE_WWDT
  wdgObjectInit(&WDGD2);
  WDGD2.wdg  = NULL;
  WDGD2.wwdt = WWDT;
#endif
}

/**
 * @brief   Configures and activates the WDG peripheral.
 *
 * @param[in,out] wdgp          Pointer to the WDG driver instance.
 * @return                      The operation status.
 *
 * @notapi
 */
msg_t wdg_lld_start(WDGDriver *wdgp) {
  const WDGConfig *config;

  chDbgCheck(wdgp != NULL);

  if (wdgp->config == NULL) {
    wdgp->config = wdg_lld_selcfg(wdgp, 0U);
    if (wdgp->config == NULL) {
      return HAL_RET_CONFIG_ERROR;
    }
  }

  config = (const WDGConfig *)wdgp->config;

#if UM32_WDG_USE_WWDT
  if (&WDGD2 == wdgp) {
    if (!um32_wwdt_is_valid_cfg(config->wwdt_cfg)) {
      return HAL_RET_CONFIG_ERROR;
    }

    chSysLock();
    rcmEnableWWDT();
    rcmResetWWDT();
    nvicClearPending(UM32_WWDT_NUMBER);
    if (config->ewi_cb != NULL) {
      nvicEnableVector(UM32_WWDT_NUMBER, UM32_WDG_WWDT_IRQ_PRIORITY);
    }
    else {
      nvicDisableVector(UM32_WWDT_NUMBER);
    }
    um32_wwdt_start_hw(wdgp->wwdt, config->wwdt_cfg, config->ewi_cb != NULL);
    chSysUnlock();

    return HAL_RET_SUCCESS;
  }
#endif

#if UM32_WDG_USE_IWDT
  if (&WDGD1 == wdgp) {
    chSysLock();
    pmuEnableIWDT();
    pmuResetIWDT();
    chSysUnlock();

    if (!um32_iwdt_configure_hw(wdgp->wdg,
                                config->div,
                                config->load,
                                config->stall)) {
      chSysLock();
      pmuResetIWDT();
      pmuDisableIWDT();
      chSysUnlock();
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
 * @param[in,out] wdgp          Pointer to the WDG driver instance.
 *
 * @notapi
 */
void wdg_lld_stop(WDGDriver *wdgp) {

  chDbgCheck(wdgp != NULL);

  if (wdgp->state != HAL_DRV_STATE_STOP) {
#if UM32_WDG_USE_WWDT
    if (&WDGD2 == wdgp) {
      chSysLock();
      nvicDisableVector(UM32_WWDT_NUMBER);
      nvicClearPending(UM32_WWDT_NUMBER);
      rcmResetWWDT();
      rcmDisableWWDT();
      chSysUnlock();
      return;
    }
#endif
#if UM32_WDG_USE_IWDT
    if (&WDGD1 == wdgp) {
      um32_iwdt_disarm_hw(wdgp->wdg);
      chSysLock();
      pmuResetIWDT();
      pmuDisableIWDT();
      chSysUnlock();
    }
#endif
  }
}

/**
 * @brief   Applies a configuration.
 *
 * @param[in,out] wdgp          Pointer to the WDG driver instance.
 * @param[in]     config        Pointer to the configuration structure.
 * @return                      The accepted configuration or @p NULL.
 *
 * @notapi
 */
const WDGConfig *wdg_lld_setcfg(WDGDriver *wdgp, const WDGConfig *config) {

  chDbgCheck(wdgp != NULL);

  if ((config == NULL) || (wdgp->state != HAL_DRV_STATE_STARTING)) {
    return NULL;
  }

#if UM32_WDG_USE_WWDT
  if ((&WDGD2 == wdgp) && !um32_wwdt_is_valid_cfg(config->wwdt_cfg)) {
    return NULL;
  }
#endif

  return config;
}

/**
 * @brief   Selects one of the predefined configurations.
 *
 * @param[in,out] wdgp          Pointer to the WDG driver instance.
 * @param[in]     cfgnum        Configuration selector.
 * @return                      The selected configuration or @p NULL.
 *
 * @notapi
 */
const WDGConfig *wdg_lld_selcfg(WDGDriver *wdgp, unsigned cfgnum) {

  chDbgCheck(wdgp != NULL);

  if (cfgnum == 0U) {
#if UM32_WDG_USE_IWDT
    if (&WDGD1 == wdgp) {
      return &default_iwdt_cfg;
    }
#endif
#if UM32_WDG_USE_WWDT
    if (&WDGD2 == wdgp) {
      return &default_wwdt_cfg;
    }
#endif
  }

  return NULL;
}

/**
 * @brief   Reloads WDG's counter.
 *
 * @param[in,out] wdgp          Pointer to the WDG driver instance.
 *
 * @notapi
 */
void wdg_lld_reset(WDGDriver *wdgp) {
  const WDGConfig *config;

  chDbgCheck(wdgp != NULL);
  config = (const WDGConfig *)wdgp->config;

#if UM32_WDG_USE_WWDT
  if (&WDGD2 == wdgp) {
    um32_wwdt_reload_hw(wdgp->wwdt,
                        (config != NULL) ? config->wwdt_check_window : true);
    return;
  }
#endif
#if UM32_WDG_USE_IWDT
  if (&WDGD1 == wdgp) {
    um32_iwdt_reload_hw(wdgp->wdg);
  }
#endif
}

#endif /* HAL_USE_WDG */

/** @} */
