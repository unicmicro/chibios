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
 * @brief   UM324xF XHAL SPI master low level driver source.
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
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Driver default configuration.
 */
static const hal_spi_config_t spi_default_config = SPI_DEFAULT_CONFIGURATION;

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Validates an XHAL SPI configuration and derives @p CCTL / @p fshift.
 */
static bool spi_lld_validate_config(const hal_spi_config_t *config,
                                    uint32_t *cctlp,
                                    uint8_t *fshiftp) {
  uint32_t cctl;
  uint32_t spilen;
  uint32_t min_spilen;
  uint32_t max_spilen;

  if ((config->mode & (SPI_MODE_CIRCULAR | SPI_MODE_SLAVE)) != 0U) {
    return false;
  }

  if ((config->cctl & ~UM32_SPI_CCTL_ALLOWED_MASK) != 0U) {
    return false;
  }

  if ((config->spbrg < UM32_SPI_SPBRG_MIN) ||
      (config->spbrg > UM32_SPI_SPBRG_MAX)) {
    return false;
  }

  cctl = config->cctl;
  switch (config->mode & SPI_MODE_FSIZE_MASK) {
  case SPI_MODE_FSIZE_8:
    if ((cctl & SPI_CCTL_SPILEN_Msk) == 0U) {
      cctl |= UM32_SPI_CCTL_8BIT;
    }
    min_spilen = 1U;
    max_spilen = 7U;
    *fshiftp   = 0U;
    break;
  case SPI_MODE_FSIZE_16:
    if ((cctl & SPI_CCTL_SPILEN_Msk) == 0U) {
      cctl |= UM32_SPI_CCTL_16BIT;
    }
    min_spilen = 8U;
    max_spilen = 15U;
    *fshiftp   = 1U;
    break;
  case SPI_MODE_FSIZE_32:
    if ((cctl & SPI_CCTL_SPILEN_Msk) == 0U) {
      cctl |= UM32_SPI_CCTL_32BIT;
    }
    min_spilen = 16U;
    max_spilen = 31U;
    *fshiftp   = 2U;
    break;
  default:
    return false;
  }

  spilen = (cctl & SPI_CCTL_SPILEN_Msk) >> SPI_CCTL_SPILEN_Pos;
  if ((spilen < min_spilen) || (spilen > max_spilen)) {
    return false;
  }

  *cctlp = cctl;

  return true;
}

/**
 * @brief   Deactivates SPI hardware and gates its clock.
 */
static void spi_lld_deactivate(SPIDriver *spip) {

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
    chDbgAssert(false, "invalid SPI instance");
  }
}

/**
 * @brief   Starts an asynchronous full-duplex FIFO transfer.
 */
static msg_t spi_lld_start_transfer(SPIDriver *spip,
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

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Shared SPI interrupt service routine.
 */
static void spi_lld_serve_interrupt(SPIDriver *spip) {

  chSysLockFromISR();

  if ((spip->state == HAL_DRV_STATE_ACTIVE) && (spip->rx_rem > 0U)) {
    um32_spi_pump_fifos(spip->spi,
                        spip->fshift,
                        &spip->txptr,
                        &spip->rxptr,
                        &spip->tx_rem,
                        &spip->rx_rem);
    if (spip->rx_rem == 0U) {
      um32_spi_disarm_irqs(spip->spi);
      _spi_isr_complete_code_i(spip);
    }
  }
  else {
    um32_spi_disarm_irqs(spip->spi);
  }

  chSysUnlockFromISR();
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
CH_IRQ_HANDLER(UM32_SPI1_HANDLER) {

  CH_IRQ_PROLOGUE();

  spi_lld_serve_interrupt(&SPID1);

  CH_IRQ_EPILOGUE();
}
#endif

#if (UM32_SPI_USE_SPI2 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   SPI2 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_SPI2_HANDLER) {

  CH_IRQ_PROLOGUE();

  spi_lld_serve_interrupt(&SPID2);

  CH_IRQ_EPILOGUE();
}
#endif

#if (UM32_SPI_USE_SPI3 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   SPI3 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_SPI3_HANDLER) {

  CH_IRQ_PROLOGUE();

  spi_lld_serve_interrupt(&SPID3);

  CH_IRQ_EPILOGUE();
}
#endif

