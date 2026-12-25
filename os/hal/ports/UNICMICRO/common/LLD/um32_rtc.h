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
 * @file    common/LLD/um32_rtc.h
 * @brief   UM324xF BBU RTC register helpers shared by HAL and XHAL.
 *
 * @addtogroup RTC
 * @{
 */

#ifndef UM32_RTC_H
#define UM32_RTC_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Size in bytes of the 20 battery-backed 32-bit registers.
 */
#define UM32_RTC_STORAGE_SIZE               80U

/**
 * @brief   Default RTC_DATE power-on reset value (2000-01-01, Saturday).
 */
#define UM32_RTC_DEFAULT_DATE               0x80010106U

/**
 * @brief   Default RTC_TAMPCTRL reset value (6 ms debounce, detector off).
 */
#define UM32_RTC_TAMPCTRL_RESET             0x00000030U

/**
 * @brief   Bounded poll budget for 32.768 kHz XTL crystal startup.
 */
#define UM32_RTC_XTL_POLLS                  20000000U

/**
 * @brief   Writable mask for @p RTC_TIME and @p RTC_DATE inside WRSTA/WRSTP.
 */
#define UM32_RTC_TIME_WR_MASK               (RTC_TIME_HOUR12_24 |           \
                                             RTC_TIME_H20_PA    |           \
                                             RTC_TIME_HOUR19    |           \
                                             RTC_TIME_MINUTE    |           \
                                             RTC_TIME_SECOND)
#define UM32_RTC_DATE_WR_MASK               (RTC_DATE_CENTURY |             \
                                             RTC_DATE_YEAR    |             \
                                             RTC_DATE_MONTH   |             \
                                             RTC_DATE_DAY     |             \
                                             RTC_DATE_WEEK)

/**
 * @brief   Writable mask for @p RTC_TRIM and @p RTC_TAMPCTRL.
 */
#define UM32_RTC_TRIM_MASK                  (RTC_TRIM_TRIM_VALUE |          \
                                             RTC_TRIM_TRIM_MODE  |          \
                                             RTC_TRIM_TRIM_EN    |          \
                                             RTC_TRIM_VLD_MODE   |          \
                                             RTC_TRIM_VLD_EN)
#define UM32_RTC_TAMPCTRL_MASK              (RTC_TAMPCTRL_TAMP_EN   |       \
                                             RTC_TAMPCTRL_TAMP_EDGE |       \
                                             RTC_TAMPCTRL_TAMP_DBNC)

/**
 * @name    Compact 32-bit Alarm 1 encoding helpers for @p alrmr
 * @details Encodes second (bits 5:0), minute (bits 11:6), 24-hour (bits
 *          16:12), day-of-month 1..31 (bits 21:17), weekday 0..6 where
 *          0 = Sunday (bits 24:22), and active match-condition flags (bits
 *          29:25).
 * @{
 */
#define UM32_RTC_ALRM1_COND_SEC             (1U << 25U)
#define UM32_RTC_ALRM1_COND_MIN             (1U << 26U)
#define UM32_RTC_ALRM1_COND_HOUR            (1U << 27U)
#define UM32_RTC_ALRM1_COND_WEEK            (1U << 28U)
#define UM32_RTC_ALRM1_COND_DAY             (1U << 29U)
#define UM32_RTC_ALRM1_COND_ALL             (UM32_RTC_ALRM1_COND_SEC  |     \
                                             UM32_RTC_ALRM1_COND_MIN  |     \
                                             UM32_RTC_ALRM1_COND_HOUR |     \
                                             UM32_RTC_ALRM1_COND_WEEK |     \
                                             UM32_RTC_ALRM1_COND_DAY)

#define UM32_RTC_ALRM1(cond, wday, day, hour, min, sec)                     \
  (((uint32_t)(cond) & UM32_RTC_ALRM1_COND_ALL) |                           \
   (((uint32_t)(wday) & 0x07U) << 22U) |                                    \
   (((uint32_t)(day)  & 0x1FU) << 17U) |                                    \
   (((uint32_t)(hour) & 0x1FU) << 12U) |                                    \
   (((uint32_t)(min)  & 0x3FU) << 6U)  |                                    \
   ((uint32_t)(sec)   & 0x3FU))
/** @} */

/**
 * @name    Periodic wakeup (Alarm 2) period codes for @p wutr
 * @{
 */
