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
 * @file    common/LLD/um32_emac.h
 * @brief   UM324xF EMAC (10/100/1000 Ethernet MAC) helpers shared by HAL/XHAL.
 *
 * @addtogroup MAC
 * @{
 */

#ifndef UM32_EMAC_H
#define UM32_EMAC_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @name    Bounded polling budgets
 * @{
 */
#define UM32_EMAC_RESET_POLL_LIMIT          2000000UL
#define UM32_EMAC_MDIO_POLL_LIMIT           200000UL
#define UM32_EMAC_FIFO_POLL_LIMIT           500000UL
/** @} */

/**
 * @name    SYSCFG_EMACMR PHY media interface encodings
 * @{
 */
#define UM32_EMAC_MEDIA_MII                 0x00000000UL
#define UM32_EMAC_MEDIA_RGMII               0x00000001UL
#define UM32_EMAC_MEDIA_RMII                0x00000004UL

#if defined(BOARD_PHY_RGMII)
#define UM32_EMAC_DEFAULT_MEDIA             UM32_EMAC_MEDIA_RGMII
#elif defined(BOARD_PHY_MII)
#define UM32_EMAC_DEFAULT_MEDIA             UM32_EMAC_MEDIA_MII
#else
#define UM32_EMAC_DEFAULT_MEDIA             UM32_EMAC_MEDIA_RMII
#endif
/** @} */

/**
 * @name    Normal 4-word TX DMA descriptor bit definitions
 * @{
 */
#define UM32_TDES0_OWN                      0x80000000UL
#define UM32_TDES0_LOCKED                   0x40000000UL
#define UM32_TDES0_ES                       0x00008000UL

#define UM32_TDES1_IC                       0x80000000UL
#define UM32_TDES1_LS                       0x40000000UL
#define UM32_TDES1_FS                       0x20000000UL
#define UM32_TDES1_CIC_MASK                 0x18000000UL
#define UM32_TDES1_CIC(n)                   (((uint32_t)(n) & 3U) << 27U)
#define UM32_TDES1_CIC_IPHDR                0x08000000UL
#define UM32_TDES1_CIC_IPHDR_PAYLOAD        0x10000000UL
#define UM32_TDES1_CIC_FULL                 0x18000000UL
#define UM32_TDES1_DC                       0x04000000UL
#define UM32_TDES1_TER                      0x02000000UL
#define UM32_TDES1_TCH                      0x01000000UL
#define UM32_TDES1_DP                       0x00800000UL
#define UM32_TDES1_TTSE                     0x00400000UL
#define UM32_TDES1_TBS1_MASK                0x000007FFUL
/** @} */

/**
 * @name    Normal 4-word RX DMA descriptor bit definitions
 * @{
 */
#define UM32_RDES0_OWN                      0x80000000UL
#define UM32_RDES0_DAFE                     0x40000000UL
#define UM32_RDES0_FL_MASK                  0x3FFF0000UL
#define UM32_RDES0_FL_POS                   16U
#define UM32_RDES0_ES                       0x00008000UL
#define UM32_RDES0_DE                       0x00004000UL
#define UM32_RDES0_SAFE                     0x00002000UL
#define UM32_RDES0_LE                       0x00001000UL
#define UM32_RDES0_OVF                      0x00000800UL
#define UM32_RDES0_VF                       0x00000400UL
#define UM32_RDES0_FS                       0x00000200UL
#define UM32_RDES0_LS                       0x00000100UL
#define UM32_RDES0_IPCSE                    0x00000080UL
#define UM32_RDES0_LC                       0x00000040UL
#define UM32_RDES0_FT                       0x00000020UL
#define UM32_RDES0_RWDTO                    0x00000010UL
#define UM32_RDES0_RE                       0x00000008UL
#define UM32_RDES0_DBE                      0x00000004UL
#define UM32_RDES0_CRCE                     0x00000002UL
#define UM32_RDES0_PLCSE                    0x00000001UL

#define UM32_RDES0_ERR_MASK                 (UM32_RDES0_DAFE |                \
                                             UM32_RDES0_DE |                  \
                                             UM32_RDES0_LE |                  \
                                             UM32_RDES0_OVF |                 \
                                             UM32_RDES0_LC |                  \
                                             UM32_RDES0_RWDTO |               \
                                             UM32_RDES0_RE |                  \
                                             UM32_RDES0_CRCE)

#define UM32_RDES1_DIC                      0x80000000UL
#define UM32_RDES1_RER                      0x02000000UL
#define UM32_RDES1_RCH                      0x01000000UL
#define UM32_RDES1_RBS1_MASK                0x000007FFUL
/** @} */

/**
 * @name    EMAC speed, DMA status, MMC mask and MDIO divider constants
 * @{
 */
#define UM32_EMAC_SPEED_1000M               0x00000000UL
#define UM32_EMAC_SPEED_10M                 EMAC_CONFIG_SPEED_1
#define UM32_EMAC_SPEED_100M                (EMAC_CONFIG_SPEED_1 |            \
                                             EMAC_CONFIG_SPEED_0)

