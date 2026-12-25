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
 * @file    common/LLD/um32_can.h
 * @brief   UM324xF CAN 2.0A/2.0B low-level helpers shared between HAL/XHAL.
 * @note    UM324xF CAN1 and CAN2 implement a 32-bit packed PeliCAN-style
 *          controller with a single 16-byte TX window (@p CAN_TXBUF) and a
 *          64-byte RX FIFO window (@p CAN_RXBUF) clocked from @p PCLK3.
 *
 * @addtogroup CAN
 * @{
 */

#ifndef UM32_CAN_H
#define UM32_CAN_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Hardware sleep/auto-wakeup capability flag.
 */
#define CAN_SUPPORTS_SLEEP                  FALSE

/**
 * @brief   Maximum classic CAN payload length in bytes.
 */
#define CAN_MAX_DLC_BYTES                   8U

/**
 * @brief   Number of hardware transmit buffers.
 */
#define CAN_TX_MAILBOXES                    1

/**
 * @brief   Number of hardware receive FIFOs.
 */
#define CAN_RX_MAILBOXES                    1

/**
 * @name    Frame identifier and RTR type constants
 * @{
 */
#define CAN_IDE_STD                         0U
#define CAN_IDE_EXT                         1U

#define CAN_RTR_DATA                        0U
#define CAN_RTR_REMOTE                      1U
/** @} */

/**
 * @name    UM324xF CAN mode and driver option flags (CANConfig.mr)
 * @{
 */
#define UM32_CAN_MR_AFM                     CAN_CONFIG0_AFM
#define UM32_CAN_MR_LOM                     CAN_CONFIG0_LOM
#define UM32_CAN_MR_HW_MASK                 (CAN_CONFIG0_AFM | CAN_CONFIG0_LOM)
#define UM32_CAN_MR_ABOM                    (1UL << 16U)
#define UM32_CAN_MR_NART                    (1UL << 17U)
#define UM32_CAN_MR_EXACT_FILTER            (1UL << 18U)
#define UM32_CAN_MR_VALID_MASK              (UM32_CAN_MR_HW_MASK |          \
                                             UM32_CAN_MR_ABOM    |          \
                                             UM32_CAN_MR_NART    |          \
                                             UM32_CAN_MR_EXACT_FILTER)
/** @} */

/**
 * @name    UM324xF CAN bit-timing register builders (CANConfig.btr)
 * @note    @p t_q = 2 * (brp + 1) / f_PCLK3; @p N = 3 + ts1 + ts2.
 * @{
 */
#define UM32_CAN_BTR_BRP(n)                                                 \
  (((uint32_t)(n) & 0x3FUL) << CAN_CONFIG1_BRP_Pos)
#define UM32_CAN_BTR_SJW(n)                                                 \
  (((uint32_t)(n) & 0x3UL) << CAN_CONFIG1_SJW_Pos)
#define UM32_CAN_BTR_TS1(n)                                                 \
  (((uint32_t)(n) & 0xFUL) << CAN_CONFIG1_TSEG1_Pos)
#define UM32_CAN_BTR_TS2(n)                                                 \
  (((uint32_t)(n) & 0x7UL) << CAN_CONFIG1_TSEG2_Pos)
#define UM32_CAN_BTR_SAM                    CAN_CONFIG1_SAM
#define UM32_CAN_BTR_MASK                   (CAN_CONFIG1_BRP   |            \
                                             CAN_CONFIG1_SJW   |            \
                                             CAN_CONFIG1_TSEG1 |            \
                                             CAN_CONFIG1_TSEG2 |            \
                                             CAN_CONFIG1_SAM)
/** @} */

/**
 * @name    UM324xF CAN acceptance filter word builders (ACR and AMR)
 * @note    In @p CAN_AMR a bit set to @p 1 means "do not compare".
 * @{
 */
#define UM32_CAN_FILTER_MASK_ALL            0xFFFFFFFFUL

#define UM32_CAN_FILTER_SINGLE_STD(id, rtr, d0, d1)                         \
  (((((uint32_t)(id)) & 0x000007F8UL) >> 3U)  |                             \
   ((((uint32_t)(id)) & 0x00000007UL) << 13U) |                             \
   ((((uint32_t)(rtr)) & 0x1UL) << 12U)       |                             \
   ((((uint32_t)(d0)) & 0xFFUL) << 16U)       |                             \
   ((((uint32_t)(d1)) & 0xFFUL) << 24U))

