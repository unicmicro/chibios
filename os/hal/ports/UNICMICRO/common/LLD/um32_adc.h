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
 * @file    common/LLD/um32_adc.h
 * @brief   UM324xF ADC low level helpers shared by HAL and XHAL.
 * @details The UM324xF integrates two independent 12-bit SAR ADCs (ADC1 and
 *          ADC2 on APB2), each providing 16 external input channels
 *          (CHDAT[0..15]), a 20-rank regular sequencer (RGLCHCFG0..3),
 *          per-channel hardware averaging from 1x to 128x (CHAVGCFG0..1),
 *          hardware trigger inputs, and a 16-channel analog window watchdog.
 *          Conversions use the end-of-regular-sequence interrupt (EORC) and
 *          read each rank's dedicated CHDAT[ch] register directly with
 *          DATA_R_CLR disabled, avoiding the Errata C27 FIFO+DMA overflow
 *          state lockup where an overflowed receive FIFO requires a full
 *          RCM peripheral reset to recover rank alignment.
 *
 * @addtogroup ADC
 * @{
 */

#ifndef UM32_ADC_H
#define UM32_ADC_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @name    Possible ADC errors mask bits
 * @{
 */
#define ADC_ERR_OVERFLOW                    1U  /**< ADC overrun/overflow.    */
#define ADC_ERR_AWD                         2U  /**< Analog watchdog alarm.   */
/** @} */

/**
 * @name    Available analog channels
 * @{
 */
#define ADC_CHANNEL_IN0                     0U  /**< Analog input PA0.        */
#define ADC_CHANNEL_IN1                     1U  /**< Analog input PA1.        */
#define ADC_CHANNEL_IN2                     2U  /**< Analog input PA2.        */
#define ADC_CHANNEL_IN3                     3U  /**< Analog input PA3.        */
#define ADC_CHANNEL_IN4                     4U  /**< Analog input PA4.        */
#define ADC_CHANNEL_IN5                     5U  /**< Analog input PA5.        */
#define ADC_CHANNEL_IN6                     6U  /**< Analog input PA6.        */
#define ADC_CHANNEL_IN7                     7U  /**< Analog input PA7.        */
#define ADC_CHANNEL_IN8                     8U  /**< Analog input PB0.        */
#define ADC_CHANNEL_IN9                     9U  /**< Analog input PB1.        */
#define ADC_CHANNEL_IN10                    10U /**< Analog input PC0.        */
#define ADC_CHANNEL_IN11                    11U /**< Analog input PC1.        */
#define ADC_CHANNEL_IN12                    12U /**< Analog input PC2.        */
#define ADC_CHANNEL_IN13                    13U /**< Analog input PC3.        */
#define ADC_CHANNEL_IN14                    14U /**< Analog input PC4.        */
#define ADC_CHANNEL_IN15                    15U /**< Analog input PC5.        */
/** @} */

/**
 * @name    Hardware averaging selectors
 * @{
 */
#define ADC_AVG_1                           0U  /**< 1 conversion (none).     */
#define ADC_AVG_2                           1U  /**< Mean of 2 conversions.   */
#define ADC_AVG_4                           2U  /**< Mean of 4 conversions.   */
#define ADC_AVG_8                           3U  /**< Mean of 8 conversions.   */
#define ADC_AVG_16                          4U  /**< Mean of 16 conversions.  */
#define ADC_AVG_32                          5U  /**< Mean of 32 conversions.  */
#define ADC_AVG_64                          6U  /**< Mean of 64 conversions.  */
#define ADC_AVG_128                         7U  /**< Mean of 128 conversions. */
/** @} */

/**
 * @name    Sampling pulse width selectors for ADC_CLKCTRL
 * @{
 */
#define ADC_SOC_WIDTH_1P5                   (0UL << ADC_CLKCTRL_SOC_WIDTH_Pos)
#define ADC_SOC_WIDTH_2P5                   (1UL << ADC_CLKCTRL_SOC_WIDTH_Pos)
#define ADC_SOC_WIDTH_3P5                   (2UL << ADC_CLKCTRL_SOC_WIDTH_Pos)
#define ADC_SOC_WIDTH_4P5                   (3UL << ADC_CLKCTRL_SOC_WIDTH_Pos)
/** @} */

/**
 * @name    Regular group trigger edges and sources for ADC_DGCTRL
 * @{
 */
#define ADC_TRIG_EDGE_NONE                  (0UL << ADC_DGCTRL_RGL_TRIG_EDG_Pos)
#define ADC_TRIG_EDGE_RISING                (1UL << ADC_DGCTRL_RGL_TRIG_EDG_Pos)
#define ADC_TRIG_EDGE_FALLING               (2UL << ADC_DGCTRL_RGL_TRIG_EDG_Pos)
#define ADC_TRIG_EDGE_BOTH                  (3UL << ADC_DGCTRL_RGL_TRIG_EDG_Pos)

#define ADC_TRIG_TIM1_CC1                   (0x0UL << ADC_DGCTRL_RGL_TRIG_SEL_Pos)
#define ADC_TRIG_TIM1_CC2                   (0x1UL << ADC_DGCTRL_RGL_TRIG_SEL_Pos)
#define ADC_TRIG_TIM1_CC3                   (0x2UL << ADC_DGCTRL_RGL_TRIG_SEL_Pos)
#define ADC_TRIG_TIM2_CC2                   (0x3UL << ADC_DGCTRL_RGL_TRIG_SEL_Pos)
#define ADC_TRIG_TIM2_CC3                   (0x4UL << ADC_DGCTRL_RGL_TRIG_SEL_Pos)
#define ADC_TRIG_TIM2_CC4                   (0x5UL << ADC_DGCTRL_RGL_TRIG_SEL_Pos)
#define ADC_TRIG_TIM2_TRGO                  (0x6UL << ADC_DGCTRL_RGL_TRIG_SEL_Pos)
#define ADC_TRIG_TIM3_CC1                   (0x7UL << ADC_DGCTRL_RGL_TRIG_SEL_Pos)
#define ADC_TRIG_TIM3_TRGO                  (0x8UL << ADC_DGCTRL_RGL_TRIG_SEL_Pos)
#define ADC_TRIG_TIM4_CC4                   (0x9UL << ADC_DGCTRL_RGL_TRIG_SEL_Pos)
#define ADC_TRIG_TIM5_CC1                   (0xAUL << ADC_DGCTRL_RGL_TRIG_SEL_Pos)
#define ADC_TRIG_TIM5_CC2                   (0xBUL << ADC_DGCTRL_RGL_TRIG_SEL_Pos)
#define ADC_TRIG_TIM5_CC3                   (0xCUL << ADC_DGCTRL_RGL_TRIG_SEL_Pos)
#define ADC_TRIG_TIM8_CC1                   (0xDUL << ADC_DGCTRL_RGL_TRIG_SEL_Pos)
#define ADC_TRIG_TIM8_TRGO                  (0xEUL << ADC_DGCTRL_RGL_TRIG_SEL_Pos)
#define ADC_TRIG_EXT_PORT11                 (0xFUL << ADC_DGCTRL_RGL_TRIG_SEL_Pos)
/** @} */

/**
 * @name    Internal register bit masks and defaults
 * @{
 */
#define UM32_ADC_SAMPLE_MASK                0x0FFFU

#define UM32_ADC_INTSTAT_AWD_MASK           (ADC_INTSTAT_WDG_CH  |            \
                                             ADC_INTSTAT_WDG_RGL |            \
                                             ADC_INTSTAT_WDG_INJ)

#define UM32_ADC_INTSTAT_ALL                (ADC_INTSTAT_EORC     |           \
                                             ADC_INTSTAT_EOIC     |           \
                                             ADC_INTSTAT_FIFO_AVL |           \
                                             ADC_INTSTAT_FIFO_OVF |           \
                                             UM32_ADC_INTSTAT_AWD_MASK)

