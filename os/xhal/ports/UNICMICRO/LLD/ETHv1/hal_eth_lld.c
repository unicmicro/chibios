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
 * @file    ETHv1/hal_eth_lld.c
 * @brief   UM324xF XHAL low level ETH driver source.
 *
 * @addtogroup HAL_ETH
 * @{
 */

#include <string.h>

#include "hal.h"

#if (HAL_USE_ETH == TRUE) || defined(__DOXYGEN__)

#include "hal_mii.h"

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

#define UM32_ETH_BUF_WORDS          ((uint32_t)UM32_ETH_BUFFERS_SIZE / 4U)

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   Ethernet driver 1.
 */
hal_eth_driver_c ETHD1;

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Per-descriptor acquire/offset tracking structure.
 */
typedef struct {
  uint32_t                  offset;
  uint32_t                  size;
} um32_eth_handle_state_t;

static const uint8_t default_mac_address[6] = UM32_ETH_ETH1_DEFAULT_MAC_ADDRESS;

static const hal_eth_config_t default_eth_config = {
  .mac_address = default_mac_address,
  .media_mode  = UM32_EMAC_DEFAULT_MEDIA
};

static um32_emac_rx_desc_t um32_eth_rx_descs[UM32_ETH_RECEIVE_BUFFERS];
static um32_emac_tx_desc_t um32_eth_tx_descs[UM32_ETH_TRANSMIT_BUFFERS];

static um32_eth_handle_state_t um32_eth_rx_states[UM32_ETH_RECEIVE_BUFFERS];
static um32_eth_handle_state_t um32_eth_tx_states[UM32_ETH_TRANSMIT_BUFFERS];

static uint32_t um32_eth_rx_bufs[UM32_ETH_RECEIVE_BUFFERS][UM32_ETH_BUF_WORDS];
static uint32_t um32_eth_tx_bufs[UM32_ETH_TRANSMIT_BUFFERS][UM32_ETH_BUF_WORDS];

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Returns the ring index of an RX descriptor pointer.
 *
 * @param[in] rdp       pointer into @p um32_eth_rx_descs
 * @return              Descriptor index.
 *
 * @notapi
 */
static inline unsigned um32_eth_rx_index(const um32_emac_rx_desc_t *rdp) {

  return (unsigned)(rdp - &um32_eth_rx_descs[0]);
}

/**
 * @brief   Returns the ring index of a TX descriptor pointer.
 *
 * @param[in] tdp       pointer into @p um32_eth_tx_descs
 * @return              Descriptor index.
 *
 * @notapi
 */
static inline unsigned um32_eth_tx_index(const um32_emac_tx_desc_t *tdp) {

  return (unsigned)(tdp - &um32_eth_tx_descs[0]);
}

/**
 * @brief   Checks whether an opaque RX handle addresses an RX descriptor slot.
 *
 * @param[in] rxh       receive handle
 * @return              @p true if aligned inside @p um32_eth_rx_descs.
 *
 * @notapi
 */
static bool um32_eth_rx_ptr_valid(eth_receive_handle_t rxh) {
  uintptr_t base = (uintptr_t)&um32_eth_rx_descs[0];
  uintptr_t limit = (uintptr_t)&um32_eth_rx_descs[UM32_ETH_RECEIVE_BUFFERS];
  uintptr_t addr = (uintptr_t)rxh;

  if ((addr < base) || (addr >= limit)) {
    return false;
  }

  return ((addr - base) % sizeof (um32_emac_rx_desc_t)) == 0U;
}

/**
 * @brief   Checks whether an opaque TX handle addresses a TX descriptor slot.
 *
 * @param[in] txh       transmit handle
 * @return              @p true if aligned inside @p um32_eth_tx_descs.
 *
 * @notapi
 */
static bool um32_eth_tx_ptr_valid(eth_transmit_handle_t txh) {
  uintptr_t base = (uintptr_t)&um32_eth_tx_descs[0];
  uintptr_t limit = (uintptr_t)&um32_eth_tx_descs[UM32_ETH_TRANSMIT_BUFFERS];
  uintptr_t addr = (uintptr_t)txh;

  if ((addr < base) || (addr >= limit)) {
    return false;
  }

  return ((addr - base) % sizeof (um32_emac_tx_desc_t)) == 0U;
}

/**
 * @brief   Initializes RX and TX normal 4-word DMA descriptor rings.
 *
 * @param[in] ethp      pointer to the @p hal_eth_driver_c object
 *
 * @notapi
 */
static void um32_eth_init_rings(hal_eth_driver_c *ethp) {
  uint32_t i;

  for (i = 0U; i < (uint32_t)UM32_ETH_RECEIVE_BUFFERS; i++) {
    uint32_t rer = (i == ((uint32_t)UM32_ETH_RECEIVE_BUFFERS - 1U)) ?
                   UM32_RDES1_RER : 0U;

    um32_eth_rx_descs[i].rdes1  = rer | (uint32_t)UM32_ETH_BUFFERS_SIZE;
    um32_eth_rx_descs[i].rdes2  = (uint32_t)(uintptr_t)um32_eth_rx_bufs[i];
    um32_eth_rx_descs[i].rdes3  = 0U;
    um32_eth_rx_states[i].offset = 0U;
    um32_eth_rx_states[i].size   = 0U;
    __DMB();
    um32_eth_rx_descs[i].rdes0  = UM32_RDES0_OWN;
  }

  for (i = 0U; i < (uint32_t)UM32_ETH_TRANSMIT_BUFFERS; i++) {
    uint32_t ter = (i == ((uint32_t)UM32_ETH_TRANSMIT_BUFFERS - 1U)) ?
                   UM32_TDES1_TER : 0U;

    um32_eth_tx_descs[i].tdes0  = 0U;
    um32_eth_tx_descs[i].tdes1  = ter;
    um32_eth_tx_descs[i].tdes2  = (uint32_t)(uintptr_t)um32_eth_tx_bufs[i];
    um32_eth_tx_descs[i].tdes3  = 0U;
    um32_eth_tx_states[i].offset = 0U;
    um32_eth_tx_states[i].size   = 0U;
  }
  __DSB();

  ethp->rx_idx = 0U;
  ethp->tx_idx = 0U;
}

/**
 * @brief   Services EMAC DMA interrupts and wakes waiting threads/callbacks.
 *
 * @param[in] ethp      pointer to the @p hal_eth_driver_c object
 *
 * @notapi
 */
static void um32_eth_serve_interrupt(hal_eth_driver_c *ethp) {
  uint32_t status = EMAC->DMA_DMASTATUS;
  uint32_t events;

  if ((status & UM32_EMAC_DMASTATUS_GLI) != 0U) {
    (void)EMAC->RGMIICS;
  }

  events = status & UM32_EMAC_DMASTATUS_CLEAR_ALL;
  if (events == 0U) {
    return;
  }
  EMAC->DMA_DMASTATUS = events;

  if ((status & (EMAC_DMA_DMASTATUS_TC |
                 EMAC_DMA_DMASTATUS_RI |
                 EMAC_DMA_DMASTATUS_RBU)) != 0U) {
    eventflags_t flags = 0U;

    if ((status & EMAC_DMA_DMASTATUS_TC) != 0U) {
      flags |= ETH_FLAGS_TX;
    }
    if ((status & (EMAC_DMA_DMASTATUS_RI | EMAC_DMA_DMASTATUS_RBU)) != 0U) {
      flags |= ETH_FLAGS_RX;
    }

    chSysLockFromISR();
#if ETH_USE_SYNCHRONIZATION == TRUE
    if ((flags & ETH_FLAGS_TX) != 0U) {
      chThdDequeueAllI(&ethp->txqueue, MSG_OK);
    }
    if ((flags & ETH_FLAGS_RX) != 0U) {
      chThdDequeueAllI(&ethp->rxqueue, MSG_OK);
    }
#endif
    ethp->lastflags = flags;
#if ETH_USE_EVENTS == TRUE
    chEvtBroadcastFlagsI(&ethp->es, flags);
#endif
    chSysUnlockFromISR();

    __cbdrv_invoke_cb(ethp);
  }
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

/**
 * @brief   EMAC global interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(UM32_EMAC_HANDLER) {

  CH_IRQ_PROLOGUE();

  um32_eth_serve_interrupt(&ETHD1);

  CH_IRQ_EPILOGUE();
}

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Writes a Clause-22 PHY register over MDIO.
 *
 * @param[in] ethp      pointer to the @p hal_eth_driver_c object
 * @param[in] reg       PHY register number (0..31)
 * @param[in] value     16-bit register value
 *
 * @notapi
 */
void mii_write(hal_eth_driver_c *ethp, uint32_t reg, uint32_t value) {

  um32_emac_mdio_write(ethp->phyaddr, reg, value);
}

/**
 * @brief   Reads a Clause-22 PHY register over MDIO.
 *
 * @param[in] ethp      pointer to the @p hal_eth_driver_c object
 * @param[in] reg       PHY register number (0..31)
 * @return              16-bit PHY register content.
 *
 * @notapi
 */
uint32_t mii_read(hal_eth_driver_c *ethp, uint32_t reg) {

  return um32_emac_mdio_read(ethp->phyaddr, reg);
}

/**
 * @brief   ETH Low Level Driver initialization.
 *
 * @init
 */
void eth_lld_init(void) {
  hal_eth_driver_c *ethp = &ETHD1;
  uint32_t tmo;

  ethObjectInit(ethp);
  ethp->link_up   = false;
  ethp->phy_found = false;
  ethp->phyaddr   = 0U;
  ethp->media     = UM32_EMAC_DEFAULT_MEDIA;
  ethp->rx_idx    = 0U;
  ethp->tx_idx    = 0U;

  um32_emac_select_media(ethp->media);

  rcmEnableEMAC();
  rcmResetEMAC();

  ethp->phyaddr = um32_emac_find_phy((unsigned)UM32_ETH_PHY_TIMEOUT,
                                     &ethp->phy_found);
  if (ethp->phy_found) {
#if defined(BOARD_PHY_RESET)
    BOARD_PHY_RESET();
#else
    mii_write(ethp, MII_BMCR, BMCR_RESET);
    for (tmo = UM32_EMAC_MDIO_POLL_LIMIT; tmo > 0U; tmo--) {
      if ((mii_read(ethp, MII_BMCR) & BMCR_RESET) == 0U) {
        break;
      }
    }
#endif
#if UM32_ETH_ETH1_CHANGE_PHY_STATE == TRUE
    mii_write(ethp, MII_BMCR, mii_read(ethp, MII_BMCR) | BMCR_PDOWN);
#endif
  }
  else {
    (void)tmo;
  }

  rcmDisableEMAC();
}

/**
 * @brief   Activates the ETH peripheral.
 *
 * @param[in,out] ethp  pointer to a @p hal_eth_driver_c instance
 * @return              The operation status.
 *
 * @notapi
 */
msg_t eth_lld_start(hal_eth_driver_c *ethp) {
  const hal_eth_config_t *cfg;
  const uint8_t *addr;
  bool csum_en = (UM32_ETH_IP_CHECKSUM_OFFLOAD != 0);

  cfg = eth_lld_setcfg(ethp, (const hal_eth_config_t *)ethp->config);
  if (cfg == NULL) {
    return HAL_RET_CONFIG_ERROR;
  }

  ethp->link_up = false;
  ethp->media   = cfg->media_mode;
  um32_emac_select_media(ethp->media);

  rcmEnableEMAC();
  rcmResetEMAC();

  if (!ethp->phy_found) {
    ethp->phyaddr = um32_emac_find_phy(1U, &ethp->phy_found);
  }
#if UM32_ETH_ETH1_CHANGE_PHY_STATE == TRUE
  if (ethp->phy_found) {
    mii_write(ethp, MII_BMCR, mii_read(ethp, MII_BMCR) & ~BMCR_PDOWN);
  }
#endif

  um32_eth_init_rings(ethp);
  addr = (cfg->mac_address != NULL) ? cfg->mac_address : default_mac_address;

  if (!um32_emac_hw_start(addr, um32_eth_rx_descs,
                          um32_eth_tx_descs, csum_en)) {
    rcmDisableEMAC();
    return HAL_RET_HW_FAILURE;
  }

  nvicEnableVector(UM32_EMAC_NUMBER, UM32_ETH_ETH1_IRQ_PRIORITY);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Stops the ETH peripheral.
 *
 * @param[in,out] ethp  pointer to a @p hal_eth_driver_c instance
 *
 * @notapi
 */
void eth_lld_stop(hal_eth_driver_c *ethp) {

  nvicDisableVector(UM32_EMAC_NUMBER);
  um32_emac_hw_stop();

#if UM32_ETH_ETH1_CHANGE_PHY_STATE == TRUE
  if (ethp->phy_found) {
    mii_write(ethp, MII_BMCR, mii_read(ethp, MII_BMCR) | BMCR_PDOWN);
  }
#endif

  rcmDisableEMAC();
  ethp->link_up = false;
}

/**
 * @brief   Applies an ETH configuration structure.
 *
 * @param[in,out] ethp  pointer to a @p hal_eth_driver_c instance
 * @param[in] config    pointer to the @p hal_eth_config_t structure
 * @return              Accepted configuration pointer or @p NULL.
 *
 * @notapi
 */
const hal_eth_config_t *eth_lld_setcfg(hal_eth_driver_c *ethp,
                                       const hal_eth_config_t *config) {

  if (config == NULL) {
    config = &default_eth_config;
  }
  if ((config->media_mode != UM32_EMAC_MEDIA_MII) &&
      (config->media_mode != UM32_EMAC_MEDIA_RMII) &&
      (config->media_mode != UM32_EMAC_MEDIA_RGMII)) {
    return NULL;
  }

  ethp->config = config;

  return config;
}

/**
 * @brief   Selects an ETH configuration by index.
 *
 * @param[in,out] ethp  pointer to a @p hal_eth_driver_c instance
 * @param[in] cfgnum    configuration index
 * @return              Selected configuration pointer or @p NULL.
 *
 * @notapi
 */
const hal_eth_config_t *eth_lld_selcfg(hal_eth_driver_c *ethp,
                                       unsigned cfgnum) {

#if ETH_USE_CONFIGURATIONS == TRUE
  extern const eth_configurations_t eth_configurations;

  if (cfgnum >= eth_configurations.cfgsnum) {
    return NULL;
  }

  return eth_lld_setcfg(ethp, &eth_configurations.cfgs[cfgnum]);
#else
  if (cfgnum > 0U) {
    return NULL;
  }

  return eth_lld_setcfg(ethp, NULL);
#endif
}

/**
 * @brief   Queries for the next received frame handle.
 *
 * @param[in,out] ethp  pointer to a @p hal_eth_driver_c instance
 * @return              Opaque receive handle, or @p 0 if none available.
 *
 * @notapi
 */
eth_receive_handle_t eth_lld_get_receive_handle(hal_eth_driver_c *ethp) {
  bool csum_en = (UM32_ETH_IP_CHECKSUM_OFFLOAD != 0);
  uint32_t n;

  for (n = 0U; n < (uint32_t)UM32_ETH_RECEIVE_BUFFERS; n++) {
    uint32_t idx = ethp->rx_idx;
    um32_emac_rx_desc_t *rdes = &um32_eth_rx_descs[idx];
    um32_eth_handle_state_t *rsp = &um32_eth_rx_states[idx];
    uint32_t rdes0 = rdes->rdes0;

    if ((rdes0 & UM32_RDES0_OWN) != 0U) {
      break;
    }
    if (rsp->size != 0U) {
      break;
    }

    ethp->rx_idx = (idx + 1U >= (uint32_t)UM32_ETH_RECEIVE_BUFFERS) ?
                   0U : (idx + 1U);

    if (um32_emac_rx_valid(rdes0, (size_t)UM32_ETH_BUFFERS_SIZE, csum_en)) {
      rsp->offset = 0U;
      rsp->size   = ((rdes0 & UM32_RDES0_FL_MASK) >> UM32_RDES0_FL_POS) - 4U;
      return (eth_receive_handle_t)(uintptr_t)rdes;
    }

    rdes->rdes1 = (rdes->rdes1 & UM32_RDES1_RER) |
                  (uint32_t)UM32_ETH_BUFFERS_SIZE;
    __DMB();
    rdes->rdes0 = UM32_RDES0_OWN;
    __DSB();
    um32_emac_resume_rx_dma();
  }

  return (eth_receive_handle_t)0U;
}

/**
 * @brief   Queries for an available transmit frame handle.
 *
 * @param[in,out] ethp  pointer to a @p hal_eth_driver_c instance
 * @return              Opaque transmit handle, or @p 0 if none available.
 *
 * @notapi
 */
eth_transmit_handle_t eth_lld_get_transmit_handle(hal_eth_driver_c *ethp) {
  uint32_t n;

  if (!ethp->link_up) {
    return (eth_transmit_handle_t)0U;
  }

  for (n = 0U; n < (uint32_t)UM32_ETH_TRANSMIT_BUFFERS; n++) {
    uint32_t idx = ethp->tx_idx;
    um32_emac_tx_desc_t *tdes = &um32_eth_tx_descs[idx];
    um32_eth_handle_state_t *tsp = &um32_eth_tx_states[idx];

    ethp->tx_idx = (idx + 1U >= (uint32_t)UM32_ETH_TRANSMIT_BUFFERS) ?
                   0U : (idx + 1U);

    if ((tsp->size == 0U) &&
        ((tdes->tdes0 & (UM32_TDES0_OWN | UM32_TDES0_LOCKED)) == 0U)) {
      tdes->tdes0 = UM32_TDES0_LOCKED;
      tsp->offset = 0U;
      tsp->size   = (uint32_t)UM32_ETH_BUFFERS_SIZE;
      return (eth_transmit_handle_t)(uintptr_t)tdes;
    }
  }

  return (eth_transmit_handle_t)0U;
}

/**
 * @brief   Checks whether an acquired receive handle is valid.
 *
 * @param[in,out] ethp  pointer to a @p hal_eth_driver_c instance
 * @param[in] rxh       receive handle
 * @return              @p true if valid.
 *
 * @notapi
 */
bool eth_lld_is_receive_handle_valid(hal_eth_driver_c *ethp,
                                     eth_receive_handle_t rxh) {
  um32_emac_rx_desc_t *rdes;
  um32_eth_handle_state_t *rsp;

  (void)ethp;

  if (!um32_eth_rx_ptr_valid(rxh)) {
    return false;
  }

  rdes = (um32_emac_rx_desc_t *)(uintptr_t)rxh;
  rsp  = &um32_eth_rx_states[um32_eth_rx_index(rdes)];

  return (rsp->size != 0U) &&
         ((rdes->rdes0 & UM32_RDES0_OWN) == 0U) &&
         (rsp->offset <= rsp->size);
}

/**
 * @brief   Checks whether an acquired transmit handle is valid.
 *
 * @param[in,out] ethp  pointer to a @p hal_eth_driver_c instance
 * @param[in] txh       transmit handle
 * @return              @p true if valid.
 *
 * @notapi
 */
bool eth_lld_is_transmit_handle_valid(hal_eth_driver_c *ethp,
                                      eth_transmit_handle_t txh) {
  um32_emac_tx_desc_t *tdes;
  um32_eth_handle_state_t *tsp;

  (void)ethp;

  if (!um32_eth_tx_ptr_valid(txh)) {
    return false;
  }

  tdes = (um32_emac_tx_desc_t *)(uintptr_t)txh;
  tsp  = &um32_eth_tx_states[um32_eth_tx_index(tdes)];

  return (tsp->size != 0U) &&
         (tdes->tdes0 == UM32_TDES0_LOCKED) &&
         (tsp->offset <= tsp->size);
}

/**
 * @brief   Releases a received frame handle back to the RX DMA.
 *
 * @param[in,out] ethp  pointer to a @p hal_eth_driver_c instance
 * @param[in] rxh       receive handle
 * @return              @p false if released, @p true on error.
 *
 * @notapi
 */
bool eth_lld_release_receive_handle(hal_eth_driver_c *ethp,
                                    eth_receive_handle_t rxh) {
  um32_emac_rx_desc_t *rdes;
  um32_eth_handle_state_t *rsp;

  if (!eth_lld_is_receive_handle_valid(ethp, rxh)) {
    return true;
  }

  rdes = (um32_emac_rx_desc_t *)(uintptr_t)rxh;
  rsp  = &um32_eth_rx_states[um32_eth_rx_index(rdes)];

  rsp->offset = 0U;
  rsp->size   = 0U;
  rdes->rdes1 = (rdes->rdes1 & UM32_RDES1_RER) |
                (uint32_t)UM32_ETH_BUFFERS_SIZE;
  __DMB();
  rdes->rdes0 = UM32_RDES0_OWN;
  __DSB();
  um32_emac_resume_rx_dma();

  return false;
}

/**
 * @brief   Releases a transmit handle and hands the frame to the TX DMA.
 *
 * @param[in,out] ethp  pointer to a @p hal_eth_driver_c instance
 * @param[in] txh       transmit handle
 * @return              @p false if queued for transmit, @p true on error.
 *
 * @notapi
 */
bool eth_lld_release_transmit_handle(hal_eth_driver_c *ethp,
                                     eth_transmit_handle_t txh) {
  um32_emac_tx_desc_t *tdes;
  um32_eth_handle_state_t *tsp;
  uint32_t cic;
  uint32_t tdes1;

  if (!eth_lld_is_transmit_handle_valid(ethp, txh)) {
    return true;
  }

  tdes = (um32_emac_tx_desc_t *)(uintptr_t)txh;
  tsp  = &um32_eth_tx_states[um32_eth_tx_index(tdes)];

  cic = um32_emac_tx_cic((const uint8_t *)(uintptr_t)tdes->tdes2,
                         (size_t)tsp->offset,
                         (uint32_t)UM32_ETH_IP_CHECKSUM_OFFLOAD);
  tdes1 = (tdes->tdes1 & UM32_TDES1_TER) |
          UM32_TDES1_IC | UM32_TDES1_FS | UM32_TDES1_LS | cic |
          (tsp->offset & UM32_TDES1_TBS1_MASK);

  tsp->offset = 0U;
  tsp->size   = 0U;
  tdes->tdes1 = tdes1;
  __DMB();
  tdes->tdes0 = UM32_TDES0_OWN;
  __DSB();
  EMAC->DMA_DMASTATUS = EMAC_DMA_DMASTATUS_TBU;
  EMAC->DMA_TPD       = 0U;

  return false;
}

/**
 * @brief   Reads data sequentially from an acquired receive handle.
 *
 * @param[in,out] ethp  pointer to a @p hal_eth_driver_c instance
 * @param[in] rxh       receive handle
 * @param[out] bp       destination buffer
 * @param[in] n         requested byte count
 * @return              Number of bytes copied.
 *
 * @notapi
 */
size_t eth_lld_read_receive_handle(hal_eth_driver_c *ethp,
                                   eth_receive_handle_t rxh,
                                   uint8_t *bp,
                                   size_t n) {
  um32_emac_rx_desc_t *rdes;
  um32_eth_handle_state_t *rsp;
  size_t rem;

  if (!eth_lld_is_receive_handle_valid(ethp, rxh)) {
    return 0U;
  }

  rdes = (um32_emac_rx_desc_t *)(uintptr_t)rxh;
  rsp  = &um32_eth_rx_states[um32_eth_rx_index(rdes)];
  rem  = (size_t)rsp->size - (size_t)rsp->offset;
  if (n > rem) {
    n = rem;
  }
  if (n > 0U) {
    memcpy(bp, (const uint8_t *)(uintptr_t)rdes->rdes2 + rsp->offset, n);
    rsp->offset += (uint32_t)n;
  }

  return n;
}

/**
 * @brief   Writes data sequentially into an acquired transmit handle.
 *
 * @param[in,out] ethp  pointer to a @p hal_eth_driver_c instance
 * @param[in] txh       transmit handle
 * @param[in] bp        source buffer
 * @param[in] n         requested byte count
 * @return              Number of bytes copied.
 *
 * @notapi
 */
size_t eth_lld_write_transmit_handle(hal_eth_driver_c *ethp,
                                     eth_transmit_handle_t txh,
                                     const uint8_t *bp,
                                     size_t n) {
  um32_emac_tx_desc_t *tdes;
  um32_eth_handle_state_t *tsp;
  size_t rem;

  if (!eth_lld_is_transmit_handle_valid(ethp, txh)) {
    return 0U;
  }

  tdes = (um32_emac_tx_desc_t *)(uintptr_t)txh;
  tsp  = &um32_eth_tx_states[um32_eth_tx_index(tdes)];
  rem  = (size_t)tsp->size - (size_t)tsp->offset;
  if (n > rem) {
    n = rem;
  }
  if (n > 0U) {
    memcpy((uint8_t *)(uintptr_t)tdes->tdes2 + tsp->offset, bp, n);
    tsp->offset += (uint32_t)n;
  }

  return n;
}

/**
 * @brief   Polls PHY link status and updates @p EMAC->CONFIG speed/duplex.
 *
 * @param[in,out] ethp  pointer to a @p hal_eth_driver_c instance
 * @return              @p true if link is active.
 *
 * @notapi
 */
bool eth_lld_poll_link_status(hal_eth_driver_c *ethp) {

  if (!ethp->phy_found) {
    ethp->link_up = false;
    return false;
  }

  ethp->link_up = um32_emac_poll_link(ethp->phyaddr, ethp->media);

  return ethp->link_up;
}

#if (ETH_SUPPORTS_ZERO_COPY == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   Direct zero-copy access to the receive handle buffer.
 *
 * @param[in,out] ethp  pointer to a @p hal_eth_driver_c instance
 * @param[in] rxh       receive handle
 * @param[out] sizep    receives remaining readable byte count
 * @return              Pointer into RX buffer, or @p NULL if invalid.
 *
 * @notapi
 */
const uint8_t *eth_lld_get_receive_buffer(hal_eth_driver_c *ethp,
                                          eth_receive_handle_t rxh,
                                          size_t *sizep) {
  um32_emac_rx_desc_t *rdes;
  um32_eth_handle_state_t *rsp;

  if (!eth_lld_is_receive_handle_valid(ethp, rxh)) {
    if (sizep != NULL) {
      *sizep = 0U;
    }
    return NULL;
  }

  rdes = (um32_emac_rx_desc_t *)(uintptr_t)rxh;
  rsp  = &um32_eth_rx_states[um32_eth_rx_index(rdes)];
  if (sizep != NULL) {
    *sizep = (size_t)rsp->size - (size_t)rsp->offset;
  }

  return (const uint8_t *)(uintptr_t)rdes->rdes2 + rsp->offset;
}

/**
 * @brief   Direct zero-copy access to the transmit handle buffer.
 *
 * @param[in,out] ethp  pointer to a @p hal_eth_driver_c instance
 * @param[in] txh       transmit handle
 * @param[out] sizep    receives remaining writable byte capacity
 * @return              Pointer into TX buffer, or @p NULL if invalid.
 *
 * @notapi
 */
uint8_t *eth_lld_get_transmit_buffer(hal_eth_driver_c *ethp,
                                     eth_transmit_handle_t txh,
                                     size_t *sizep) {
  um32_emac_tx_desc_t *tdes;
  um32_eth_handle_state_t *tsp;

  if (!eth_lld_is_transmit_handle_valid(ethp, txh)) {
    if (sizep != NULL) {
      *sizep = 0U;
    }
    return NULL;
  }

  tdes = (um32_emac_tx_desc_t *)(uintptr_t)txh;
  tsp  = &um32_eth_tx_states[um32_eth_tx_index(tdes)];
  if (sizep != NULL) {
    *sizep = (size_t)tsp->size - (size_t)tsp->offset;
  }

  return (uint8_t *)(uintptr_t)tdes->tdes2 + tsp->offset;
}
#endif /* ETH_SUPPORTS_ZERO_COPY == TRUE */

#endif /* HAL_USE_ETH == TRUE */

/** @} */