#define UM32_CAN_FILTER_SINGLE_EXT(id, rtr)                                 \
  (((((uint32_t)(id)) & 0x1FE00000UL) >> 21U) |                             \
   ((((uint32_t)(id)) & 0x001FE000UL) >> 5U)  |                             \
   ((((uint32_t)(id)) & 0x00001FE0UL) << 11U) |                             \
   ((((uint32_t)(id)) & 0x0000001FUL) << 27U) |                             \
   ((((uint32_t)(rtr)) & 0x1UL) << 26U))

#define UM32_CAN_FILTER_DUAL_STD(id1, rtr1, d1, id2, rtr2)                  \
  (((((uint32_t)(id1)) & 0x000007F8UL) >> 3U)   |                           \
   ((((uint32_t)(id1)) & 0x00000007UL) << 13U)  |                           \
   ((((uint32_t)(rtr1)) & 0x1UL) << 12U)        |                           \
   (((((uint32_t)(d1)) & 0xF0UL) >> 4U) << 8U)  |                           \
   ((((uint32_t)(d1)) & 0x0FUL) << 24U)         |                           \
   ((((uint32_t)(id2)) & 0x000007F8UL) << 13U)  |                           \
   ((((uint32_t)(id2)) & 0x00000007UL) << 29U)  |                           \
   ((((uint32_t)(rtr2)) & 0x1UL) << 28U))

#define UM32_CAN_FILTER_DUAL_EXT(id1, id2)                                  \
  (((((uint32_t)(id1)) & 0x1FE00000UL) >> 21U) |                            \
   ((((uint32_t)(id1)) & 0x001FE000UL) >> 5U)  |                            \
   ((((uint32_t)(id2)) & 0x1FE00000UL) >> 5U)  |                            \
   ((((uint32_t)(id2)) & 0x001FE000UL) << 11U))
/** @} */

/**
 * @name    Internal CAN register masks and limits
 * @{
 */
#define UM32_CAN_CONFIG0_MODE_MASK          (CAN_CONFIG0_RM  |              \
                                             CAN_CONFIG0_LOM |              \
                                             CAN_CONFIG0_AFM)
#define UM32_CAN_CONFIG0_ISR_MASK           (CAN_CONFIG0_DOI |              \
                                             CAN_CONFIG0_BEI |              \
                                             CAN_CONFIG0_TI  |              \
                                             CAN_CONFIG0_RI  |              \
                                             CAN_CONFIG0_EPI |              \
                                             CAN_CONFIG0_EWI |              \
                                             CAN_CONFIG0_ALI)
#define UM32_CAN_ERRCR_ECC_MASK             (CAN_ERRCR_BER   |              \
                                             CAN_ERRCR_STFER |              \
                                             CAN_ERRCR_CRCER |              \
                                             CAN_ERRCR_FRMER |              \
                                             CAN_ERRCR_ACKER |              \
                                             CAN_ERRCR_EDIR  |              \
                                             CAN_ERRCR_TXWRN |              \
                                             CAN_ERRCR_RXWRN)
#define UM32_CAN_MODE_POLL_LIMIT            100000U
#define UM32_CAN_TARGET_SAMPLE_POINT        875U
#define UM32_CAN_PREFERRED_MIN_TQ           12U
#define UM32_CAN_MIN_TQ                     3U
#define UM32_CAN_MAX_TQ                     25U
/** @} */

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   CAN transmission frame.
 */
typedef struct {
  struct {
    uint8_t                 DLC:4;          /**< @brief Data length.        */
    uint8_t                 RTR:1;          /**< @brief Frame type.         */
    uint8_t                 IDE:1;          /**< @brief Identifier type.    */
  };
  union {
    struct {
      uint32_t              SID:11;         /**< @brief Standard identifier.*/
    };
    struct {
      uint32_t              EID:29;         /**< @brief Extended identifier.*/
    };
  };
  union {
    uint8_t                 data8[8];       /**< @brief Frame data.         */
    uint16_t                data16[4];      /**< @brief Frame data.         */
    uint32_t                data32[2];      /**< @brief Frame data.         */
    uint64_t                data64[1];      /**< @brief Frame data.         */
  };
} CANTxFrame;

