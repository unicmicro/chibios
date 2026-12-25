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
 * @file    MACv1/hal_mac_lld.h
 * @brief   UM324xF Classic HAL low level MAC driver header.
 *
 * @addtogroup MAC
 * @{
 */

#ifndef HAL_MAC_LLD_H
#define HAL_MAC_LLD_H

#if (HAL_USE_MAC == TRUE) || defined(__DOXYGEN__)

#include "um32_emac.h"

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   This LLD supports returning status from @p mac_lld_start().
 */
#define MAC_LLD_ENHANCED_API

/**
 * @brief   This implementation supports the zero-copy mode API.
 */
#define MAC_SUPPORTS_ZERO_COPY              TRUE

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    UM324xF configuration options
 * @{
 */
/**
 * @brief   Number of available transmit buffers.
 */
#if !defined(UM32_MAC_TRANSMIT_BUFFERS) || defined(__DOXYGEN__)
#define UM32_MAC_TRANSMIT_BUFFERS           2
#endif

/**
 * @brief   Number of available receive buffers.
 */
#if !defined(UM32_MAC_RECEIVE_BUFFERS) || defined(__DOXYGEN__)
#define UM32_MAC_RECEIVE_BUFFERS            4
#endif

/**
 * @brief   Maximum supported frame buffer size (multiple of 4, >= 1522).
 */
#if !defined(UM32_MAC_BUFFERS_SIZE) || defined(__DOXYGEN__)
#define UM32_MAC_BUFFERS_SIZE               1536
#endif

/**
 * @brief   PHY detection scan retries.
 */
#if !defined(UM32_MAC_PHY_TIMEOUT) || defined(__DOXYGEN__)
#define UM32_MAC_PHY_TIMEOUT                100
#endif

/**
 * @brief   Change the PHY power state inside the driver.
 */
#if !defined(UM32_MAC_ETH1_CHANGE_PHY_STATE) || defined(__DOXYGEN__)
#define UM32_MAC_ETH1_CHANGE_PHY_STATE      TRUE
#endif

/**
 * @brief   ETHD1 interrupt priority level setting.
 */
#if !defined(UM32_MAC_ETH1_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_MAC_ETH1_IRQ_PRIORITY          13
#endif

/**
 * @brief   IPv4/TCP/UDP hardware checksum offload mode (0..3).
 */
#if !defined(UM32_MAC_IP_CHECKSUM_OFFLOAD) || defined(__DOXYGEN__)
#define UM32_MAC_IP_CHECKSUM_OFFLOAD        0
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if !UM32_HAS_ETH
#error "EMAC not present in the selected device"
#endif

#if (UM32_MAC_TRANSMIT_BUFFERS < 2) || (UM32_MAC_TRANSMIT_BUFFERS > 64)
#error "Invalid UM32_MAC_TRANSMIT_BUFFERS value (2..64)"
#endif

#if (UM32_MAC_RECEIVE_BUFFERS < 2) || (UM32_MAC_RECEIVE_BUFFERS > 64)
#error "Invalid UM32_MAC_RECEIVE_BUFFERS value (2..64)"
#endif

#if (UM32_MAC_BUFFERS_SIZE < 1522) || (UM32_MAC_BUFFERS_SIZE > 2044) ||      \
    ((UM32_MAC_BUFFERS_SIZE & 3) != 0)
#error "Invalid UM32_MAC_BUFFERS_SIZE value (1522..2044, multiple of 4)"
#endif

#if (UM32_MAC_IP_CHECKSUM_OFFLOAD < 0) || (UM32_MAC_IP_CHECKSUM_OFFLOAD > 3)
#error "Invalid UM32_MAC_IP_CHECKSUM_OFFLOAD value (0..3)"
#endif

#if !OSAL_IRQ_IS_VALID_PRIORITY(UM32_MAC_ETH1_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to EMAC"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Low level fields of the MAC driver structure.
 */
#define mac_lld_driver_fields                                               \
  bool                      link_up;                                        \
  bool                      phy_found;                                      \
  uint32_t                  phyaddr;                                        \
  uint32_t                  media;                                          \
  uint32_t                  rx_idx;                                         \
  uint32_t                  tx_idx;

/**
 * @brief   Low level fields of the MAC configuration structure.
 */
#define mac_lld_config_fields                                               \
  const uint8_t             *mac_address;

/**
 * @brief   Low level fields of the MAC transmit descriptor structure.
 */
#define mac_lld_transmit_descriptor_fields                                  \
  um32_emac_tx_desc_t       *physdesc;

/**
 * @brief   Low level fields of the MAC receive descriptor structure.
 */
#define mac_lld_receive_descriptor_fields                                   \
  um32_emac_rx_desc_t       *physdesc;

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if !defined(__DOXYGEN__)
extern MACDriver ETHD1;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void mii_write(MACDriver *macp, uint32_t reg, uint32_t value);
  uint32_t mii_read(MACDriver *macp, uint32_t reg);
  void mac_lld_init(void);
  msg_t mac_lld_start(MACDriver *macp);
  void mac_lld_stop(MACDriver *macp);
  msg_t mac_lld_get_transmit_descriptor(MACDriver *macp,
                                        MACTransmitDescriptor *tdp);
  void mac_lld_release_transmit_descriptor(MACTransmitDescriptor *tdp);
  msg_t mac_lld_get_receive_descriptor(MACDriver *macp,
                                       MACReceiveDescriptor *rdp);
  void mac_lld_release_receive_descriptor(MACReceiveDescriptor *rdp);
  bool mac_lld_poll_link_status(MACDriver *macp);
  size_t mac_lld_write_transmit_descriptor(MACTransmitDescriptor *tdp,
                                           const uint8_t *buf,
                                           size_t size);
  size_t mac_lld_read_receive_descriptor(MACReceiveDescriptor *rdp,
                                         uint8_t *buf,
                                         size_t size);
#if (MAC_USE_ZERO_COPY == TRUE) || defined(__DOXYGEN__)
  uint8_t *mac_lld_get_next_transmit_buffer(MACTransmitDescriptor *tdp,
                                            size_t size,
                                            size_t *sizep);
  const uint8_t *mac_lld_get_next_receive_buffer(MACReceiveDescriptor *rdp,
                                                 size_t *sizep);
#endif
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_MAC == TRUE */

#endif /* HAL_MAC_LLD_H */

/** @} */
