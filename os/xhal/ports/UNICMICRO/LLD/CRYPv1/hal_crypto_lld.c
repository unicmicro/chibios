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
 * @file    CRYPv1/hal_crypto_lld.c
 * @brief   UM324xF XHAL AES/SHA low level driver source.
 *
 * @addtogroup HAL_CRYPTO
 * @{
 */

#include <string.h>

#include "hal.h"

#if (HAL_USE_CRY == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   CRYD1 driver identifier.
 */
hal_crypto_driver_c CRYD1;

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Default configuration.
 */
static const hal_crypto_config_t cry_default_config = {0U};

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Initializes an operation context for a begin function.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @param[out] op       operation context, previous content ignored
 * @param[in] cl        class of the stream
 *
 * @notapi
 */
static void cry_op_init(hal_crypto_driver_c *cryp,
                        cry_operation_t *op,
                        cry_class_t cl) {

  memset(op, 0, sizeof (*op));
  op->driver     = cryp;
  op->generation = cryp->generation;
  op->cl         = cl;
}

/**
 * @brief   Checks whether any hardware resource unit is currently in use.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @return              @p true if a unit is in use.
 *
 * @notapi
 */
static bool cry_units_busy(const hal_crypto_driver_c *cryp) {
  bool busy = false;

#if UM32_CRY_USE_AES1 == TRUE
  busy = busy || !cryp->aes_free || (cryp->tkey_holds != 0U);
#endif
#if UM32_CRY_USE_SHA1 == TRUE
  busy = busy || !cryp->sha_free;
#endif
  (void)cryp;

  return busy;
}

#if (UM32_CRY_USE_AES1 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   Processes one or more full 16-byte blocks in ECB or CBC mode.
 *
 * @param[in,out] op    active cipher stream context
 * @param[in] size      byte count, multiple of 16
 * @param[in] in        input buffer
 * @param[out] out      output buffer
 * @return              @p true on completion, @p false on hardware timeout.
 *
 * @notapi
 */
static bool cry_aes_transfer_blocks(cry_operation_t *op,
                                    size_t size,
                                    const uint8_t *in,
                                    uint8_t *out) {
  const hal_crypto_driver_c *cryp = op->driver;
  bool enc = (op->direction == CRY_ENCRYPT);

  if (op->algorithm == CRY_ALG_AES_ECB) {
    return um32_aes_ecb_blocks(cryp->tkey, cryp->tkey_ksize, enc,
                               size, in, out);
  }

  return um32_aes_cbc_blocks(cryp->tkey, cryp->tkey_ksize, enc,
                             op->iv, size, in, out);
}
#endif

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level Crypto driver initialization.
 *
 * @notapi
 */
void cry_lld_init(void) {

  cryObjectInit(&CRYD1);
}

/**
 * @brief   Initializes the LLD driver fields.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 *
 * @notapi
 */
void cry_lld_object_init(hal_crypto_driver_c *cryp) {

  cryp->generation = 0U;
#if UM32_CRY_USE_AES1 == TRUE
  cryp->aes_free    = true;
  cryp->tkey_loaded = false;
  cryp->tkey_holds  = 0U;
  cryp->tkey_ksize  = 0U;
  memset(cryp->tkey, 0, sizeof (cryp->tkey));
#endif
#if UM32_CRY_USE_SHA1 == TRUE
  cryp->sha_free    = true;
#endif
}

/**
 * @brief   Configures and activates the crypto peripherals.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t cry_lld_start(hal_crypto_driver_c *cryp) {

  (void)cryp;

#if UM32_CRY_USE_AES1 == TRUE
  rcmEnableAES();
  rcmResetAES();
  um32_aes_hw_init();
#endif

#if UM32_CRY_USE_SHA1 == TRUE
  rcmEnableSHA();
  rcmResetSHA();
#endif

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the crypto peripherals.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 *
 * @notapi
 */
void cry_lld_stop(hal_crypto_driver_c *cryp) {

#if UM32_CRY_USE_AES1 == TRUE
  rcmResetAES();
  rcmDisableAES();
  cryp->aes_free    = true;
  cryp->tkey_loaded = false;
  cryp->tkey_holds  = 0U;
  cryp->tkey_ksize  = 0U;
  memset(cryp->tkey, 0, sizeof (cryp->tkey));
#endif

#if UM32_CRY_USE_SHA1 == TRUE
  rcmResetSHA();
  rcmDisableSHA();
  cryp->sha_free = true;
#endif

  cryp->generation++;
}

/**
 * @brief   Selects a configuration.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @param[in] config    requested configuration
 * @return              The selected configuration, or @p NULL.
 *
 * @notapi
 */
const hal_crypto_config_t *cry_lld_setcfg(hal_crypto_driver_c *cryp,
                                          const hal_crypto_config_t *config) {

  if (cry_units_busy(cryp)) {
    return NULL;
  }

  return config;
}

/**
 * @brief   Selects a configuration by index.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @param[in] cfgnum    configuration index
 * @return              The selected configuration, or @p NULL.
 *
 * @notapi
 */
const hal_crypto_config_t *cry_lld_selcfg(hal_crypto_driver_c *cryp,
                                          unsigned cfgnum) {

  if (cry_units_busy(cryp) || (cfgnum != 0U)) {
    return NULL;
  }

  return &cry_default_config;
}

/**
 * @brief   Queries algorithm capabilities.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @param[in] algorithm explicit algorithm selector
 * @param[out] caps     algorithm capabilities, cleared by the HLD
 * @return              The operation status.
 *
 * @notapi
 */
msg_t cry_lld_get_capabilities(hal_crypto_driver_c *cryp,
                               cry_algorithm_t algorithm,
                               cry_capabilities_t *caps) {

  (void)cryp;

  switch (algorithm) {
#if UM32_CRY_USE_AES1 == TRUE
  case CRY_ALG_AES_ECB:
  case CRY_ALG_AES_CBC:
  case CRY_ALG_AES_CTR:
    caps->flags        = CRY_CAP_STREAM;
    caps->min_key_bits = 128U;
    caps->max_key_bits = 256U;
    return HAL_RET_SUCCESS;
#endif
#if UM32_CRY_USE_SHA1 == TRUE
  case CRY_ALG_SHA256:
  case CRY_ALG_SHA384:
    caps->flags = CRY_CAP_STREAM;
    return HAL_RET_SUCCESS;
#endif
  default:
    return CRY_ERR_UNSUPPORTED;
  }
}

/**
 * @brief   Loads the transient AES-128 or AES-256 key.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @param[in] key       key identifier
 * @param[in] params    mathematical key parameters
 * @param[in] format    key material encoding
 * @param[in] size      encoded key length in bytes
 * @param[in] data      encoded key material
 * @return              The operation status.
 *
 * @notapi
 */
#if UM32_CRY_USE_AES1 == TRUE
msg_t cry_lld_key_load(hal_crypto_driver_c *cryp, crykey_t key,
                       const cry_key_params_t *params,
                       cry_key_format_t format, size_t size,
                       const uint8_t *data) {
  uint32_t k[8];
  uint32_t ksize = 0U;
  msg_t msg = HAL_RET_SUCCESS;

  if ((key != CRY_KEY_TRANSIENT) || (params->type != CRY_KEY_AES) ||
      (format != CRY_KEY_FORMAT_RAW)) {
    return CRY_ERR_UNSUPPORTED;
  }
  if (size != (params->bits / 8U)) {
    return CRY_ERR_ARGUMENT;
  }
  if (!um32_aes_pack_key(size, data, k, &ksize)) {
    return CRY_ERR_UNSUPPORTED;
  }

  chSysLock();
  if (cryp->tkey_holds != 0U) {
    msg = CRY_ERR_BUSY;
  }
  else {
    memcpy(cryp->tkey, k, sizeof (cryp->tkey));
    cryp->tkey_ksize  = ksize;
    cryp->tkey_loaded = true;
  }
  chSysUnlock();

  memset(k, 0, sizeof (k));

  return msg;
}
#else
msg_t cry_lld_key_load(hal_crypto_driver_c *cryp, crykey_t key,
                       const cry_key_params_t *params,
                       cry_key_format_t format, size_t size,
                       const uint8_t *data) {

  (void)cryp;
  (void)key;
  (void)params;
  (void)format;
  (void)size;
  (void)data;

  return CRY_ERR_UNSUPPORTED;
}
#endif

/**
 * @brief   Begins a SHA-256 or SHA-384 hash stream.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @param[out] op       operation context, initialized by this call
 * @param[in] algorithm hash algorithm
 * @return              The operation status.
 *
 * @notapi
 */
#if UM32_CRY_USE_SHA1 == TRUE
msg_t cry_lld_hash_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                         cry_algorithm_t algorithm) {
  msg_t msg = HAL_RET_SUCCESS;

  cry_op_init(cryp, op, CRY_CLASS_HASH);

  if ((algorithm != CRY_ALG_SHA256) && (algorithm != CRY_ALG_SHA384)) {
    return CRY_ERR_UNSUPPORTED;
  }

  chSysLock();
  if (!cryp->sha_free) {
    msg = CRY_ERR_BUSY;
  }
  else {
    cryp->sha_free = false;
    op->sha_held   = true;
  }
  chSysUnlock();

  if (msg == HAL_RET_SUCCESS) {
    op->algorithm = algorithm;
    um32_sha_init_state(&op->sha, algorithm == CRY_ALG_SHA384);
  }

  return msg;
}
#else
msg_t cry_lld_hash_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                         cry_algorithm_t algorithm) {

  (void)algorithm;
  cry_op_init(cryp, op, CRY_CLASS_HASH);

  return CRY_ERR_UNSUPPORTED;
}
#endif