#define UM32_RTC_WAKEUP_OFF                 0U
#define UM32_RTC_WAKEUP_1S                  1U
#define UM32_RTC_WAKEUP_500MS               2U
#define UM32_RTC_WAKEUP_250MS               3U
#define UM32_RTC_WAKEUP_125MS               4U
#define UM32_RTC_WAKEUP_62P5MS              5U
#define UM32_RTC_WAKEUP_31P25MS             6U
#define UM32_RTC_WAKEUP_15P625MS            7U
#define UM32_RTC_WAKEUP_7P8125MS            8U
#define UM32_RTC_WAKEUP_1MIN                9U
/** @} */

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Converts a binary value (0..99) to 2-digit BCD.
 */
static inline uint32_t um32_rtc_bin2bcd(uint32_t val) {

  return ((val / 10U) << 4U) | (val % 10U);
}

/**
 * @brief   Converts a 2-digit BCD byte to binary (0..99).
 */
static inline uint32_t um32_rtc_bcd2bin(uint32_t bcd) {

  return (((bcd >> 4U) & 0x0FU) * 10U) + (bcd & 0x0FU);
}

/**
 * @brief   Ensures the 32 kHz RTC clock source and BBU access are active.
 *
 * @param[in] use_xtl   @p true to start and select the external 32.768 kHz XTL
 *
 * @notapi
 */
static inline void um32_rtc_enable_domain(bool use_xtl) {
  bool was_unlocked = ((PMU->CPR & PMU_CPR_CONFIGEN) != 0U);

  PMU->CPR = UM32_PMU_UNLOCK_KEY;

  /* Keep internal 32 kHz RCL enabled as startup and CSS fallback clock.*/
  PMU->RCLCR &= ~PMU_RCLCR_RCL_PD;

  if (use_xtl && ((PMU->XTLCR & PMU_XTLCR_LSCLK_SEL) == 0U)) {
    uint32_t polls = UM32_RTC_XTL_POLLS;

    PMU->XTLCR |= PMU_XTLCR_XTL_EN;
    while (((RCM->CIFR & RCM_CIFR_LSERDYF) == 0U) && (polls > 0U)) {
      polls--;
    }
    if ((RCM->CIFR & RCM_CIFR_LSERDYF) != 0U) {
      PMU->XTLCR |= PMU_XTLCR_LSCLK_SEL;
      PMU->SASR  |= PMU_SASR_XTL_DT_EN;
    }
  }

  PMU->FCCR |= PMU_FCCR_RTCEN;
  (void)PMU->FCCR;
  PMU->FRCR &= ~PMU_FRCR_RTCRST;
  (void)PMU->FRCR;
  PMU->SASR |= PMU_SASR_BAT_SEL;
  (void)PMU->SASR;

  if (!was_unlocked) {
    PMU->CPR = UM32_PMU_LOCK_KEY;
  }
}

/**
 * @brief   Latches and reads @p RTC_TIME and @p RTC_DATE in one snapshot.
 */
static inline void um32_rtc_latch_read(RTC_TypeDef *rtc,
                                       uint32_t *timep,
                                       uint32_t *datep) {

  rtc->ACCESS = RTC_ACCESS_RDSTA;
  rtc->ACCESS = RTC_ACCESS_RDSTP;
  *timep = rtc->TIME;
  *datep = rtc->DATE;
}

/**
 * @brief   Writes @p RTC_TIME and @p RTC_DATE inside one @p WRSTA/WRSTP window.
 */
static inline void um32_rtc_write_calendar(RTC_TypeDef *rtc,
                                           uint32_t time_reg,
                                           uint32_t date_reg) {

  rtc->ACCESS = RTC_ACCESS_WRSTA;
  rtc->TIME   = time_reg & UM32_RTC_TIME_WR_MASK;
  rtc->DATE   = date_reg & UM32_RTC_DATE_WR_MASK;
  rtc->ACCESS = RTC_ACCESS_WRSTP;
}

/**
 * @brief   Ensures a fresh power-on BBU starts in valid 24-hour mode.
 */
