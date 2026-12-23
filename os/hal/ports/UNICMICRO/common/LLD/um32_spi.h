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
 * @file    common/LLD/um32_spi.h
 * @brief   UM324xF SPI master register helpers shared by HAL and XHAL.
 *
 * @addtogroup SPI
 * @{
 */

#ifndef UM32_SPI_H
#define UM32_SPI_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Depth of the 32-bit wide SPI TX and RX FIFOs.
 */
#define UM32_SPI_FIFO_DEPTH                 8U

/**
 * @brief   Bounded poll budget waiting for TX shift register idle.
 */
#define UM32_SPI_DRAIN_POLLS                262144U

/**
 * @name    SPI register reset and mask constants
 * @{
 */
#define UM32_SPI_CCTL_RESET_VALUE           0x00000700UL
#define UM32_SPI_SCSR_NONE                  0x000000FFUL
#define UM32_SPI_INTCLR_ALL                 0x000000FFUL
#define UM32_SPI_SPBRG_MIN                  2U
#define UM32_SPI_SPBRG_MAX                  65535U

#define UM32_SPI_CCTL_ALLOWED_MASK          (SPI_CCTL_CKPH |                \
                                             SPI_CCTL_CKPL |                \
                                             SPI_CCTL_TI_MOD |              \
                                             SPI_CCTL_RXEDGE |              \
                                             SPI_CCTL_LSBFE |               \
                                             SPI_CCTL_SPILEN)
/** @} */

/**
 * @name    SPI CCTL and SPBRG helper macros
 * @{
 */
/**
 * @brief   Encodes character bit length (2..32 bits) for @p SPI_CCTL.SPILEN.
 */
#define UM32_SPI_CCTL_SPILEN(bits)                                          \
  ((((uint32_t)(bits) - 1U) << SPI_CCTL_SPILEN_Pos) & SPI_CCTL_SPILEN_Msk)

#define UM32_SPI_CCTL_8BIT                  UM32_SPI_CCTL_SPILEN(8U)
#define UM32_SPI_CCTL_16BIT                 UM32_SPI_CCTL_SPILEN(16U)
#define UM32_SPI_CCTL_32BIT                 UM32_SPI_CCTL_SPILEN(32U)

/**
 * @brief   Computes ceiling @p SPBRG divider so @p f_SCLK <= @p hz.
 */
#define UM32_SPI_SPBRG_DIV(pclk, hz)                                        \
  (((uint32_t)(pclk) + (uint32_t)(hz) - 1U) / (uint32_t)(hz))
/** @} */

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Drains any unread entries from the SPI RX FIFO.
 */
static inline void um32_spi_drain_rx(SPI_TypeDef *spi) {

  while ((spi->CSTAT & SPI_CSTAT_RXAVL) != 0U) {
    (void)spi->RXREG;
  }
}

/**
 * @brief   Masks SPI interrupt sources and closes the global interrupt gate.
 */
static inline void um32_spi_disarm_irqs(SPI_TypeDef *spi) {

  spi->INTEN  = 0U;
  spi->GCTL  &= ~SPI_GCTL_INT_EN;
  spi->INTCLR = UM32_SPI_INTCLR_ALL;
}

/**
 * @brief   Waits (bounded) for TX FIFO + shift register empty and drains RX.
 */
static inline void um32_spi_wait_idle_and_drain(SPI_TypeDef *spi) {
  uint32_t polls = UM32_SPI_DRAIN_POLLS;

  while ((spi->CSTAT & SPI_CSTAT_TXEPT) == 0U) {
    if ((spi->CSTAT & SPI_CSTAT_RXAVL) != 0U) {
      (void)spi->RXREG;
    }
    if (polls == 0U) {
      break;
    }
    polls--;
  }

  um32_spi_drain_rx(spi);
  spi->INTCLR = UM32_SPI_INTCLR_ALL;
}

/**
 * @brief   Restores an SPI peripheral to its documented reset state.
 */
static inline void um32_spi_reset_hw(SPI_TypeDef *spi) {

  spi->GCTL   = 0U;
  spi->INTEN  = 0U;
  spi->INTCLR = UM32_SPI_INTCLR_ALL;
  spi->CCTL   = UM32_SPI_CCTL_RESET_VALUE;
  spi->SPBRG  = UM32_SPI_SPBRG_MIN;
  spi->SCSR   = UM32_SPI_SCSR_NONE;
}

/**
 * @brief   Configures and enables an SPI peripheral in full-duplex master mode.
 *
 * @param[in] spi       pointer to the @p SPI_TypeDef registers
 * @param[in] cctl      validated @p SPI_CCTL value (including @p SPILEN)
 * @param[in] spbrg     clock divider in @p 2..65535
 */
