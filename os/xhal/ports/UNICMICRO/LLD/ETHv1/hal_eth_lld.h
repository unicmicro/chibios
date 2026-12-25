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
 * @file    ETHv1/hal_eth_lld.h
 * @brief   UM324xF XHAL low level ETH driver header.
 *
 * @addtogroup HAL_ETH
 * @{
 */

#ifndef HAL_ETH_LLD_H
#define HAL_ETH_LLD_H

#if (HAL_USE_ETH == TRUE) || defined(__DOXYGEN__)

#include "um32_emac.h"

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   This implementation supports the zero-copy ETH API.
 */
#define ETH_SUPPORTS_ZERO_COPY              TRUE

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
#if !defined(UM32_ETH_TRANSMIT_BUFFERS) || defined(__DOXYGEN__)
#define UM32_ETH_TRANSMIT_BUFFERS           4
#endif

/**
 * @brief   Number of available receive buffers.
 */
#if !defined(UM32_ETH_RECEIVE_BUFFERS) || defined(__DOXYGEN__)
#define UM32_ETH_RECEIVE_BUFFERS            4
#endif

/**
 * @brief   Maximum supported frame buffer size (multiple of 4, >= 1522).
 */
#if !defined(UM32_ETH_BUFFERS_SIZE) || defined(__DOXYGEN__)
#define UM32_ETH_BUFFERS_SIZE               1536
#endif

/**
 * @brief   PHY detection scan retries.
 */
#if !defined(UM32_ETH_PHY_TIMEOUT) || defined(__DOXYGEN__)
#define UM32_ETH_PHY_TIMEOUT                100
#endif

/**
 * @brief   Default MAC address.
 */
#if !defined(UM32_ETH_ETH1_DEFAULT_MAC_ADDRESS) || defined(__DOXYGEN__)
#define UM32_ETH_ETH1_DEFAULT_MAC_ADDRESS   {0xAAU, 0x55U, 0x13U, 0x37U, 0x01U, 0x10U}
#endif

/**
 * @brief   Change the PHY power state inside the driver.
 */
#if !defined(UM32_ETH_ETH1_CHANGE_PHY_STATE) || defined(__DOXYGEN__)
#define UM32_ETH_ETH1_CHANGE_PHY_STATE      TRUE
#endif

/**
 * @brief   ETHD1 interrupt priority level setting.
 */
#if !defined(UM32_ETH_ETH1_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_ETH_ETH1_IRQ_PRIORITY          13
#endif

/**
 * @brief   IPv4/TCP/UDP hardware checksum offload mode (0..3).
 */
#if !defined(UM32_ETH_IP_CHECKSUM_OFFLOAD) || defined(__DOXYGEN__)
#define UM32_ETH_IP_CHECKSUM_OFFLOAD        0
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if !UM32_HAS_ETH
#error "EMAC not present in the selected device"
#endif

#if (UM32_ETH_TRANSMIT_BUFFERS < 2) || (UM32_ETH_TRANSMIT_BUFFERS > 64)
#error "Invalid UM32_ETH_TRANSMIT_BUFFERS value (2..64)"
#endif

#if (UM32_ETH_RECEIVE_BUFFERS < 2) || (UM32_ETH_RECEIVE_BUFFERS > 64)
#error "Invalid UM32_ETH_RECEIVE_BUFFERS value (2..64)"
#endif

#if (UM32_ETH_BUFFERS_SIZE < 1522) || (UM32_ETH_BUFFERS_SIZE > 2044) ||      \
    ((UM32_ETH_BUFFERS_SIZE & 3) != 0)
#error "Invalid UM32_ETH_BUFFERS_SIZE value (1522..2044, multiple of 4)"
#endif

#if (UM32_ETH_IP_CHECKSUM_OFFLOAD < 0) || (UM32_ETH_IP_CHECKSUM_OFFLOAD > 3)
#error "Invalid UM32_ETH_IP_CHECKSUM_OFFLOAD value (0..3)"
#endif

#if !CH_IRQ_IS_VALID_PRIORITY(UM32_ETH_ETH1_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to EMAC"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Low level fields of the ETH driver structure.
 */
#define eth_lld_driver_fields                                               \
  bool                      link_up;                                        \
  bool                      phy_found;                                      \
  uint32_t                  phyaddr;                                        \
  uint32_t                  media;                                          \
  uint32_t                  rx_idx;                                         \
  uint32_t                  tx_idx

/**
 * @brief   Low level fields of the ETH configuration structure.
 */
#define eth_lld_config_fields                                               \
  uint32_t                  media_mode

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if !defined(__DOXYGEN__)
extern hal_eth_driver_c ETHD1;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void mii_write(hal_eth_driver_c *ethp, uint32_t reg, uint32_t value);
  uint32_t mii_read(hal_eth_driver_c *ethp, uint32_t reg);
  void eth_lld_init(void);
  msg_t eth_lld_start(hal_eth_driver_c *ethp);
  void eth_lld_stop(hal_eth_driver_c *ethp);
  const hal_eth_config_t *eth_lld_setcfg(hal_eth_driver_c *ethp,
                                         const hal_eth_config_t *config);
  const hal_eth_config_t *eth_lld_selcfg(hal_eth_driver_c *ethp,
                                         unsigned cfgnum);
  eth_receive_handle_t eth_lld_get_receive_handle(hal_eth_driver_c *ethp);
  eth_transmit_handle_t eth_lld_get_transmit_handle(hal_eth_driver_c *ethp);
  bool eth_lld_is_receive_handle_valid(hal_eth_driver_c *ethp,
                                       eth_receive_handle_t rxh);
  bool eth_lld_is_transmit_handle_valid(hal_eth_driver_c *ethp,
                                        eth_transmit_handle_t txh);
  bool eth_lld_release_receive_handle(hal_eth_driver_c *ethp,
                                      eth_receive_handle_t rxh);
  bool eth_lld_release_transmit_handle(hal_eth_driver_c *ethp,
                                       eth_transmit_handle_t txh);
  size_t eth_lld_read_receive_handle(hal_eth_driver_c *ethp,
                                     eth_receive_handle_t rxh,
                                     uint8_t *bp, size_t n);
  size_t eth_lld_write_transmit_handle(hal_eth_driver_c *ethp,
                                       eth_transmit_handle_t txh,
                                       const uint8_t *bp, size_t n);
  bool eth_lld_poll_link_status(hal_eth_driver_c *ethp);
#if (ETH_SUPPORTS_ZERO_COPY == TRUE) || defined(__DOXYGEN__)
  const uint8_t *eth_lld_get_receive_buffer(hal_eth_driver_c *ethp,
                                            eth_receive_handle_t rxh,
                                            size_t *sizep);
  uint8_t *eth_lld_get_transmit_buffer(hal_eth_driver_c *ethp,
                                       eth_transmit_handle_t txh,
                                       size_t *sizep);
#endif
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_ETH == TRUE */

#endif /* HAL_ETH_LLD_H */

/** @} */