#define UM32_ADC_ANCTRL_CMD_MASK            (ADC_ANCTRL_RGL_START |           \
                                             ADC_ANCTRL_INJ_START |           \
                                             ADC_ANCTRL_ADC_STOP)

#define UM32_ADC_ANCTRL_CFG_MASK            (ADC_ANCTRL_VREFP_SEL    |        \
                                             ADC_ANCTRL_DIFF_IN0_EN  |        \
                                             ADC_ANCTRL_DIFF_IN2_EN  |        \
                                             ADC_ANCTRL_DIFF_IIN4_EN |        \
                                             ADC_ANCTRL_DIFF_IN6_EN  |        \
                                             ADC_ANCTRL_DIFF_IN8_EN  |        \
                                             ADC_ANCTRL_DIFF_IN10_EN |        \
                                             ADC_ANCTRL_DIFF_IN12_EN |        \
                                             ADC_ANCTRL_DIFF_IN14_EN |        \
                                             ADC_ANCTRL_OPAMP_EN)

#define UM32_ADC_DGCTRL_GRP_MASK            (ADC_DGCTRL_RD_EDGE      |        \
                                             ADC_DGCTRL_RGL_TRIG_SEL |        \
                                             ADC_DGCTRL_RGL_TRIG_EDG |        \
                                             ADC_DGCTRL_COMPLEMNT_EN)