static inline void um32_spi_configure_master(SPI_TypeDef *spi,
                                             uint32_t cctl,
                                             uint32_t spbrg) {

  if ((spi->GCTL & SPI_GCTL_EN) != 0U) {
    um32_spi_wait_idle_and_drain(spi);
  }

  spi->GCTL   = 0U;
  spi->INTEN  = 0U;
  spi->INTCLR = UM32_SPI_INTCLR_ALL;
  spi->CCTL   = cctl & UM32_SPI_CCTL_ALLOWED_MASK;
  spi->SPBRG  = spbrg;
  spi->SCSR   = UM32_SPI_SCSR_NONE;
  spi->GCTL   = SPI_GCTL_MM | SPI_GCTL_TXEN | SPI_GCTL_RXEN | SPI_GCTL_EN;
}

/**
 * @brief   Fetches one TX frame from memory (or @p 0xFFFFFFFF idle word).
 */
static inline uint32_t um32_spi_fetch_tx(uint8_t fshift, const void **txptrp) {
  uint32_t data = 0xFFFFFFFFUL;

  if (*txptrp != NULL) {
    if (fshift == 0U) {
      const uint8_t *p = (const uint8_t *)*txptrp;

      data = (uint32_t)(*p++);
      *txptrp = p;
    }
    else if (fshift == 1U) {
      const uint16_t *p = (const uint16_t *)*txptrp;

      data = (uint32_t)(*p++);
      *txptrp = p;
    }
    else {
      const uint32_t *p = (const uint32_t *)*txptrp;

      data = *p++;
      *txptrp = p;
    }
  }

  return data;
}

/**
 * @brief   Stores one RX frame to memory (or discards it if @p NULL).
 */
static inline void um32_spi_store_rx(uint8_t fshift,
                                     void **rxptrp,
                                     uint32_t data) {

  if (*rxptrp != NULL) {
    if (fshift == 0U) {
      uint8_t *p = (uint8_t *)*rxptrp;

      *p++ = (uint8_t)data;
      *rxptrp = p;
    }
    else if (fshift == 1U) {
      uint16_t *p = (uint16_t *)*rxptrp;

      *p++ = (uint16_t)data;
      *rxptrp = p;
    }
    else {
      uint32_t *p = (uint32_t *)*rxptrp;

      *p++ = data;
      *rxptrp = p;
    }
  }
}

/**
 * @brief   Arms an interrupt-driven transfer by pre-filling up to 8 TX frames.
 * @note    Deliberately does not pop @p RXREG so completion always occurs in
 *          ISR context after the caller releases the system lock.
 */
static inline void um32_spi_arm_transfer_hw(SPI_TypeDef *spi,
                                            uint8_t fshift,
                                            const void **txptrp,
                                            size_t *txremp,
                                            size_t rxrem) {

  um32_spi_drain_rx(spi);
  spi->INTCLR = UM32_SPI_INTCLR_ALL;

  while ((*txremp > 0U) &&
         ((rxrem - *txremp) < UM32_SPI_FIFO_DEPTH) &&
         ((spi->CSTAT & SPI_CSTAT_TXFULL) == 0U)) {
    spi->TXREG = um32_spi_fetch_tx(fshift, txptrp);
    (*txremp)--;
  }

  spi->INTEN = SPI_INTEN_RXIEN;
  spi->GCTL |= SPI_GCTL_INT_EN;
}

/**
 * @brief   Drains available RX frames and refills TX keeping <= 8 in flight.
 */
static inline void um32_spi_pump_fifos(SPI_TypeDef *spi,
                                       uint8_t fshift,
                                       const void **txptrp,
                                       void **rxptrp,
                                       size_t *txremp,
                                       size_t *rxremp) {

  for (;;) {
    spi->INTCLR = SPI_INTCLR_RXICLR;

    while ((*rxremp > 0U) && ((spi->CSTAT & SPI_CSTAT_RXAVL) != 0U)) {
      um32_spi_store_rx(fshift, rxptrp, spi->RXREG);
      (*rxremp)--;
    }

    while ((*txremp > 0U) &&
           ((*rxremp - *txremp) < UM32_SPI_FIFO_DEPTH) &&
           ((spi->CSTAT & SPI_CSTAT_TXFULL) == 0U)) {
      spi->TXREG = um32_spi_fetch_tx(fshift, txptrp);
      (*txremp)--;
    }

    if ((*rxremp == 0U) || ((spi->CSTAT & SPI_CSTAT_RXAVL) == 0U)) {
      break;
    }
  }
}

/**
 * @brief   Exchanges a single frame synchronously via polling.
 */
static inline uint32_t um32_spi_polled_exchange_hw(SPI_TypeDef *spi,
                                                   uint32_t frame) {
  uint32_t polls = UM32_SPI_DRAIN_POLLS;

  um32_spi_drain_rx(spi);
  spi->TXREG = frame;
  while ((spi->CSTAT & SPI_CSTAT_RXAVL) == 0U) {
    if (polls == 0U) {
      return 0xFFFFFFFFUL;
    }
    polls--;
  }

  return spi->RXREG;
}

#endif /* UM32_SPI_H */

/** @} */