static inline void um32_rtc_ensure_valid_reset_state(RTC_TypeDef *rtc) {
  uint32_t time_reg, date_reg;

  um32_rtc_latch_read(rtc, &time_reg, &date_reg);
  if (((time_reg & RTC_TIME_HOUR12_24) == 0U) &&
      ((time_reg & (RTC_TIME_H20_PA | RTC_TIME_HOUR19)) == 0U)) {
    um32_rtc_write_calendar(rtc, RTC_TIME_HOUR12_24, UM32_RTC_DEFAULT_DATE);
  }
}

/**
 * @brief   Encodes broken-down calendar values into UM324xF @p TIME and @p DATE.
 */
static inline void um32_rtc_encode_calendar(uint32_t year_since_1980,
                                            uint32_t month,
                                            uint32_t day,
                                            uint32_t dayofweek,
                                            uint32_t millisecond,
                                            uint32_t *timep,
                                            uint32_t *datep) {
  uint32_t civil_year = year_since_1980 + 1980U;
  uint32_t total_sec = millisecond / 1000U;
  uint32_t hour = (total_sec / 3600U) % 24U;
  uint32_t min = (total_sec % 3600U) / 60U;
  uint32_t sec = total_sec % 60U;
  uint32_t hour19, h20, century, y2d, hw_week;

  if (hour >= 20U) {
    h20    = RTC_TIME_H20_PA;
    hour19 = um32_rtc_bin2bcd(hour - 20U);
  }
  else {
    h20    = 0U;
    hour19 = um32_rtc_bin2bcd(hour);
  }

  *timep = RTC_TIME_HOUR12_24 | h20 |
           ((hour19 << RTC_TIME_HOUR19_Pos) & RTC_TIME_HOUR19) |
           ((um32_rtc_bin2bcd(min) << RTC_TIME_MINUTE_Pos) & RTC_TIME_MINUTE) |
           ((um32_rtc_bin2bcd(sec) << RTC_TIME_SECOND_Pos) & RTC_TIME_SECOND);

  if (civil_year < 2000U) {
    century = RTC_DATE_CENTURY;
    y2d     = civil_year - 1900U;
  }
  else if (civil_year < 2100U) {
    century = RTC_DATE_CENTURY;
    y2d     = civil_year - 2000U;
  }
  else {
    century = 0U;
    y2d     = (civil_year - 2100U) % 100U;
  }

  hw_week = (dayofweek >= 7U) ? 0U : (dayofweek & 0x07U);

  *datep = century |
           ((um32_rtc_bin2bcd(y2d) << RTC_DATE_YEAR_Pos) & RTC_DATE_YEAR) |
           ((um32_rtc_bin2bcd(month) << RTC_DATE_MONTH_Pos) & RTC_DATE_MONTH) |
           ((um32_rtc_bin2bcd(day) << RTC_DATE_DAY_Pos) & RTC_DATE_DAY) |
           ((hw_week << RTC_DATE_WEEK_Pos) & RTC_DATE_WEEK);
}

/**
 * @brief   Decodes UM324xF @p TIME and @p DATE words into broken-down fields.
 */
static inline void um32_rtc_decode_calendar(uint32_t time_reg,
                                            uint32_t date_reg,
                                            uint32_t *year_since_1980p,
                                            uint32_t *monthp,
                                            uint32_t *dayp,
                                            uint32_t *dayofweekp,
                                            uint32_t *millisecondp) {
  uint32_t hour19 = um32_rtc_bcd2bin((time_reg & RTC_TIME_HOUR19) >>
                                     RTC_TIME_HOUR19_Pos);
  uint32_t min    = um32_rtc_bcd2bin((time_reg & RTC_TIME_MINUTE) >>
                                     RTC_TIME_MINUTE_Pos);
  uint32_t sec    = um32_rtc_bcd2bin((time_reg & RTC_TIME_SECOND) >>
                                     RTC_TIME_SECOND_Pos);
  uint32_t csec   = um32_rtc_bcd2bin((time_reg & RTC_TIME_CENTISEC) >>
                                     RTC_TIME_CENTISEC_Pos);
  uint32_t y2d    = um32_rtc_bcd2bin((date_reg & RTC_DATE_YEAR) >>
                                     RTC_DATE_YEAR_Pos);
  uint32_t month  = um32_rtc_bcd2bin((date_reg & RTC_DATE_MONTH) >>
                                     RTC_DATE_MONTH_Pos);
  uint32_t day    = um32_rtc_bcd2bin((date_reg & RTC_DATE_DAY) >>
                                     RTC_DATE_DAY_Pos);
  uint32_t week   = (date_reg & RTC_DATE_WEEK) >> RTC_DATE_WEEK_Pos;
  uint32_t hour, civil_year;

  if ((time_reg & RTC_TIME_HOUR12_24) != 0U) {
    hour = hour19 + (((time_reg & RTC_TIME_H20_PA) != 0U) ? 20U : 0U);
  }
  else {
    hour = (hour19 % 12U) + (((time_reg & RTC_TIME_H20_PA) != 0U) ? 12U : 0U);
  }
  if (hour >= 24U) {
    hour = 0U;
  }

  civil_year = ((date_reg & RTC_DATE_CENTURY) != 0U) ? (2000U + y2d)
                                                     : (2100U + y2d);
  if ((month < 1U) || (month > 12U)) {
    month = 1U;
  }
  if ((day < 1U) || (day > 31U)) {
    day = 1U;
  }

  *year_since_1980p = civil_year - 1980U;
  *monthp           = month;
  *dayp             = day;
  *dayofweekp       = (week == 0U) ? 7U : ((week > 6U) ? 7U : week);
  *millisecondp     = (((hour * 3600U) + (min * 60U) + sec) * 1000U) +
                      ((csec % 100U) * 10U);
}

