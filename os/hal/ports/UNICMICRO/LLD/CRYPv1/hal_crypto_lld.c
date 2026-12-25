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
 * @brief   UM324xF Classic HAL cryptographic subsystem low level driver source.
 *
 * @addtogroup CRYPTO
 * @{
 */

#include "hal.h"

#if (HAL_USE_CRY == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/** @brief CRYD1 driver identifier.*/
#if (UM32_CRY_ENABLED1 == TRUE) || defined(__DOXYGEN__)
CRYDriver CRYD1;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

#if (UM32_CRY_USE_AES1 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   Validates that the transient AES key is selected and loaded.
 *
 * @param[in] cryp      pointer to the @p CRYDriver object
 * @param[in] key_id    requested key identifier
 * @return              @p CRY_NOERROR or @p CRY_ERR_INV_KEY_ID.
 *
 * @notapi
 */
static cryerror_t um32_cry_check_aes_key(const CRYDriver *cryp,
                                         crykey_t key_id) {

  if ((key_id != (crykey_t)0U) || !cryp->aes_key_valid) {
    return CRY_ERR_INV_KEY_ID;
  }

  return CRY_NOERROR;
}
#endif

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level crypto driver initialization.
 *
 * @notapi
 */
void cry_lld_init(void) {

#if UM32_CRY_ENABLED1 == TRUE
  cryObjectInit(&CRYD1);
#if UM32_CRY_USE_AES1 == TRUE
  CRYD1.aes_key_valid = false;
  CRYD1.aes_ksize     = 0U;
  memset(CRYD1.aes_key, 0, sizeof (CRYD1.aes_key));
#endif
#endif
}

/**
 * @brief   Configures and activates the cryptographic peripherals.
 *
 * @param[in] cryp      pointer to the @p CRYDriver object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t cry_lld_start(CRYDriver *cryp) {

  if (cryp->state == CRY_STOP) {
#if UM32_CRY_USE_AES1 == TRUE
    rcmEnableAES();
    rcmResetAES();
    um32_aes_hw_init();
    cryp->aes_key_valid = false;
    cryp->aes_ksize     = 0U;
    memset(cryp->aes_key, 0, sizeof (cryp->aes_key));
#endif
#if UM32_CRY_USE_SHA1 == TRUE
    rcmEnableSHA();
    rcmResetSHA();
#endif
  }

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the cryptographic peripherals.
 *
 * @param[in] cryp      pointer to the @p CRYDriver object
 *
 * @notapi
 */
void cry_lld_stop(CRYDriver *cryp) {

  if (cryp->state == CRY_READY) {
#if UM32_CRY_USE_AES1 == TRUE
    cryp->aes_key_valid = false;
    cryp->aes_ksize     = 0U;
    memset(cryp->aes_key, 0, sizeof (cryp->aes_key));
    rcmResetAES();
    rcmDisableAES();
#endif
#if UM32_CRY_USE_SHA1 == TRUE
    rcmResetSHA();
    rcmDisableSHA();
#endif
  }
}

#if (CRY_LLD_SUPPORTS_AES == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   Loads the transient 128-bit or 256-bit AES key.
 *
 * @param[in] cryp      pointer to the @p CRYDriver object
 * @param[in] size      key size in bytes (16 or 32)
 * @param[in] keyp      pointer to the raw key bytes
 * @return              The operation status.
 *
 * @notapi
 */
cryerror_t cry_lld_aes_loadkey(CRYDriver *cryp,
                               size_t size,
                               const uint8_t *keyp) {

  if (!um32_aes_pack_key(size, keyp, cryp->aes_key, &cryp->aes_ksize)) {
    return CRY_ERR_INV_KEY_SIZE;
  }
  cryp->aes_key_valid = true;

  return CRY_NOERROR;
}

/**
 * @brief   Encrypts a single 16-byte block using AES.
 *
 * @param[in] cryp      pointer to the @p CRYDriver object
 * @param[in] key_id    key identifier (0 = transient key)
 * @param[in] in        16-byte plaintext buffer
 * @param[out] out      16-byte ciphertext buffer
 * @return              The operation status.
 *
 * @notapi
 */
cryerror_t cry_lld_encrypt_AES(CRYDriver *cryp,
                               crykey_t key_id,
                               const uint8_t *in,
                               uint8_t *out) {
  cryerror_t err = um32_cry_check_aes_key(cryp, key_id);

  if (err != CRY_NOERROR) {
    return err;
  }
  if (!um32_aes_run_block(cryp->aes_key, cryp->aes_ksize, UM32_AES_ALG_ECB,
                          true, NULL, in, out)) {
    return CRY_ERR_OP_FAILURE;
  }

  return CRY_NOERROR;
}

/**
 * @brief   Decrypts a single 16-byte block using AES.
 *
 * @param[in] cryp      pointer to the @p CRYDriver object
 * @param[in] key_id    key identifier (0 = transient key)
 * @param[in] in        16-byte ciphertext buffer
 * @param[out] out      16-byte plaintext buffer
 * @return              The operation status.
 *
 * @notapi
 */
cryerror_t cry_lld_decrypt_AES(CRYDriver *cryp,
                               crykey_t key_id,
                               const uint8_t *in,
                               uint8_t *out) {
  cryerror_t err = um32_cry_check_aes_key(cryp, key_id);

  if (err != CRY_NOERROR) {
    return err;
  }
  if (!um32_aes_run_block(cryp->aes_key, cryp->aes_ksize, UM32_AES_ALG_ECB,
                          false, NULL, in, out)) {
    return CRY_ERR_OP_FAILURE;
  }

  return CRY_NOERROR;
}
#endif /* CRY_LLD_SUPPORTS_AES == TRUE */

#if (CRY_LLD_SUPPORTS_AES_ECB == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   Encrypts whole blocks using AES-ECB.
 *
 * @param[in] cryp      pointer to the @p CRYDriver object
 * @param[in] key_id    key identifier (0 = transient key)
 * @param[in] size      buffer size in bytes (multiple of 16)
 * @param[in] in        plaintext buffer
 * @param[out] out      ciphertext buffer
 * @return              The operation status.
 *
 * @notapi
 */
cryerror_t cry_lld_encrypt_AES_ECB(CRYDriver *cryp,
                                   crykey_t key_id,
                                   size_t size,
                                   const uint8_t *in,
                                   uint8_t *out) {
  cryerror_t err = um32_cry_check_aes_key(cryp, key_id);

  if (err != CRY_NOERROR) {
    return err;
  }
  if (!um32_aes_ecb_blocks(cryp->aes_key, cryp->aes_ksize, true,
                           size, in, out)) {
    return CRY_ERR_OP_FAILURE;
  }

  return CRY_NOERROR;
}

/**
 * @brief   Decrypts whole blocks using AES-ECB.
 *
 * @param[in] cryp      pointer to the @p CRYDriver object
 * @param[in] key_id    key identifier (0 = transient key)
 * @param[in] size      buffer size in bytes (multiple of 16)
 * @param[in] in        ciphertext buffer
 * @param[out] out      plaintext buffer
 * @return              The operation status.
 *
 * @notapi
 */
cryerror_t cry_lld_decrypt_AES_ECB(CRYDriver *cryp,
                                   crykey_t key_id,
                                   size_t size,
                                   const uint8_t *in,
                                   uint8_t *out) {
  cryerror_t err = um32_cry_check_aes_key(cryp, key_id);

  if (err != CRY_NOERROR) {
    return err;
  }
  if (!um32_aes_ecb_blocks(cryp->aes_key, cryp->aes_ksize, false,
                           size, in, out)) {
    return CRY_ERR_OP_FAILURE;
  }

  return CRY_NOERROR;
}
#endif /* CRY_LLD_SUPPORTS_AES_ECB == TRUE */

#if (CRY_LLD_SUPPORTS_AES_CBC == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   Encrypts whole blocks using AES-CBC.
 *
 * @param[in] cryp      pointer to the @p CRYDriver object
 * @param[in] key_id    key identifier (0 = transient key)
 * @param[in] size      buffer size in bytes (multiple of 16)
 * @param[in] in        plaintext buffer
 * @param[out] out      ciphertext buffer
 * @param[in] iv        16-byte initialization vector
 * @return              The operation status.
 *
 * @notapi
 */
cryerror_t cry_lld_encrypt_AES_CBC(CRYDriver *cryp,
                                   crykey_t key_id,
                                   size_t size,
                                   const uint8_t *in,
                                   uint8_t *out,
                                   const uint8_t *iv) {
  uint8_t cur_iv[UM32_AES_BLOCK_SIZE];
  cryerror_t err = um32_cry_check_aes_key(cryp, key_id);
  bool ok;

  if (err != CRY_NOERROR) {
    return err;
  }
  memcpy(cur_iv, iv, UM32_AES_BLOCK_SIZE);
  ok = um32_aes_cbc_blocks(cryp->aes_key, cryp->aes_ksize, true,
                           cur_iv, size, in, out);
  memset(cur_iv, 0, sizeof (cur_iv));

  return ok ? CRY_NOERROR : CRY_ERR_OP_FAILURE;
}

/**
 * @brief   Decrypts whole blocks using AES-CBC.
 *
 * @param[in] cryp      pointer to the @p CRYDriver object
 * @param[in] key_id    key identifier (0 = transient key)
 * @param[in] size      buffer size in bytes (multiple of 16)
 * @param[in] in        ciphertext buffer
 * @param[out] out      plaintext buffer
 * @param[in] iv        16-byte initialization vector
 * @return              The operation status.
 *
 * @notapi
 */
cryerror_t cry_lld_decrypt_AES_CBC(CRYDriver *cryp,
                                   crykey_t key_id,
                                   size_t size,
                                   const uint8_t *in,
                                   uint8_t *out,
                                   const uint8_t *iv) {
  uint8_t cur_iv[UM32_AES_BLOCK_SIZE];
  cryerror_t err = um32_cry_check_aes_key(cryp, key_id);
  bool ok;

  if (err != CRY_NOERROR) {
    return err;
  }
  memcpy(cur_iv, iv, UM32_AES_BLOCK_SIZE);
  ok = um32_aes_cbc_blocks(cryp->aes_key, cryp->aes_ksize, false,
                           cur_iv, size, in, out);
  memset(cur_iv, 0, sizeof (cur_iv));

  return ok ? CRY_NOERROR : CRY_ERR_OP_FAILURE;
}
#endif /* CRY_LLD_SUPPORTS_AES_CBC == TRUE */

#if (CRY_LLD_SUPPORTS_AES_CTR == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   Encrypts a byte stream using AES-CTR.
 *
 * @param[in] cryp      pointer to the @p CRYDriver object
 * @param[in] key_id    key identifier (0 = transient key)
 * @param[in] size      buffer size in bytes
 * @param[in] in        plaintext buffer
 * @param[out] out      ciphertext buffer
 * @param[in] iv        16-byte initial counter block
 * @return              The operation status.
 *
 * @notapi
 */
cryerror_t cry_lld_encrypt_AES_CTR(CRYDriver *cryp,
                                   crykey_t key_id,
                                   size_t size,
                                   const uint8_t *in,
                                   uint8_t *out,
                                   const uint8_t *iv) {
  uint8_t ctr[UM32_AES_BLOCK_SIZE];
  uint8_t ks[UM32_AES_BLOCK_SIZE];
  size_t ks_pos = UM32_AES_BLOCK_SIZE;
  cryerror_t err = um32_cry_check_aes_key(cryp, key_id);
  bool ok;

  if (err != CRY_NOERROR) {
    return err;
  }
  memcpy(ctr, iv, UM32_AES_BLOCK_SIZE);
  ok = um32_aes_ctr_stream(cryp->aes_key, cryp->aes_ksize, ctr, ks,
                           &ks_pos, size, in, out);
  memset(ctr, 0, sizeof (ctr));
  memset(ks, 0, sizeof (ks));

  return ok ? CRY_NOERROR : CRY_ERR_OP_FAILURE;
}

/**
 * @brief   Decrypts a byte stream using AES-CTR.
 *
 * @param[in] cryp      pointer to the @p CRYDriver object
 * @param[in] key_id    key identifier (0 = transient key)
 * @param[in] size      buffer size in bytes
 * @param[in] in        ciphertext buffer
 * @param[out] out      plaintext buffer
 * @param[in] iv        16-byte initial counter block
 * @return              The operation status.
 *
 * @notapi
 */
cryerror_t cry_lld_decrypt_AES_CTR(CRYDriver *cryp,
                                   crykey_t key_id,
                                   size_t size,
                                   const uint8_t *in,
                                   uint8_t *out,
                                   const uint8_t *iv) {

  return cry_lld_encrypt_AES_CTR(cryp, key_id, size, in, out, iv);
}
#endif /* CRY_LLD_SUPPORTS_AES_CTR == TRUE */

#if (CRY_LLD_SUPPORTS_SHA256 == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   Initializes a SHA-256 hash context.
 *
 * @param[in] cryp          pointer to the @p CRYDriver object
 * @param[out] sha256ctxp   pointer to the @p SHA256Context object
 * @return                  The operation status.
 *
 * @notapi
 */
cryerror_t cry_lld_SHA256_init(CRYDriver *cryp, SHA256Context *sha256ctxp) {

  (void)cryp;
  um32_sha_init_state(&sha256ctxp->sha, false);

  return CRY_NOERROR;
}

/**
 * @brief   Updates a SHA-256 hash context with message bytes.
 *
 * @param[in] cryp          pointer to the @p CRYDriver object
 * @param[in,out] sha256ctxp pointer to the @p SHA256Context object
 * @param[in] size          input size in bytes
 * @param[in] in            input buffer
 * @return                  The operation status.
 *
 * @notapi
 */
cryerror_t cry_lld_SHA256_update(CRYDriver *cryp, SHA256Context *sha256ctxp,
                                 size_t size, const uint8_t *in) {

  (void)cryp;
  if (!um32_sha_update_state(&sha256ctxp->sha, size, in)) {
    return CRY_ERR_OP_FAILURE;
  }

  return CRY_NOERROR;
}

/**
 * @brief   Finalizes a SHA-256 hash computation and stores the 32-byte digest.
 *
 * @param[in] cryp          pointer to the @p CRYDriver object
 * @param[in,out] sha256ctxp pointer to the @p SHA256Context object
 * @param[out] out          32-byte output digest buffer
 * @return                  The operation status.
 *
 * @notapi
 */
cryerror_t cry_lld_SHA256_final(CRYDriver *cryp, SHA256Context *sha256ctxp,
                                uint8_t *out) {
  bool ok;

  (void)cryp;
  ok = um32_sha_final_state(&sha256ctxp->sha, out);
  memset(sha256ctxp, 0, sizeof (*sha256ctxp));

  return ok ? CRY_NOERROR : CRY_ERR_OP_FAILURE;
}
#endif /* CRY_LLD_SUPPORTS_SHA256 == TRUE */

#endif /* HAL_USE_CRY == TRUE */

/** @} */
