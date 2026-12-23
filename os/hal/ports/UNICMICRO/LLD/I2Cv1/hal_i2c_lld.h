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
 * @brief   UM324xF Classic HAL I2C master low level driver header.
 *
 * @addtogroup I2C
 * @{
 */

#ifndef HAL_I2C_LLD_H
#define HAL_I2C_LLD_H

#if (HAL_USE_I2C == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Slave mode support flag.
 */
#define I2C_SUPPORTS_SLAVE_MODE             FALSE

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
 * @brief   I2C timeout on busy condition in milliseconds.
 */
#if !defined(UM32_I2C_BUSY_TIMEOUT) || defined(__DOXYGEN__)
#define UM32_I2C_BUSY_TIMEOUT               50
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
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_I2C_I2C1_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to I2C1"
#endif

#if UM32_I2C_USE_I2C2 &&                                                    \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_I2C_I2C2_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to I2C2"
#endif

#if UM32_I2C_USE_I2C3 &&                                                    \
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_I2C_I2C3_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to I2C3"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Type representing an I2C address.
 */
typedef uint16_t i2caddr_t;

/**
 * @brief   Type of I2C driver condition flags.
 */
typedef uint32_t i2cflags_t;

#include "um32_i2c.h"

/**
 * @brief   Type of I2C driver configuration structure.
 */
typedef struct {
  /**
   * @brief   Requested I2C bus clock frequency in Hz (up to 1 MHz).
   */
  uint32_t                  baudrate;
} I2CConfig;

/**
 * @brief   Type of a structure representing an I2C driver.
 */
typedef struct I2CDriver I2CDriver;

/**
 * @brief   Structure representing an I2C driver.
 */
struct I2CDriver {
  /**
   * @brief   Driver state.
   */
  i2cstate_t                state;
  /**
   * @brief   Current configuration data.
   */
  const I2CConfig           *config;
  /**
   * @brief   Error flags.
   */
  i2cflags_t                errors;
#if (I2C_USE_MUTUAL_EXCLUSION == TRUE) || defined(__DOXYGEN__)
  /**
   * @brief   Mutex protecting the bus.
   */
  mutex_t                   mutex;
#endif
#if defined(I2C_DRIVER_EXT_FIELDS)
  I2C_DRIVER_EXT_FIELDS
#endif
  /* End of the mandatory fields.*/
  /**
   * @brief   Thread waiting for I/O completion.
   */
  thread_reference_t        thread;
  /**
   * @brief   Pointer to the I2Cx registers block.
   */
  I2C_TypeDef               *i2c;
  /**
   * @brief   Pointer to the next TX byte to queue.
   */
  const uint8_t             *txptr;
  /**
   * @brief   Remaining TX bytes to queue.
   */
  size_t                    txbytes;
  /**
   * @brief   Pointer to the next RX byte destination.
   */
  uint8_t                   *rxptr;
  /**
   * @brief   Remaining RX read commands to queue.
   */
  size_t                    rxreq;
  /**
   * @brief   Remaining RX bytes to store.
   */
  size_t                    rxrem;
  /**
   * @brief   Next read command carries a repeated START.
   */
  bool                      send_restart;
  /**
   * @brief   Final command carrying STOP has been queued.
   */
  bool                      stop_expected;
};

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Get errors from I2C driver.
 *
 * @param[in] i2cp      pointer to the @p I2CDriver object
 *
 * @notapi
 */
#define i2c_lld_get_errors(i2cp) ((i2cp)->errors)

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if UM32_I2C_USE_I2C1 && !defined(__DOXYGEN__)
extern I2CDriver I2CD1;
#endif

#if UM32_I2C_USE_I2C2 && !defined(__DOXYGEN__)
extern I2CDriver I2CD2;
#endif

#if UM32_I2C_USE_I2C3 && !defined(__DOXYGEN__)
extern I2CDriver I2CD3;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void i2c_lld_init(void);
  void i2c_lld_start(I2CDriver *i2cp);
  void i2c_lld_stop(I2CDriver *i2cp);
  msg_t i2c_lld_master_transmit_timeout(I2CDriver *i2cp, i2caddr_t addr,
                                        const uint8_t *txbuf, size_t txbytes,
                                        uint8_t *rxbuf, size_t rxbytes,
                                        sysinterval_t timeout);
  msg_t i2c_lld_master_receive_timeout(I2CDriver *i2cp, i2caddr_t addr,
                                       uint8_t *rxbuf, size_t rxbytes,
                                       sysinterval_t timeout);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_I2C == TRUE */

#endif /* HAL_I2C_LLD_H */

/** @} */