/**
 * @brief   Validates and programs Alarm 1 from the compact 32-bit @p alrmr.
 */
static inline bool um32_rtc_program_alarm1(RTC_TypeDef *rtc, uint32_t alrmr) {
  uint32_t cond = alrmr & UM32_RTC_ALRM1_COND_ALL;
  uint32_t sec  = alrmr & 0x3FU;
  uint32_t min  = (alrmr >> 6U) & 0x3FU;
  uint32_t hour = (alrmr >> 12U) & 0x1FU;
  uint32_t day  = (alrmr >> 17U) & 0x1FU;
  uint32_t wday = (alrmr >> 22U) & 0x07U;
  uint32_t hw_cond = 0U;
  uint32_t h20, hour19;

  if (((alrmr & ~(UM32_RTC_ALRM1_COND_ALL | 0x01FFFFFFU)) != 0U) ||
      (cond == 0U) || (sec >= 60U) || (min >= 60U) || (hour >= 24U) ||
      (wday > 6U)) {
    return false;
  }
  if (((cond & UM32_RTC_ALRM1_COND_DAY) != 0U) &&
      ((day < 1U) || (day > 31U))) {
    return false;
  }
  if (day == 0U) {
    day = 1U;
  }

  if ((cond & UM32_RTC_ALRM1_COND_SEC) != 0U) {
    hw_cond |= RTC_ALM1EN_ALM1_EN_SEC | RTC_ALM1EN_ALM1_EN_CS;
  }
  if ((cond & UM32_RTC_ALRM1_COND_MIN) != 0U) {
    hw_cond |= RTC_ALM1EN_ALM1_EN_MIN;
  }
  if ((cond & UM32_RTC_ALRM1_COND_HOUR) != 0U) {
    hw_cond |= RTC_ALM1EN_ALM1_EN_HOUR;
  }
  if ((cond & UM32_RTC_ALRM1_COND_WEEK) != 0U) {
    hw_cond |= RTC_ALM1EN_ALM1_EN_WEEK;
  }
  if ((cond & UM32_RTC_ALRM1_COND_DAY) != 0U) {
    hw_cond |= RTC_ALM1EN_ALM1_EN_DAY;
  }

  if (hour >= 20U) {
    h20    = RTC_ALM1TIME_ALM1_H20_PA;
    hour19 = um32_rtc_bin2bcd(hour - 20U);
  }
  else {
    h20    = 0U;
    hour19 = um32_rtc_bin2bcd(hour);
  }

  rtc->ALM1EN   &= ~RTC_ALM1EN_ALM1_EN;
  rtc->INTEN    &= ~RTC_INTEN_ALM1_INT_EN;
  rtc->INTCLR    = RTC_INTCLR_ALM1_INT_CLR;
  rtc->ALM1TIME  = RTC_ALM1TIME_ALM1_HOUR12_24 | h20 |
                   ((hour19 << RTC_ALM1TIME_ALM1_HOUR19_Pos) &
                    RTC_ALM1TIME_ALM1_HOUR19) |
                   ((um32_rtc_bin2bcd(min) << RTC_ALM1TIME_ALM1_MINUTE_Pos) &
                    RTC_ALM1TIME_ALM1_MINUTE) |
                   ((um32_rtc_bin2bcd(sec) << RTC_ALM1TIME_ALM1_SECOND_Pos) &
                    RTC_ALM1TIME_ALM1_SECOND);
  rtc->ALM1DATE  = ((um32_rtc_bin2bcd(day) << RTC_ALM1DATE_ALM1_DAY_Pos) &
                    RTC_ALM1DATE_ALM1_DAY) |
                   ((wday << RTC_ALM1DATE_ALM1_WEEK_Pos) &
                    RTC_ALM1DATE_ALM1_WEEK) |
                   (1U << RTC_ALM1DATE_ALM1_MONTH_Pos);
  rtc->ALM1EN    = hw_cond | RTC_ALM1EN_ALM1_EN;
  rtc->INTEN    |= RTC_INTEN_ALM1_INT_EN;
  return true;
}