/**
 * @brief   Begins an AES-ECB, AES-CBC or AES-CTR cipher stream.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @param[out] op       operation context, initialized by this call
 * @param[in] key       key identifier
 * @param[in] algorithm cipher algorithm
 * @param[in] direction encryption or decryption
 * @param[in] params    cipher parameters
 * @return              The operation status.
 *
 * @notapi
 */
#if UM32_CRY_USE_AES1 == TRUE
msg_t cry_lld_cipher_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                           crykey_t key, cry_algorithm_t algorithm,
                           cry_direction_t direction,
                           const cry_cipher_params_t *params) {
  msg_t msg = HAL_RET_SUCCESS;

  cry_op_init(cryp, op, CRY_CLASS_CIPHER);

  if ((algorithm != CRY_ALG_AES_ECB) &&
      (algorithm != CRY_ALG_AES_CBC) &&
      (algorithm != CRY_ALG_AES_CTR)) {
    return CRY_ERR_UNSUPPORTED;
  }

  chSysLock();
  if ((key != CRY_KEY_TRANSIENT) || !cryp->tkey_loaded) {
    msg = CRY_ERR_KEY;
  }
  else if (!cryp->aes_free) {
    msg = CRY_ERR_BUSY;
  }
  else {
    cryp->aes_free = false;
    cryp->tkey_holds++;
    op->aes_held   = true;
    op->tkey_held  = true;
  }
  chSysUnlock();

  if (msg != HAL_RET_SUCCESS) {
    return msg;
  }

  op->algorithm = algorithm;
  op->direction = direction;
  if (algorithm != CRY_ALG_AES_ECB) {
    memcpy(op->iv, params->iv, UM32_AES_BLOCK_SIZE);
  }
  if (algorithm == CRY_ALG_AES_CTR) {
    op->partial_size = UM32_AES_BLOCK_SIZE;
  }

  return HAL_RET_SUCCESS;
}
#else
msg_t cry_lld_cipher_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                           crykey_t key, cry_algorithm_t algorithm,
                           cry_direction_t direction,
                           const cry_cipher_params_t *params) {

  (void)key;
  (void)algorithm;
  (void)direction;
  (void)params;
  cry_op_init(cryp, op, CRY_CLASS_CIPHER);

  return CRY_ERR_UNSUPPORTED;
}
#endif

