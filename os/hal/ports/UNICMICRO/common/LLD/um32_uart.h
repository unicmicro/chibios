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
 * @brief   UM324xF UART1..6, USART7..8 and LPUART1 helpers shared by HAL/XHAL.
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
 * @name    Classic HAL SerialConfig / UARTConfig CR1/CR2/CR3 compatibility bits
 * @{
 */
#if !defined(USART_CR1_RE)
#define USART_CR1_SBK                       (1U << 0U)
#define USART_CR1_RWU                       (1U << 1U)
#define USART_CR1_RE                        (1U << 2U)
#define USART_CR1_TE                        (1U << 3U)
#define USART_CR1_IDLEIE                    (1U << 4U)
#define USART_CR1_RXNEIE                    (1U << 5U)
#define USART_CR1_TCIE                      (1U << 6U)
#define USART_CR1_TXEIE                     (1U << 7U)
#define USART_CR1_PEIE                      (1U << 8U)
#define USART_CR1_PS                        (1U << 9U)
#define USART_CR1_PCE                       (1U << 10U)
#define USART_CR1_WAKE                      (1U << 11U)
#define USART_CR1_M                         (1U << 12U)
#define USART_CR1_UE                        (1U << 13U)
#define USART_CR1_OVER8                     (1U << 15U)

#define USART_CR2_LBDIE                     (1U << 6U)
#define USART_CR2_STOP                      (3U << 12U)
#define USART_CR2_STOP1_BITS                (0U << 12U)
#define USART_CR2_STOP0P5_BITS              (1U << 12U)
#define USART_CR2_STOP2_BITS                (2U << 12U)
#define USART_CR2_STOP1P5_BITS              (3U << 12U)
#define USART_CR2_LINEN                     (1U << 14U)

#define USART_CR3_EIE                       (1U << 0U)
#define USART_CR3_IREN                      (1U << 1U)
#define USART_CR3_IRLP                      (1U << 2U)
#define USART_CR3_HDSEL                     (1U << 3U)
#define USART_CR3_NACK                      (1U << 4U)
#define USART_CR3_SCEN                      (1U << 5U)
#define USART_CR3_DMAR                      (1U << 6U)
#define USART_CR3_DMAT                      (1U << 7U)
#define USART_CR3_RTSE                      (1U << 8U)
#define USART_CR3_CTSE                      (1U << 9U)
#define USART_CR3_CTSIE                     (1U << 10U)
#define USART_CR3_ONEBIT                    (1U << 11U)
#endif
/** @} */

/**
 * @brief   DesignWare UART hardware FIFO depth in bytes.
 */
#define UM32_UART_FIFO_DEPTH                16U

/**
 * @brief   DesignWare busy-detect interrupt ID in IIR[3:0].
 */
#define UM32_UART_IIR_IID_BUSY              0x07U

/**
 * @brief   DesignWare IIR[3:0] interrupt IDs.
 */
#define UM32_UART_IIR_IID_NONE              0x01U
#define UM32_UART_IIR_IID_THRE              0x02U
#define UM32_UART_IIR_IID_RDA               0x04U
#define UM32_UART_IIR_IID_RLS               0x06U
#define UM32_UART_IIR_IID_CTI               0x0CU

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

/**
 * @name    LPUART constants and bounded 32 kHz handshake budget
 * @{
 */
#define UM32_LPUART_DEFAULT_BITRATE         9600U
#define UM32_LPUART_EN_POLLS                0x00020000U
#define UM32_LPUART_STA_IDLE                (LPUART_STA_TC | LPUART_STA_TXE)
#define UM32_LPUART_STA_ERR_MASK            (LPUART_STA_RXOV |              \
                                             LPUART_STA_FERR |              \
                                             LPUART_STA_PERR)
#define UM32_LPUART_STA_W1C_MASK            (LPUART_STA_START |             \
                                             LPUART_STA_PERR  |             \
                                             LPUART_STA_FERR  |             \
                                             LPUART_STA_RXOV  |             \
                                             LPUART_STA_MATCH)
#define UM32_LPUART_IF_W1C_ALL              (LPUART_IF_RX_IF    |           \
                                             LPUART_IF_RXNEG_IF |           \
                                             LPUART_IF_TX_IF    |           \
                                             LPUART_IF_TC_IF)
