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
 * @file    SPIv1/hal_spi_lld.c
 * @brief   UM324xF Classic HAL SPI master low level driver source.
 *
 * @addtogroup SPI
 * @{
 */

#include "hal.h"

#if (HAL_USE_SPI == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/** @brief SPI1 driver identifier.*/
#if (UM32_SPI_USE_SPI1 == TRUE) || defined(__DOXYGEN__)
SPIDriver SPID1;
#endif

/** @brief SPI2 driver identifier.*/
#if (UM32_SPI_USE_SPI2 == TRUE) || defined(__DOXYGEN__)
SPIDriver SPID2;
#endif

/** @brief SPI3 driver identifier.*/
#if (UM32_SPI_USE_SPI3 == TRUE) || defined(__DOXYGEN__)
SPIDriver SPID3;
#endif

/** @brief SPI4 driver identifier.*/
#if (UM32_SPI_USE_SPI4 == TRUE) || defined(__DOXYGEN__)
SPIDriver SPID4;
#endif

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Starts an asynchronous full-duplex FIFO transfer.
 */
static void spi_lld_start_transfer(SPIDriver *spip,
                                   size_t n,
                                   const void *txbuf,
                                   void *rxbuf) {

  spip->txptr  = txbuf;
  spip->rxptr  = rxbuf;
  spip->tx_rem = n;
  spip->rx_rem = n;

  um32_spi_arm_transfer_hw(spip->spi,
                           spip->fshift,
                           &spip->txptr,
                           &spip->tx_rem,
                           n);
}

/**
 * @brief   Shared SPI interrupt service routine.
 */
static void spi_lld_serve_interrupt(SPIDriver *spip) {
  bool complete = false;

  osalSysLockFromISR();

  if ((spip->state == SPI_ACTIVE) && (spip->rx_rem > 0U)) {
    um32_spi_pump_fifos(spip->spi,
                        spip->fshift,
                        &spip->txptr,
                        &spip->rxptr,
                        &spip->tx_rem,
                        &spip->rx_rem);
    if (spip->rx_rem == 0U) {
      um32_spi_disarm_irqs(spip->spi);
      complete = true;
    }
  }
  else {
    um32_spi_disarm_irqs(spip->spi);
  }

  osalSysUnlockFromISR();

  if (complete) {
    _spi_isr_code(spip);
  }
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if (UM32_SPI_USE_SPI1 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   SPI1 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_SPI1_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  spi_lld_serve_interrupt(&SPID1);

  OSAL_IRQ_EPILOGUE();
}
#endif

#if (UM32_SPI_USE_SPI2 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   SPI2 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_SPI2_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  spi_lld_serve_interrupt(&SPID2);

  OSAL_IRQ_EPILOGUE();
}
#endif

#if (UM32_SPI_USE_SPI3 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   SPI3 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_SPI3_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  spi_lld_serve_interrupt(&SPID3);

  OSAL_IRQ_EPILOGUE();
}
#endif

#if (UM32_SPI_USE_SPI4 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   SPI4 interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_SPI4_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  spi_lld_serve_interrupt(&SPID4);

  OSAL_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level SPI driver initialization.
 *
 * @notapi
 */
void spi_lld_init(void) {

#if UM32_SPI_USE_SPI1 == TRUE
  spiObjectInit(&SPID1);
  SPID1.spi = SPI1;
#endif

#if UM32_SPI_USE_SPI2 == TRUE
  spiObjectInit(&SPID2);
  SPID2.spi = SPI2;
#endif

#if UM32_SPI_USE_SPI3 == TRUE
  spiObjectInit(&SPID3);
  SPID3.spi = SPI3;
#endif

#if UM32_SPI_USE_SPI4 == TRUE
  spiObjectInit(&SPID4);
  SPID4.spi = SPI4;
#endif
}

/**
 * @brief   Configures and activates the SPI peripheral.
 *
 * @param[in] spip      pointer to the @p SPIDriver object
 *
 * @notapi
 */