/**
 * @brief   Begins a MAC stream, not supported.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @param[out] op       operation context, initialized by this call
 * @param[in] key       key identifier
 * @param[in] algorithm MAC algorithm
 * @param[in] verify    @p true for verification, @p false for generation
 * @param[in] tag_size  tag size in bytes
 * @return              @p CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_mac_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                        crykey_t key, cry_algorithm_t algorithm,
                        bool verify, size_t tag_size) {

  (void)key;
  (void)algorithm;
  (void)verify;
  (void)tag_size;
  cry_op_init(cryp, op, CRY_CLASS_MAC);

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Begins an AEAD stream, not supported.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @param[out] op       operation context, initialized by this call
 * @param[in] key       key identifier
 * @param[in] algorithm AEAD algorithm
 * @param[in] direction encryption or decryption
 * @param[in] params    AEAD parameters
 * @return              @p CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_aead_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                         crykey_t key, cry_algorithm_t algorithm,
                         cry_direction_t direction,
                         const cry_aead_params_t *params) {

  (void)key;
  (void)algorithm;
  (void)direction;
  (void)params;
  cry_op_init(cryp, op, CRY_CLASS_AEAD);

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Adds bytes to an active SHA-256 or SHA-384 stream.
 *
 * @param[in,out] op    active hash context
 * @param[in] size      input length in bytes
 * @param[in] in        input buffer
 * @return              The operation status.
 *
 * @notapi
 */