/** @} */

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Translates Classic HAL CR1/CR2/CR3 fields to LCR/MCR and RX mask.
 *
 * @param[in] cr1       CR1 word-length / parity flags
 * @param[in] cr2       CR2 stop-bit flags
 * @param[in] cr3       CR3 RTS/CTS flow-control flags
 * @param[out] lcrp     computed LCR format bits
 * @param[out] mcrp     computed MCR flow-control bits
 * @param[out] rxmaskp  7-bit or 8-bit data mask
 *
 * @notapi
 */
static inline void um32_uart_cr_to_lcr(uint16_t cr1,
                                       uint16_t cr2,
                                       uint16_t cr3,
                                       uint32_t *lcrp,
                                       uint32_t *mcrp,
                                       uint8_t *rxmaskp) {
  uint32_t lcr;
  uint32_t mcr = 0U;
  uint8_t rxmask = 0xFFU;

  if ((cr1 & USART_CR1_PCE) != 0U) {
    if ((cr1 & USART_CR1_M) != 0U) {
      lcr = UM32_UART_LCR_WL8;
    }
    else {
      lcr = UM32_UART_LCR_WL7;
      rxmask = 0x7FU;
    }
    lcr |= ((cr1 & USART_CR1_PS) != 0U) ? UM32_UART_LCR_PARITY_ODD
                                        : UM32_UART_LCR_PARITY_EVEN;
  }
  else {
    lcr = UM32_UART_LCR_WL8;
  }

  if ((cr2 & USART_CR2_STOP) == USART_CR2_STOP2_BITS) {
    lcr |= UM32_UART_LCR_STOP2;
  }

  if ((cr3 & (USART_CR3_RTSE | USART_CR3_CTSE)) != 0U) {
    mcr = UART_MCR_AFCE | UART_MCR_RTS;
  }

  *lcrp = lcr;
  *mcrp = mcr;
  *rxmaskp = rxmask;
}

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

/**
 * @brief   Computes and validates LPUART1 BAUD, MODU and CON register values.
 * @details Supports the six hardware-tabulated rates (300..9600 bit/s within
 *          2.5%), 7 or 8 data bits, 1 or 2 stop bits, and none/even/odd
 *          parity; rejects stick parity, 5/6-bit frames, and flow control.
 *
 * @param[in] baud      target baud rate in bit/s (300..9600)
 * @param[in] lcr       LCR data/stop/parity bits
 * @param[in] mcr       MCR flow-control bits (must be 0 on LPUART)
 * @param[out] baudp    computed @p LPUART_BAUD code (0..5)
 * @param[out] modup    computed @p LPUART_MODU 12-bit modulation word
 * @param[out] conp     computed @p LPUART_CON format + RXEV=BYTE value
 * @return              Validation status.
 * @retval true         if the configuration is supported by LPUART.
 * @retval false        if the configuration cannot be applied.
 *
 * @notapi
 */
static inline bool um32_lpuart_calc_config(uint32_t baud,
                                           uint32_t lcr,
                                           uint32_t mcr,
                                           uint32_t *baudp,
                                           uint32_t *modup,
                                           uint32_t *conp) {
  static const uint16_t rates[6] = {9600U, 4800U, 2400U, 1200U, 600U, 300U};
  static const uint16_t mctls[6] = {
    0x952U, 0xEFBU, 0x6DBU, 0x492U, 0x6D6U, 0x842U
  };
  uint32_t code = 6U;
  uint32_t con = LPUART_CON_RXEV_0;
  uint32_t dls;
  uint32_t i;

  if ((baud == 0U) || (lcr > 0x3FU) || ((lcr & UM32_UART_LCR_SP) != 0U) ||
      (mcr != 0U)) {
    return false;
  }

  for (i = 0U; i < 6U; i++) {
    uint32_t nom = (uint32_t)rates[i];
    uint32_t diff = (baud > nom) ? (baud - nom) : (nom - baud);

    if ((diff * 40U) <= nom) {
      code = i;
      break;
    }
  }
  if (code >= 6U) {
    return false;
  }

  dls = lcr & UART_LCR_DLS;
  if (dls == UM32_UART_LCR_WL7) {
    con |= LPUART_CON_DL;
  }
  else if (dls != UM32_UART_LCR_WL8) {
    return false;
  }

  if ((lcr & UART_LCR_STOP) != 0U) {
    con |= LPUART_CON_SL;
  }

  if ((lcr & UART_LCR_PEN) != 0U) {
    con |= LPUART_CON_PAREN;
    if ((lcr & UART_LCR_EPS) == 0U) {
      con |= LPUART_CON_PTYP;
    }
  }

  *baudp = code;
  *modup = (uint32_t)mctls[code];
  *conp  = con;
  return true;
}

