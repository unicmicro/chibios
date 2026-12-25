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
 * @file    MACv1/hal_mac_lld.c
 * @brief   UM324xF Classic HAL low level MAC driver source.
 *
 * @addtogroup MAC
 * @{
 */

#include <string.h>

#include "hal.h"

#if (HAL_USE_MAC == TRUE) || defined(__DOXYGEN__)

#include "hal_mii.h"

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

#define UM32_MAC_BUF_WORDS          ((uint32_t)UM32_MAC_BUFFERS_SIZE / 4U)

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   Ethernet driver 1.
 */
MACDriver ETHD1;

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

static const uint8_t default_mac_address[6] = {
  0xAAU, 0x55U, 0x13U, 0x37U, 0x01U, 0x10U
};

static um32_emac_rx_desc_t um32_mac_rx_descs[UM32_MAC_RECEIVE_BUFFERS];
static um32_emac_tx_desc_t um32_mac_tx_descs[UM32_MAC_TRANSMIT_BUFFERS];

static uint32_t um32_mac_rx_bufs[UM32_MAC_RECEIVE_BUFFERS][UM32_MAC_BUF_WORDS];
static uint32_t um32_mac_tx_bufs[UM32_MAC_TRANSMIT_BUFFERS][UM32_MAC_BUF_WORDS];

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Initializes the RX and TX normal 4-word DMA descriptor rings.
 *
 * @param[in] macp      pointer to the @p MACDriver object
 *
 * @notapi
 */
static void um32_mac_init_rings(MACDriver *macp) {
  uint32_t i;

  for (i = 0U; i < (uint32_t)UM32_MAC_RECEIVE_BUFFERS; i++) {
    uint32_t rer = (i == ((uint32_t)UM32_MAC_RECEIVE_BUFFERS - 1U)) ?
                   UM32_RDES1_RER : 0U;

    um32_mac_rx_descs[i].rdes1 = rer | (uint32_t)UM32_MAC_BUFFERS_SIZE;
    um32_mac_rx_descs[i].rdes2 = (uint32_t)(uintptr_t)um32_mac_rx_bufs[i];
    um32_mac_rx_descs[i].rdes3 = 0U;
    __DMB();
    um32_mac_rx_descs[i].rdes0 = UM32_RDES0_OWN;
  }

  for (i = 0U; i < (uint32_t)UM32_MAC_TRANSMIT_BUFFERS; i++) {
    uint32_t ter = (i == ((uint32_t)UM32_MAC_TRANSMIT_BUFFERS - 1U)) ?
                   UM32_TDES1_TER : 0U;

    um32_mac_tx_descs[i].tdes0 = 0U;
    um32_mac_tx_descs[i].tdes1 = ter;
    um32_mac_tx_descs[i].tdes2 = (uint32_t)(uintptr_t)um32_mac_tx_bufs[i];
    um32_mac_tx_descs[i].tdes3 = 0U;
  }
  __DSB();

  macp->rx_idx = 0U;
  macp->tx_idx = 0U;
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

/**
 * @brief   EMAC global interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_EMAC_HANDLER) {
  MACDriver *macp = &ETHD1;
  uint32_t status;
  uint32_t events;

  OSAL_IRQ_PROLOGUE();

  status = EMAC->DMA_DMASTATUS;
  if ((status & UM32_EMAC_DMASTATUS_GLI) != 0U) {
    (void)EMAC->RGMIICS;
  }

  events = status & UM32_EMAC_DMASTATUS_CLEAR_ALL;
  if (events != 0U) {
    EMAC->DMA_DMASTATUS = events;

    if ((status & (EMAC_DMA_DMASTATUS_TC |
                   EMAC_DMA_DMASTATUS_RI |
                   EMAC_DMA_DMASTATUS_RBU)) != 0U) {
      if ((status & EMAC_DMA_DMASTATUS_TC) != 0U) {
        __mac_tx_wakeup(macp);
      }
      if ((status & (EMAC_DMA_DMASTATUS_RI | EMAC_DMA_DMASTATUS_RBU)) != 0U) {
        __mac_rx_wakeup(macp);
      }
      __mac_callback(macp);
    }
  }

  OSAL_IRQ_EPILOGUE();
}

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Writes a Clause-22 PHY register over MDIO.
 *
 * @param[in] macp      pointer to the @p MACDriver object
 * @param[in] reg       PHY register number (0..31)
 * @param[in] value     16-bit register value
 *
 * @notapi
 */
void mii_write(MACDriver *macp, uint32_t reg, uint32_t value) {

  um32_emac_mdio_write(macp->phyaddr, reg, value);
}

/**
 * @brief   Reads a Clause-22 PHY register over MDIO.
 *
 * @param[in] macp      pointer to the @p MACDriver object
 * @param[in] reg       PHY register number (0..31)
 * @return              16-bit PHY register content.
 *
 * @notapi
 */
uint32_t mii_read(MACDriver *macp, uint32_t reg) {

  return um32_emac_mdio_read(macp->phyaddr, reg);
}

/**
 * @brief   Low level MAC initialization.
 *
 * @notapi
 */
void mac_lld_init(void) {
  uint32_t tmo;

  macObjectInit(&ETHD1);
  ETHD1.link_up   = false;
  ETHD1.phy_found = false;
  ETHD1.phyaddr   = 0U;
  ETHD1.media     = UM32_EMAC_DEFAULT_MEDIA;
  ETHD1.rx_idx    = 0U;
  ETHD1.tx_idx    = 0U;

  um32_emac_select_media(ETHD1.media);

  rcmEnableEMAC();
  rcmResetEMAC();

  ETHD1.phyaddr = um32_emac_find_phy((unsigned)UM32_MAC_PHY_TIMEOUT,
                                     &ETHD1.phy_found);
  if (ETHD1.phy_found) {
#if defined(BOARD_PHY_RESET)
    BOARD_PHY_RESET();
#else
    mii_write(&ETHD1, MII_BMCR, BMCR_RESET);
    for (tmo = UM32_EMAC_MDIO_POLL_LIMIT; tmo > 0U; tmo--) {
      if ((mii_read(&ETHD1, MII_BMCR) & BMCR_RESET) == 0U) {
        break;
      }
    }
#endif
#if UM32_MAC_ETH1_CHANGE_PHY_STATE == TRUE
    mii_write(&ETHD1, MII_BMCR, mii_read(&ETHD1, MII_BMCR) | BMCR_PDOWN);
#endif
  }
  else {
    (void)tmo;
  }

  rcmDisableEMAC();
}

/**
 * @brief   Configures and activates the MAC peripheral.
 *
 * @param[in] macp      pointer to the @p MACDriver object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t mac_lld_start(MACDriver *macp) {
  const uint8_t *addr;
  bool csum_en = (UM32_MAC_IP_CHECKSUM_OFFLOAD != 0);

  macp->link_up = false;
  um32_emac_select_media(macp->media);
  rcmEnableEMAC();
  rcmResetEMAC();

  if (!macp->phy_found) {
    macp->phyaddr = um32_emac_find_phy(1U, &macp->phy_found);
  }
#if UM32_MAC_ETH1_CHANGE_PHY_STATE == TRUE
  if (macp->phy_found) {
    mii_write(macp, MII_BMCR, mii_read(macp, MII_BMCR) & ~BMCR_PDOWN);
  }
#endif

  um32_mac_init_rings(macp);
  addr = (macp->config->mac_address != NULL) ?
         macp->config->mac_address : default_mac_address;

  if (!um32_emac_hw_start(addr, um32_mac_rx_descs,
                          um32_mac_tx_descs, csum_en)) {
    rcmDisableEMAC();
    return HAL_RET_HW_FAILURE;
  }

  nvicEnableVector(UM32_EMAC_NUMBER, UM32_MAC_ETH1_IRQ_PRIORITY);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the MAC peripheral.
 *
 * @param[in] macp      pointer to the @p MACDriver object
 *
 * @notapi
 */
void mac_lld_stop(MACDriver *macp) {

  if (macp->state != MAC_STOP) {
    nvicDisableVector(UM32_EMAC_NUMBER);
    um32_emac_hw_stop();

#if UM32_MAC_ETH1_CHANGE_PHY_STATE == TRUE
    if (macp->phy_found) {
      mii_write(macp, MII_BMCR, mii_read(macp, MII_BMCR) | BMCR_PDOWN);
    }
#endif

    rcmDisableEMAC();
    macp->link_up = false;
  }
}

/**
 * @brief   Returns a locked transmission descriptor.
 *
 * @param[in] macp      pointer to the @p MACDriver object
 * @param[out] tdp      pointer to a @p MACTransmitDescriptor structure
 * @return              The operation status.
 * @retval MSG_OK       the descriptor has been obtained.
 * @retval MSG_TIMEOUT  descriptor not available.
 *
 * @notapi
 */
msg_t mac_lld_get_transmit_descriptor(MACDriver *macp,
                                      MACTransmitDescriptor *tdp) {
  um32_emac_tx_desc_t *tdes;

  if (!macp->link_up) {
    return MSG_TIMEOUT;
  }

  tdes = &um32_mac_tx_descs[macp->tx_idx];
  if ((tdes->tdes0 & (UM32_TDES0_OWN | UM32_TDES0_LOCKED)) != 0U) {
    return MSG_TIMEOUT;
  }

  tdes->tdes0 = UM32_TDES0_LOCKED;
  macp->tx_idx++;
  if (macp->tx_idx >= (uint32_t)UM32_MAC_TRANSMIT_BUFFERS) {
    macp->tx_idx = 0U;
  }

  tdp->offset   = 0U;
  tdp->size     = (size_t)UM32_MAC_BUFFERS_SIZE;
  tdp->physdesc = tdes;

  return MSG_OK;
}

/**
 * @brief   Releases a transmit descriptor and starts frame transmission.
 *
 * @param[in] tdp       pointer to the @p MACTransmitDescriptor structure
 *
 * @notapi
 */
void mac_lld_release_transmit_descriptor(MACTransmitDescriptor *tdp) {
  um32_emac_tx_desc_t *tdes = tdp->physdesc;
  uint32_t cic;
  uint32_t tdes1;

  osalDbgAssert((tdes->tdes0 & UM32_TDES0_OWN) == 0U,
                "descriptor already owned by DMA");

  cic = um32_emac_tx_cic((const uint8_t *)(uintptr_t)tdes->tdes2,
                         tdp->offset,
                         (uint32_t)UM32_MAC_IP_CHECKSUM_OFFLOAD);
  tdes1 = (tdes->tdes1 & UM32_TDES1_TER) |
          UM32_TDES1_IC | UM32_TDES1_FS | UM32_TDES1_LS | cic |
          ((uint32_t)tdp->offset & UM32_TDES1_TBS1_MASK);

  osalSysLock();
  tdes->tdes1 = tdes1;
  __DMB();
  tdes->tdes0 = UM32_TDES0_OWN;
  __DSB();
  EMAC->DMA_DMASTATUS = EMAC_DMA_DMASTATUS_TBU;
  EMAC->DMA_TPD       = 0U;
  osalSysUnlock();
}

/**
 * @brief   Returns a receive descriptor holding the next valid frame.
 *
 * @param[in] macp      pointer to the @p MACDriver object
 * @param[out] rdp      pointer to a @p MACReceiveDescriptor structure
 * @return              The operation status.
 * @retval MSG_OK       a valid received frame descriptor was obtained.
 * @retval MSG_TIMEOUT  no valid received frame available.
 *
 * @notapi
 */
msg_t mac_lld_get_receive_descriptor(MACDriver *macp,
                                     MACReceiveDescriptor *rdp) {
  bool csum_en = (UM32_MAC_IP_CHECKSUM_OFFLOAD != 0);
  uint32_t n;

  for (n = 0U; n < (uint32_t)UM32_MAC_RECEIVE_BUFFERS; n++) {
    uint32_t idx = macp->rx_idx;
    um32_emac_rx_desc_t *rdes = &um32_mac_rx_descs[idx];
    uint32_t rdes0 = rdes->rdes0;

    if ((rdes0 & UM32_RDES0_OWN) != 0U) {
      break;
    }

    macp->rx_idx = (idx + 1U >= (uint32_t)UM32_MAC_RECEIVE_BUFFERS) ?
                   0U : (idx + 1U);

    if (um32_emac_rx_valid(rdes0, (size_t)UM32_MAC_BUFFERS_SIZE, csum_en)) {
      rdp->offset   = 0U;
      rdp->size     = (size_t)(((rdes0 & UM32_RDES0_FL_MASK) >>
                                UM32_RDES0_FL_POS) - 4U);
      rdp->physdesc = rdes;
      return MSG_OK;
    }

    rdes->rdes1 = (rdes->rdes1 & UM32_RDES1_RER) |
                  (uint32_t)UM32_MAC_BUFFERS_SIZE;
    __DMB();
    rdes->rdes0 = UM32_RDES0_OWN;
    __DSB();
    um32_emac_resume_rx_dma();
  }

  return MSG_TIMEOUT;
}

/**
 * @brief   Releases a receive descriptor back to the EMAC RX DMA.
 *
 * @param[in] rdp       pointer to the @p MACReceiveDescriptor structure
 *
 * @notapi
 */
void mac_lld_release_receive_descriptor(MACReceiveDescriptor *rdp) {
  um32_emac_rx_desc_t *rdes = rdp->physdesc;

  osalDbgAssert((rdes->rdes0 & UM32_RDES0_OWN) == 0U,
                "descriptor already owned by DMA");

  osalSysLock();
  rdes->rdes1 = (rdes->rdes1 & UM32_RDES1_RER) |
                (uint32_t)UM32_MAC_BUFFERS_SIZE;
  __DMB();
  rdes->rdes0 = UM32_RDES0_OWN;
  __DSB();
  um32_emac_resume_rx_dma();
  osalSysUnlock();
}

/**
 * @brief   Updates and returns the PHY link status.
 *
 * @param[in] macp      pointer to the @p MACDriver object
 * @return              @p true if the link is active.
 *
 * @notapi
 */
bool mac_lld_poll_link_status(MACDriver *macp) {

  if (!macp->phy_found) {
    macp->link_up = false;
    return false;
  }

  macp->link_up = um32_emac_poll_link(macp->phyaddr, macp->media);

  return macp->link_up;
}

/**
 * @brief   Writes bytes sequentially to a transmit descriptor buffer.
 *
 * @param[in] tdp       pointer to a @p MACTransmitDescriptor structure
 * @param[in] buf       source data pointer
 * @param[in] size      number of bytes to write
 * @return              Number of bytes written.
 *
 * @notapi
 */
size_t mac_lld_write_transmit_descriptor(MACTransmitDescriptor *tdp,
                                         const uint8_t *buf,
                                         size_t size) {

  osalDbgAssert((tdp->physdesc->tdes0 & UM32_TDES0_OWN) == 0U,
                "descriptor already owned by DMA");

  if (size > (tdp->size - tdp->offset)) {
    size = tdp->size - tdp->offset;
  }
  if (size > 0U) {
    memcpy((uint8_t *)(uintptr_t)tdp->physdesc->tdes2 + tdp->offset,
           buf, size);
    tdp->offset += size;
  }

  return size;
}

/**
 * @brief   Reads bytes sequentially from a receive descriptor buffer.
 *
 * @param[in] rdp       pointer to a @p MACReceiveDescriptor structure
 * @param[out] buf      destination buffer pointer
 * @param[in] size      number of bytes to read
 * @return              Number of bytes read.
 *
 * @notapi
 */
size_t mac_lld_read_receive_descriptor(MACReceiveDescriptor *rdp,
                                       uint8_t *buf,
                                       size_t size) {

  osalDbgAssert((rdp->physdesc->rdes0 & UM32_RDES0_OWN) == 0U,
                "descriptor already owned by DMA");

  if (size > (rdp->size - rdp->offset)) {
    size = rdp->size - rdp->offset;
  }
  if (size > 0U) {
    memcpy(buf,
           (const uint8_t *)(uintptr_t)rdp->physdesc->rdes2 + rdp->offset,
           size);
    rdp->offset += size;
  }

  return size;
}

#if (MAC_USE_ZERO_COPY == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   Returns a direct pointer to the transmit descriptor buffer.
 *
 * @param[in] tdp       pointer to a @p MACTransmitDescriptor structure
 * @param[in] size      requested frame size
 * @param[out] sizep    receives the available buffer capacity
 * @return              Pointer to the buffer, or @p NULL if already consumed.
 *
 * @notapi
 */
uint8_t *mac_lld_get_next_transmit_buffer(MACTransmitDescriptor *tdp,
                                          size_t size,
                                          size_t *sizep) {

  if (tdp->offset == 0U) {
    *sizep      = tdp->size;
    tdp->offset = size;
    return (uint8_t *)(uintptr_t)tdp->physdesc->tdes2;
  }

  *sizep = 0U;
  return NULL;
}

/**
 * @brief   Returns a direct pointer to the receive descriptor buffer.
 *
 * @param[in] rdp       pointer to a @p MACReceiveDescriptor structure
 * @param[out] sizep    receives the frame size
 * @return              Pointer to the buffer, or @p NULL if already consumed.
 *
 * @notapi
 */
const uint8_t *mac_lld_get_next_receive_buffer(MACReceiveDescriptor *rdp,
                                               size_t *sizep) {

  if (rdp->size > 0U) {
    *sizep      = rdp->size;
    rdp->offset = rdp->size;
    rdp->size   = 0U;
    return (const uint8_t *)(uintptr_t)rdp->physdesc->rdes2;
  }

  *sizep = 0U;
  return NULL;
}
#endif /* MAC_USE_ZERO_COPY == TRUE */

#endif /* HAL_USE_MAC == TRUE */

/** @} */