#if UM32_CRY_USE_SHA1 == TRUE
msg_t cry_lld_hash_update(cry_operation_t *op, size_t size,
                          const uint8_t *in) {

  chDbgAssert(op->cl == CRY_CLASS_HASH, "wrong operation class");

  if (!um32_sha_update_state(&op->sha, size, in)) {
    return CRY_ERR_FAILURE;
  }

  return HAL_RET_SUCCESS;
}
#else
msg_t cry_lld_hash_update(cry_operation_t *op, size_t size,
                          const uint8_t *in) {

  (void)op;
  (void)size;
  (void)in;

  return CRY_ERR_UNSUPPORTED;
}
#endif

/**
 * @brief   Adds bytes to a MAC stream, not supported.
 *
 * @param[in,out] op    active MAC context
 * @param[in] size      input length in bytes
 * @param[in] in        input buffer
 * @return              @p CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_mac_update(cry_operation_t *op, size_t size,
                         const uint8_t *in) {

  chDbgAssert(op->cl == CRY_CLASS_MAC, "wrong operation class");
  (void)size;
  (void)in;

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Processes a cipher payload fragment.
 *
 * @param[in,out] op    active cipher context
 * @param[in] size      input length in bytes
 * @param[in] in        input buffer
 * @param[in] out_size  output buffer capacity in bytes
 * @param[out] out      output buffer
 * @param[out] out_length actual output length, preset to zero by the HLD
 * @return              The operation status.
 *
 * @notapi
 */
#if UM32_CRY_USE_AES1 == TRUE
msg_t cry_lld_cipher_update(cry_operation_t *op, size_t size,
                            const uint8_t *in, size_t out_size,
                            uint8_t *out, size_t *out_length) {
  size_t take;
  size_t full;

  chDbgAssert(op->cl == CRY_CLASS_CIPHER, "wrong operation class");

  if (op->algorithm == CRY_ALG_AES_CTR) {
    if (out_size < size) {
      return CRY_ERR_BUFFER;
    }
    if (size == 0U) {
      return HAL_RET_SUCCESS;
    }
    if (!um32_aes_ctr_stream(op->driver->tkey, op->driver->tkey_ksize,
                             op->iv, op->partial, &op->partial_size,
                             size, in, out)) {
      return CRY_ERR_FAILURE;
    }
    *out_length = size;
    return HAL_RET_SUCCESS;
  }

  if (out_size < ((op->partial_size + size) & ~(size_t)15U)) {
    return CRY_ERR_BUFFER;
  }
  if (size == 0U) {
    return HAL_RET_SUCCESS;
  }

  if (op->partial_size > 0U) {
    take = UM32_AES_BLOCK_SIZE - op->partial_size;
    if (take > size) {
      take = size;
    }
    memcpy(&op->partial[op->partial_size], in, take);
    op->partial_size += take;
    in   += take;
    size -= take;
    if (op->partial_size < UM32_AES_BLOCK_SIZE) {
      return HAL_RET_SUCCESS;
    }
    if (!cry_aes_transfer_blocks(op, UM32_AES_BLOCK_SIZE, op->partial, out)) {
      return CRY_ERR_FAILURE;
    }
    memset(op->partial, 0, sizeof (op->partial));
    op->partial_size = 0U;
    out         += UM32_AES_BLOCK_SIZE;
    *out_length += UM32_AES_BLOCK_SIZE;
  }

  full = size & ~(size_t)15U;
  if (full > 0U) {
    if (!cry_aes_transfer_blocks(op, full, in, out)) {
      return CRY_ERR_FAILURE;
    }
    in          += full;
    size        -= full;
    *out_length += full;
  }

  if (size > 0U) {
    memcpy(op->partial, in, size);
    op->partial_size = size;
  }

  return HAL_RET_SUCCESS;
}
#else
msg_t cry_lld_cipher_update(cry_operation_t *op, size_t size,
                            const uint8_t *in, size_t out_size,
                            uint8_t *out, size_t *out_length) {

  (void)op;
  (void)size;
  (void)in;
  (void)out_size;
  (void)out;
  (void)out_length;

  return CRY_ERR_UNSUPPORTED;
}
#endif