/**
 * @brief   CAN received frame.
 */
typedef struct {
  struct {
    uint8_t                 FMI;            /**< @brief Filter id.          */
    uint16_t                TIME;           /**< @brief Time stamp.         */
  };
  struct {
    uint8_t                 DLC:4;          /**< @brief Data length.        */
    uint8_t                 RTR:1;          /**< @brief Frame type.         */
    uint8_t                 IDE:1;          /**< @brief Identifier type.    */
  };
  union {
    struct {
      uint32_t              SID:11;         /**< @brief Standard identifier.*/
    };
    struct {
      uint32_t              EID:29;         /**< @brief Extended identifier.*/
    };
  };
  union {
    uint8_t                 data8[8];       /**< @brief Frame data.         */
    uint16_t                data16[4];      /**< @brief Frame data.         */
    uint32_t                data32[2];      /**< @brief Frame data.         */
    uint64_t                data64[1];      /**< @brief Frame data.         */
  };
} CANRxFrame;

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Safely writes command or W1C flag bits to @p CAN_CONFIG0 while
 *          preserving @p RM, @p LOM, and @p AFM without touching other flags.
 *
 * @param[in] canp      pointer to the @p CAN_TypeDef register block
 * @param[in] action    CMR command bits and/or ISR W1C bits to write
 *
 * @notapi
 */
static inline void um32_can_write_action(CAN_TypeDef *canp, uint32_t action) {

  canp->CONFIG0 = (canp->CONFIG0 & UM32_CAN_CONFIG0_MODE_MASK) | action;
}

/**
 * @brief   Requests reset mode (@p RM = 1) with a bounded acknowledge wait.
 *
 * @param[in] canp      pointer to the @p CAN_TypeDef register block
 * @return              @p true if @p RM read back 1 within the poll budget.
 *
 * @notapi
 */
static inline bool um32_can_enter_reset(CAN_TypeDef *canp) {
  uint32_t polls;

  canp->CONFIG0 = (canp->CONFIG0 & UM32_CAN_CONFIG0_MODE_MASK) |
                  CAN_CONFIG0_RM;
  for (polls = UM32_CAN_MODE_POLL_LIMIT; polls > 0U; polls--) {
    if ((canp->CONFIG0 & CAN_CONFIG0_RM) != 0U) {
      return true;
    }
  }
  return false;
}

/**
 * @brief   Leaves reset mode (@p RM = 0) with a bounded acknowledge wait.
 *
 * @param[in] canp      pointer to the @p CAN_TypeDef register block
 * @return              @p true if @p RM read back 0 within the poll budget.
 *
 * @notapi
 */
static inline bool um32_can_exit_reset(CAN_TypeDef *canp) {
  uint32_t polls;

  canp->CONFIG0 = (canp->CONFIG0 & UM32_CAN_CONFIG0_MODE_MASK) &
                  ~CAN_CONFIG0_RM;
  for (polls = UM32_CAN_MODE_POLL_LIMIT; polls > 0U; polls--) {
    if ((canp->CONFIG0 & CAN_CONFIG0_RM) == 0U) {
      return true;
    }
  }
  return false;
}

/**
 * @brief   Searches for an exact bit-timing register encoding for @p bitrate.
 *
 * @param[in]  pclk3    APB3 clock frequency in Hz
 * @param[in]  bitrate  desired bit rate in bit/s (1..1000000)
 * @param[in]  min_tq   minimum acceptable time quanta per bit
 * @param[out] btrp     computed @p CAN_CONFIG1 bit-timing mask
 * @return              @p true if an exact divider was found.
 *
 * @notapi
 */