void spi_lld_start(SPIDriver *spip) {
  uint32_t cctl;
  uint32_t spilen;
  uint32_t spbrg;

  if (spip->state == SPI_STOP) {
    if (false) {
    }
#if UM32_SPI_USE_SPI1 == TRUE
    else if (&SPID1 == spip) {
      rcmEnableSPI1();
      rcmResetSPI1();
      nvicEnableVector(UM32_SPI1_NUMBER, UM32_SPI_SPI1_IRQ_PRIORITY);
    }
#endif
#if UM32_SPI_USE_SPI2 == TRUE
    else if (&SPID2 == spip) {
      rcmEnableSPI2();
      rcmResetSPI2();
      nvicEnableVector(UM32_SPI2_NUMBER, UM32_SPI_SPI2_IRQ_PRIORITY);
    }
#endif
#if UM32_SPI_USE_SPI3 == TRUE
    else if (&SPID3 == spip) {
      rcmEnableSPI3();
      rcmResetSPI3();
      nvicEnableVector(UM32_SPI3_NUMBER, UM32_SPI_SPI3_IRQ_PRIORITY);
    }
#endif
#if UM32_SPI_USE_SPI4 == TRUE
    else if (&SPID4 == spip) {
      rcmEnableSPI4();
      rcmResetSPI4();
      nvicEnableVector(UM32_SPI4_NUMBER, UM32_SPI_SPI4_IRQ_PRIORITY);
    }
#endif
    else {
      osalDbgAssert(false, "invalid SPI instance");
    }
  }

  cctl = spip->config->cctl;
  if ((cctl & SPI_CCTL_SPILEN_Msk) == 0U) {
    cctl |= UM32_SPI_CCTL_8BIT;
  }

  spilen = (cctl & SPI_CCTL_SPILEN_Msk) >> SPI_CCTL_SPILEN_Pos;
  if (spilen <= 7U) {
    spip->fshift = 0U;
  }
  else if (spilen <= 15U) {
    spip->fshift = 1U;
  }
  else {
    spip->fshift = 2U;
  }

  spbrg = spip->config->spbrg;
  osalDbgAssert((spbrg >= UM32_SPI_SPBRG_MIN) &&
                (spbrg <= UM32_SPI_SPBRG_MAX),
                "invalid SPBRG divider");
  if (spbrg < UM32_SPI_SPBRG_MIN) {
    spbrg = UM32_SPI_SPBRG_MIN;
  }
  else if (spbrg > UM32_SPI_SPBRG_MAX) {
    spbrg = UM32_SPI_SPBRG_MAX;
  }

  spip->tx_rem = 0U;
  spip->rx_rem = 0U;
  um32_spi_configure_master(spip->spi, cctl, spbrg);
}

/**
 * @brief   Deactivates the SPI peripheral.
 *
 * @param[in] spip      pointer to the @p SPIDriver object
 *
 * @notapi
 */
void spi_lld_stop(SPIDriver *spip) {

  if (spip->state == SPI_READY) {
    spip->tx_rem = 0U;
    spip->rx_rem = 0U;
    um32_spi_reset_hw(spip->spi);

    if (false) {
    }
#if UM32_SPI_USE_SPI1 == TRUE
    else if (&SPID1 == spip) {
      nvicDisableVector(UM32_SPI1_NUMBER);
      rcmDisableSPI1();
    }
#endif
#if UM32_SPI_USE_SPI2 == TRUE
    else if (&SPID2 == spip) {
      nvicDisableVector(UM32_SPI2_NUMBER);
      rcmDisableSPI2();
    }
#endif
#if UM32_SPI_USE_SPI3 == TRUE
    else if (&SPID3 == spip) {
      nvicDisableVector(UM32_SPI3_NUMBER);
      rcmDisableSPI3();
    }
#endif
#if UM32_SPI_USE_SPI4 == TRUE
    else if (&SPID4 == spip) {
      nvicDisableVector(UM32_SPI4_NUMBER);
      rcmDisableSPI4();
    }
#endif
    else {
      osalDbgAssert(false, "invalid SPI instance");
    }
  }
}

/**
 * @brief   Ignores data on the SPI bus.
 *
 * @param[in] spip      pointer to the @p SPIDriver object
 * @param[in] n         number of frames to ignore
 *
 * @notapi
 */
void spi_lld_ignore(SPIDriver *spip, size_t n) {

  spi_lld_start_transfer(spip, n, NULL, NULL);
}

/**
 * @brief   Exchanges data on the SPI bus.
 *
 * @param[in] spip      pointer to the @p SPIDriver object
 * @param[in] n         number of frames to exchange
 * @param[in] txbuf     pointer to the transmit buffer
 * @param[out] rxbuf    pointer to the receive buffer
 *
 * @notapi
 */
void spi_lld_exchange(SPIDriver *spip, size_t n,
                      const void *txbuf, void *rxbuf) {

  spi_lld_start_transfer(spip, n, txbuf, rxbuf);
}

/**
 * @brief   Sends data over the SPI bus.
 *
 * @param[in] spip      pointer to the @p SPIDriver object
 * @param[in] n         number of frames to send
 * @param[in] txbuf     pointer to the transmit buffer
 *
 * @notapi
 */
void spi_lld_send(SPIDriver *spip, size_t n, const void *txbuf) {

  spi_lld_start_transfer(spip, n, txbuf, NULL);
}

/**
 * @brief   Receives data from the SPI bus.
 *
 * @param[in] spip      pointer to the @p SPIDriver object
 * @param[in] n         number of frames to receive
 * @param[out] rxbuf    pointer to the receive buffer
 *
 * @notapi
 */
void spi_lld_receive(SPIDriver *spip, size_t n, void *rxbuf) {

  spi_lld_start_transfer(spip, n, NULL, rxbuf);
}

/**
 * @brief   Exchanges one frame using a polled wait.
 *
 * @param[in] spip      pointer to the @p SPIDriver object
 * @param[in] frame     the data frame to send over the SPI bus
 * @return              The received data frame from the SPI bus.
 *
 * @notapi
 */
uint32_t spi_lld_polled_exchange(SPIDriver *spip, uint32_t frame) {

  return um32_spi_polled_exchange_hw(spip->spi, frame);
}

#endif /* HAL_USE_SPI == TRUE */

/** @} */
