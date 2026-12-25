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
 * @file    WDGv1/hal_wdg_lld.h
 * @brief   UM324xF WDG subsystem low level driver header.
 *
 * @addtogroup WDG
 * @{
 */

#ifndef HAL_WDG_LLD_H
#define HAL_WDG_LLD_H

#if HAL_USE_WDG || defined(__DOXYGEN__)

#include "um32_iwdt.h"
#include "um32_wwdt.h"

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    UM324xF configuration options
 * @{
 */
/**
 * @brief   IWDT driver enable switch.
 * @details If set to @p TRUE the support for @p WDGD1 (IWDT) is included.
 * @note    The default is @p FALSE.
 */
#if !defined(UM32_WDG_USE_IWDT) || defined(__DOXYGEN__)
#define UM32_WDG_USE_IWDT                   FALSE
#endif

/**
 * @brief   WWDT driver enable switch.
 * @details If set to @p TRUE the support for @p WDGD2 (WWDT) is included.
 * @note    The default is @p FALSE.
 */
#if !defined(UM32_WDG_USE_WWDT) || defined(__DOXYGEN__)
#define UM32_WDG_USE_WWDT                   FALSE
#endif

/**
 * @brief   WWDT early-warning interrupt priority level setting.
 */
#if !defined(UM32_WDG_WWDT_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_WDG_WWDT_IRQ_PRIORITY          4
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if UM32_WDG_USE_IWDT && !UM32_HAS_IWDT
#error "IWDT not present in the selected device"
#endif

#if UM32_WDG_USE_WWDT && !UM32_HAS_WWDT
#error "WWDT not present in the selected device"
#endif

#if !UM32_WDG_USE_IWDT && !UM32_WDG_USE_WWDT
#error "WDG driver activated but no WDG peripheral assigned"
#endif

#if UM32_WDG_USE_WWDT &&                                                    \
    !CH_IRQ_IS_VALID_KERNEL_PRIORITY(UM32_WDG_WWDT_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to WWDT"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Type of a WWDT 75% early-warning callback.
 */
typedef void (*um32_wdg_cb_t)(WDGDriver *wdgp);

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Low level fields of the WDG driver structure.
 */
#define wdg_lld_driver_fields                                               \
  IWDT_TypeDef              *wdg;                                           \
  WWDT_TypeDef              *wwdt

/**
 * @brief   Low level fields of the WDG configuration structure.
 */
#define wdg_lld_config_fields                                               \
  uint32_t                  load;                                           \
  uint16_t                  div;                                            \
  bool                      stall;                                          \
  uint8_t                   wwdt_cfg;                                       \
  bool                      wwdt_check_window;                              \
  um32_wdg_cb_t             ewi_cb

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if UM32_WDG_USE_IWDT && !defined(__DOXYGEN__)
extern WDGDriver WDGD1;
#endif

#if UM32_WDG_USE_WWDT && !defined(__DOXYGEN__)
extern WDGDriver WDGD2;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void wdg_lld_init(void);
  msg_t wdg_lld_start(WDGDriver *wdgp);
  void wdg_lld_stop(WDGDriver *wdgp);
  const WDGConfig *wdg_lld_setcfg(WDGDriver *wdgp, const WDGConfig *config);
  const WDGConfig *wdg_lld_selcfg(WDGDriver *wdgp, unsigned cfgnum);
  void wdg_lld_reset(WDGDriver *wdgp);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_WDG */

#endif /* HAL_WDG_LLD_H */

/** @} */
