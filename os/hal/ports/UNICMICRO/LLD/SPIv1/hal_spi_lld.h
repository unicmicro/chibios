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
 * @file    SPIv1/hal_spi_lld.h
 * @brief   UM324xF Classic HAL SPI master low level driver header.
 *
 * @addtogroup SPI
 * @{
 */

#ifndef HAL_SPI_LLD_H
#define HAL_SPI_LLD_H

#if (HAL_USE_SPI == TRUE) || defined(__DOXYGEN__)

#include "um32_spi.h"

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Circular mode support flag.
 */
#define SPI_SUPPORTS_CIRCULAR               FALSE

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    UM324xF SPI configuration options
 * @{
 */
/**
 * @brief   SPI1 driver enable switch.
 */
#if !defined(UM32_SPI_USE_SPI1) || defined(__DOXYGEN__)
#define UM32_SPI_USE_SPI1                   FALSE
#endif

/**
 * @brief   SPI2 driver enable switch.
 */
#if !defined(UM32_SPI_USE_SPI2) || defined(__DOXYGEN__)
#define UM32_SPI_USE_SPI2                   FALSE
#endif

/**
 * @brief   SPI3 driver enable switch.
 */
#if !defined(UM32_SPI_USE_SPI3) || defined(__DOXYGEN__)
#define UM32_SPI_USE_SPI3                   FALSE
#endif

/**
 * @brief   SPI4 driver enable switch.
 */
#if !defined(UM32_SPI_USE_SPI4) || defined(__DOXYGEN__)
#define UM32_SPI_USE_SPI4                   FALSE
#endif

/**
 * @brief   SPI1 interrupt priority level setting.
 */
#if !defined(UM32_SPI_SPI1_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_SPI_SPI1_IRQ_PRIORITY          10
#endif

/**
 * @brief   SPI2 interrupt priority level setting.
 */
#if !defined(UM32_SPI_SPI2_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_SPI_SPI2_IRQ_PRIORITY          10
#endif

/**
 * @brief   SPI3 interrupt priority level setting.
 */
#if !defined(UM32_SPI_SPI3_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_SPI_SPI3_IRQ_PRIORITY          10
#endif

/**
 * @brief   SPI4 interrupt priority level setting.
 */
#if !defined(UM32_SPI_SPI4_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_SPI_SPI4_IRQ_PRIORITY          10
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if SPI_SELECT_MODE == SPI_SELECT_MODE_LLD
#error "SPI_SELECT_MODE_LLD is not supported by the UM324xF SPI driver"
#endif

#if !UM32_SPI_USE_SPI1 && !UM32_SPI_USE_SPI2 &&                             \
    !UM32_SPI_USE_SPI3 && !UM32_SPI_USE_SPI4
#error "SPI driver activated but no SPI peripheral assigned"
#endif

#if UM32_SPI_USE_SPI1
#if !UM32_HAS_SPI1
#error "SPI1 not present in the selected device"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_SPI_SPI1_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to SPI1"
#endif
#endif

#if UM32_SPI_USE_SPI2
#if !UM32_HAS_SPI2
#error "SPI2 not present in the selected device"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_SPI_SPI2_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to SPI2"
#endif
#endif

#if UM32_SPI_USE_SPI3
#if !UM32_HAS_SPI3
#error "SPI3 not present in the selected device"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_SPI_SPI3_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to SPI3"
#endif
#endif

#if UM32_SPI_USE_SPI4
#if !UM32_HAS_SPI4
#error "SPI4 not present in the selected device"
#endif
#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_SPI_SPI4_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to SPI4"
#endif
#endif

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Low level fields of the SPI driver structure.
 */
#define spi_lld_driver_fields                                               \
  /* Pointer to the SPIx registers block.*/                                 \
  SPI_TypeDef               *spi;                                           \
  /* Active transmit buffer pointer.*/                                      \
  const void                *txptr;                                         \
  /* Active receive buffer pointer.*/                                       \
  void                      *rxptr;                                         \
  /* Remaining frames to push into TX FIFO.*/                               \
  size_t                    tx_rem;                                         \
  /* Remaining frames to pop from RX FIFO.*/                                \
  size_t                    rx_rem;                                         \
  /* Log2 of memory frame size in bytes (0, 1 or 2).*/                      \
  uint8_t                   fshift;

/**
 * @brief   Low level fields of the SPI configuration structure.
 */
#define spi_lld_config_fields                                               \
  /* SPI_CCTL register initialization value (0 SPILEN defaults to 8-bit).*/ \
  uint32_t                  cctl;                                           \
  /* SPI_SPBRG clock divider (2..65535, f_SCLK = f_PCLK / spbrg).*/         \
  uint32_t                  spbrg;

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if (UM32_SPI_USE_SPI1 == TRUE) && !defined(__DOXYGEN__)
extern SPIDriver SPID1;
#endif

#if (UM32_SPI_USE_SPI2 == TRUE) && !defined(__DOXYGEN__)
extern SPIDriver SPID2;
#endif

#if (UM32_SPI_USE_SPI3 == TRUE) && !defined(__DOXYGEN__)
extern SPIDriver SPID3;
#endif

#if (UM32_SPI_USE_SPI4 == TRUE) && !defined(__DOXYGEN__)
extern SPIDriver SPID4;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void spi_lld_init(void);
  void spi_lld_start(SPIDriver *spip);
  void spi_lld_stop(SPIDriver *spip);
  void spi_lld_ignore(SPIDriver *spip, size_t n);
  void spi_lld_exchange(SPIDriver *spip, size_t n,
                        const void *txbuf, void *rxbuf);
  void spi_lld_send(SPIDriver *spip, size_t n, const void *txbuf);
  void spi_lld_receive(SPIDriver *spip, size_t n, void *rxbuf);
  uint32_t spi_lld_polled_exchange(SPIDriver *spip, uint32_t frame);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_SPI == TRUE */

#endif /* HAL_SPI_LLD_H */

/** @} */
