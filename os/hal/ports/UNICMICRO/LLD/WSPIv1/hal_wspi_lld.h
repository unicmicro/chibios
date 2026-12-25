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
 * @file    WSPIv1/hal_wspi_lld.h
 * @brief   UM324xF Classic HAL WSPI subsystem low level driver header.
 * @note    Commands without an address phase are served through the STIG
 *          engine and support up to 8 data bytes. Commands with a 1..4 byte
 *          address phase are served through the indirect access controller
 *          (INDAC) for arbitrary byte counts or mapped directly into AHB
 *          memory space through the direct access controller (DAC) and
 *          QSPICACHE.
 *
 * @addtogroup WSPI
 * @{
 */

#ifndef HAL_WSPI_LLD_H
#define HAL_WSPI_LLD_H

#if (HAL_USE_WSPI == TRUE) || defined(__DOXYGEN__)

#include "um32_qspi.h"

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @name    WSPI implementation capabilities
 * @{
 */
#define WSPI_SUPPORTS_MEMMAP                TRUE
#define WSPI_LLD_SUPPORTS_STATUS_POLL       FALSE
#define WSPI_DEFAULT_CFG_MASKS              FALSE
/** @} */

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    UM324xF WSPI configuration options
 * @{
 */
/**
 * @brief   WSPID1 driver enable switch.
 * @details If set to @p TRUE the support for QSPI is included.
 * @note    The default is @p FALSE.
 */
#if !defined(UM32_WSPI_USE_QSPI1) || defined(__DOXYGEN__)
#define UM32_WSPI_USE_QSPI1                 FALSE
#endif

/**
 * @brief   Default QSPI serial clock prescaler (even divider 2..32).
 * @note    Applied when @p WSPIConfig.prescaler is left at @p 0U.
 *          @p sclk_out = @p SYSCLK / prescaler.
 */
#if !defined(UM32_WSPI_QSPI1_PRESCALER_VALUE) || defined(__DOXYGEN__)
#define UM32_WSPI_QSPI1_PRESCALER_VALUE     8
#endif

/**
 * @brief   QSPI interrupt priority level setting.
 */
#if !defined(UM32_WSPI_QSPI1_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_WSPI_QSPI1_IRQ_PRIORITY        10
#endif

/**
 * @brief   Memory-mapped AHB base address returned by @p wspiMapFlash().
 */
#if !defined(UM32_WSPI_MEMMAP_BASE) || defined(__DOXYGEN__)
#define UM32_WSPI_MEMMAP_BASE               QSPI_MEM_BASE
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if !defined(UM32_HAS_QSPI)
#define UM32_HAS_QSPI                       FALSE
#endif

#if UM32_WSPI_USE_QSPI1 && !UM32_HAS_QSPI
#error "QSPI not present in the selected device"
#endif

#if !UM32_WSPI_USE_QSPI1
#error "WSPI driver activated but QSPI peripheral not assigned"
#endif

#if UM32_WSPI_USE_QSPI1 &&                                                  \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_WSPI_QSPI1_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to QSPI"
#endif

#if (UM32_WSPI_QSPI1_PRESCALER_VALUE < 2) ||                                \
    (UM32_WSPI_QSPI1_PRESCALER_VALUE > 32) ||                               \
    ((UM32_WSPI_QSPI1_PRESCALER_VALUE & 1) != 0)
#error "UM32_WSPI_QSPI1_PRESCALER_VALUE must be an even integer in 2..32"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Low level fields of the WSPI configuration structure.
 */
#define wspi_lld_config_fields                                              \
  /* Even serial clock divider 2..32, or 0 for mcuconf default.*/           \
  uint32_t                  prescaler;                                      \
  /* Extra QSPI_CR clock mode flags (UM32_WSPI_CR_CPOL / CPHA).*/           \
  uint32_t                  cr;                                             \
  /* QSPI_DDLR chip-select timing value (UM32_WSPI_DDLR).*/                 \
  uint32_t                  ddlr;                                           \
  /* QSPI_RDCR read data capture value (UM32_WSPI_RDCR).*/                  \
  uint32_t                  rdcr;                                           \
  /* QSPI_DSCR page/block geometry value (0 for 256B page / 64KB block).*/  \
  uint32_t                  dscr;

/**
 * @brief   Low level fields of the WSPI driver structure.
 */
#define wspi_lld_driver_fields                                              \
  /* Pointer to the QSPI registers block.*/                                 \
  QSPI_TypeDef              *qspi;                                          \
  /* Current transmit buffer cursor.*/                                      \
  const uint8_t             *txbuf;                                         \
  /* Current receive buffer cursor.*/                                       \
  uint8_t                   *rxbuf;                                         \
  /* Remaining bytes in the active indirect transfer.*/                     \
  size_t                    rem;                                            \
  /* Active QSPI operation mode.*/                                          \
  um32_qspi_op_t            op;

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if (UM32_WSPI_USE_QSPI1 == TRUE) && !defined(__DOXYGEN__)
extern WSPIDriver WSPID1;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void wspi_lld_init(void);
  void wspi_lld_start(WSPIDriver *wspip);
  void wspi_lld_stop(WSPIDriver *wspip);
  void wspi_lld_command(WSPIDriver *wspip, const wspi_command_t *cmdp);
  void wspi_lld_send(WSPIDriver *wspip, const wspi_command_t *cmdp,
                     size_t n, const uint8_t *txbuf);
  void wspi_lld_receive(WSPIDriver *wspip, const wspi_command_t *cmdp,
                        size_t n, uint8_t *rxbuf);
#if (WSPI_SUPPORTS_MEMMAP == TRUE) || defined(__DOXYGEN__)
  void wspi_lld_map_flash(WSPIDriver *wspip,
                          const wspi_command_t *cmdp,
                          uint8_t **addrp);
  void wspi_lld_unmap_flash(WSPIDriver *wspip);
#endif
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_WSPI == TRUE */

#endif /* HAL_WSPI_LLD_H */

/** @} */
