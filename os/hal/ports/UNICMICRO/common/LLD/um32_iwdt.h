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
 * @file    common/LLD/um32_iwdt.h
 * @brief   UM324xF IWDT low-level helpers shared between HAL and XHAL.
 *
 * @addtogroup WDG
 * @{
 */

#ifndef UM32_IWDT_H
#define UM32_IWDT_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @name    IWDT register keys and defaults
 * @{
 */
#define UM32_IWDT_LOCK_UNLOCK               0x1ACCE551U
#define UM32_IWDT_LOCK_LOCK                 0x00000001U
#define UM32_IWDT_CLR_KEY                   0x00000001U
#define UM32_IWDT_LOAD_DEFAULT              0x00003FFFU
#define UM32_IWDT_WRC_POLL_LIMIT            2000000U
/** @} */

/**
 * @name    IWDT prescaler encodings (divider = code + 1)
 * @{
 */
#define UM32_IWDT_DIV(n)                    ((uint16_t)((n) - 1U))
#define UM32_IWDT_DIV_1                     0x0000U
#define UM32_IWDT_DIV_2                     0x0001U
#define UM32_IWDT_DIV_4                     0x0003U
#define UM32_IWDT_DIV_8                     0x0007U
#define UM32_IWDT_DIV_16                    0x000FU
#define UM32_IWDT_DIV_32                    0x001FU
#define UM32_IWDT_DIV_64                    0x003FU
#define UM32_IWDT_DIV_128                   0x007FU
#define UM32_IWDT_DIV_256                   0x00FFU
#define UM32_IWDT_DIV_1024                  0x03FFU
#define UM32_IWDT_DIV_65536                 0xFFFFU
/** @} */

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Waits for @p IWDT_CTRL.WRC to confirm 32 kHz domain synchronization.
 *
 * @param[in] iwdtp     pointer to the @p IWDT_TypeDef register block
 * @return              The synchronization status.
 * @retval true         if @p WRC became 1 within the poll budget.
 * @retval false        if the poll budget expired.
 *
 * @notapi
 */
static inline bool um32_iwdt_wait_wrc(const IWDT_TypeDef *iwdtp) {
  uint32_t polls;

  for (polls = UM32_IWDT_WRC_POLL_LIMIT; polls > 0U; polls--) {
    if ((iwdtp->CTRL & IWDT_CTRL_WRC) != 0U) {
      return true;
    }
  }
  return false;
}

/**
 * @brief   Programs and starts the IWDT hardware registers.
 * @note    Caller must have already enabled the PMU IWDT clock and pulsed
 *          @p PMU_FRCR_IWDTRST to clear any prior latched overflow memory.
 *
 * @param[in] iwdtp     pointer to the @p IWDT_TypeDef register block
 * @param[in] clk_div   16-bit prescaler field (@p divider - 1)
 * @param[in] load      32-bit down-counter reload value
 * @param[in] stall     halt counter when Cortex-M4 core is halted in debug
 * @return              The configuration result.
 * @retval true         if all 32 kHz register synchronizations completed.
 * @retval false        if @p IWDT_CTRL.WRC timed out.
 *
 * @notapi
 */
static inline bool um32_iwdt_configure_hw(IWDT_TypeDef *iwdtp,
                                          uint16_t clk_div,
                                          uint32_t load,
                                          bool stall) {
  uint32_t stall_reg;

  if (!um32_iwdt_wait_wrc(iwdtp)) {
    return false;
  }

  stall_reg = ((uint32_t)clk_div << IWDT_STALL_CLK_DIV_Pos) |
              (stall ? IWDT_STALL_STALL : 0U);

  iwdtp->LOCK  = UM32_IWDT_LOCK_UNLOCK;
  iwdtp->STALL = stall_reg;
  iwdtp->CTRL  = IWDT_CTRL_RST_MODE | IWDT_CTRL_RSTEN;
  if (!um32_iwdt_wait_wrc(iwdtp)) {
    iwdtp->LOCK = UM32_IWDT_LOCK_LOCK;
    return false;
  }

  /* Writing IWDT_LOAD starts the 32-bit down-counter.*/
  iwdtp->LOAD = load;
  if (!um32_iwdt_wait_wrc(iwdtp)) {
    iwdtp->LOCK = UM32_IWDT_LOCK_LOCK;
    return false;
  }

  iwdtp->LOCK = UM32_IWDT_LOCK_LOCK;
  return true;
}

/**
 * @brief   Disarms the IWDT reset/interrupt outputs prior to PMU reset/gate.
 *
 * @param[in] iwdtp     pointer to the @p IWDT_TypeDef register block
 *
 * @notapi
 */
static inline void um32_iwdt_disarm_hw(IWDT_TypeDef *iwdtp) {

  iwdtp->LOCK = UM32_IWDT_LOCK_UNLOCK;
  iwdtp->CTRL = IWDT_CTRL_RST_MODE;
  (void)um32_iwdt_wait_wrc(iwdtp);
  iwdtp->LOCK = UM32_IWDT_LOCK_LOCK;
}

/**
 * @brief   Feeds the IWDT counter inside a system critical section.
 * @note    @p IWDT_CLR is write-protected when @p IWDT_LOCK is locked, so
 *          feeding requires an atomic unlock, clear write, and re-lock.
 *
 * @param[in] iwdtp     pointer to the @p IWDT_TypeDef register block
 *
 * @notapi
 */
static inline void um32_iwdt_reload_hw(IWDT_TypeDef *iwdtp) {

  iwdtp->LOCK = UM32_IWDT_LOCK_UNLOCK;
  iwdtp->CLR  = UM32_IWDT_CLR_KEY;
  iwdtp->LOCK = UM32_IWDT_LOCK_LOCK;
}

#endif /* UM32_IWDT_H */

/** @} */
