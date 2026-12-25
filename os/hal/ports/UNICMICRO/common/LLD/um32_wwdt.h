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
 * @file    common/LLD/um32_wwdt.h
 * @brief   UM324xF WWDT low-level helpers shared between HAL and XHAL.
 *
 * @addtogroup WDG
 * @{
 */

#ifndef UM32_WWDT_H
#define UM32_WWDT_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @name    WWDT control keys and timing constants
 * @{
 */
#define UM32_WWDT_CTRL_START                0x0000005AU
#define UM32_WWDT_CTRL_REFRESH              0x000000ACU
#define UM32_WWDT_PRESCALER                 4096UL
#define UM32_WWDT_HALF_PRESCALER            2048UL
/** @} */

/**
 * @name    WWDT timeout length encodings (4096 * N / f_PCLK0)
 * @{
 */
#define UM32_WWDT_CFG_1                     0x00U
#define UM32_WWDT_CFG_4                     0x01U
#define UM32_WWDT_CFG_16                    0x02U
#define UM32_WWDT_CFG_64                    0x03U
#define UM32_WWDT_CFG_128                   0x04U
#define UM32_WWDT_CFG_256                   0x05U
#define UM32_WWDT_CFG_512                   0x06U
#define UM32_WWDT_CFG_1024                  0x07U
#define UM32_WWDT_CFG_2048                  0x08U
#define UM32_WWDT_CFG_4096                  0x09U
#define UM32_WWDT_CFG_8192                  0x0AU
#define UM32_WWDT_CFG_16384                 0x0BU
#define UM32_WWDT_CFG_32768                 0x0CU
#define UM32_WWDT_CFG_65536                 0x0DU
#define UM32_WWDT_CFG_MAX                   0x0DU
#define UM32_WWDT_CFG_DEFAULT               UM32_WWDT_CFG_65536
/** @} */

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Checks whether a WWDT timeout code is in the legal 0..13 range.
 *
 * @param[in] cfg       4-bit @p WWDT_CFG timeout encoding
 * @return              @p true if @p cfg is not one of the reserved 0xE/0xF.
 *
 * @notapi
 */
static inline bool um32_wwdt_is_valid_cfg(uint8_t cfg) {

  return cfg <= UM32_WWDT_CFG_MAX;
}

/**
 * @brief   Returns the number of @p WWDT_CNT ticks for a timeout code.
 *
 * @param[in] cfg       valid @p WWDT_CFG timeout code (0..13)
 * @return              Number of 4096-PCLK0 ticks (1..65536).
 *
 * @notapi
 */
static inline uint32_t um32_wwdt_timeout_ticks(uint8_t cfg) {

  if (cfg < 3U) {
    return 1UL << (2U * (uint32_t)cfg);
  }

  return 64UL << ((uint32_t)cfg - 3U);
}

/**
 * @brief   Checks whether the WWDT counter has reached the 50% open window.
 * @note    Refreshing @p WWDT_CTRL before 50% triggers an immediate MCU reset.
 *          Combining @p WWDT_CNT and @p WWDT_DIV_CNT resolves the boundary to
 *          a single @p PCLK0 cycle even at @p UM32_WWDT_CFG_1.
 *
 * @param[in] wwdtp     pointer to the @p WWDT_TypeDef register block
 * @return              @p true if the refresh window is currently open.
 *
 * @notapi
 */
static inline bool um32_wwdt_is_window_open(const WWDT_TypeDef *wwdtp) {
  uint32_t cnt;
  uint32_t div_cnt;
  uint32_t pos;
  uint32_t open_pos;
  uint8_t cfg;

  cnt = wwdtp->CNT & WWDT_CNT_CNT_Msk;
  div_cnt = wwdtp->DIV_CNT & WWDT_DIV_CNT_DIV_CNT_Msk;
  pos = (cnt * UM32_WWDT_PRESCALER) + div_cnt;
  cfg = (uint8_t)(wwdtp->CFG & WWDT_CFG_CFG_Msk);
  open_pos = um32_wwdt_timeout_ticks(cfg) * UM32_WWDT_HALF_PRESCALER;

  return pos >= open_pos;
}

/**
 * @brief   Programs and starts the WWDT hardware registers.
 * @note    Caller must have enabled the APB0 WWDT clock and pulsed
 *          @p RCM_APB0RSTR_WWDTRST so the peripheral starts from reset state.
 *
 * @param[in] wwdtp         pointer to the @p WWDT_TypeDef register block
 * @param[in] cfg           timeout code (0..13)
 * @param[in] enable_ewi    unmask the 75% early-warning interrupt
 *
 * @notapi
 */
static inline void um32_wwdt_start_hw(WWDT_TypeDef *wwdtp,
                                      uint8_t cfg,
                                      bool enable_ewi) {

  wwdtp->CFG = (uint32_t)cfg & WWDT_CFG_CFG_Msk;
  wwdtp->IF  = WWDT_IF_IF;
  (void)wwdtp->IF;
  wwdtp->IE  = enable_ewi ? WWDT_IE_IE : 0U;
  wwdtp->CTRL = UM32_WWDT_CTRL_START;
}

/**
 * @brief   Refreshes the WWDT counter.
 *
 * @param[in] wwdtp         pointer to the @p WWDT_TypeDef register block
 * @param[in] check_window  if @p true, skip refresh while below 50% window
 *
 * @notapi
 */
static inline void um32_wwdt_reload_hw(WWDT_TypeDef *wwdtp,
                                       bool check_window) {

  if (!check_window || um32_wwdt_is_window_open(wwdtp)) {
    wwdtp->CTRL = UM32_WWDT_CTRL_REFRESH;
  }
}

/**
 * @brief   Acknowledges the WWDT 75% early-warning interrupt flag.
 * @note    Reads back @p WWDT_IF after writing the W1C mask so the APB0 clear
 *          completes before returning from the ISR.
 *
 * @param[in] wwdtp     pointer to the @p WWDT_TypeDef register block
 * @return              @p true if @p WWDT_IF was pending.
 *
 * @notapi
 */
static inline bool um32_wwdt_ack_ewi(WWDT_TypeDef *wwdtp) {

  if ((wwdtp->IF & WWDT_IF_IF) != 0U) {
    wwdtp->IF = WWDT_IF_IF;
    (void)wwdtp->IF;
    return true;
  }

  return false;
}

#endif /* UM32_WWDT_H */

/** @} */
