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
 * @file    common/LLD/um32_uart.h
 * @brief   UM324xF UART1..6 and USART7..8 helpers shared by HAL and XHAL.
 *
 * @addtogroup SIO
 * @{
 */

#ifndef UM32_UART_H
#define UM32_UART_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @name    UART LCR line format helpers
 * @{
 */
#define UM32_UART_LCR_WL5                   0x00U
#define UM32_UART_LCR_WL6                   UART_LCR_DLS_0
#define UM32_UART_LCR_WL7                   UART_LCR_DLS_1
#define UM32_UART_LCR_WL8                   UART_LCR_DLS

#define UM32_UART_LCR_STOP1                 0x00U
#define UM32_UART_LCR_STOP2                 UART_LCR_STOP

#define UM32_UART_LCR_PARITY_NONE           0x00U
#define UM32_UART_LCR_PARITY_ODD            UART_LCR_PEN
#define UM32_UART_LCR_PARITY_EVEN           (UART_LCR_PEN | UART_LCR_EPS)

#define UM32_UART_LCR_8N1                   (UM32_UART_LCR_WL8 |            \
                                             UM32_UART_LCR_STOP1 |          \
                                             UM32_UART_LCR_PARITY_NONE)
/** @} */

/**
 * @brief   DesignWare busy-detect interrupt ID in IIR[3:0].
 */
#define UM32_UART_IIR_IID_BUSY              0x07U

/**
 * @brief   Allowed MCR user configuration bits (auto RTS/CTS flow control).
 */
#define UM32_UART_MCR_CFG_MASK              (UART_MCR_AFCE | UART_MCR_RTS)

/**
 * @brief   LCR stick parity bit (bit 5, force mark/space parity).
 */
#define UM32_UART_LCR_SP                    0x20U

/**
 * @brief   USART7/USART8 write-protection unlock value ("USA", WPEN = 0).
 */
#define UM32_USART_WPMR_UNLOCK              (0x555341UL << USART_WPMR_WPKEY_Pos)

/**
 * @brief   USART7/USART8 receiver idle timeout (TO + 1 = 48 bit periods).
 */
#define UM32_USART_IDLE_TO_BITS             47U

/**
 * @brief   USART_CSR error and break flags cleared together by CR.RSTSTA.
 */
#define UM32_USART_CSR_ERR_MASK             (USART_CSR_OVRE |               \
                                             USART_CSR_PARE |               \
                                             USART_CSR_FRAME |              \
                                             USART_CSR_RXBRK)

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Computes and validates the 16x + 1/64 fractional baud divisor.
 * @details Rejects out-of-range configurations or baud errors exceeding 2.5%.
 *
 * @param[in] clock     APB kernel clock frequency in Hz
 * @param[in] baud      target baud rate
 * @param[in] lcr       LCR data/stop/parity bits
 * @param[in] mcr       MCR flow-control bits
 * @param[out] intdivp  integer divisor (1..65535)
 * @param[out] fracp    6-bit fractional divisor (0..63)
 * @return              Validation status.
 * @retval true         if the configuration is valid.
 * @retval false        if the configuration cannot be applied.
 *
 * @notapi
 */
static inline bool um32_uart_calc_divisor(uint32_t clock,
                                          uint32_t baud,
                                          uint32_t lcr,
                                          uint32_t mcr,
                                          uint32_t *intdivp,
                                          uint32_t *fracp) {
  uint32_t num, scaled_div, intdiv, frac;
  uint64_t actual_num, target_num, error;

  if ((baud == 0U) || (baud > (clock / 16U)) ||
      (lcr > 0x3FU) || ((mcr & ~UM32_UART_MCR_CFG_MASK) != 0U)) {
    return false;
  }

  /* Baud = clock / (16 * (intdiv + frac / 64)) = (4 * clock) / scaled_div.*/
  num = 4U * clock;
  scaled_div = (num + (baud / 2U)) / baud;
  intdiv = scaled_div >> 6U;
  frac = scaled_div & 0x3FU;
  if ((intdiv == 0U) || (intdiv > 0xFFFFU)) {
    return false;
  }

  actual_num = (uint64_t)scaled_div * (uint64_t)baud;
  target_num = (uint64_t)num;
  error = actual_num > target_num ? actual_num - target_num
                                  : target_num - actual_num;
  if ((error * 40ULL) > actual_num) {
    return false;
  }

  *intdivp = intdiv;
  *fracp = frac;
  return true;
}