#define UM32_ADC_CLKCTRL_VALID_MASK         (ADC_CLKCTRL_PCLK_DIV   |         \
                                             ADC_CLKCTRL_ADCCLK_SEL |         \
                                             ADC_CLKCTRL_STABL_TIME |         \
                                             ADC_CLKCTRL_SOC_WIDTH  |         \
                                             ADC_CLKCTRL_CH_SWITCH  |         \
                                             ADC_CLKCTRL_SYNC_DELAY)

#define UM32_ADC_CHAVGCFG0_VALID_MASK       0x3FFFFFFFUL
#define UM32_ADC_CHAVGCFG1_VALID_MASK       0x0003FFFFUL
#define UM32_ADC_RGLCHCFG012_VALID_MASK     0x3FFFFFFFUL
#define UM32_ADC_RGLCHCFG3_RANKS_MASK       0x000003FFUL
#define UM32_ADC_WDGEN_VALID_MASK           0x0000FFFFUL
#define UM32_ADC_WDGCOND_VALID_MASK         0x8FFF0FFFUL

/* Target ADCCLK <= 36 MHz from APB2 PCLK2 (e.g. 288 MHz / 8 = 36 MHz).*/
#define UM32_ADC_MAX_ADCCLK                 36000000UL
#define UM32_ADC_DEFAULT_PCLK_DIV           (((UM32_PCLK2 +                   \
                                               UM32_ADC_MAX_ADCCLK - 1UL) /   \
                                              UM32_ADC_MAX_ADCCLK) - 1UL)

#define UM32_ADC_CLKCTRL_DEFAULT            ((UM32_ADC_DEFAULT_PCLK_DIV &     \
                                              ADC_CLKCTRL_PCLK_DIV_Msk) |     \
                                             (31UL <<                         \
                                              ADC_CLKCTRL_STABL_TIME_Pos) |   \
                                             ADC_SOC_WIDTH_4P5 |              \
                                             (15UL <<                         \
                                              ADC_CLKCTRL_CH_SWITCH_Pos))