#if (UM32_SPI_USE_SPI4 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   SPI4 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_SPI4_HANDLER) {

  CH_IRQ_PROLOGUE();

  spi_lld_serve_interrupt(&SPID4);

  CH_IRQ_EPILOGUE();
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
 * @return              The operation status.
 *
 * @notapi
 */
msg_t spi_lld_start(SPIDriver *spip) {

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
    chDbgAssert(false, "invalid SPI instance");
    return HAL_RET_NO_RESOURCE;
  }

  spip->config = spi_lld_setcfg(spip, (const hal_spi_config_t *)spip->config);
  if (spip->config == NULL) {
    spi_lld_deactivate(spip);
    return HAL_RET_CONFIG_ERROR;
  }

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the SPI peripheral.
 *
 * @param[in] spip      pointer to the @p SPIDriver object
 *
 * @notapi
 */
void spi_lld_stop(SPIDriver *spip) {

  spi_lld_deactivate(spip);
}

/**
 * @brief   SPI configuration.
 *
 * @param[in] spip      pointer to the @p SPIDriver object
 * @param[in] config    pointer to the @p hal_spi_config_t structure
 * @return              A pointer to the current configuration structure.
 * @retval NULL         if the configuration failed.
 *
 * @notapi
 */
const hal_spi_config_t *spi_lld_setcfg(SPIDriver *spip,
                                       const hal_spi_config_t *config) {
  uint32_t cctl;
  uint8_t fshift;

  if (config == NULL) {
    config = &spi_default_config;
  }

  if (!spi_lld_validate_config(config, &cctl, &fshift)) {
    return NULL;
  }

  spip->fshift = fshift;
  spip->tx_rem = 0U;
  spip->rx_rem = 0U;
  um32_spi_configure_master(spip->spi, cctl, config->spbrg);

  return config;
}

/**
 * @brief   Selects one of the pre-defined SPI configurations.
 *
 * @param[in] spip      pointer to the @p SPIDriver object
 * @param[in] cfgnum    driver configuration number
 * @return              The configuration pointer.
 *
 * @notapi
 */
const hal_spi_config_t *spi_lld_selcfg(SPIDriver *spip,
                                       unsigned cfgnum) {
#if SPI_USE_CONFIGURATIONS == TRUE
  extern const spi_configurations_t spi_configurations;

  if (cfgnum >= spi_configurations.cfgsnum) {
    return NULL;
  }

  return spi_lld_setcfg(spip, &spi_configurations.cfgs[cfgnum]);
#else

  if (cfgnum > 0U) {
    return NULL;
  }

  return spi_lld_setcfg(spip, NULL);
#endif
}

/**
 * @brief   Ignores data on the SPI bus.
 */
msg_t spi_lld_ignore(SPIDriver *spip, size_t n) {

  return spi_lld_start_transfer(spip, n, NULL, NULL);
}

/**
 * @brief   Exchanges data on the SPI bus.
 */
msg_t spi_lld_exchange(SPIDriver *spip, size_t n,
                       const void *txbuf, void *rxbuf) {

  return spi_lld_start_transfer(spip, n, txbuf, rxbuf);
}

/**
 * @brief   Sends data over the SPI bus.
 */
msg_t spi_lld_send(SPIDriver *spip, size_t n, const void *txbuf) {

  return spi_lld_start_transfer(spip, n, txbuf, NULL);
}

/**
 * @brief   Receives data from the SPI bus.
 */
msg_t spi_lld_receive(SPIDriver *spip, size_t n, void *rxbuf) {

  return spi_lld_start_transfer(spip, n, NULL, rxbuf);
}

/**
 * @brief   Aborts the ongoing SPI operation, if any.
 */
msg_t spi_lld_stop_transfer(SPIDriver *spip, size_t *sizep) {

  um32_spi_disarm_irqs(spip->spi);

  if (sizep != NULL) {
    *sizep = spip->rx_rem;
  }

  spip->tx_rem = 0U;
  spip->rx_rem = 0U;
  um32_spi_wait_idle_and_drain(spip->spi);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Exchanges one frame using a polled wait.
 */
uint32_t spi_lld_polled_exchange(SPIDriver *spip, uint32_t frame) {

  return um32_spi_polled_exchange_hw(spip->spi, frame);
}

#endif /* HAL_USE_SPI == TRUE */

/** @} */
