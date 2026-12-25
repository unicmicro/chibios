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
 * @file    RTCv1/hal_rtc_lld.c
 * @brief   UM324xF Classic HAL RTC low level driver code.
 *
 * @addtogroup RTC
 * @{
 */

#include "hal.h"

#if (HAL_USE_RTC == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   RTC driver identifier.
 */
RTCDriver RTCD1;

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

static size_t rtc_ps_getsize(void *instance) {

  (void)instance;

  return (size_t)UM32_RTC_STORAGE_SIZE;
}

static ps_error_t rtc_ps_read(void *instance,
                              ps_offset_t offset,
                              size_t n,
                              uint8_t *rp) {
  volatile uint32_t *bkpr = &((RTCDriver *)instance)->rtc->BKREG[0];
  size_t i;

  osalDbgCheck((instance != NULL) && (rp != NULL));
  osalDbgCheck((n > 0U) && (n <= UM32_RTC_STORAGE_SIZE));
  osalDbgCheck((offset < UM32_RTC_STORAGE_SIZE) &&
               (((size_t)offset + n) <= UM32_RTC_STORAGE_SIZE));

  for (i = 0U; i < n; i++) {
    size_t pos   = (size_t)offset + i;
    size_t index = pos / sizeof (uint32_t);
    size_t shift = (pos % sizeof (uint32_t)) * 8U;

    *rp++ = (uint8_t)(bkpr[index] >> shift);
  }

  return PS_NO_ERROR;
}

static ps_error_t rtc_ps_write(void *instance,
                               ps_offset_t offset,
                               size_t n,
                               const uint8_t *wp) {
  volatile uint32_t *bkpr = &((RTCDriver *)instance)->rtc->BKREG[0];
  syssts_t sts;
  size_t i;

  osalDbgCheck((instance != NULL) && (wp != NULL));
  osalDbgCheck((n > 0U) && (n <= UM32_RTC_STORAGE_SIZE));
  osalDbgCheck((offset < UM32_RTC_STORAGE_SIZE) &&
               (((size_t)offset + n) <= UM32_RTC_STORAGE_SIZE));

  sts = osalSysGetStatusAndLockX();
  for (i = 0U; i < n; i++) {
    size_t pos      = (size_t)offset + i;
    size_t index    = pos / sizeof (uint32_t);
    size_t shift    = (pos % sizeof (uint32_t)) * 8U;
    uint32_t regval = bkpr[index];

    regval &= ~(0xFFUL << shift);
    regval |= (uint32_t)(*wp++) << shift;
    bkpr[index] = regval;
  }
  osalSysRestoreStatusX(sts);

  return PS_NO_ERROR;
}

/**
 * @brief   VMT for the RTC persistent backup storage interface.
 */
struct RTCDriverVMT _rtc_lld_vmt = {
  (size_t)0,
  rtc_ps_getsize,
  rtc_ps_read,
  rtc_ps_write
};

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

/**
 * @brief   RTC Alarm 1 and Alarm 2 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_RTC_ALARM_HANDLER) {
  uint32_t sta;
  rtccb_t cb;

  OSAL_IRQ_PROLOGUE();

  sta = RTCD1.rtc->INTSTA & (RTC_INTSTA_ALM1_INT_STA |
                             RTC_INTSTA_ALM2_INT_STA);
  if (sta != 0U) {
    RTCD1.rtc->INTCLR = sta;
  }

  cb = RTCD1.callback;
  if (cb != NULL) {
    if ((sta & RTC_INTSTA_ALM1_INT_STA) != 0U) {
      cb(&RTCD1, RTC_EVENT_ALARM_A);
    }
    if ((sta & RTC_INTSTA_ALM2_INT_STA) != 0U) {
      cb(&RTCD1, RTC_EVENT_WAKEUP);
    }
  }

  OSAL_IRQ_EPILOGUE();
}

/**
 * @brief   RTC Tamper interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_RTC_TAMPER_HANDLER) {
  uint32_t sta;
  rtccb_t cb;

  OSAL_IRQ_PROLOGUE();

  sta = RTCD1.rtc->INTSTA & RTC_INTSTA_TAMP_INT_STA;
  if (sta != 0U) {
    RTCD1.rtc->INTCLR = RTC_INTCLR_TAMP_INT_CLR;
  }

  cb = RTCD1.callback;
  if ((cb != NULL) && (sta != 0U)) {
    cb(&RTCD1, RTC_EVENT_TAMP1);
  }

  OSAL_IRQ_EPILOGUE();
}

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Enable access to RTC registers and initialize RTCD1.
 *
 * @notapi
 */
void rtc_lld_init(void) {

  rtcObjectInit(&RTCD1);
  RTCD1.rtc      = RTC;
  RTCD1.callback = NULL;
  RTCD1.dstflag  = 0U;

  um32_rtc_enable_domain(UM32_RTC_USE_XTL == TRUE);
  um32_rtc_ensure_valid_reset_state(RTCD1.rtc);

  RTCD1.rtc->TRIM     = UM32_RTC_TRIM_INIT & UM32_RTC_TRIM_MASK;
  RTCD1.rtc->TAMPCTRL = UM32_RTC_TAMPCTRL_INIT & UM32_RTC_TAMPCTRL_MASK;
  if ((UM32_RTC_TAMPCTRL_INIT & RTC_TAMPCTRL_TAMP_EN) != 0U) {
    RTCD1.rtc->INTCLR = RTC_INTCLR_TAMP_INT_CLR;
    RTCD1.rtc->INTEN |= RTC_INTEN_TAMP_INT_EN;
  }

  nvicEnableVector(UM32_RTC_ALARM_NUMBER, UM32_RTC_IRQ_PRIORITY);
  nvicEnableVector(UM32_RTC_TAMPER_NUMBER, UM32_RTC_IRQ_PRIORITY);
}

/**
 * @brief   Sets current time inside one coherent @p WRSTA/WRSTP window.
 *
 * @param[in] rtcp      pointer to RTC driver structure
 * @param[in] timespec  pointer to a @p RTCDateTime structure
 *
 * @notapi
 */
void rtc_lld_set_time(RTCDriver *rtcp, const RTCDateTime *timespec) {
  uint32_t time_reg, date_reg;
  syssts_t sts;

  um32_rtc_encode_calendar(timespec->year, timespec->month,
                           timespec->day, timespec->dayofweek,
                           timespec->millisecond,
                           &time_reg, &date_reg);

  sts = osalSysGetStatusAndLockX();
  um32_rtc_write_calendar(rtcp->rtc, time_reg, date_reg);
  rtcp->dstflag = (uint8_t)timespec->dstflag;
  osalSysRestoreStatusX(sts);
}

/**
 * @brief   Gets current time from one coherent @p RDSTA/RDSTP latch.
 *
 * @param[in] rtcp      pointer to RTC driver structure
 * @param[out] timespec pointer to a @p RTCDateTime structure
 *
 * @notapi
 */
void rtc_lld_get_time(RTCDriver *rtcp, RTCDateTime *timespec) {
  uint32_t time_reg, date_reg;
  uint32_t year, month, day, wday, msec;
  uint8_t dst;
  syssts_t sts;

  sts = osalSysGetStatusAndLockX();
  um32_rtc_latch_read(rtcp->rtc, &time_reg, &date_reg);
  dst = rtcp->dstflag;
  osalSysRestoreStatusX(sts);

  um32_rtc_decode_calendar(time_reg, date_reg,
                           &year, &month, &day, &wday, &msec);
  timespec->year        = year;
  timespec->month       = month;
  timespec->day         = day;
  timespec->dayofweek   = wday;
  timespec->dstflag     = dst;
  timespec->millisecond = msec;
}

/**
 * @brief   Sets or disables Alarm 1.
 *
 * @param[in] rtcp      pointer to RTC driver structure
 * @param[in] alarm     alarm identifier (0)
 * @param[in] alarmspec pointer to a @p RTCAlarm structure or @p NULL
 *
 * @notapi
 */
void rtc_lld_set_alarm(RTCDriver *rtcp,
                       rtcalarm_t alarm,
                       const RTCAlarm *alarmspec) {
  syssts_t sts;

  (void)alarm;

  sts = osalSysGetStatusAndLockX();
  if (alarmspec != NULL) {
    bool ok = um32_rtc_program_alarm1(rtcp->rtc, alarmspec->alrmr);

    osalDbgAssert(ok, "invalid RTC alarm configuration");
    (void)ok;
  }
  else {
    um32_rtc_disable_alarm1(rtcp->rtc);
  }
  osalSysRestoreStatusX(sts);
}

/**
 * @brief   Gets current Alarm 1 configuration.
 *
 * @param[in] rtcp       pointer to RTC driver structure
 * @param[in] alarm      alarm identifier (0)
 * @param[out] alarmspec pointer to a @p RTCAlarm structure
 *
 * @notapi
 */
void rtc_lld_get_alarm(RTCDriver *rtcp,
                       rtcalarm_t alarm,
                       RTCAlarm *alarmspec) {
  syssts_t sts;

  (void)alarm;

  sts = osalSysGetStatusAndLockX();
  alarmspec->alrmr = um32_rtc_read_alarm1(rtcp->rtc);
  osalSysRestoreStatusX(sts);
}

/**
 * @brief   Enables or disables RTC event callbacks.
 *
 * @param[in] rtcp      pointer to RTC driver structure
 * @param[in] callback  callback function pointer or @p NULL
 *
 * @notapi
 */
void rtc_lld_set_callback(RTCDriver *rtcp, rtccb_t callback) {
  syssts_t sts;

  sts = osalSysGetStatusAndLockX();
  rtcp->callback = callback;
  osalSysRestoreStatusX(sts);
}

/**
 * @brief   Programs or disables periodic wakeup via Hardware Alarm 2.
 *
 * @param[in] rtcp       pointer to RTC driver structure
 * @param[in] wakeupspec pointer to a @p RTCWakeup structure or @p NULL
 *
 * @api
 */
void rtcUM32SetPeriodicWakeup(RTCDriver *rtcp, const RTCWakeup *wakeupspec) {
  syssts_t sts;

  osalDbgCheck(rtcp != NULL);

  sts = osalSysGetStatusAndLockX();
  rtcp->rtc->INTEN       &= ~RTC_INTEN_ALM2_INT_EN;
  rtcp->rtc->ALM2SETTING &= ~RTC_ALM2SETTING_ALM2_EN;
  rtcp->rtc->INTCLR       = RTC_INTCLR_ALM2_INT_CLR;

  if ((wakeupspec != NULL) && (wakeupspec->wutr != UM32_RTC_WAKEUP_OFF)) {
    osalDbgAssert(wakeupspec->wutr <= UM32_RTC_WAKEUP_1MIN,
                  "invalid RTC wakeup period");
    rtcp->rtc->ALM2SETTING = (wakeupspec->wutr &
                              RTC_ALM2SETTING_ALM2_SETTING) |
                             RTC_ALM2SETTING_ALM2_EN;
    rtcp->rtc->INTEN |= RTC_INTEN_ALM2_INT_EN;
  }
  osalSysRestoreStatusX(sts);
}

/**
 * @brief   Reads current Hardware Alarm 2 periodic wakeup configuration.
 *
 * @param[in] rtcp        pointer to RTC driver structure
 * @param[out] wakeupspec pointer to a @p RTCWakeup structure
 *
 * @api
 */
void rtcUM32GetPeriodicWakeup(RTCDriver *rtcp, RTCWakeup *wakeupspec) {
  syssts_t sts;

  osalDbgCheck((rtcp != NULL) && (wakeupspec != NULL));

  sts = osalSysGetStatusAndLockX();
  wakeupspec->wutr = rtcp->rtc->ALM2SETTING & RTC_ALM2SETTING_ALM2_SETTING;
  osalSysRestoreStatusX(sts);
}

#endif /* HAL_USE_RTC == TRUE */

/** @} */