/** @} */

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @name    Configuration helper macros
 * @{
 */
/**
 * @brief   Builds an @p ADC_CLKCTRL value.
 * @note    Hardware forbids @p ch_switch values 0..3.
 */
#define ADC_CLKCTRL_CFG(pclk_div, stabl, soc_width, ch_switch)              \
  ((((uint32_t)(pclk_div) << ADC_CLKCTRL_PCLK_DIV_Pos) &                    \
    ADC_CLKCTRL_PCLK_DIV_Msk) |                                             \
   (((uint32_t)(stabl) << ADC_CLKCTRL_STABL_TIME_Pos) &                     \
    ADC_CLKCTRL_STABL_TIME_Msk) |                                           \
   ((uint32_t)(soc_width) & ADC_CLKCTRL_SOC_WIDTH_Msk) |                    \
   (((uint32_t)(ch_switch) << ADC_CLKCTRL_CH_SWITCH_Pos) &                  \
    ADC_CLKCTRL_CH_SWITCH_Msk))

/**
 * @brief   Per-channel averaging field builder for @p chavgcfg0 (CH0..CH9).
 */
#define ADC_CHAVGCFG0_CH(ch, avg)                                           \
  (((uint32_t)(avg) & 0x7UL) << ((uint32_t)(ch) * 3U))

/**
 * @brief   Per-channel averaging field builder for @p chavgcfg1 (CH10..CH15).
 */
#define ADC_CHAVGCFG1_CH(ch, avg)                                           \
  (((uint32_t)(avg) & 0x7UL) << (((uint32_t)(ch) - 10U) * 3U))

/**
 * @brief   Regular sequence rank macros for @p rglchcfg0 (ranks 1..6).
 */
#define ADC_RGLCHCFG0_RK(rk, ch)                                            \
  (((uint32_t)(ch) & 0x1FUL) << (((uint32_t)(rk) - 1U) * 5U))
#define ADC_RGLCHCFG0_CH1(ch)               ADC_RGLCHCFG0_RK(1U, (ch))
#define ADC_RGLCHCFG0_CH2(ch)               ADC_RGLCHCFG0_RK(2U, (ch))
#define ADC_RGLCHCFG0_CH3(ch)               ADC_RGLCHCFG0_RK(3U, (ch))
#define ADC_RGLCHCFG0_CH4(ch)               ADC_RGLCHCFG0_RK(4U, (ch))
#define ADC_RGLCHCFG0_CH5(ch)               ADC_RGLCHCFG0_RK(5U, (ch))
#define ADC_RGLCHCFG0_CH6(ch)               ADC_RGLCHCFG0_RK(6U, (ch))

/**
 * @brief   Regular sequence rank macros for @p rglchcfg1 (ranks 7..12).
 */
#define ADC_RGLCHCFG1_RK(rk, ch)                                            \
  (((uint32_t)(ch) & 0x1FUL) << (((uint32_t)(rk) - 7U) * 5U))
#define ADC_RGLCHCFG1_CH7(ch)               ADC_RGLCHCFG1_RK(7U, (ch))
#define ADC_RGLCHCFG1_CH8(ch)               ADC_RGLCHCFG1_RK(8U, (ch))
#define ADC_RGLCHCFG1_CH9(ch)               ADC_RGLCHCFG1_RK(9U, (ch))
#define ADC_RGLCHCFG1_CH10(ch)              ADC_RGLCHCFG1_RK(10U, (ch))
#define ADC_RGLCHCFG1_CH11(ch)              ADC_RGLCHCFG1_RK(11U, (ch))
#define ADC_RGLCHCFG1_CH12(ch)              ADC_RGLCHCFG1_RK(12U, (ch))

/**
 * @brief   Regular sequence rank macros for @p rglchcfg2 (ranks 13..18).
 */
#define ADC_RGLCHCFG2_RK(rk, ch)                                            \
  (((uint32_t)(ch) & 0x1FUL) << (((uint32_t)(rk) - 13U) * 5U))
#define ADC_RGLCHCFG2_CH13(ch)              ADC_RGLCHCFG2_RK(13U, (ch))
#define ADC_RGLCHCFG2_CH14(ch)              ADC_RGLCHCFG2_RK(14U, (ch))
#define ADC_RGLCHCFG2_CH15(ch)              ADC_RGLCHCFG2_RK(15U, (ch))
#define ADC_RGLCHCFG2_CH16(ch)              ADC_RGLCHCFG2_RK(16U, (ch))
#define ADC_RGLCHCFG2_CH17(ch)              ADC_RGLCHCFG2_RK(17U, (ch))
#define ADC_RGLCHCFG2_CH18(ch)              ADC_RGLCHCFG2_RK(18U, (ch))

/**
 * @brief   Regular sequence rank macros for @p rglchcfg3 (ranks 19..20).
 */
#define ADC_RGLCHCFG3_RK(rk, ch)                                            \
  (((uint32_t)(ch) & 0x1FUL) << (((uint32_t)(rk) - 19U) * 5U))
#define ADC_RGLCHCFG3_CH19(ch)              ADC_RGLCHCFG3_RK(19U, (ch))
#define ADC_RGLCHCFG3_CH20(ch)              ADC_RGLCHCFG3_RK(20U, (ch))

/**
 * @brief   Regular group hardware trigger field builder for @p dgctrl.
 */
#define ADC_DGCTRL_RGL_TRIG(src, edge)                                      \
  (((uint32_t)(src) & ADC_DGCTRL_RGL_TRIG_SEL_Msk) |                        \
   ((uint32_t)(edge) & ADC_DGCTRL_RGL_TRIG_EDG_Msk))

/**
 * @brief   Analog watchdog window builder for @p wdgcond.
 */
#define ADC_WDGCOND_BOUNDS(low, high, inside)                               \
  ((((uint32_t)(low) << ADC_WDGCOND_L_THRESHOLD_Pos) &                      \
    ADC_WDGCOND_L_THRESHOLD_Msk) |                                          \
   (((uint32_t)(high) << ADC_WDGCOND_H_THRESHOLD_Pos) &                     \
    ADC_WDGCOND_H_THRESHOLD_Msk) |                                          \
   ((inside) ? ADC_WDGCOND_CONDITION : 0UL))
/** @} */

/*===========================================================================*/
/* Shared inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Extracts the 5-bit channel selector for 0-based regular rank @p idx.
 */
static inline uint8_t um32_adc_rank_channel(uint32_t r0, uint32_t r1,
                                            uint32_t r2, uint32_t r3,
                                            unsigned idx) {

  if (idx < 6U) {
    return (uint8_t)((r0 >> (idx * 5U)) & 0x1FU);
  }
  if (idx < 12U) {
    return (uint8_t)((r1 >> ((idx - 6U) * 5U)) & 0x1FU);
  }
  if (idx < 18U) {
    return (uint8_t)((r2 >> ((idx - 12U) * 5U)) & 0x1FU);
  }

  return (uint8_t)((r3 >> ((idx - 18U) * 5U)) & 0x1FU);
}

/**
 * @brief   Validates converter-wide @p clkctrl and @p anctrl settings.
 */
static inline bool um32_adc_validate_cfg(uint32_t clkctrl, uint32_t anctrl) {

  if ((anctrl & ~UM32_ADC_ANCTRL_CFG_MASK) != 0U) {
    return false;
  }

  if (clkctrl != 0U) {
    uint32_t ch_sw;

    if ((clkctrl & ~UM32_ADC_CLKCTRL_VALID_MASK) != 0U) {
      return false;
    }
    ch_sw = (clkctrl & ADC_CLKCTRL_CH_SWITCH_Msk) >> ADC_CLKCTRL_CH_SWITCH_Pos;
    if (ch_sw < 4U) {
      return false;
    }
  }

  return true;
}

/**
 * @brief   Validates a UM324xF regular conversion group definition.
 */
static inline bool um32_adc_validate_group(uint32_t num_channels,
                                           uint32_t dgctrl,
                                           uint32_t chavgcfg0,
                                           uint32_t chavgcfg1,
                                           uint32_t r0, uint32_t r1,
                                           uint32_t r2, uint32_t r3,
                                           uint32_t wdgen,
                                           uint32_t wdgcond) {
  unsigned i;

  if ((num_channels == 0U) || (num_channels > UM32_ADC_MAX_SEQUENCE)) {
    return false;
  }
  if ((dgctrl & ~UM32_ADC_DGCTRL_GRP_MASK) != 0U) {
    return false;
  }
  if ((chavgcfg0 & ~UM32_ADC_CHAVGCFG0_VALID_MASK) != 0U) {
    return false;
  }
  if ((chavgcfg1 & ~UM32_ADC_CHAVGCFG1_VALID_MASK) != 0U) {
    return false;
  }
  if (((r0 & ~UM32_ADC_RGLCHCFG012_VALID_MASK) != 0U) ||
      ((r1 & ~UM32_ADC_RGLCHCFG012_VALID_MASK) != 0U) ||
      ((r2 & ~UM32_ADC_RGLCHCFG012_VALID_MASK) != 0U) ||
      ((r3 & ~UM32_ADC_RGLCHCFG3_RANKS_MASK) != 0U)) {
    return false;
  }
  if (((wdgen & ~UM32_ADC_WDGEN_VALID_MASK) != 0U) ||
      ((wdgcond & ~UM32_ADC_WDGCOND_VALID_MASK) != 0U)) {
    return false;
  }

  for (i = 0U; i < (unsigned)num_channels; i++) {
    if (um32_adc_rank_channel(r0, r1, r2, r3, i) >= UM32_ADC_NUM_CHANNELS) {
      return false;
    }
  }

  return true;
}

/**
 * @brief   Stops any active conversion and masks all ADC interrupts.
 */
static inline void um32_adc_hw_stop_conversion(ADC_TypeDef *adc) {

  adc->INTEN = 0U;
  adc->ANCTRL = (adc->ANCTRL & ~UM32_ADC_ANCTRL_CMD_MASK) |
                ADC_ANCTRL_ADC_STOP;
  adc->DGCTRL &= ~ADC_DGCTRL_ADCC_EN;
  adc->INTSTAT = UM32_ADC_INTSTAT_ALL;
}

/**
 * @brief   Powers on and initializes an ADC instance in idle state.
 */
static inline void um32_adc_hw_init(ADC_TypeDef *adc,
                                    uint32_t clkctrl,
                                    uint32_t anctrl) {
  uint32_t eff_clk = (clkctrl != 0U) ? clkctrl : UM32_ADC_CLKCTRL_DEFAULT;

  adc->INTEN = 0U;
  adc->DGCTRL = 0U;
  adc->WDGEN = 0U;
  adc->CLKCTRL = eff_clk;
  adc->ANCTRL = (anctrl & UM32_ADC_ANCTRL_CFG_MASK) | ADC_ANCTRL_POWER_ON;
  adc->INTSTAT = UM32_ADC_INTSTAT_ALL;
}

/**
 * @brief   Stops and powers down an ADC instance.
 */
static inline void um32_adc_hw_deinit(ADC_TypeDef *adc) {

  um32_adc_hw_stop_conversion(adc);
  adc->ANCTRL = 0U;
}

/**
 * @brief   Programs and starts a regular sequence conversion on @p adc.
 */
static inline void um32_adc_hw_start_conversion(ADC_TypeDef *adc,
                                                uint32_t clkctrl,
                                                uint32_t anctrl,
                                                bool circular,
                                                size_t depth,
                                                uint32_t num_channels,
                                                uint32_t dgctrl,
                                                uint32_t chavgcfg0,
                                                uint32_t chavgcfg1,
                                                uint32_t r0, uint32_t r1,
                                                uint32_t r2, uint32_t r3,
                                                uint32_t wdgen,
                                                uint32_t wdgcond,
                                                uint8_t *seq_ch) {
  uint32_t eff_clk = (clkctrl != 0U) ? clkctrl : UM32_ADC_CLKCTRL_DEFAULT;
  uint32_t rgl_mod;
  uint32_t inten;
  bool hw_trig;
  unsigned i;

  um32_adc_hw_stop_conversion(adc);

  for (i = 0U; i < (unsigned)num_channels; i++) {
    seq_ch[i] = um32_adc_rank_channel(r0, r1, r2, r3, i);
  }

  adc->CLKCTRL = eff_clk;
  adc->ANCTRL = (anctrl & UM32_ADC_ANCTRL_CFG_MASK) | ADC_ANCTRL_POWER_ON;
  adc->CHAVGCFG0 = chavgcfg0 & UM32_ADC_CHAVGCFG0_VALID_MASK;
  adc->CHAVGCFG1 = chavgcfg1 & UM32_ADC_CHAVGCFG1_VALID_MASK;
  adc->RGLCHCFG0 = r0 & UM32_ADC_RGLCHCFG012_VALID_MASK;
  adc->RGLCHCFG1 = r1 & UM32_ADC_RGLCHCFG012_VALID_MASK;
  adc->RGLCHCFG2 = r2 & UM32_ADC_RGLCHCFG012_VALID_MASK;
  adc->RGLCHCFG3 = (r3 & UM32_ADC_RGLCHCFG3_RANKS_MASK) |
                   (((num_channels - 1UL) << ADC_RGLCHCFG3_RGL_LENG_Pos) &
                    ADC_RGLCHCFG3_RGL_LENG_Msk);
  adc->WDGCOND = wdgcond & UM32_ADC_WDGCOND_VALID_MASK;
  adc->WDGEN = wdgen & UM32_ADC_WDGEN_VALID_MASK;

  hw_trig = (dgctrl & ADC_DGCTRL_RGL_TRIG_EDG_Msk) != 0U;
  if (hw_trig || (!circular && (depth == 1U))) {
    rgl_mod = ADC_DGCTRL_RGL_MOD_0;
  }
  else {
    rgl_mod = ADC_DGCTRL_RGL_MOD_1;
  }

  adc->DGCTRL = (dgctrl & UM32_ADC_DGCTRL_GRP_MASK) | rgl_mod;
  adc->INTSTAT = UM32_ADC_INTSTAT_ALL;

  inten = ADC_INTEN_EORC_EN;
  if ((wdgen & UM32_ADC_WDGEN_VALID_MASK) != 0U) {
    inten |= ADC_INTEN_WDG_CH_EN | ADC_INTEN_WDG_RGL_EN;
  }
  adc->INTEN = inten;

  /* Enable controller before issuing a software start command.*/
  adc->DGCTRL |= ADC_DGCTRL_ADCC_EN;
  if (!hw_trig) {
    adc->ANCTRL = (adc->ANCTRL & ~UM32_ADC_ANCTRL_CMD_MASK) |
                  ADC_ANCTRL_RGL_START;
  }
}

#endif /* UM32_ADC_H */

/** @} */