/**
 * @brief   Programs the DesignWare 16550 divisor, line format and FIFOs.
 * @details Isolates external RX via internal loopback while programming LCR
 *          and the divisor registers so DesignWare never latches busy-detect
 *          if the external RX pin transitions mid-setup.
 *
 * @param[in] u         pointer to the @p UART_TypeDef register block
 * @param[in] intdiv    integer divisor (1..65535)
 * @param[in] frac      fractional divisor (0..63)
 * @param[in] lcr       LCR data/stop/parity bits
 * @param[in] mcr       MCR flow-control bits
 *
 * @notapi
 */
static inline void um32_uart_setup_hw(UART_TypeDef *u,
                                      uint32_t intdiv,
                                      uint32_t frac,
                                      uint32_t lcr,
                                      uint32_t mcr) {

  u->MCR = UART_MCR_LB;
  u->DLF = frac;
  u->LCR = UART_LCR_DLAB;
  u->DLL = intdiv & 0xFFU;
  u->DLH = (intdiv >> 8U) & 0xFFU;
  u->LCR = lcr;
  (void)u->USR;
  u->FCR = UART_FCR_FIFOE | UART_FCR_RT_0 |
           UART_FCR_RFIFOR | UART_FCR_XFIFOR;
  u->MCR = mcr & UM32_UART_MCR_CFG_MASK;
  (void)u->LSR;
}

/**
 * @brief   Computes and validates USART7/USART8 MR and BRGR register values.
 * @details Maps the shared @p lcr / @p mcr format onto @p USART_MR, supports
 *          16x, 8x and @p MCK/DIV baud generation with 1/8 fractional @p FP,
 *          and rejects baud errors exceeding 2.5%.
 *
 * @param[in] u         pointer to the @p USART_TypeDef register block
 * @param[in] clock     APB kernel clock frequency in Hz
 * @param[in] baud      target baud rate
 * @param[in] lcr       LCR data/stop/parity bits
 * @param[in] mcr       MCR flow-control bits
 * @param[out] mrp      computed @p USART_MR value
 * @param[out] brgrp    computed @p USART_BRGR value
 * @return              Validation status.
 * @retval true         if the configuration is valid.
 * @retval false        if the configuration cannot be applied.
 *
 * @notapi
 */