#define UM32_EMAC_DMA_PBL                   32UL
#define UM32_EMAC_MIN_RX_LEN                18UL
#define UM32_EMAC_RPS_SUSPENDED             4UL
#define UM32_EMAC_TPS_SUSPENDED             6UL

#define UM32_EMAC_DMASTATUS_GLI             (1UL << 26U)
#define UM32_EMAC_DMASTATUS_CLEAR_ALL       (EMAC_DMA_DMASTATUS_TC |          \
                                             EMAC_DMA_DMASTATUS_TSI |         \
                                             EMAC_DMA_DMASTATUS_TBU |         \
                                             EMAC_DMA_DMASTATUS_TJTO |        \
                                             EMAC_DMA_DMASTATUS_RO |          \
                                             EMAC_DMA_DMASTATUS_TU |          \
                                             EMAC_DMA_DMASTATUS_RI |          \
                                             EMAC_DMA_DMASTATUS_RBU |         \
                                             EMAC_DMA_DMASTATUS_RPSI |        \
                                             EMAC_DMA_DMASTATUS_RWT |         \
                                             EMAC_DMA_DMASTATUS_ET |          \
                                             EMAC_DMA_DMASTATUS_FBE |         \
                                             EMAC_DMA_DMASTATUS_ER |          \
                                             EMAC_DMA_DMASTATUS_AIS |         \
                                             EMAC_DMA_DMASTATUS_NIS)

#define UM32_EMAC_DMA_INTEN_DEFAULT         (EMAC_DMA_INTEN_NIE |             \
                                             EMAC_DMA_INTEN_RIE |             \
                                             EMAC_DMA_INTEN_TCE |             \
                                             EMAC_DMA_INTEN_AIE |             \
                                             EMAC_DMA_INTEN_RBUE)

#define UM32_EMAC_MMC_RX_TX_MASK_ALL        0x03FFFFFFUL
#define UM32_EMAC_MMC_IPC_MASK_ALL          0x3FFF3FFFUL

#define UM32_MII_BMSR_ESTATEN               0x0100U
#define UM32_MII_LPA1000_HALF               0x0400U
#define UM32_MII_LPA1000_FULL               0x0800U
#define UM32_MII_BMCR_SPEED1000             0x0040U

#if (UM32_HCLK >= 250000000)
#define UM32_EMAC_MDC_CR                    (5UL << EMAC_GMIIADDRESS_CR_Pos)
#elif (UM32_HCLK >= 150000000)
#define UM32_EMAC_MDC_CR                    (4UL << EMAC_GMIIADDRESS_CR_Pos)
#elif (UM32_HCLK >= 100000000)
#define UM32_EMAC_MDC_CR                    (1UL << EMAC_GMIIADDRESS_CR_Pos)
#elif (UM32_HCLK >= 60000000)
#define UM32_EMAC_MDC_CR                    (0UL << EMAC_GMIIADDRESS_CR_Pos)
#elif (UM32_HCLK >= 35000000)
#define UM32_EMAC_MDC_CR                    (3UL << EMAC_GMIIADDRESS_CR_Pos)
#else
#define UM32_EMAC_MDC_CR                    (2UL << EMAC_GMIIADDRESS_CR_Pos)
#endif
/** @} */

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   UM324xF EMAC normal 4-word receive DMA descriptor.
 */
typedef struct {
  volatile uint32_t         rdes0;
  volatile uint32_t         rdes1;
  volatile uint32_t         rdes2;
  volatile uint32_t         rdes3;
} um32_emac_rx_desc_t;

/**
 * @brief   UM324xF EMAC normal 4-word transmit DMA descriptor.
 */
typedef struct {
  volatile uint32_t         tdes0;
  volatile uint32_t         tdes1;
  volatile uint32_t         tdes2;
  volatile uint32_t         tdes3;
} um32_emac_tx_desc_t;

/*===========================================================================*/
/* Inline helper functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Short CSR delay separating back-to-back MAC/OPMODE writes.
 *
 * @notapi
 */
