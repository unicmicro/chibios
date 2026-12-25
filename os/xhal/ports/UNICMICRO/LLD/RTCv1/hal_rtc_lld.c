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
 * @brief   UM324xF XHAL RTC low level driver source.
 *
 * @addtogroup HAL_RTC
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
 * @brief   RTC1 driver identifier.
 */
hal_rtc_driver_c RTCD1;

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Default XHAL RTC configuration.
 */
static const hal_rtc_config_t rtc_default_config = {
  .cr       = UM32_RTC_TRIM_INIT,
  .prer     = 32768U,
  .tampctrl = UM32_RTC_TAMPCTRL_INIT
};

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

/**
 * @brief   RTC Alarm 1 and Alarm 2 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_RTC_ALARM_HANDLER) {

  CH_IRQ_PROLOGUE();
  rtc_lld_serve_interrupt();
  CH_IRQ_EPILOGUE();
}

/**
 * @brief   RTC Tamper interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_RTC_TAMPER_HANDLER) {

  CH_IRQ_PROLOGUE();
  rtc_lld_serve_interrupt();
  CH_IRQ_EPILOGUE();
}

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Common RTC interrupt service routine.
 *
 * @notapi
 */
void rtc_lld_serve_interrupt(void) {
  rtceventflags_t flags = 0U;
  uint32_t sta;
  drv_cb_t cb;
  syssts_t sts;

  sts = chSysGetStatusAndLockX();
  sta = RTCD1.rtc->INTSTA & (RTC_INTSTA_ALM1_INT_STA |
                             RTC_INTSTA_ALM2_INT_STA |
                             RTC_INTSTA_TAMP_INT_STA);
  if (sta != 0U) {
    RTCD1.rtc->INTCLR = sta;
  }
  if ((sta & RTC_INTSTA_ALM1_INT_STA) != 0U) {
    flags |= RTC_FLAGS_ALARM_A;
  }
  if ((sta & RTC_INTSTA_ALM2_INT_STA) != 0U) {
    flags |= RTC_FLAGS_WAKEUP;
  }
  if ((sta & RTC_INTSTA_TAMP_INT_STA) != 0U) {
    flags |= RTC_FLAGS_TAMP1;
  }
  RTCD1.events |= flags;
  cb = RTCD1.cb;
  chSysRestoreStatusX(sts);

  if ((flags != 0U) && (cb != NULL)) {
    cb(&RTCD1);
  }
}

/**
 * @brief   Low level RTC driver initialization.
 *
 * @notapi
 */
void rtc_lld_init(void) {

  rtcObjectInit(&RTCD1);
  RTCD1.rtc     = RTC;
  RTCD1.dstflag = 0U;
}

/**
 * @brief   Configures and activates the RTC peripheral.
 *
 * @param[in,out] rtcp  pointer to a @p hal_rtc_driver_c instance
 * @return              The operation status.
 *
 * @notapi
 */