static inline bool um32_usart_calc_config(const USART_TypeDef *u,
                                          uint32_t clock,
                                          uint32_t baud,
                                          uint32_t lcr,
                                          uint32_t mcr,
                                          uint32_t *mrp,
                                          uint32_t *brgrp) {
  uint32_t mr, eff_clk, over_shift, scaled, cd, fp, div_field;
  uint64_t actual_num, target_num, error;

  if ((baud == 0U) || (baud > (clock / 8U)) ||
      (lcr > 0x3FU) || ((mcr & ~UM32_UART_MCR_CFG_MASK) != 0U)) {
    return false;
  }

  /* Preserve reset Manchester delimiter bits ONEBIT and MODSYNC in MR.*/
  mr = USART_MR_ONEBIT | USART_MR_MODSYNC;
  if ((mcr & UART_MCR_AFCE) != 0U) {
    mr |= USART_MR_MODE_1;
  }

  /* Data length: LCR.DLS[1:0] (5..8 bits) maps 1:1 to MR.CHRL[1:0].*/
  mr |= (lcr & UART_LCR_DLS) << USART_MR_CHRL_Pos;

  /* Stop bits: 5-bit + STOP selects 1.5 stop bits, 6..8-bit + STOP -> 2.*/
  if ((lcr & UART_LCR_STOP) != 0U) {
    if ((lcr & UART_LCR_DLS) == UM32_UART_LCR_WL5) {
      mr |= USART_MR_NBSTOP_0;
    }
    else {
      mr |= USART_MR_NBSTOP_1;
    }
  }

  /* Parity: none (100b), even (000b), odd (001b), space (010b), mark (011b).*/
  if ((lcr & UART_LCR_PEN) == 0U) {
    mr |= USART_MR_PAR_2;
  }
  else if ((lcr & UM32_UART_LCR_SP) != 0U) {
    mr |= ((lcr & UART_LCR_EPS) != 0U) ? USART_MR_PAR_1
                                       : (USART_MR_PAR_1 | USART_MR_PAR_0);
  }
  else if ((lcr & UART_LCR_EPS) == 0U) {
    mr |= USART_MR_PAR_0;
  }

  /* Select 16x (OVER=0), 8x (OVER=1), or MCK/DIV for very low baud rates.*/
  eff_clk = clock;
  if (baud > (clock / 16U)) {
    mr |= USART_MR_OVER;
    over_shift = 0U;
  }
  else {
    over_shift = 1U;
    scaled = (eff_clk + (baud << 0U)) / (2U * baud);
    if ((scaled >> 3U) > 0xFFFFU) {
      div_field = (u == USART7) ?
                  ((RCM->CFGR1 & RCM_CFGR1_USART7_DIV) >>
                   RCM_CFGR1_USART7_DIV_Pos) :
                  ((RCM->CFGR1 & RCM_CFGR1_USART8_DIV) >>
                   RCM_CFGR1_USART8_DIV_Pos);
      if (div_field == 0U) {
        return false;
      }
      eff_clk = clock / (div_field + 1U);
      mr |= USART_MR_USCLKS_0;
    }
  }

  /* Scaled = 8 * CD + FP; baud = eff_clk / ((1 << over_shift) * scaled).*/
  if (over_shift != 0U) {
    scaled = (eff_clk + baud) / (2U * baud);
    target_num = (uint64_t)eff_clk;
    actual_num = 2ULL * (uint64_t)scaled * (uint64_t)baud;
  }
  else {
    scaled = (eff_clk + (baud / 2U)) / baud;
    target_num = (uint64_t)eff_clk;
    actual_num = (uint64_t)scaled * (uint64_t)baud;
  }

  cd = scaled >> 3U;
  fp = scaled & 0x7U;
  if ((cd == 0U) || (cd > 0xFFFFU)) {
    return false;
  }

  error = actual_num > target_num ? actual_num - target_num
                                  : target_num - actual_num;
  if ((error * 40ULL) > actual_num) {
    return false;
  }

  *mrp = mr;
  *brgrp = (cd << USART_BRGR_CD_Pos) | (fp << USART_BRGR_FP_Pos);
  return true;
}

/**
 * @brief   Programs the USART7/USART8 registers and arms RX idle timeout.
 *
 * @param[in] u         pointer to the @p USART_TypeDef register block
 * @param[in] mr        computed @p USART_MR value
 * @param[in] brgr      computed @p USART_BRGR value
 * @param[in] mcr       MCR flow-control bits
 *
 * @notapi
 */
static inline void um32_usart_setup_hw(USART_TypeDef *u,
                                       uint32_t mr,
                                       uint32_t brgr,
                                       uint32_t mcr) {
  uint32_t cr_en = USART_CR_RXEN | USART_CR_TXEN;

  u->IDR  = 0xFFFFFFFFUL;
  u->WPMR = UM32_USART_WPMR_UNLOCK;
  u->CR   = USART_CR_RSTRX | USART_CR_RSTTX |
            USART_CR_RXDIS | USART_CR_TXDIS | USART_CR_RSTSTA;
  u->BRGR = brgr;
  u->MR   = mr;
  u->TTGR = 0U;
  u->RTOR = UM32_USART_IDLE_TO_BITS;
  u->CR   = USART_CR_STTTO;
  if ((mcr & (UART_MCR_AFCE | UART_MCR_RTS)) == UART_MCR_RTS) {
    cr_en |= USART_CR_RTSEN;
  }
  u->CR   = cr_en;
  (void)u->CSR;
}

#endif /* UM32_UART_H */

/** @} */
