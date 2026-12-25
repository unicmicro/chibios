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
 * @brief   UM324xF Classic HAL RTC low level driver header.
 *
 * @addtogroup RTC
 * @{
 */

#ifndef HAL_RTC_LLD_H
#define HAL_RTC_LLD_H

#if (HAL_USE_RTC == TRUE) || defined(__DOXYGEN__)

#include "um32_rtc.h"

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @name    Implementation capabilities
 * @{
 */
#define RTC_SUPPORTS_CALLBACKS              TRUE
#define RTC_ALARMS                          1
#define RTC_HAS_STORAGE                     TRUE
/** @} */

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

#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_RTC_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to RTC"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Type of an RTC event.
 */
typedef enum {
  RTC_EVENT_ALARM_A = 0,
  RTC_EVENT_TAMP1   = 1,
  RTC_EVENT_WAKEUP  = 2
} rtcevent_t;

/**
 * @brief   Type of a generic RTC callback.
 */
typedef void (*rtccb_t)(RTCDriver *rtcp, rtcevent_t event);

/**
 * @brief   Type of a structure representing an RTC alarm time stamp.
 * @details Encoded with @p UM32_RTC_ALRM1().
 */
typedef struct hal_rtc_alarm {
  uint32_t                  alrmr;
} RTCAlarm;

/**
 * @brief   Type of a periodic wakeup specification (Alarm 2 period code 0..9).
 */
typedef struct hal_rtc_wakeup {
  uint32_t                  wutr;
} RTCWakeup;

/**
 * @brief   Implementation-specific @p RTCDriver fields.
 */
#define rtc_lld_driver_fields                                               \
  RTC_TypeDef               *rtc;                                           \
  rtccb_t                   callback;                                       \
  uint8_t                   dstflag;

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#ifdef __cplusplus
extern "C" {
#endif
  void rtc_lld_init(void);
  void rtc_lld_set_time(RTCDriver *rtcp, const RTCDateTime *timespec);
  void rtc_lld_get_time(RTCDriver *rtcp, RTCDateTime *timespec);
  void rtc_lld_set_callback(RTCDriver *rtcp, rtccb_t callback);
  void rtc_lld_set_alarm(RTCDriver *rtcp,
                         rtcalarm_t alarm,
                         const RTCAlarm *alarmspec);
  void rtc_lld_get_alarm(RTCDriver *rtcp,
                         rtcalarm_t alarm,
                         RTCAlarm *alarmspec);
  void rtcUM32SetPeriodicWakeup(RTCDriver *rtcp, const RTCWakeup *wakeupspec);
  void rtcUM32GetPeriodicWakeup(RTCDriver *rtcp, RTCWakeup *wakeupspec);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_RTC == TRUE */

#endif /* HAL_RTC_LLD_H */

/** @} */
