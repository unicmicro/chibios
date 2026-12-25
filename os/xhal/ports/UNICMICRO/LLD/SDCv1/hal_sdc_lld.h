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
 * @file    SDCv1/hal_sdc_lld.h
 * @brief   UM324xF XHAL SDC subsystem low level driver header.
 *
 * @addtogroup SDC
 * @{
 */

#ifndef HAL_SDC_LLD_H
#define HAL_SDC_LLD_H

#if HAL_USE_SDC || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    Configuration options
 * @{
 */
/**
 * @brief   SDIO1 driver enable switch.
 */
#if !defined(UM32_SDC_USE_SDIO1) || defined(__DOXYGEN__)
#define UM32_SDC_USE_SDIO1                  FALSE
#endif

/**
 * @brief   Support for unaligned synchronous transfers.
 */
#if !defined(UM32_SDC_UNALIGNED_SUPPORT) || defined(__DOXYGEN__)
#define UM32_SDC_UNALIGNED_SUPPORT          TRUE
#endif

/**
 * @brief   Read transaction timeout in milliseconds.
 */
#if !defined(UM32_SDC_READ_TIMEOUT_MS) || defined(__DOXYGEN__)
#define UM32_SDC_READ_TIMEOUT_MS            1000
#endif

/**
 * @brief   Write transaction timeout in milliseconds.
 */
#if !defined(UM32_SDC_WRITE_TIMEOUT_MS) || defined(__DOXYGEN__)
#define UM32_SDC_WRITE_TIMEOUT_MS           2500
#endif

/**
 * @brief   Card clock activation delay in milliseconds.
 */
#if !defined(UM32_SDC_CLOCK_DELAY_MS) || defined(__DOXYGEN__)
#define UM32_SDC_CLOCK_DELAY_MS             10
#endif

/**
 * @brief   Card clock low-power gating when bus is idle.
 */
#if !defined(UM32_SDC_PWRSAV) || defined(__DOXYGEN__)
#define UM32_SDC_PWRSAV                     TRUE
#endif

/**
 * @brief   SDIO interrupt priority level setting.
 */
#if !defined(UM32_SDC_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_SDC_IRQ_PRIORITY               9
#endif
/** @} */

/* Generated os/xhal/include/hal_sdc.h and os/xhal/src/hal_sdc.c currently
   test these three macro names directly under -Wundef.*/
#if !defined(STM32_SDC_USE_SDMMC1) && !defined(__DOXYGEN__)
#define STM32_SDC_USE_SDMMC1                UM32_SDC_USE_SDIO1
#endif
#if !defined(STM32_SDC_USE_SDMMC2) && !defined(__DOXYGEN__)
#define STM32_SDC_USE_SDMMC2                FALSE
#endif
#if !defined(STM32_SDC_SDMMC_UNALIGNED_SUPPORT) && !defined(__DOXYGEN__)
#define STM32_SDC_SDMMC_UNALIGNED_SUPPORT   UM32_SDC_UNALIGNED_SUPPORT
#endif

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if UM32_SDC_USE_SDIO1 && !UM32_HAS_SDIO
#error "SDIO not present in the selected device"
#endif

#if !UM32_SDC_USE_SDIO1
#error "SDC driver activated but UM32_SDC_USE_SDIO1 is not enabled"
#endif

#if !defined(UM32_SDIO_HANDLER)
#error "UM32_SDIO_HANDLER not defined"
#endif

#if !defined(UM32_SDIO_NUMBER)
#error "UM32_SDIO_NUMBER not defined"
#endif

#if UM32_SDC_USE_SDIO1 &&                                                   \
    !CH_IRQ_IS_VALID_KERNEL_PRIORITY(UM32_SDC_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to UM32_SDC_IRQ_PRIORITY"
#endif

#if UM32_SDC_USE_SDIO1
#if defined(UM32_SDIO1_IS_USED)
#error "SDCD1 requires SDIO1 but it is already used"
#else
#define UM32_SDIO1_IS_USED
#endif
#endif

#if !defined(UM32_SDIOCLK)
#error "UM32_SDIOCLK not defined"
#endif

#if UM32_SDIOCLK > 48000000U
#error "UM32_SDIOCLK must not exceed 48 MHz"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   No platform-specific SDC configuration fields.
 */
#define sdc_lld_config_fields

/**
 * @brief   SDC low level driver fields.
 */
#define sdc_lld_driver_fields                                               \
  uint8_t                   *buf;                                           \
  SDIO_TypeDef              *sdio;                                          \
  uint32_t                  clkfreq;                                        \
  uint32_t                  transfer_blocks;                                \
  uint32_t                  rint_done_mask;                                 \
  uint32_t                  idma_done_mask;                                 \
  uint32_t                  rint_latched;                                   \
  uint32_t                  idma_latched;                                   \
  bool                      clear_end_status

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#ifdef __cplusplus
extern "C" {
#endif
  void sdc_lld_init(void);
  msg_t sdc_lld_start(hal_sdc_driver_c *sdcp);
  void sdc_lld_stop(hal_sdc_driver_c *sdcp);
  const hal_sdc_config_t *sdc_lld_setcfg(hal_sdc_driver_c *sdcp,
                                         const hal_sdc_config_t *config);
  const hal_sdc_config_t *sdc_lld_selcfg(hal_sdc_driver_c *sdcp,
                                         unsigned cfgnum);
  void sdc_lld_set_callback(hal_sdc_driver_c *sdcp, drv_cb_t cb);
  void sdc_lld_start_clk(hal_sdc_driver_c *sdcp);
  void sdc_lld_set_data_clk(hal_sdc_driver_c *sdcp, sdcbusclk_t clk);
  void sdc_lld_stop_clk(hal_sdc_driver_c *sdcp);
  void sdc_lld_set_bus_mode(hal_sdc_driver_c *sdcp, sdcbusmode_t mode);
  void sdc_lld_send_cmd_none(hal_sdc_driver_c *sdcp, uint8_t cmd,
                             uint32_t arg);
  bool sdc_lld_send_cmd_short(hal_sdc_driver_c *sdcp, uint8_t cmd,
                              uint32_t arg, uint32_t *resp);
  bool sdc_lld_send_cmd_short_crc(hal_sdc_driver_c *sdcp, uint8_t cmd,
                                  uint32_t arg, uint32_t *resp);
  bool sdc_lld_send_cmd_long_crc(hal_sdc_driver_c *sdcp, uint8_t cmd,
                                 uint32_t arg, uint32_t *resp);
  bool sdc_lld_read_special(hal_sdc_driver_c *sdcp, uint8_t *buf, size_t bytes,
                            uint8_t cmd, uint32_t arg);
  msg_t sdc_lld_start_read(hal_sdc_driver_c *sdcp, uint32_t startblk,
                           uint8_t *buf, uint32_t blocks);
  msg_t sdc_lld_start_write(hal_sdc_driver_c *sdcp, uint32_t startblk,
                            const uint8_t *buf, uint32_t blocks);
  msg_t sdc_lld_stop_transfer(hal_sdc_driver_c *sdcp);
  bool sdc_lld_sync(hal_sdc_driver_c *sdcp);
  bool sdc_lld_is_card_inserted(hal_sdc_driver_c *sdcp);
  bool sdc_lld_is_write_protected(hal_sdc_driver_c *sdcp);
  void sdc_lld_serve_interrupt(hal_sdc_driver_c *sdcp);

#if UM32_SDC_USE_SDIO1 || defined(__DOXYGEN__)
  extern hal_sdc_driver_c SDCD1;
#endif
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_SDC */

#endif /* HAL_SDC_LLD_H */

/** @} */