static inline void um32_emac_csr_delay(void) {
  volatile uint32_t cnt = ((uint32_t)UM32_HCLK / 1000000U) * 3U;

  while (cnt > 0U) {
    cnt--;
  }
}

/**
 * @brief   Waits for the MDIO @p GMIIADDRESS.BUSY bit to clear.
 *
 * @return              @p true if idle, @p false on timeout.
 *
 * @notapi
 */
static inline bool um32_emac_mdio_wait_idle(void) {
  uint32_t tmo;

  for (tmo = UM32_EMAC_MDIO_POLL_LIMIT; tmo > 0U; tmo--) {
    if ((EMAC->GMIIADDRESS & EMAC_GMIIADDRESS_BUSY) == 0U) {
      return true;
    }
  }

  return false;
}

/**
 * @brief   Reads a Clause-22 PHY register over MDIO.
 *
 * @param[in] phyaddr   pre-shifted @p EMAC_GMIIADDRESS_PA value
 * @param[in] reg       PHY register index (0..31)
 * @return              16-bit register value, or @p 0xFFFFU on timeout.
 *
 * @notapi
 */
static inline uint32_t um32_emac_mdio_read(uint32_t phyaddr, uint32_t reg) {

  if (!um32_emac_mdio_wait_idle()) {
    return 0xFFFFU;
  }

  EMAC->GMIIADDRESS = (phyaddr & EMAC_GMIIADDRESS_PA) |
                      ((reg << EMAC_GMIIADDRESS_GR_Pos) &
                       EMAC_GMIIADDRESS_GR) |
                      UM32_EMAC_MDC_CR |
                      EMAC_GMIIADDRESS_BUSY;

  if (!um32_emac_mdio_wait_idle()) {
    return 0xFFFFU;
  }

  return EMAC->GMIIDATA & EMAC_GMIIDATA_DATA;
}

/**
 * @brief   Writes a Clause-22 PHY register over MDIO.
 *
 * @param[in] phyaddr   pre-shifted @p EMAC_GMIIADDRESS_PA value
 * @param[in] reg       PHY register index (0..31)
 * @param[in] value     16-bit value to write
 *
 * @notapi
 */
static inline void um32_emac_mdio_write(uint32_t phyaddr,
                                        uint32_t reg,
                                        uint32_t value) {

  if (!um32_emac_mdio_wait_idle()) {
    return;
  }

  EMAC->GMIIDATA = value & EMAC_GMIIDATA_DATA;
  EMAC->GMIIADDRESS = (phyaddr & EMAC_GMIIADDRESS_PA) |
                      ((reg << EMAC_GMIIADDRESS_GR_Pos) &
                       EMAC_GMIIADDRESS_GR) |
                      UM32_EMAC_MDC_CR |
                      EMAC_GMIIADDRESS_WR |
                      EMAC_GMIIADDRESS_BUSY;
  (void)um32_emac_mdio_wait_idle();
}

/**
 * @brief   Detects or returns the pre-shifted PHY address.
 *
 * @param[in] retries   number of full 0..31 MDIO scans (0 = single scan)
 * @param[out] foundp   receives @p true if a PHY was detected or fixed
 * @return              Pre-shifted @p EMAC_GMIIADDRESS_PA value.
 *
 * @notapi
 */
static inline uint32_t um32_emac_find_phy(unsigned retries, bool *foundp) {
#if defined(BOARD_PHY_ADDRESS)
  (void)retries;
  *foundp = true;
  return ((uint32_t)BOARD_PHY_ADDRESS << EMAC_GMIIADDRESS_PA_Pos) &
         EMAC_GMIIADDRESS_PA;
#else
  unsigned pass = 0U;

  do {
    uint32_t i;

    for (i = 0U; i <= 31U; i++) {
      uint32_t pa = i << EMAC_GMIIADDRESS_PA_Pos;
      uint32_t id1 = um32_emac_mdio_read(pa, 0x02U);
      uint32_t id2;

      if ((id1 == 0xFFFFU) || (id1 == 0x0000U)) {
        continue;
      }
      id2 = um32_emac_mdio_read(pa, 0x03U);
#if defined(BOARD_PHY_ID)
      if ((id1 == ((uint32_t)BOARD_PHY_ID >> 16U)) &&
          ((id2 & 0xFFF0U) == ((uint32_t)BOARD_PHY_ID & 0xFFF0U))) {
        *foundp = true;
        return pa;
      }
#else
      if (id2 != 0xFFFFU) {
        *foundp = true;
        return pa;
      }
#endif
    }
    pass++;
  } while (pass < retries);

  *foundp = false;
  return 0U;
#endif
}

