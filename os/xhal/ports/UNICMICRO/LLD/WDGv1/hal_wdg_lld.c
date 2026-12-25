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
 * @brief   WDGD1 driver identifier.
 */
#if UM32_WDG_USE_IWDT || defined(__DOXYGEN__)
WDGDriver WDGD1;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Default watchdog configuration (~0.5 s at 32 kHz LSCLK).
 */
static const WDGConfig default_cfg = {
  .load  = UM32_IWDT_LOAD_DEFAULT,
  .div   = UM32_IWDT_DIV_1,
  .stall = true
};

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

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
  WDGD1.wdg = IWDT;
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

  config = (const WDGConfig *)wdgp->config;
  chDbgAssert(config != NULL, "config missing");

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
    um32_iwdt_disarm_hw(wdgp->wdg);
    chSysLock();
    pmuResetIWDT();
    pmuDisableIWDT();
    chSysUnlock();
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
  (void)wdgp;

  if (cfgnum == 0U) {
    return &default_cfg;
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

  chDbgCheck(wdgp != NULL);

  um32_iwdt_reload_hw(wdgp->wdg);
}

#endif /* HAL_USE_WDG */

/** @} */