/**
 * @brief   Disables Alarm 1 and clears any pending Alarm 1 interrupt flag.
 */
static inline void um32_rtc_disable_alarm1(RTC_TypeDef *rtc) {

  rtc->INTEN  &= ~RTC_INTEN_ALM1_INT_EN;
  rtc->ALM1EN &= ~RTC_ALM1EN_ALM1_EN;
  rtc->INTCLR  = RTC_INTCLR_ALM1_INT_CLR;
}

/**
 * @brief   Reconstructs the compact 32-bit @p alrmr from Alarm 1 registers.
 */
static inline uint32_t um32_rtc_read_alarm1(const RTC_TypeDef *rtc) {
  uint32_t t = rtc->ALM1TIME;
  uint32_t d = rtc->ALM1DATE;
  uint32_t e = rtc->ALM1EN;
  uint32_t hour19 = um32_rtc_bcd2bin((t & RTC_ALM1TIME_ALM1_HOUR19) >>
                                     RTC_ALM1TIME_ALM1_HOUR19_Pos);
  uint32_t min    = um32_rtc_bcd2bin((t & RTC_ALM1TIME_ALM1_MINUTE) >>
                                     RTC_ALM1TIME_ALM1_MINUTE_Pos);
  uint32_t sec    = um32_rtc_bcd2bin((t & RTC_ALM1TIME_ALM1_SECOND) >>
                                     RTC_ALM1TIME_ALM1_SECOND_Pos);
  uint32_t day    = um32_rtc_bcd2bin((d & RTC_ALM1DATE_ALM1_DAY) >>
                                     RTC_ALM1DATE_ALM1_DAY_Pos);
  uint32_t wday   = (d & RTC_ALM1DATE_ALM1_WEEK) >> RTC_ALM1DATE_ALM1_WEEK_Pos;
  uint32_t cond   = 0U;
  uint32_t hour;

  if ((t & RTC_ALM1TIME_ALM1_HOUR12_24) != 0U) {
    hour = hour19 + (((t & RTC_ALM1TIME_ALM1_H20_PA) != 0U) ? 20U : 0U);
  }
  else {
    hour = (hour19 % 12U) + (((t & RTC_ALM1TIME_ALM1_H20_PA) != 0U) ? 12U : 0U);
  }

  if ((e & RTC_ALM1EN_ALM1_EN) != 0U) {
    if ((e & RTC_ALM1EN_ALM1_EN_SEC) != 0U) {
      cond |= UM32_RTC_ALRM1_COND_SEC;
    }
    if ((e & RTC_ALM1EN_ALM1_EN_MIN) != 0U) {
      cond |= UM32_RTC_ALRM1_COND_MIN;
    }
    if ((e & RTC_ALM1EN_ALM1_EN_HOUR) != 0U) {
      cond |= UM32_RTC_ALRM1_COND_HOUR;
    }
    if ((e & RTC_ALM1EN_ALM1_EN_WEEK) != 0U) {
      cond |= UM32_RTC_ALRM1_COND_WEEK;
    }
    if ((e & RTC_ALM1EN_ALM1_EN_DAY) != 0U) {
      cond |= UM32_RTC_ALRM1_COND_DAY;
    }
  }

  return UM32_RTC_ALRM1(cond, wday, day, hour, min, sec);
}

#endif /* UM32_RTC_H */

/** @} */
