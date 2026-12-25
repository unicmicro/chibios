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
 * @file    RTCv1/hal_rtc_lld.h
 * @brief   UM324xF XHAL RTC low level driver header.
 *
 * @addtogroup HAL_RTC
 * @{
 */

#ifndef HAL_RTC_LLD_H
#define HAL_RTC_LLD_H

#if (HAL_USE_RTC == TRUE) || defined(__DOXYGEN__)

#include "um32_rtc.h"

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

#define RTC_ALARMS                          1U
#define RTC_SUPPORTS_PERIODIC_WAKEUP        TRUE

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    UM324xF RTC configuration options
 * @{
 */
/**
 * @brief   Selects external 32.768 kHz XTL oscillator for the BBU domain.
 */
#if !defined(UM32_RTC_USE_XTL) || defined(__DOXYGEN__)
#define UM32_RTC_USE_XTL                    FALSE
#endif

/**
 * @brief   Initial @p RTC_TRIM oscillator calibration value.
 */
#if !defined(UM32_RTC_TRIM_INIT) || defined(__DOXYGEN__)
#define UM32_RTC_TRIM_INIT                  0U
#endif

/**
 * @brief   Initial @p RTC_TAMPCTRL tamper detector configuration value.
 */
#if !defined(UM32_RTC_TAMPCTRL_INIT) || defined(__DOXYGEN__)
#define UM32_RTC_TAMPCTRL_INIT              UM32_RTC_TAMPCTRL_RESET
#endif

/**
 * @brief   RTC Alarm and Tamper interrupt priority level setting.
 */
#if !defined(UM32_RTC_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_RTC_IRQ_PRIORITY               14
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if !UM32_HAS_RTC
#error "RTC not present in the selected device"
#endif

#if !CH_IRQ_IS_VALID_PRIORITY(UM32_RTC_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to RTC"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Low level fields of the XHAL RTC configuration structure.
 * @note    Generated @p hal_rtc_config maps @p cr to @p RTC_TRIM and may also
 *          configure @p tampctrl for @p RTC_TAMPCTRL.
 */
#define rtc_lld_config_fields                                               \
  uint32_t                  tampctrl

/**
 * @brief   Low level fields of the XHAL RTC driver structure.
 */
#define rtc_lld_driver_fields                                               \
  RTC_TypeDef               *rtc;                                           \
  uint8_t                   dstflag

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#ifdef __cplusplus
extern "C" {
#endif
  msg_t rtc_lld_set_periodic_wakeup(hal_rtc_driver_c *rtcp,
                                    const rtc_wakeup_t *wakeupspec);
  msg_t rtc_lld_get_periodic_wakeup(hal_rtc_driver_c *rtcp,
                                    rtc_wakeup_t *wakeupspec);
  void rtc_lld_init(void);
  msg_t rtc_lld_start(hal_rtc_driver_c *rtcp);
  void rtc_lld_stop(hal_rtc_driver_c *rtcp);
  const hal_rtc_config_t *rtc_lld_setcfg(hal_rtc_driver_c *rtcp,
                                         const hal_rtc_config_t *config);
  const hal_rtc_config_t *rtc_lld_selcfg(hal_rtc_driver_c *rtcp,
                                         unsigned cfgnum);
  void rtc_lld_set_callback(hal_rtc_driver_c *rtcp, drv_cb_t cb);
  void rtc_lld_serve_interrupt(void);
  msg_t rtc_lld_set_datetime(hal_rtc_driver_c *rtcp,
                             const rtc_datetime_t *timespec);
  msg_t rtc_lld_get_datetime(hal_rtc_driver_c *rtcp,
                             rtc_datetime_t *timespec);
  msg_t rtc_lld_set_alarm(hal_rtc_driver_c *rtcp,
                          rtcalarm_t alarm,
                          const rtc_alarm_t *alarmspec);
  msg_t rtc_lld_get_alarm(hal_rtc_driver_c *rtcp,
                          rtcalarm_t alarm,
                          rtc_alarm_t *alarmspec);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_RTC == TRUE */

#endif /* HAL_RTC_LLD_H */

/** @} */