static inline bool um32_can_solve_tq(uint32_t pclk3,
                                     uint32_t bitrate,
                                     uint32_t min_tq,
                                     uint32_t *btrp) {
  bool found = false;
  uint32_t best_err = 0xFFFFFFFFU;
  uint32_t best_tq = 0U;
  uint32_t presc;

  for (presc = 1U; presc <= 64U; presc++) {
    uint32_t div = 2U * presc * bitrate;
    uint32_t tq;
    uint32_t seg1;

    if (div == 0U) {
      continue;
    }
    tq = pclk3 / div;
    if ((tq * div) != pclk3) {
      continue;
    }
    if ((tq < min_tq) || (tq < UM32_CAN_MIN_TQ) || (tq > UM32_CAN_MAX_TQ)) {
      continue;
    }

    for (seg1 = 0U; seg1 <= 15U; seg1++) {
      uint32_t seg2;
      uint32_t sp;
      uint32_t err;

      if ((seg1 + 3U) > tq) {
        break;
      }
      seg2 = tq - 3U - seg1;
      if (seg2 > 7U) {
        continue;
      }

      sp = ((seg1 + 2U) * 1000U) / tq;
      err = (sp > UM32_CAN_TARGET_SAMPLE_POINT) ?
            (sp - UM32_CAN_TARGET_SAMPLE_POINT) :
            (UM32_CAN_TARGET_SAMPLE_POINT - sp);
      if ((err < best_err) || ((err == best_err) && (tq > best_tq))) {
        uint32_t sjw = (seg2 < 3U) ? seg2 : 3U;

        best_err = err;
        best_tq  = tq;
        *btrp = UM32_CAN_BTR_BRP(presc - 1U) |
                UM32_CAN_BTR_SJW(sjw)        |
                UM32_CAN_BTR_TS1(seg1)       |
                UM32_CAN_BTR_TS2(seg2);
        found = true;
      }
    }
  }

  return found;
}

/**
 * @brief   Resolves and validates @p mr / @p btr / @p bitrate configuration.
 *
 * @param[in]  mr       mode and driver option flags
 * @param[in]  btr      explicit @p CAN_CONFIG1 bit-timing fields (or 0)
 * @param[in]  bitrate  desired bit rate in bit/s when @p btr is 0
 * @param[out] out_btrp validated @p CAN_CONFIG1 bit-timing fields
 * @return              @p true if configuration is valid.
 *
 * @notapi
 */
static inline bool um32_can_resolve_timing(uint32_t mr,
                                           uint32_t btr,
                                           uint32_t bitrate,
                                           uint32_t *out_btrp) {

  if ((mr & ~UM32_CAN_MR_VALID_MASK) != 0U) {
    return false;
  }

  if (btr != 0U) {
    uint32_t sjw;
    uint32_t ts2;

    if (((btr & ~UM32_CAN_BTR_MASK) != 0U) || (bitrate != 0U)) {
      return false;
    }
    sjw = (btr & CAN_CONFIG1_SJW) >> CAN_CONFIG1_SJW_Pos;
    ts2 = (btr & CAN_CONFIG1_TSEG2) >> CAN_CONFIG1_TSEG2_Pos;
    if (sjw > ts2) {
      return false;
    }
    *out_btrp = btr;
    return true;
  }

  if ((bitrate == 0U) || (bitrate > 1000000U)) {
    return false;
  }
  if (um32_can_solve_tq(UM32_PCLK3, bitrate,
                        UM32_CAN_PREFERRED_MIN_TQ, out_btrp)) {
    return true;
  }
  return um32_can_solve_tq(UM32_PCLK3, bitrate, UM32_CAN_MIN_TQ, out_btrp);
}

/**
 * @brief   Packs and writes a @p CANTxFrame into @p CAN_TXBUF and triggers TX.
 *
 * @param[in] canp        pointer to the @p CAN_TypeDef register block
 * @param[in] ctfp        pointer to the frame to transmit
 * @param[in] single_shot send once without automatic retry when @p true
 *
 * @notapi
 */