msg_t rtc_lld_start(hal_rtc_driver_c *rtcp) {
  const hal_rtc_config_t *cfg;

  cfg = (const hal_rtc_config_t *)rtcp->config;
  if (cfg == NULL) {
    cfg = rtc_lld_selcfg(rtcp, 0U);
  }
  if (cfg == NULL) {
    return HAL_RET_CONFIG_ERROR;
  }
  if (((cfg->cr & ~UM32_RTC_TRIM_MASK) != 0U) ||
      ((cfg->tampctrl & ~UM32_RTC_TAMPCTRL_MASK) != 0U)) {
    return HAL_RET_CONFIG_ERROR;
  }
  rtcp->config = cfg;

  chSysLock();
  um32_rtc_enable_domain(UM32_RTC_USE_XTL == TRUE);
  um32_rtc_ensure_valid_reset_state(rtcp->rtc);

  rtcp->rtc->TRIM     = cfg->cr & UM32_RTC_TRIM_MASK;
  rtcp->rtc->TAMPCTRL = cfg->tampctrl & UM32_RTC_TAMPCTRL_MASK;
  if ((cfg->tampctrl & RTC_TAMPCTRL_TAMP_EN) != 0U) {
    rtcp->rtc->INTCLR = RTC_INTCLR_TAMP_INT_CLR;
    rtcp->rtc->INTEN |= RTC_INTEN_TAMP_INT_EN;
  }
  else {
    rtcp->rtc->INTEN &= ~RTC_INTEN_TAMP_INT_EN;
  }
  rtcp->events = 0U;
  nvicEnableVector(UM32_RTC_ALARM_NUMBER, UM32_RTC_IRQ_PRIORITY);
  nvicEnableVector(UM32_RTC_TAMPER_NUMBER, UM32_RTC_IRQ_PRIORITY);
  chSysUnlock();

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates RTC interrupt generation while preserving BBU calendar.
 *
 * @param[in,out] rtcp  pointer to a @p hal_rtc_driver_c instance
 *
 * @notapi
 */
void rtc_lld_stop(hal_rtc_driver_c *rtcp) {

  chSysLock();
  nvicDisableVector(UM32_RTC_ALARM_NUMBER);
  nvicDisableVector(UM32_RTC_TAMPER_NUMBER);
  rtcp->rtc->INTEN = 0U;
  rtcp->rtc->INTCLR = RTC_INTCLR_ALM1_INT_CLR |
                      RTC_INTCLR_ALM2_INT_CLR |
                      RTC_INTCLR_TAMP_INT_CLR;
  nvicClearPending(UM32_RTC_ALARM_NUMBER);
  nvicClearPending(UM32_RTC_TAMPER_NUMBER);
  rtcp->cb     = NULL;
  rtcp->events = 0U;
  chSysUnlock();
}

/**
 * @brief   Applies a runtime RTC configuration pointer.
 */
const hal_rtc_config_t *rtc_lld_setcfg(hal_rtc_driver_c *rtcp,
                                       const hal_rtc_config_t *config) {

  (void)rtcp;

  if (config == NULL) {
    return rtc_lld_selcfg(rtcp, 0U);
  }
  if (((config->cr & ~UM32_RTC_TRIM_MASK) != 0U) ||
      ((config->tampctrl & ~UM32_RTC_TAMPCTRL_MASK) != 0U)) {
    return NULL;
  }
  return config;
}

/**
 * @brief   Selects one of the predefined RTC configurations.
 */
const hal_rtc_config_t *rtc_lld_selcfg(hal_rtc_driver_c *rtcp,
                                       unsigned cfgnum) {

  (void)rtcp;

  if (cfgnum != 0U) {
    return NULL;
  }
  return &rtc_default_config;
}

/**
 * @brief   Notification hook on callback change.
 */
void rtc_lld_set_callback(hal_rtc_driver_c *rtcp, drv_cb_t cb) {

  (void)rtcp;
  (void)cb;
}

/**
 * @brief   Sets the broken-down calendar date and time.
 */
msg_t rtc_lld_set_datetime(hal_rtc_driver_c *rtcp,
                           const rtc_datetime_t *timespec) {
  uint32_t civil_year = (uint32_t)timespec->year + RTC_BASE_YEAR;
  uint32_t time_reg, date_reg;
  syssts_t sts;

  if ((civil_year < 2000U) || (civil_year > 2199U)) {
    return HAL_RET_CONFIG_ERROR;
  }

  um32_rtc_encode_calendar(timespec->year, timespec->month,
                           timespec->day, timespec->dayofweek,
                           timespec->millisecond,
                           &time_reg, &date_reg);

  sts = chSysGetStatusAndLockX();
  um32_rtc_write_calendar(rtcp->rtc, time_reg, date_reg);
  rtcp->dstflag = timespec->dstflag;
  chSysRestoreStatusX(sts);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Reads the broken-down calendar date and time from one latch.
 */
msg_t rtc_lld_get_datetime(hal_rtc_driver_c *rtcp,
                           rtc_datetime_t *timespec) {
  uint32_t time_reg, date_reg;
  uint32_t year, month, day, wday, msec;
  uint8_t dst;
  syssts_t sts;

  sts = chSysGetStatusAndLockX();
  um32_rtc_latch_read(rtcp->rtc, &time_reg, &date_reg);
  dst = rtcp->dstflag;
  chSysRestoreStatusX(sts);

  um32_rtc_decode_calendar(time_reg, date_reg,
                           &year, &month, &day, &wday, &msec);
  timespec->year        = (uint16_t)year;
  timespec->month       = (uint8_t)month;
  timespec->day         = (uint8_t)day;
  timespec->dayofweek   = (uint8_t)wday;
  timespec->dstflag     = dst;
  timespec->millisecond = msec;

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Programs or disables Alarm 1.
 */
msg_t rtc_lld_set_alarm(hal_rtc_driver_c *rtcp,
                        rtcalarm_t alarm,
                        const rtc_alarm_t *alarmspec) {
  syssts_t sts;
  bool ok = true;

  if (alarm >= RTC_ALARMS) {
    return HAL_RET_CONFIG_ERROR;
  }

  sts = chSysGetStatusAndLockX();
  if (alarmspec != NULL) {
    ok = um32_rtc_program_alarm1(rtcp->rtc, alarmspec->alrmr);
  }
  else {
    um32_rtc_disable_alarm1(rtcp->rtc);
  }
  chSysRestoreStatusX(sts);

  return ok ? HAL_RET_SUCCESS : HAL_RET_CONFIG_ERROR;
}

/**
 * @brief   Reads current Alarm 1 configuration.
 */
msg_t rtc_lld_get_alarm(hal_rtc_driver_c *rtcp,
                        rtcalarm_t alarm,
                        rtc_alarm_t *alarmspec) {
  syssts_t sts;

  if (alarm >= RTC_ALARMS) {
    return HAL_RET_CONFIG_ERROR;
  }

  sts = chSysGetStatusAndLockX();
  alarmspec->alrmr = um32_rtc_read_alarm1(rtcp->rtc);
  chSysRestoreStatusX(sts);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Programs or disables periodic wakeup via Hardware Alarm 2.
 */
msg_t rtc_lld_set_periodic_wakeup(hal_rtc_driver_c *rtcp,
                                  const rtc_wakeup_t *wakeupspec) {
  syssts_t sts;

  if ((wakeupspec != NULL) && (wakeupspec->wutr > UM32_RTC_WAKEUP_1MIN)) {
    return HAL_RET_CONFIG_ERROR;
  }

  sts = chSysGetStatusAndLockX();
  rtcp->rtc->INTEN       &= ~RTC_INTEN_ALM2_INT_EN;
  rtcp->rtc->ALM2SETTING &= ~RTC_ALM2SETTING_ALM2_EN;
  rtcp->rtc->INTCLR       = RTC_INTCLR_ALM2_INT_CLR;

  if ((wakeupspec != NULL) && (wakeupspec->wutr != UM32_RTC_WAKEUP_OFF)) {
    rtcp->rtc->ALM2SETTING = (wakeupspec->wutr &
                              RTC_ALM2SETTING_ALM2_SETTING) |
                             RTC_ALM2SETTING_ALM2_EN;
    rtcp->rtc->INTEN |= RTC_INTEN_ALM2_INT_EN;
  }
  chSysRestoreStatusX(sts);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Reads current Hardware Alarm 2 periodic wakeup configuration.
 */
msg_t rtc_lld_get_periodic_wakeup(hal_rtc_driver_c *rtcp,
                                  rtc_wakeup_t *wakeupspec) {
  syssts_t sts;

  sts = chSysGetStatusAndLockX();
  wakeupspec->wutr = rtcp->rtc->ALM2SETTING & RTC_ALM2SETTING_ALM2_SETTING;
  chSysRestoreStatusX(sts);

  return HAL_RET_SUCCESS;
}

#endif /* HAL_USE_RTC == TRUE */

/** @} */