/**
 * @brief   Polls @p LPUART_EN until its 32 kHz synchronized state matches.
 *
 * @param[in] lpu       pointer to the @p LPUART_TypeDef register block
 * @param[in] target    expected @p LPUART_EN_RXEN / @p LPUART_EN_TXEN value
 * @return              @p true if the 32 kHz handshake completed.
 *
 * @notapi
 */
static inline bool um32_lpuart_wait_en(const LPUART_TypeDef *lpu,
                                       uint32_t target) {
  uint32_t polls = UM32_LPUART_EN_POLLS;
  uint32_t mask = LPUART_EN_RXEN | LPUART_EN_TXEN;

  while ((lpu->EN & mask) != (target & mask)) {
    if (polls == 0U) {
      return false;
    }
    polls--;
  }

  return true;
}

/**
 * @brief   Programs and enables LPUART1 (TX + RX) with 32 kHz read-back sync.
 *
 * @param[in] lpu       pointer to the @p LPUART_TypeDef register block
 * @param[in] baud_code @p LPUART_BAUD code (0..5)
 * @param[in] modu      @p LPUART_MODU 12-bit modulation word
 * @param[in] con       @p LPUART_CON frame format and @p RXEV bits
 * @return              @p true if 32 kHz enable read-back succeeded.
 *
 * @notapi
 */
static inline bool um32_lpuart_setup_hw(LPUART_TypeDef *lpu,
                                        uint32_t baud_code,
                                        uint32_t modu,
                                        uint32_t con) {

  lpu->CON &= ~(LPUART_CON_RXIE | LPUART_CON_ERRIE |
                LPUART_CON_TXIE | LPUART_CON_TCIE);
  lpu->EN = 0U;
  if (!um32_lpuart_wait_en(lpu, 0U)) {
    return false;
  }

  lpu->BAUD = baud_code & LPUART_BAUD_BAUD_Msk;
  lpu->MODU = modu & LPUART_MODU_MCTL_Msk;
  lpu->CON  = con;
  (void)lpu->RXD;
  lpu->STA  = UM32_LPUART_STA_W1C_MASK;
  lpu->IF   = LPUART_IF_RX_IF | LPUART_IF_RXNEG_IF | LPUART_IF_TC_IF;

  lpu->EN = LPUART_EN_RXEN | LPUART_EN_TXEN;
  return um32_lpuart_wait_en(lpu, LPUART_EN_RXEN | LPUART_EN_TXEN);
}

/**
 * @brief   Masks LPUART interrupts and disables RX/TX with bounded read-back.
 *
 * @param[in] lpu       pointer to the @p LPUART_TypeDef register block
 *
 * @notapi
 */
static inline void um32_lpuart_stop_hw(LPUART_TypeDef *lpu) {

  lpu->CON &= ~(LPUART_CON_RXIE | LPUART_CON_ERRIE |
                LPUART_CON_TXIE | LPUART_CON_TCIE);
  lpu->EN = 0U;
  (void)um32_lpuart_wait_en(lpu, 0U);
  lpu->STA = UM32_LPUART_STA_W1C_MASK;
  lpu->IF  = LPUART_IF_RX_IF | LPUART_IF_RXNEG_IF | LPUART_IF_TC_IF;
}

/**
 * @brief   Computes the 48-bit-period RX-idle timeout in system timer ticks.
 *
 * @param[in]  st_freq      system tick frequency in Hz
 * @param[in]  max_interval maximum allowed tick interval
 * @param[in]  baud         active bit rate
 * @param[out] ticksp       computed tick count
 * @return                  Validation status.
 * @retval true             if @p *ticksp fits in @p max_interval.
 * @retval false            if @p baud is zero or @p *ticksp overflows.
 *
 * @notapi
 */
static inline bool um32_uart_calc_idle_ticks(uint32_t st_freq,
                                             uint32_t max_interval,
                                             uint32_t baud,
                                             uint32_t *ticksp) {
  uint32_t ticks, extra;

  if (baud == 0U) {
    return false;
  }

  ticks = st_freq / baud;
  extra = (((48U * (st_freq % baud)) + baud - 1U) / baud) + 1U;
  if (ticks > ((max_interval - extra) / 48U)) {
    return false;
  }

  *ticksp = (48U * ticks) + extra;
  return true;
}

#endif /* UM32_UART_H */

/** @} */