/**
 * @brief   Selects the PHY media interface in @p SYSCFG->EMACMR.
 *
 * @param[in] media     one of @p UM32_EMAC_MEDIA_MII / @p RMII / @p RGMII
 *
 * @notapi
 */
static inline void um32_emac_select_media(uint32_t media) {

  SYSCFG->EMACMR = (SYSCFG->EMACMR & ~SYSCFG_EMACMR_EMACMR) |
                   (media & SYSCFG_EMACMR_EMACMR);
  (void)SYSCFG->EMACMR;
}

/**
 * @brief   Programs MAC address 0 and disables secondary filters.
 *
 * @param[in] p         6-byte MAC address
 *
 * @notapi
 */
static inline void um32_emac_set_mac_addr(const uint8_t *p) {

  EMAC->MACADDR[0].H = ((uint32_t)p[5] << 8U) | (uint32_t)p[4];
  EMAC->MACADDR[0].L = ((uint32_t)p[3] << 24U) |
                       ((uint32_t)p[2] << 16U) |
                       ((uint32_t)p[1] << 8U) |
                       (uint32_t)p[0];
  EMAC->HASHTABLEHIGH = 0U;
  EMAC->HASHTABLELOW  = 0U;
}

/**
 * @brief   Computes the @p TDES1.CIC field for a transmit frame.
 *
 * @param[in] frame     frame bytes (destination MAC first)
 * @param[in] len       frame byte length
 * @param[in] mode      configured checksum offload mode (0..3)
 * @return              @p TDES1 @p CIC field bits.
 *
 * @notapi
 */
static inline uint32_t um32_emac_tx_cic(const uint8_t *frame,
                                        size_t len,
                                        uint32_t mode) {
  uint32_t frag;

  if (mode == 0U) {
    return 0U;
  }
  if (mode < 3U) {
    return UM32_TDES1_CIC(mode);
  }
  if ((len < 34U) || (frame[12] != 0x08U) || (frame[13] != 0x00U)) {
    return UM32_TDES1_CIC_FULL;
  }

  frag = (((uint32_t)frame[20] & 0x3FU) << 8U) | (uint32_t)frame[21];
  if ((frag != 0U) || (frame[23] == 1U)) {
    return UM32_TDES1_CIC_IPHDR;
  }

  return UM32_TDES1_CIC_FULL;
}

/**
 * @brief   Validates a completed RX DMA descriptor @p RDES0 status word.
 *
 * @param[in] rdes0     descriptor @p rdes0 word (with @p OWN already zero)
 * @param[in] max_buf   per-descriptor buffer size in bytes
 * @param[in] csum_en   @p true when @p EMAC_CONFIG_CSE is enabled
 * @return              @p true if the descriptor holds a valid single-buffer frame.
 *
 * @notapi
 */
static inline bool um32_emac_rx_valid(uint32_t rdes0,
                                      size_t max_buf,
                                      bool csum_en) {
  uint32_t fl;

  if ((rdes0 & (UM32_RDES0_FS | UM32_RDES0_LS)) !=
      (UM32_RDES0_FS | UM32_RDES0_LS)) {
    return false;
  }
  if ((rdes0 & UM32_RDES0_ERR_MASK) != 0U) {
    return false;
  }
  if (csum_en) {
    if (((rdes0 & UM32_RDES0_FT) != 0U) &&
        ((rdes0 & (UM32_RDES0_IPCSE | UM32_RDES0_PLCSE)) != 0U)) {
      return false;
    }
  }
  else if ((rdes0 & (UM32_RDES0_IPCSE | UM32_RDES0_PLCSE)) != 0U) {
    return false;
  }

  fl = (rdes0 & UM32_RDES0_FL_MASK) >> UM32_RDES0_FL_POS;
  if ((fl < UM32_EMAC_MIN_RX_LEN) || (fl > (uint32_t)max_buf)) {
    return false;
  }

  return true;
}

/**
 * @brief   Resets, configures and starts the EMAC MAC and DMA engines.
 *
 * @param[in] mac_addr  6-byte MAC address
 * @param[in] rx_ring   base of RX descriptor ring
 * @param[in] tx_ring   base of TX descriptor ring
 * @param[in] csum_en   @p true to enable RX IPv4/TCP/UDP checksum check
 * @return              @p true on success, @p false if soft reset timed out.
 *
 * @notapi
 */