/**
 * @brief   Processes an AEAD payload fragment, not supported.
 *
 * @param[in,out] op    active AEAD context
 * @param[in] size      input length in bytes
 * @param[in] in        input buffer
 * @param[in] out_size  output buffer capacity in bytes
 * @param[out] out      output buffer
 * @param[out] out_length actual output length
 * @return              @p CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_aead_update(cry_operation_t *op, size_t size,
                          const uint8_t *in, size_t out_size,
                          uint8_t *out, size_t *out_length) {

  chDbgAssert(op->cl == CRY_CLASS_AEAD, "wrong operation class");
  (void)size;
  (void)in;
  (void)out_size;
  (void)out;
  (void)out_length;

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Adds AEAD associated data, not supported.
 *
 * @param[in,out] op    active AEAD context
 * @param[in] size      associated-data length in bytes
 * @param[in] in        associated data
 * @return              @p CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_aead_update_aad(cry_operation_t *op, size_t size,
                              const uint8_t *in) {

  chDbgAssert(op->cl == CRY_CLASS_AEAD, "wrong operation class");
  (void)size;
  (void)in;

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Finalizes a SHA-256 or SHA-384 stream.
 *
 * @param[in,out] op    active hash context
 * @param[in] out_size  output buffer capacity
 * @param[out] out      digest output buffer
 * @param[out] out_length digest size, preset to zero by the HLD
 * @return              The operation status.
 *
 * @notapi
 */
#if UM32_CRY_USE_SHA1 == TRUE
msg_t cry_lld_hash_final(cry_operation_t *op, size_t out_size,
                         uint8_t *out, size_t *out_length) {
  size_t dsize;

  chDbgAssert(op->cl == CRY_CLASS_HASH, "wrong operation class");

  dsize = (op->algorithm == CRY_ALG_SHA384) ?
          UM32_SHA384_DIGEST_SIZE : UM32_SHA256_DIGEST_SIZE;
  if (out_size < dsize) {
    return CRY_ERR_BUFFER;
  }
  if (!um32_sha_final_state(&op->sha, out)) {
    return CRY_ERR_FAILURE;
  }
  *out_length = dsize;

  return HAL_RET_SUCCESS;
}
#else
msg_t cry_lld_hash_final(cry_operation_t *op, size_t out_size,
                         uint8_t *out, size_t *out_length) {

  (void)op;
  (void)out_size;
  (void)out;
  (void)out_length;

  return CRY_ERR_UNSUPPORTED;
}
#endif

/**
 * @brief   Finalizes a cipher stream.
 *
 * @param[in,out] op    active cipher context
 * @param[in] out_size  output buffer capacity in bytes
 * @param[out] out      output buffer
 * @param[out] out_length actual output length, preset to zero by the HLD
 * @return              The operation status.
 *
 * @notapi
 */