static inline void um32_can_hw_transmit(CAN_TypeDef *canp,
                                        const CANTxFrame *ctfp,
                                        bool single_shot) {
  uint8_t image[16];
  uint32_t offset;
  uint32_t len;
  uint32_t words;
  uint32_t i;

  for (i = 0U; i < sizeof (image); i++) {
    image[i] = 0U;
  }

  if (ctfp->RTR != CAN_RTR_DATA) {
    len = 0U;
  }
  else {
    len = ((uint32_t)ctfp->DLC > CAN_MAX_DLC_BYTES) ?
          CAN_MAX_DLC_BYTES : (uint32_t)ctfp->DLC;
  }

  image[0] = (uint8_t)((((uint32_t)ctfp->IDE & 1U) << 7U) |
                       (((uint32_t)ctfp->RTR & 1U) << 6U) |
                       ((uint32_t)ctfp->DLC & 0xFU));

  if (ctfp->IDE == CAN_IDE_STD) {
    uint32_t sid = (uint32_t)ctfp->SID & 0x7FFU;

    image[1] = (uint8_t)((sid & 0x7F8U) >> 3U);
    image[2] = (uint8_t)(((sid & 0x7U) << 5U) |
                         (((uint32_t)ctfp->RTR & 1U) << 4U));
    offset = 3U;
  }
  else {
    uint32_t eid = (uint32_t)ctfp->EID & 0x1FFFFFFFU;

    image[1] = (uint8_t)((eid & 0x1FE00000U) >> 21U);
    image[2] = (uint8_t)((eid & 0x001FE000U) >> 13U);
    image[3] = (uint8_t)((eid & 0x00001FE0U) >> 5U);
    image[4] = (uint8_t)(((eid & 0x1FU) << 3U) |
                         (((uint32_t)ctfp->RTR & 1U) << 2U));
    offset = 5U;
  }

  for (i = 0U; i < len; i++) {
    image[offset + i] = ctfp->data8[i];
  }
  words = (offset + len + 3U) / 4U;

  /* Rewind TX write pointer via TI W1C before writing TXBUF words.*/
  um32_can_write_action(canp, CAN_CONFIG0_TI);
  for (i = 0U; i < words; i++) {
    uint32_t base = i * 4U;

    canp->TXBUF = ((uint32_t)image[base])              |
                  ((uint32_t)image[base + 1U] << 8U)   |
                  ((uint32_t)image[base + 2U] << 16U)  |
                  ((uint32_t)image[base + 3U] << 24U);
  }

  um32_can_write_action(canp,
                        single_shot ? (CAN_CONFIG0_TR | CAN_CONFIG0_AT) :
                                      CAN_CONFIG0_TR);
}

/**
 * @brief   Pops and decodes one @p CANRxFrame from @p CAN_RXBUF.
 *
 * @param[in]  canp     pointer to the @p CAN_TypeDef register block
 * @param[out] crfp     destination receive frame
 *
 * @notapi
 */
static inline void um32_can_hw_receive(CAN_TypeDef *canp, CANRxFrame *crfp) {
  uint32_t word[4] = {0U, 0U, 0U, 0U};
  uint32_t ide;
  uint32_t rtr;
  uint32_t dlc;
  uint32_t offset;
  uint32_t len;
  uint32_t words;
  uint32_t i;

  word[0] = canp->RXBUF;
  ide = (word[0] >> 7U) & 1U;
  rtr = (word[0] >> 6U) & 1U;
  dlc = word[0] & 0xFU;
  offset = (ide != 0U) ? 5U : 3U;
  len = (rtr != 0U) ? 0U :
        ((dlc > CAN_MAX_DLC_BYTES) ? CAN_MAX_DLC_BYTES : dlc);
  words = (offset + len + 3U) / 4U;

  for (i = 1U; i < words; i++) {
    word[i] = canp->RXBUF;
  }

  /* Acknowledge frame read to decrement CAN_RMC.*/
  um32_can_write_action(canp, CAN_CONFIG0_RI);

  crfp->FMI  = 0U;
  crfp->TIME = 0U;
  crfp->IDE  = (uint8_t)ide;
  crfp->RTR  = (uint8_t)rtr;
  crfp->DLC  = (uint8_t)((dlc > CAN_MAX_DLC_BYTES) ? CAN_MAX_DLC_BYTES : dlc);

  if (ide == CAN_IDE_STD) {
    crfp->SID = (uint16_t)((((word[0] >> 8U) & 0xFFU) << 3U) |
                           ((word[0] >> 21U) & 0x7U));
  }
  else {
    crfp->EID = (((word[0] >> 8U) & 0xFFU) << 21U)  |
                (((word[0] >> 16U) & 0xFFU) << 13U) |
                (((word[0] >> 24U) & 0xFFU) << 5U)  |
                ((word[1] >> 3U) & 0x1FU);
  }

  crfp->data32[0] = 0U;
  crfp->data32[1] = 0U;
  for (i = 0U; i < len; i++) {
    uint32_t idx = offset + i;

    crfp->data8[i] = (uint8_t)((word[idx / 4U] >> ((idx & 3U) * 8U)) & 0xFFU);
  }
}

#endif /* UM32_CAN_H */

/** @} */