static inline bool um32_emac_hw_start(const uint8_t *mac_addr,
                                      const um32_emac_rx_desc_t *rx_ring,
                                      const um32_emac_tx_desc_t *tx_ring,
                                      bool csum_en) {
  uint32_t cfg;
  uint32_t tmo;

  EMAC->DMA_INTEN = 0U;
  EMAC->DMA_BUSMODE |= EMAC_DMA_BUSMODE_RESET;
  for (tmo = UM32_EMAC_RESET_POLL_LIMIT; tmo > 0U; tmo--) {
    if ((EMAC->DMA_BUSMODE & EMAC_DMA_BUSMODE_RESET) == 0U) {
      break;
    }
  }
  if (tmo == 0U) {
    return false;
  }

  cfg = UM32_EMAC_SPEED_100M | EMAC_CONFIG_DP;
  if (csum_en) {
    cfg |= EMAC_CONFIG_CSE;
  }
  EMAC->CONFIG = cfg;
  um32_emac_csr_delay();

  EMAC->FRAMEFILTER = 0U;
  EMAC->FLOWCONTROL = 0U;
  EMAC->VLANTAG     = 0U;

  /* Mask RGMII, timestamp and LPI MAC interrupts and clear latched GLI.*/
  EMAC->INTMASK = EMAC_INTMASK_RGMIIIM |
                  EMAC_INTMASK_TSIM |
                  EMAC_INTMASK_LPIIM;
  (void)EMAC->RGMIICS;

  /* Mask all MMC counter interrupts.*/
  EMAC->MMC_RIM         = UM32_EMAC_MMC_RX_TX_MASK_ALL;
  EMAC->MMC_TIM         = UM32_EMAC_MMC_RX_TX_MASK_ALL;
  EMAC->MMC_IPCINTRMASK = UM32_EMAC_MMC_IPC_MASK_ALL;

  um32_emac_set_mac_addr(mac_addr);

  EMAC->DMA_BUSMODE = EMAC_DMA_BUSMODE_ALIGN |
                      EMAC_DMA_BUSMODE_SEPPBL |
                      (UM32_EMAC_DMA_PBL << EMAC_DMA_BUSMODE_RXPBL_Pos) |
                      EMAC_DMA_BUSMODE_FB |
                      (UM32_EMAC_DMA_PBL << EMAC_DMA_BUSMODE_TXPBL_Pos);

  EMAC->DMA_RLA = (uint32_t)(uintptr_t)rx_ring;
  EMAC->DMA_TLA = (uint32_t)(uintptr_t)tx_ring;

  EMAC->DMA_OPMODE = EMAC_DMA_OPMODE_RSF |
                     EMAC_DMA_OPMODE_TSF |
                     EMAC_DMA_OPMODE_OSF |
                     EMAC_DMA_OPMODE_FTF;
  for (tmo = UM32_EMAC_FIFO_POLL_LIMIT; tmo > 0U; tmo--) {
    if ((EMAC->DMA_OPMODE & EMAC_DMA_OPMODE_FTF) == 0U) {
      break;
    }
  }
  um32_emac_csr_delay();

  EMAC->DMA_DMASTATUS = UM32_EMAC_DMASTATUS_CLEAR_ALL;
  EMAC->DMA_INTEN     = UM32_EMAC_DMA_INTEN_DEFAULT;

  EMAC->DMA_OPMODE |= EMAC_DMA_OPMODE_ST | EMAC_DMA_OPMODE_SR;
  um32_emac_csr_delay();
  EMAC->CONFIG |= EMAC_CONFIG_TE | EMAC_CONFIG_RE;
  um32_emac_csr_delay();

  return true;
}

/**
 * @brief   Gracefully stops the EMAC DMA and MAC transmitter/receiver.
 *
 * @notapi
 */
static inline void um32_emac_hw_stop(void) {
  uint32_t tmo;

  EMAC->DMA_INTEN = 0U;
  EMAC->DMA_OPMODE &= ~EMAC_DMA_OPMODE_ST;
  um32_emac_csr_delay();

  for (tmo = UM32_EMAC_FIFO_POLL_LIMIT; tmo > 0U; tmo--) {
    if ((EMAC->DEBUGER & (EMAC_DEBUGER_TXDSTS | EMAC_DEBUGER_TRCSTS)) == 0U) {
      break;
    }
  }

  EMAC->CONFIG &= ~(EMAC_CONFIG_TE | EMAC_CONFIG_RE);
  um32_emac_csr_delay();

  for (tmo = UM32_EMAC_FIFO_POLL_LIMIT; tmo > 0U; tmo--) {
    if ((EMAC->DEBUGER & (EMAC_DEBUGER_RXFSTS | EMAC_DEBUGER_RRCSTS)) == 0U) {
      break;
    }
  }

  EMAC->DMA_OPMODE &= ~EMAC_DMA_OPMODE_SR;
  um32_emac_csr_delay();
  EMAC->DMA_DMASTATUS = UM32_EMAC_DMASTATUS_CLEAR_ALL;
}

