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
 * @file    common/LLD/um32_cryp.h
 * @brief   UM324xF AES and SHA hardware helpers shared by HAL and XHAL.
 *
 * @addtogroup CRYPTO
 * @{
 */

#ifndef UM32_CRYP_H
#define UM32_CRYP_H

#include <string.h>

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   AES block size in bytes.
 */
#define UM32_AES_BLOCK_SIZE                 16U

/**
 * @brief   Bounded poll budget waiting for @p AES_DONE or @p SHA_DONE.
 */
#define UM32_CRYP_POLL_LIMIT                2000000UL

/**
 * @name    AES_MSGCFG algorithm modes and key sizes
 * @{
 */
#define UM32_AES_ALG_ECB                    (0x0UL << AES_MSGCFG_ALG_MODE_Pos)
#define UM32_AES_ALG_CBC                    (0x1UL << AES_MSGCFG_ALG_MODE_Pos)

#define UM32_AES_KEYSIZE_128                (0x0UL << AES_MSGCFG_KEY_SIZE_Pos)
#define UM32_AES_KEYSIZE_256                (0x2UL << AES_MSGCFG_KEY_SIZE_Pos)
/** @} */

/**
 * @name    SHA_MODE encodings and limits
 * @{
 */
#define UM32_SHA_MODE_256                   (0x1UL << SHA_MODE_MODE_Pos)
#define UM32_SHA_MODE_384                   (0x2UL << SHA_MODE_MODE_Pos)

#define UM32_SHA256_BLOCK_SIZE              64U
#define UM32_SHA384_BLOCK_SIZE              128U
#define UM32_SHA256_DIGEST_SIZE             32U
#define UM32_SHA384_DIGEST_SIZE             48U

#define UM32_SHA_MAX_CHUNK_BYTES            32640U
#define UM32_SHA_MAX_TOTAL_BYTES            0x03FFFFFFUL
/** @} */

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Shared multi-segment hardware SHA streaming state.
 */
typedef struct {
  uint32_t                  mode;
  uint32_t                  block_size;
  uint32_t                  total_bytes;
  uint32_t                  buf_len;
  bool                      started;
  uint8_t                   buf[UM32_SHA384_BLOCK_SIZE];
} um32_sha_state_t;

/*===========================================================================*/
/* Inline helper functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Reads an unaligned little-endian 32-bit word from a byte buffer.
 *
 * @param[in] p         source byte pointer
 * @return              32-bit little-endian word.
 *
 * @notapi
 */
static inline uint32_t um32_cryp_rd32_le(const uint8_t *p) {

  return (uint32_t)p[0] |
         ((uint32_t)p[1] << 8U) |
         ((uint32_t)p[2] << 16U) |
         ((uint32_t)p[3] << 24U);
}

/**
 * @brief   Writes a 32-bit word in little-endian byte order to a byte buffer.
 *
 * @param[out] p        destination byte pointer
 * @param[in] v         32-bit word to serialize
 *
 * @notapi
 */
static inline void um32_cryp_wr32_le(uint8_t *p, uint32_t v) {

  p[0] = (uint8_t)v;
  p[1] = (uint8_t)(v >> 8U);
  p[2] = (uint8_t)(v >> 16U);
  p[3] = (uint8_t)(v >> 24U);
}

/**
 * @brief   Increments a 128-bit big-endian counter block by one.
 *
 * @param[in,out] ctr   16-byte counter block
 *
 * @notapi
 */
static inline void um32_aes_inc_ctr_be(uint8_t ctr[UM32_AES_BLOCK_SIZE]) {
  unsigned i = UM32_AES_BLOCK_SIZE;

  while (i > 0U) {
    i--;
    ctr[i] = (uint8_t)(ctr[i] + 1U);
    if (ctr[i] != 0U) {
      break;
    }
  }
}

/**
 * @brief   Configures the AES ingress/egress FIFOs for CPU 32-bit access.
 *
 * @notapi
 */
static inline void um32_aes_hw_init(void) {

  AES->MSGCFG   = 0U;
  AES->INGDBCFG = (AES->INGDBCFG &
                   ~(AES_INGDBCFG_DMA_EN |
                     AES_INGDBCFG_DST_MSIZE |
                     AES_INGDBCFG_DST_TR_WIDTH)) |
                  AES_INGDBCFG_PLAINTEXT_REQ |
                  AES_INGDBCFG_DST_TR_WIDTH_1;
  AES->ENGDBCFG = (AES->ENGDBCFG &
                   ~(AES_ENGDBCFG_DMA_EN |
                     AES_ENGDBCFG_SRC_MSIZE |
                     AES_ENGDBCFG_SRC_TR_WIDTH)) |
                  AES_ENGDBCFG_CIPERTEXT_REQ |
                  AES_ENGDBCFG_SRC_TR_WIDTH_1;
}

/**
 * @brief   Packs a 16-byte or 32-byte raw AES key into 8 little-endian words.
 *
 * @param[in] size          key length in bytes (16 or 32)
 * @param[in] keyp          raw key byte buffer
 * @param[out] words_out    8-word key array
 * @param[out] ksize_out    @p AES_MSGCFG @p KEY_SIZE encoding
 * @return                  @p true if @p size is supported by the hardware.
 *
 * @notapi
 */
static inline bool um32_aes_pack_key(size_t size,
                                     const uint8_t *keyp,
                                     uint32_t words_out[8],
                                     uint32_t *ksize_out) {
  size_t nwords;
  size_t i;

  if (size == 16U) {
    *ksize_out = UM32_AES_KEYSIZE_128;
    nwords = 4U;
  }
  else if (size == 32U) {
    *ksize_out = UM32_AES_KEYSIZE_256;
    nwords = 8U;
  }
  else {
    return false;
  }

  memset(words_out, 0, 8U * sizeof (uint32_t));
  for (i = 0U; i < nwords; i++) {
    words_out[i] = um32_cryp_rd32_le(&keyp[i * 4U]);
  }

  return true;
}

/**
 * @brief   Processes one 16-byte AES block in ECB or CBC mode by CPU polling.
 *
 * @param[in] key_words 8-word little-endian key array
 * @param[in] key_size  @p UM32_AES_KEYSIZE_128 or @p UM32_AES_KEYSIZE_256
 * @param[in] alg_mode  @p UM32_AES_ALG_ECB or @p UM32_AES_ALG_CBC
 * @param[in] encrypt   @p true for encryption, @p false for decryption
 * @param[in] iv        16-byte IV for CBC, or @p NULL for ECB
 * @param[in] in        16-byte input block
 * @param[out] out      16-byte output block
 * @return              @p true on completion, @p false on hardware timeout.
 *
 * @notapi
 */
static inline bool um32_aes_run_block(const uint32_t key_words[8],
                                      uint32_t key_size,
                                      uint32_t alg_mode,
                                      bool encrypt,
                                      const uint8_t *iv,
                                      const uint8_t *in,
                                      uint8_t *out) {
  uint32_t msgcfg;
  uint32_t tmo;
  unsigned i;

  um32_aes_hw_init();
  AES->CTXKEYSEL = AES_CTXKEYSEL_KEY_SEL_0;
  for (i = 0U; i < 8U; i++) {
    AES->CTXKEY[i] = key_words[i];
  }
  AES->CTXCFG = AES_CTXCFG_CTX_RET | AES_CTXCFG_CTX_STR;

  if (iv != NULL) {
    for (i = 0U; i < 4U; i++) {
      AES->CTXIV[i] = um32_cryp_rd32_le(&iv[i * 4U]);
    }
  }

  AES->MSGTOTALBYTES = UM32_AES_BLOCK_SIZE;
  AES->MSGAADBYTES   = UM32_AES_BLOCK_SIZE;
  AES->DMAINGLEN     = UM32_AES_BLOCK_SIZE;
  AES->DMAENGLEN     = UM32_AES_BLOCK_SIZE;

  for (i = 0U; i < 4U; i++) {
    AES->INGRESSFIFO = um32_cryp_rd32_le(&in[i * 4U]);
  }

  msgcfg = alg_mode | key_size |
           (encrypt ? AES_MSGCFG_DIR : 0U) |
           AES_MSGCFG_MSG_BEGIN | AES_MSGCFG_MSG_END;
  AES->MSGCFG = msgcfg;
  AES->MSGCFG = msgcfg | AES_MSGCFG_AES_GO;

  for (tmo = UM32_CRYP_POLL_LIMIT; tmo > 0U; tmo--) {
    if ((AES->DONESTATUS & AES_DONESTATUS_AES_DONE) != 0U) {
      break;
    }
  }
  if (tmo == 0U) {
    rcmResetAES();
    um32_aes_hw_init();
    return false;
  }

  for (i = 0U; i < 4U; i++) {
    um32_cryp_wr32_le(&out[i * 4U], AES->ENGRESSFIFO);
  }
  AES->MSGCFG &= ~AES_MSGCFG_AES_GO;

  return true;
}

/**
 * @brief   Processes multiple 16-byte blocks in AES-ECB mode.
 *
 * @param[in] key_words 8-word little-endian key array
 * @param[in] key_size  @p UM32_AES_KEYSIZE_128 or @p UM32_AES_KEYSIZE_256
 * @param[in] encrypt   @p true for encryption, @p false for decryption
 * @param[in] size      byte length, multiple of 16
 * @param[in] in        input buffer
 * @param[out] out      output buffer
 * @return              @p true on completion, @p false on timeout.
 *
 * @notapi
 */
static inline bool um32_aes_ecb_blocks(const uint32_t key_words[8],
                                       uint32_t key_size,
                                       bool encrypt,
                                       size_t size,
                                       const uint8_t *in,
                                       uint8_t *out) {
  size_t off;

  for (off = 0U; off < size; off += UM32_AES_BLOCK_SIZE) {
    if (!um32_aes_run_block(key_words, key_size, UM32_AES_ALG_ECB,
                            encrypt, NULL, &in[off], &out[off])) {
      return false;
    }
  }

  return true;
}

/**
 * @brief   Processes multiple 16-byte blocks in AES-CBC mode, updating @p iv.
 *
 * @param[in] key_words 8-word little-endian key array
 * @param[in] key_size  @p UM32_AES_KEYSIZE_128 or @p UM32_AES_KEYSIZE_256
 * @param[in] encrypt   @p true for encryption, @p false for decryption
 * @param[in,out] iv    16-byte chaining vector updated after each block
 * @param[in] size      byte length, multiple of 16
 * @param[in] in        input buffer (may alias @p out)
 * @param[out] out      output buffer
 * @return              @p true on completion, @p false on timeout.
 *
 * @notapi
 */
static inline bool um32_aes_cbc_blocks(const uint32_t key_words[8],
                                       uint32_t key_size,
                                       bool encrypt,
                                       uint8_t iv[UM32_AES_BLOCK_SIZE],
                                       size_t size,
                                       const uint8_t *in,
                                       uint8_t *out) {
  uint8_t next_iv[UM32_AES_BLOCK_SIZE];
  size_t off;

  for (off = 0U; off < size; off += UM32_AES_BLOCK_SIZE) {
    if (!encrypt) {
      memcpy(next_iv, &in[off], UM32_AES_BLOCK_SIZE);
    }
    if (!um32_aes_run_block(key_words, key_size, UM32_AES_ALG_CBC,
                            encrypt, iv, &in[off], &out[off])) {
      memset(next_iv, 0, sizeof (next_iv));
      return false;
    }
    if (encrypt) {
      memcpy(iv, &out[off], UM32_AES_BLOCK_SIZE);
    }
    else {
      memcpy(iv, next_iv, UM32_AES_BLOCK_SIZE);
    }
  }
  memset(next_iv, 0, sizeof (next_iv));

  return true;
}

/**
 * @brief   Processes arbitrary byte lengths in AES-CTR mode.
 *
 * @param[in] key_words     8-word little-endian key array
 * @param[in] key_size      @p UM32_AES_KEYSIZE_128 or @p UM32_AES_KEYSIZE_256
 * @param[in,out] ctr       16-byte big-endian counter block
 * @param[in,out] ks        16-byte keystream cache
 * @param[in,out] ks_posp   next unused keystream index in @p ks (0..16)
 * @param[in] size          byte length to process
 * @param[in] in            input buffer (may alias @p out)
 * @param[out] out          output buffer
 * @return                  @p true on completion, @p false on timeout.
 *
 * @notapi
 */
static inline bool um32_aes_ctr_stream(const uint32_t key_words[8],
                                       uint32_t key_size,
                                       uint8_t ctr[UM32_AES_BLOCK_SIZE],
                                       uint8_t ks[UM32_AES_BLOCK_SIZE],
                                       size_t *ks_posp,
                                       size_t size,
                                       const uint8_t *in,
                                       uint8_t *out) {
  size_t ks_pos = *ks_posp;
  size_t i;

  for (i = 0U; i < size; i++) {
    if (ks_pos >= UM32_AES_BLOCK_SIZE) {
      if (!um32_aes_run_block(key_words, key_size, UM32_AES_ALG_ECB,
                              true, NULL, ctr, ks)) {
        return false;
      }
      um32_aes_inc_ctr_be(ctr);
      ks_pos = 0U;
    }
    out[i] = (uint8_t)(in[i] ^ ks[ks_pos]);
    ks_pos++;
  }
  *ks_posp = ks_pos;

  return true;
}

/**
 * @brief   Initializes a hardware SHA-256 or SHA-384 streaming state.
 *
 * @param[out] st       pointer to the @p um32_sha_state_t structure
 * @param[in] sha384    @p true for SHA-384, @p false for SHA-256
 *
 * @notapi
 */
static inline void um32_sha_init_state(um32_sha_state_t *st, bool sha384) {

  memset(st, 0, sizeof (*st));
  if (sha384) {
    st->mode       = UM32_SHA_MODE_384;
    st->block_size = UM32_SHA384_BLOCK_SIZE;
  }
  else {
    st->mode       = UM32_SHA_MODE_256;
    st->block_size = UM32_SHA256_BLOCK_SIZE;
  }
}

/**
 * @brief   Executes one hardware SHA segment via CPU FIFO writes.
 *
 * @param[in] mode          @p UM32_SHA_MODE_256 or @p UM32_SHA_MODE_384
 * @param[in] seg_flags     combination of @p SHA_MSGCFG_MSG_BEGIN / @p END
 * @param[in] seg_bytes     number of bytes in this segment (1..32767)
 * @param[in] total_bytes   whole-message byte length (valid on @p MSG_END)
 * @param[in] data          input segment bytes
 * @return                  @p true on completion, @p false on timeout.
 *
 * @notapi
 */
static inline bool um32_sha_run_segment(uint32_t mode,
                                        uint32_t seg_flags,
                                        uint32_t seg_bytes,
                                        uint32_t total_bytes,
                                        const uint8_t *data) {
  uint32_t full_words = seg_bytes >> 2U;
  uint32_t rem = seg_bytes & 3U;
  uint32_t i;
  uint32_t tmo;

  SHA->MODE = mode;
  SHA->MSGCFG = ((seg_bytes << SHA_MSGCFG_NUM_BYTES_Pos) &
                 SHA_MSGCFG_NUM_BYTES_Msk) | seg_flags;
  SHA->MSGTOTALBYTES = total_bytes & SHA_MSGTOTALBYTES_TOTAL_BYTES_Msk;
  SHA->CMD = SHA_CMD_SHA_GO;

  for (i = 0U; i < full_words; i++) {
    SHA->DATAIN = um32_cryp_rd32_le(&data[i * 4U]);
  }
  if (rem != 0U) {
    uint32_t tail = 0U;
    const uint8_t *tp = &data[full_words * 4U];

    for (i = 0U; i < rem; i++) {
      tail |= (uint32_t)tp[i] << (i * 8U);
    }
    SHA->DATAIN = tail;
  }

  for (tmo = UM32_CRYP_POLL_LIMIT; tmo > 0U; tmo--) {
    if ((SHA->CMD & SHA_CMD_SHA_DONE) != 0U) {
      return true;
    }
  }

  rcmResetSHA();
  return false;
}

/**
 * @brief   Feeds message bytes into a hardware SHA-256 / SHA-384 stream.
 *
 * @param[in,out] st    active @p um32_sha_state_t context
 * @param[in] size      input length in bytes
 * @param[in] in        input byte buffer
 * @return              @p true on success, @p false if length > 64 MiB or timeout.
 *
 * @notapi
 */
static inline bool um32_sha_update_state(um32_sha_state_t *st,
                                         size_t size,
                                         const uint8_t *in) {
  uint32_t bsz = st->block_size;

  if (size == 0U) {
    return true;
  }
  if ((size > UM32_SHA_MAX_TOTAL_BYTES) ||
      (st->total_bytes > (UM32_SHA_MAX_TOTAL_BYTES - (uint32_t)size))) {
    return false;
  }
  st->total_bytes += (uint32_t)size;

  if (st->buf_len > 0U) {
    if ((st->buf_len + size) <= bsz) {
      memcpy(&st->buf[st->buf_len], in, size);
      st->buf_len += (uint32_t)size;
      return true;
    }
    else {
      size_t fill = (size_t)(bsz - st->buf_len);
      uint32_t seg = st->started ? 0U : SHA_MSGCFG_MSG_BEGIN;

      memcpy(&st->buf[st->buf_len], in, fill);
      if (!um32_sha_run_segment(st->mode, seg, bsz, 0U, st->buf)) {
        return false;
      }
      st->started = true;
      st->buf_len = 0U;
      in   += fill;
      size -= fill;
    }
  }

  while (size > bsz) {
    size_t blocks = (size - 1U) / bsz;
    size_t chunk = blocks * bsz;
    uint32_t seg = st->started ? 0U : SHA_MSGCFG_MSG_BEGIN;

    if (chunk > UM32_SHA_MAX_CHUNK_BYTES) {
      chunk = UM32_SHA_MAX_CHUNK_BYTES;
    }
    if (!um32_sha_run_segment(st->mode, seg, (uint32_t)chunk, 0U, in)) {
      return false;
    }
    st->started = true;
    in   += chunk;
    size -= chunk;
  }

  memcpy(st->buf, in, size);
  st->buf_len = (uint32_t)size;

  return true;
}

/**
 * @brief   Finalizes a hardware SHA-256 / SHA-384 stream and reads the digest.
 *
 * @param[in,out] st    active @p um32_sha_state_t context
 * @param[out] out      output buffer (32 bytes for SHA-256, 48 for SHA-384)
 * @return              @p true on success, @p false on hardware timeout.
 *
 * @notapi
 */
static inline bool um32_sha_final_state(um32_sha_state_t *st, uint8_t *out) {
  static const uint8_t empty_sha256[UM32_SHA256_DIGEST_SIZE] = {
    0xE3U, 0xB0U, 0xC4U, 0x42U, 0x98U, 0xFCU, 0x1CU, 0x14U,
    0x9AU, 0xFBU, 0xF4U, 0xC8U, 0x99U, 0x6FU, 0xB9U, 0x24U,
    0x27U, 0xAEU, 0x41U, 0xE4U, 0x64U, 0x9BU, 0x93U, 0x4CU,
    0xA4U, 0x95U, 0x99U, 0x1BU, 0x78U, 0x52U, 0xB8U, 0x55U
  };
  static const uint8_t empty_sha384[UM32_SHA384_DIGEST_SIZE] = {
    0x38U, 0xB0U, 0x60U, 0xA7U, 0x51U, 0xACU, 0x96U, 0x38U,
    0x4CU, 0xD9U, 0x32U, 0x7EU, 0xB1U, 0xB1U, 0xE3U, 0x6AU,
    0x21U, 0xFDU, 0xB7U, 0x11U, 0x14U, 0xBEU, 0x07U, 0x43U,
    0x4CU, 0x0CU, 0xC7U, 0xBFU, 0x63U, 0xF6U, 0xE1U, 0xDAU,
    0x27U, 0x4EU, 0xDEU, 0xBFU, 0xE7U, 0x6FU, 0x65U, 0xFBU,
    0xD5U, 0x1AU, 0xD2U, 0xF1U, 0x48U, 0x98U, 0xB9U, 0x5BU
  };
  const volatile uint32_t *icvp = &SHA->ICV00;
  uint32_t seg;
  unsigned first_word;
  unsigned words;
  unsigned i;

  if (st->total_bytes == 0U) {
    if (st->mode == UM32_SHA_MODE_384) {
      memcpy(out, empty_sha384, UM32_SHA384_DIGEST_SIZE);
    }
    else {
      memcpy(out, empty_sha256, UM32_SHA256_DIGEST_SIZE);
    }
    return true;
  }

  seg = SHA_MSGCFG_MSG_END | (st->started ? 0U : SHA_MSGCFG_MSG_BEGIN);
  if (!um32_sha_run_segment(st->mode, seg, st->buf_len,
                            st->total_bytes, st->buf)) {
    return false;
  }

  if (st->mode == UM32_SHA_MODE_384) {
    first_word = 0U;
    words      = 12U;
  }
  else {
    first_word = 4U;
    words      = 8U;
  }

  for (i = 0U; i < words; i++) {
    um32_cryp_wr32_le(&out[i * 4U], icvp[first_word + i]);
  }

  return true;
}

#endif /* UM32_CRYP_H */

/** @} */
