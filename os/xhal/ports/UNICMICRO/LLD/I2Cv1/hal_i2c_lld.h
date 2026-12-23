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
 * @file    I2Cv1/hal_i2c_lld.h
 * @brief   UM324xF XHAL I2C master low level driver header.
 *
 * @addtogroup I2C
 * @{
 */

#ifndef HAL_I2C_LLD_H
#define HAL_I2C_LLD_H

#if (HAL_USE_I2C == TRUE) || defined(__DOXYGEN__)

#include "um32_i2c.h"

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Slave mode support flag.
 */
#define I2C_SUPPORTS_SLAVE_MODE             FALSE

/**
 * @brief   Error termination does not wait for the trailing STOP condition.
 */
#define I2C_LLD_SUPPORTS_STOP_DETECTION     FALSE

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    UM324xF I2C configuration options
 * @{
 */
/**
 * @brief   I2C1 driver enable switch.
 */
#if !defined(UM32_I2C_USE_I2C1) || defined(__DOXYGEN__)
#define UM32_I2C_USE_I2C1                   FALSE
#endif

/**
 * @brief   I2C2 driver enable switch.
 */
#if !defined(UM32_I2C_USE_I2C2) || defined(__DOXYGEN__)
#define UM32_I2C_USE_I2C2                   FALSE
#endif

/**
 * @brief   I2C3 driver enable switch.
 */
#if !defined(UM32_I2C_USE_I2C3) || defined(__DOXYGEN__)
#define UM32_I2C_USE_I2C3                   FALSE
#endif

/**
 * @brief   I2C 10-bit master addressing mode switch.
 */
#if !defined(UM32_I2C_ADDRESS_MODE_10BIT) || defined(__DOXYGEN__)
#define UM32_I2C_ADDRESS_MODE_10BIT         FALSE
#endif

/**
 * @brief   I2C1 interrupt priority level setting.
 */
#if !defined(UM32_I2C_I2C1_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_I2C_I2C1_IRQ_PRIORITY          10
#endif

/**
 * @brief   I2C2 interrupt priority level setting.
 */
#if !defined(UM32_I2C_I2C2_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_I2C_I2C2_IRQ_PRIORITY          10
#endif

/**
 * @brief   I2C3 interrupt priority level setting.
 */
#if !defined(UM32_I2C_I2C3_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_I2C_I2C3_IRQ_PRIORITY          10
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if (UM32_I2C_ADDRESS_MODE_10BIT != FALSE) &&                               \
    (UM32_I2C_ADDRESS_MODE_10BIT != TRUE)
#error "invalid UM32_I2C_ADDRESS_MODE_10BIT value"
#endif

#if !UM32_I2C_USE_I2C1 && !UM32_I2C_USE_I2C2 && !UM32_I2C_USE_I2C3
#error "I2C driver activated but no I2C peripheral assigned"
#endif

#if UM32_I2C_USE_I2C1 && !UM32_HAS_I2C1
#error "I2C1 not present in the selected device"
#endif

#if UM32_I2C_USE_I2C2 && !UM32_HAS_I2C2
#error "I2C2 not present in the selected device"
#endif

#if UM32_I2C_USE_I2C3 && !UM32_HAS_I2C3
#error "I2C3 not present in the selected device"
#endif

#if UM32_I2C_USE_I2C1 &&                                                    \
    !CH_IRQ_IS_VALID_KERNEL_PRIORITY(UM32_I2C_I2C1_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to I2C1"
#endif

#if UM32_I2C_USE_I2C2 &&                                                    \
    !CH_IRQ_IS_VALID_KERNEL_PRIORITY(UM32_I2C_I2C2_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to I2C2"
#endif

#if UM32_I2C_USE_I2C3 &&                                                    \
    !CH_IRQ_IS_VALID_KERNEL_PRIORITY(UM32_I2C_I2C3_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to I2C3"
#endif

/**
 * @brief   Default I2C configuration (100 kHz Standard Mode).
 */
#define I2C_DEFAULT_CONFIGURATION                                           \
{                                                                           \
  .baudrate         = 100000U                                               \
}

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Low level fields of the I2C configuration structure.
 */
#define i2c_lld_config_fields                                               \
  /* Requested I2C bus clock in Hz (up to 1 MHz).*/                         \
  uint32_t                  baudrate

/**
 * @brief   Low level fields of the I2C driver structure.
 */
#define i2c_lld_driver_fields                                               \
  /* Pointer to the I2Cx registers block.*/                                 \
  I2C_TypeDef               *i2c;                                           \
  /* Pointer to the next TX byte to queue.*/                                \
  const uint8_t             *txptr;                                         \
  /* Remaining TX bytes to queue.*/                                         \
  size_t                    txbytes;                                        \
  /* Pointer to the next RX byte destination.*/                             \
  uint8_t                   *rxptr;                                         \
  /* Remaining RX read commands to queue.*/                                 \
  size_t                    rxreq;                                          \
  /* Remaining RX bytes to store.*/                                         \
  size_t                    rxrem;                                          \
  /* Next read command carries a repeated START.*/                          \
  bool                      send_restart;                                   \
  /* Final command carrying STOP has been queued.*/                         \
  bool                      stop_expected;                                  \
  /* Asynchronous abort flush still pending.*/                              \
  bool                      abort_pending;                                  \
  /* Odd/even transfer generation counter.*/                                \
  uint32_t                  tgen

/**
 * @brief   Returns the active configuration.
 *
 * @param[in] i2cp      pointer to the @p hal_i2c_driver_c object
 *
 * @notapi
 */
#define i2c_lld_getcfg(i2cp) ((const hal_i2c_config_t *)((i2cp)->config))

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if (UM32_I2C_USE_I2C1 == TRUE) && !defined(__DOXYGEN__)
extern hal_i2c_driver_c I2CD1;
#endif

#if (UM32_I2C_USE_I2C2 == TRUE) && !defined(__DOXYGEN__)
extern hal_i2c_driver_c I2CD2;
#endif

#if (UM32_I2C_USE_I2C3 == TRUE) && !defined(__DOXYGEN__)
extern hal_i2c_driver_c I2CD3;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void i2c_lld_init(void);
  msg_t i2c_lld_start(hal_i2c_driver_c *i2cp);
  void i2c_lld_stop(hal_i2c_driver_c *i2cp);
  const hal_i2c_config_t *i2c_lld_setcfg(hal_i2c_driver_c *i2cp,
                                         const hal_i2c_config_t *config);
  const hal_i2c_config_t *i2c_lld_selcfg(hal_i2c_driver_c *i2cp,
                                         unsigned cfgnum);
  void i2c_lld_set_callback(hal_i2c_driver_c *i2cp, drv_cb_t cb);
  msg_t i2c_lld_start_master_transmit(hal_i2c_driver_c *i2cp, i2caddr_t addr,
                                      const uint8_t *txbuf, size_t txbytes,
                                      uint8_t *rxbuf, size_t rxbytes);
  msg_t i2c_lld_start_master_receive(hal_i2c_driver_c *i2cp, i2caddr_t addr,
                                     uint8_t *rxbuf, size_t rxbytes);
  msg_t i2c_lld_stop_transfer(hal_i2c_driver_c *i2cp);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_I2C == TRUE */

#endif /* HAL_I2C_LLD_H */

/** @} */