/**
 * @brief   Resumes a suspended RX DMA engine after returning a descriptor.
 *
 * @notapi
 */
static inline void um32_emac_resume_rx_dma(void) {
  uint32_t rps = (EMAC->DMA_DMASTATUS & EMAC_DMA_DMASTATUS_RPS) >>
                 EMAC_DMA_DMASTATUS_RPS_Pos;

  if (rps == UM32_EMAC_RPS_SUSPENDED) {
    EMAC->DMA_DMASTATUS = EMAC_DMA_DMASTATUS_RBU;
    EMAC->DMA_RPD       = 0U;
  }
}

/**
 * @brief   Polls PHY link state over MDIO and updates @p EMAC->CONFIG speed/duplex.
 *
 * @param[in] phyaddr   pre-shifted @p EMAC_GMIIADDRESS_PA value
 * @param[in] media     active @p UM32_EMAC_MEDIA_* mode
 * @return              @p true if link is up, @p false if down.
 *
 * @notapi
 */
static inline bool um32_emac_poll_link(uint32_t phyaddr, uint32_t media) {
  uint32_t bmsr;
  uint32_t bmcr;
  uint32_t speed = UM32_EMAC_SPEED_10M;
  bool fulldpx = false;
  uint32_t cfg;
  uint32_t new_cfg;

  (void)um32_emac_mdio_read(phyaddr, 0x01U);
  bmsr = um32_emac_mdio_read(phyaddr, 0x01U);
  if ((bmsr == 0xFFFFU) || (bmsr == 0x0000U)) {
    return false;
  }
  bmcr = um32_emac_mdio_read(phyaddr, 0x00U);

  if ((bmcr & 0x1000U) != 0U) {
    uint32_t lpa;

    if ((bmsr & (0x0004U | 0x0010U | 0x0020U)) != (0x0004U | 0x0020U)) {
      return false;
    }

    if ((media == UM32_EMAC_MEDIA_RGMII) &&
        ((bmsr & UM32_MII_BMSR_ESTATEN) != 0U)) {
      uint32_t stat1000 = um32_emac_mdio_read(phyaddr, 0x0AU);

      if ((stat1000 & (UM32_MII_LPA1000_FULL | UM32_MII_LPA1000_HALF)) != 0U) {
        speed   = UM32_EMAC_SPEED_1000M;
        fulldpx = ((stat1000 & UM32_MII_LPA1000_FULL) != 0U);
      }
    }

    if ((media != UM32_EMAC_MEDIA_RGMII) || (speed != UM32_EMAC_SPEED_1000M)) {
      lpa = um32_emac_mdio_read(phyaddr, 0x05U);
      if ((lpa & (0x0080U | 0x0100U | 0x0200U)) != 0U) {
        speed = UM32_EMAC_SPEED_100M;
      }
      fulldpx = ((lpa & (0x0040U | 0x0100U)) != 0U);
    }
  }
  else {
    if ((bmsr & 0x0004U) == 0U) {
      return false;
    }
    if ((media == UM32_EMAC_MEDIA_RGMII) &&
        ((bmcr & UM32_MII_BMCR_SPEED1000) != 0U) &&
        ((bmcr & 0x2000U) == 0U)) {
      speed = UM32_EMAC_SPEED_1000M;
    }
    else if ((bmcr & 0x2000U) != 0U) {
      speed = UM32_EMAC_SPEED_100M;
    }
    fulldpx = ((bmcr & 0x0100U) != 0U);
  }

  cfg = EMAC->CONFIG;
  new_cfg = (cfg & ~(EMAC_CONFIG_SPEED | EMAC_CONFIG_DP)) | speed;
  if (fulldpx) {
    new_cfg |= EMAC_CONFIG_DP;
  }
  if (new_cfg != cfg) {
    EMAC->CONFIG = new_cfg;
    um32_emac_csr_delay();
  }

  return true;
}

#endif /* UM32_EMAC_H */

/** @} */
