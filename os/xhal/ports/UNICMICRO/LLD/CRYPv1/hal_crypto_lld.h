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
 * @file    CRYPv1/hal_crypto_lld.h
 * @brief   UM324xF XHAL AES/SHA low level driver header.
 * @details AES-128 and AES-256 cipher streams (ECB, CBC, CTR) on the AES
 *          accelerator and SHA-256 / SHA-384 hash streams on the SHA
 *          accelerator. AES and SHA are independent resource units held by an
 *          active stream from begin to finalization or abort.
 *
 * @addtogroup HAL_CRYPTO
 * @{
 */

#ifndef HAL_CRYPTO_LLD_H
#define HAL_CRYPTO_LLD_H

#if (HAL_USE_CRY == TRUE) || defined(__DOXYGEN__)

#include "um32_cryp.h"

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    UM324xF configuration options
 * @{
 */
/**
 * @brief   AES accelerator enable switch.
 */
#if !defined(UM32_CRY_USE_AES1) || defined(__DOXYGEN__)
#define UM32_CRY_USE_AES1                   FALSE
#endif

/**
 * @brief   SHA accelerator enable switch.
 */
#if !defined(UM32_CRY_USE_SHA1) || defined(__DOXYGEN__)
#define UM32_CRY_USE_SHA1                   FALSE
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if UM32_CRY_USE_AES1 && !UM32_HAS_AES
#error "AES not present in the selected device"
#endif

#if UM32_CRY_USE_SHA1 && !UM32_HAS_SHA
#error "SHA not present in the selected device"
#endif

#if !UM32_CRY_USE_AES1 && !UM32_CRY_USE_SHA1
#error "CRY driver activated but neither AES nor SHA peripheral assigned"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Caller-owned stream context.
 */
struct cry_operation {
  /**
   * @brief   Driver owning the stream, @p NULL while idle.
   */
  hal_crypto_driver_c       *driver;
  /**
   * @brief   Driver generation at begin.
   */
  uint32_t                  generation;
  /**
   * @brief   Class of the stream.
   */
  cry_class_t               cl;
  /**
   * @brief   Selected algorithm.
   */
  cry_algorithm_t           algorithm;
  /**
   * @brief   Cipher direction.
   */
  cry_direction_t           direction;
  /**
   * @brief   The stream holds the AES engine.
   */
  bool                      aes_held;
  /**
   * @brief   The stream holds the SHA engine.
   */
  bool                      sha_held;
  /**
   * @brief   The stream holds the transient key.
   */
  bool                      tkey_held;
  /**
   * @brief   Size of buffered partial AES block, or CTR keystream index.
   */
  size_t                    partial_size;
  /**
   * @brief   Buffered partial AES block or CTR keystream block.
   */
  uint8_t                   partial[UM32_AES_BLOCK_SIZE];
  /**
   * @brief   Active CBC chaining IV or CTR counter block.
   */
  uint8_t                   iv[UM32_AES_BLOCK_SIZE];
  /**
   * @brief   Active SHA-256 / SHA-384 streaming state.
   */
  um32_sha_state_t          sha;
};

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   LLD configuration fields.
 */
#define cry_lld_config_fields                                               \
  uint32_t                  dummy

#if (UM32_CRY_USE_AES1 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   AES related driver fields.
 */
#define cry_lld_aes_fields                                                  \
  bool                      aes_free;                                       \
  bool                      tkey_loaded;                                    \
  unsigned                  tkey_holds;                                     \
  uint32_t                  tkey_ksize;                                     \
  uint32_t                  tkey[8];
#else
#define cry_lld_aes_fields
#endif

#if (UM32_CRY_USE_SHA1 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   SHA related driver fields.
 */
#define cry_lld_sha_fields                                                  \
  bool                      sha_free;
#else
#define cry_lld_sha_fields
#endif

/**
 * @brief   LLD driver fields.
 */
#define cry_lld_driver_fields                                               \
  cry_lld_aes_fields                                                        \
  cry_lld_sha_fields                                                        \
  uint32_t                  generation

/**
 * @brief   Returns the driver owning an operation context.
 *
 * @param[in] op        initialized operation context
 * @return              The owning driver, or @p NULL if idle or invalidated.
 *
 * @notapi
 */
#define cry_lld_operation_driver(op)                                        \
  ((((op)->driver != NULL) &&                                               \
    ((op)->generation == (op)->driver->generation)) ? (op)->driver : NULL)

/**
 * @brief   Initializes an operation context as idle.
 *
 * @param[out] op       operation context
 *
 * @notapi
 */
#define cry_lld_operation_clear(op)                                         \
  ((void)memset((op), 0, sizeof (cry_operation_t)))

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if !defined(__DOXYGEN__)
extern hal_crypto_driver_c CRYD1;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void cry_lld_init(void);
  void cry_lld_object_init(hal_crypto_driver_c *cryp);
  msg_t cry_lld_start(hal_crypto_driver_c *cryp);
  void cry_lld_stop(hal_crypto_driver_c *cryp);
  const hal_crypto_config_t *cry_lld_setcfg(hal_crypto_driver_c *cryp,
                                            const hal_crypto_config_t *config);
  const hal_crypto_config_t *cry_lld_selcfg(hal_crypto_driver_c *cryp,
                                            unsigned cfgnum);
  msg_t cry_lld_get_capabilities(hal_crypto_driver_c *cryp,
                                 cry_algorithm_t algorithm,
                                 cry_capabilities_t *caps);
  msg_t cry_lld_key_load(hal_crypto_driver_c *cryp, crykey_t key,
                         const cry_key_params_t *params,
                         cry_key_format_t format, size_t size,
                         const uint8_t *data);
  msg_t cry_lld_hash_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                           cry_algorithm_t algorithm);
  msg_t cry_lld_cipher_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                             crykey_t key, cry_algorithm_t algorithm,
                             cry_direction_t direction,
                             const cry_cipher_params_t *params);
  msg_t cry_lld_mac_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                          crykey_t key, cry_algorithm_t algorithm,
                          bool verify, size_t tag_size);
  msg_t cry_lld_aead_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                           crykey_t key, cry_algorithm_t algorithm,
                           cry_direction_t direction,
                           const cry_aead_params_t *params);
  msg_t cry_lld_hash_update(cry_operation_t *op, size_t size,
                            const uint8_t *in);
  msg_t cry_lld_mac_update(cry_operation_t *op, size_t size,
                           const uint8_t *in);
  msg_t cry_lld_cipher_update(cry_operation_t *op, size_t size,
                              const uint8_t *in, size_t out_size,
                              uint8_t *out, size_t *out_length);
  msg_t cry_lld_aead_update(cry_operation_t *op, size_t size,
                            const uint8_t *in, size_t out_size,
                            uint8_t *out, size_t *out_length);
  msg_t cry_lld_aead_update_aad(cry_operation_t *op, size_t size,
                                const uint8_t *in);
  msg_t cry_lld_hash_final(cry_operation_t *op, size_t out_size,
                           uint8_t *out, size_t *out_length);
  msg_t cry_lld_cipher_final(cry_operation_t *op, size_t out_size,
                             uint8_t *out, size_t *out_length);
  msg_t cry_lld_mac_final(cry_operation_t *op, size_t out_size,
                          uint8_t *out, size_t *out_length);
  msg_t cry_lld_mac_verify(cry_operation_t *op, size_t tag_size,
                           const uint8_t *tag);
  msg_t cry_lld_aead_final(cry_operation_t *op, size_t out_size,
                           uint8_t *out, size_t *out_length,
                           size_t tag_size, uint8_t *tag);
  msg_t cry_lld_aead_verify(cry_operation_t *op, size_t out_size,
                            uint8_t *out, size_t *out_length,
                            size_t tag_size, const uint8_t *tag);
  void cry_lld_abort(cry_operation_t *op);
  msg_t cry_lld_execute(hal_crypto_driver_c *cryp, crykey_t key,
                        cry_algorithm_t algorithm, const cry_job_t *job);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_CRY == TRUE */

#endif /* HAL_CRYPTO_LLD_H */

/** @} */