msg_t cry_lld_cipher_final(cry_operation_t *op, size_t out_size,
                           uint8_t *out, size_t *out_length) {

  chDbgAssert(op->cl == CRY_CLASS_CIPHER, "wrong operation class");
  chDbgAssert((op->algorithm == CRY_ALG_AES_CTR) || (op->partial_size == 0U),
              "partial block");
  (void)out_size;
  (void)out;
  (void)out_length;

  if ((op->algorithm != CRY_ALG_AES_CTR) && (op->partial_size != 0U)) {
    return CRY_ERR_ARGUMENT;
  }

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Finalizes a MAC generation stream, not supported.
 *
 * @param[in,out] op    active MAC generation context
 * @param[in] out_size  output buffer capacity in bytes
 * @param[out] out      tag output
 * @param[out] out_length tag size
 * @return              @p CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_mac_final(cry_operation_t *op, size_t out_size,
                        uint8_t *out, size_t *out_length) {

  chDbgAssert(op->cl == CRY_CLASS_MAC, "wrong operation class");
  (void)out_size;
  (void)out;
  (void)out_length;

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Verifies a MAC stream, not supported.
 *
 * @param[in,out] op    active MAC verification context
 * @param[in] tag_size  received tag size in bytes
 * @param[in] tag       received tag
 * @return              @p CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_mac_verify(cry_operation_t *op, size_t tag_size,
                         const uint8_t *tag) {

  chDbgAssert(op->cl == CRY_CLASS_MAC, "wrong operation class");
  (void)tag_size;
  (void)tag;

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Finalizes AEAD encryption, not supported.
 *
 * @param[in,out] op    active AEAD encryption context
 * @param[in] out_size  output buffer capacity in bytes
 * @param[out] out      output buffer
 * @param[out] out_length actual output length
 * @param[in] tag_size  tag size in bytes
 * @param[out] tag      generated tag
 * @return              @p CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_aead_final(cry_operation_t *op, size_t out_size,
                         uint8_t *out, size_t *out_length,
                         size_t tag_size, uint8_t *tag) {

  chDbgAssert(op->cl == CRY_CLASS_AEAD, "wrong operation class");
  (void)out_size;
  (void)out;
  (void)out_length;
  (void)tag_size;
  (void)tag;

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Verifies an AEAD tag, not supported.
 *
 * @param[in,out] op    active AEAD decryption context
 * @param[in] out_size  output buffer capacity in bytes
 * @param[out] out      output buffer
 * @param[out] out_length actual output length
 * @param[in] tag_size  received tag size in bytes
 * @param[in] tag       received tag
 * @return              @p CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_aead_verify(cry_operation_t *op, size_t out_size,
                          uint8_t *out, size_t *out_length,
                          size_t tag_size, const uint8_t *tag) {

  chDbgAssert(op->cl == CRY_CLASS_AEAD, "wrong operation class");
  (void)out_size;
  (void)out;
  (void)out_length;
  (void)tag_size;
  (void)tag;

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Cleans up a stream and returns the context to idle.
 *
 * @param[in,out] op    operation context
 *
 * @notapi
 */
void cry_lld_abort(cry_operation_t *op) {
  hal_crypto_driver_c *cryp = cry_lld_operation_driver(op);

  if (cryp != NULL) {
    chSysLock();
#if UM32_CRY_USE_AES1 == TRUE
    if (op->aes_held) {
      AES->MSGCFG    = 0U;
      cryp->aes_free = true;
    }
    if (op->tkey_held) {
      cryp->tkey_holds--;
    }
#endif
#if UM32_CRY_USE_SHA1 == TRUE
    if (op->sha_held) {
      cryp->sha_free = true;
    }
#endif
    chSysUnlock();
  }

  memset(op, 0, sizeof (*op));
}

/**
 * @brief   Executes a single-call operation, not supported.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @param[in] key       key identifier
 * @param[in] algorithm explicit algorithm selector
 * @param[in] job       operation parameters and buffers
 * @return              @p CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_execute(hal_crypto_driver_c *cryp, crykey_t key,
                      cry_algorithm_t algorithm, const cry_job_t *job) {

  (void)cryp;
  (void)key;
  (void)algorithm;
  (void)job;

  return CRY_ERR_UNSUPPORTED;
}

#endif /* HAL_USE_CRY == TRUE */

/** @} */
