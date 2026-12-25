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
 * @file    common/LLD/um32_usb.h
 * @brief   UM324xF USB full-speed device controller register helpers.
 *
 * @addtogroup USB
 * @{
 */

#ifndef UM32_USB_H
#define UM32_USB_H

#include <string.h>

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Highest non-zero endpoint index (EP0 plus EP1..EP4).
 */
#define UM32_USB_MAX_ENDPOINTS              4U

/**
 * @brief   Total number of hardware endpoints including EP0.
 */
#define UM32_USB_ENDPOINT_COUNT             5U

/**
 * @brief   Fixed hardware packet buffer size per endpoint in bytes.
 */
#define UM32_USB_MAX_PACKET_SIZE            64U

/**
 * @brief   Offset of EP0 packet memory from the USB peripheral base.
 */
#define UM32_USB_PMA_OFFSET                 0x200U

/**
 * @brief   Byte stride between consecutive endpoint packet buffers.
 */
#define UM32_USB_PMA_STRIDE                 0x40U

/**
 * @brief   Bit stride between consecutive endpoint interrupt triplets.
 */
#define UM32_USB_IT_EP_STRIDE               (USB_INTEN_EP1_IN_EN_Pos -      \
                                             USB_INTEN_EP0_IN_EN_Pos)

/**
 * @brief   Width in bits of each endpoint address field in @p USB_EPADDR.
 */
#define UM32_USB_EPADDR_RESET               0x00004321U

/**
 * @brief   Default status detection threshold (256 * 2.5 us = 640 us).
 */
#define UM32_USB_STATUSDETECT_RESET         0x000000FFU

/**
 * @brief   Reset value of @p USB_WORKINGMODE (full-speed + auto bus reset).
 */
#define UM32_USB_WORKINGMODE_RESET          (USB_WORKINGMODE_SPEED_MODE |   \
                                             USB_WORKINGMODE_USB_BUS_AUTO_RST_EN)

/**
 * @brief   Active @p USB_WORKINGMODE configuration (disconnected).
 */
#define UM32_USB_WORKINGMODE_ACTIVE         (UM32_USB_WORKINGMODE_RESET |   \
                                             USB_WORKINGMODE_USB_TOKEN_NOEOP_EN | \
                                             USB_WORKINGMODE_USB_DATA_NOEOP_EN)

/**
 * @brief   Both DP pull-up bits required for full-speed soft-connect.
 */
#define UM32_USB_DPPU_MASK                  (USB_WORKINGMODE_USB_DPPU |     \
                                             USB_WORKINGMODE_USB_DPPU_LO)

/**
 * @brief   Self-acting and write-1-to-clear bits in @p EP1CSR..@p EP4CSR.
 */
#define UM32_USB_EPXCSR_ACTION_MASK         (USB_EP0CSR_EP0_FIFOCLR |       \
                                             USB_EP0CSR_EP0_DATA_START |    \
                                             USB_EP0CSR_EP0_RECEIVED_DONE | \
                                             USB_EP0CSR_EP0_SEND_STALL_DONE | \
                                             USB_EP0CSR_EP0_IN_TOGGLE_CTRL_EN | \
                                             USB_EP0CSR_EP0_OUT_TOGGLE_CTRL_En)

/**
 * @brief   Self-acting and write-1-to-clear bits in @p EP0CSR.
 * @note    On EP0 @p SEND_STALL is write-only and one-shot, whereas on
 *          EP1..EP4 it is a read/write level bit.
 */
#define UM32_USB_EP0CSR_ACTION_MASK         (UM32_USB_EPXCSR_ACTION_MASK |  \
                                             USB_EP0CSR_EP0_SEND_STALL)

/**
 * @brief   Endpoint bit helper.
 */
#define UM32_USB_EP_BIT(n)                  ((uint8_t)(1U << (n)))

/**
 * @brief   @p EPx_OUT raw/clear bit for endpoint @p n.
 */
#define UM32_USB_IT_EP_OUT(n)               (USB_INTSTATRAW_EP0_OUT_RAW <<  \
                                             ((n) * UM32_USB_IT_EP_STRIDE))

/**
 * @brief   @p EPx_ACK raw/clear bit for endpoint @p n.
 */
#define UM32_USB_IT_EP_ACK(n)               (USB_INTSTATRAW_EP0_ACK_RAW <<  \
                                             ((n) * UM32_USB_IT_EP_STRIDE))

/**
 * @brief   Mask of all @p EPx_OUT flags.
 */
#define UM32_USB_IT_OUT_ALL                 (UM32_USB_IT_EP_OUT(0U) |       \
                                             UM32_USB_IT_EP_OUT(1U) |       \
                                             UM32_USB_IT_EP_OUT(2U) |       \
                                             UM32_USB_IT_EP_OUT(3U) |       \
                                             UM32_USB_IT_EP_OUT(4U))

/**
 * @brief   Flags preserved across the initial @p INTCLR acknowledge.
 */
#define UM32_USB_IT_KEEP                    (UM32_USB_IT_OUT_ALL |          \
                                             USB_INTSTATRAW_SUDAV_RAW)

/**
 * @brief   Base interrupt mask enabled while the controller is active.
 */
#define UM32_USB_IT_ENABLED                 (USB_INTEN_BUS_RESET_EN |       \
                                             USB_INTEN_SUSPEND_EN |         \
                                             USB_INTEN_RESUME_EN |          \
                                             USB_INTEN_SETADDR_EN |         \
                                             USB_INTEN_EP0_ACK_EN |         \
                                             USB_INTEN_EP1_ACK_EN |         \
                                             USB_INTEN_EP2_ACK_EN |         \
                                             USB_INTEN_EP3_ACK_EN |         \
                                             USB_INTEN_EP4_ACK_EN)

/**
 * @brief   Mask of all 32 USB interrupt flags.
 */
#define UM32_USB_IT_ALL                     0xFFFFFFFFU

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Holds @p USB_FORCE_RST for at least two 48 MHz kernel clock cycles.
 */
static inline void um32_usb_reset_hold(void) {
  uint32_t i;

  for (i = 0U; i < 16U; i++) {
    __NOP();
  }
}

/**
 * @brief   Safely modifies @p USB->EPxCSR[ep] without re-triggering actions.
 *
 * @param[in] ep          endpoint index (0..4)
 * @param[in] clear_mask  state bits to clear
 * @param[in] set_mask    state or action bits to set
 */
static inline void um32_usb_modify_epcsr(uint32_t ep,
                                         uint32_t clear_mask,
                                         uint32_t set_mask) {
  uint32_t action;
  uint32_t csr;

  action = (ep == 0U) ? UM32_USB_EP0CSR_ACTION_MASK
                      : UM32_USB_EPXCSR_ACTION_MASK;
  csr = USB->EPxCSR[ep] & ~action;
  USB->EPxCSR[ep] = (csr & ~clear_mask) | set_mask;
}

/**
 * @brief   Returns the expected OUT data toggle (0 or 1) for endpoint @p ep.
 *
 * @param[in] ep          endpoint index (0..4)
 * @return                Expected OUT data toggle (0 = DATA0, 1 = DATA1).
 */
static inline uint8_t um32_usb_get_out_toggle(uint32_t ep) {

  return ((USB->EPxCSR[ep] & USB_EP0CSR_EP0_OUT_TOGGLE_WANT) != 0U) ? 1U : 0U;
}

/**
 * @brief   Resets the IN data toggle of endpoint @p ep to DATA0.
 *
 * @param[in] ep          endpoint index (1..4)
 */
static inline void um32_usb_reset_in_toggle(uint32_t ep) {

  um32_usb_modify_epcsr(ep,
                        USB_EP0CSR_EP0_IN_TOGGLE_VALUE,
                        USB_EP0CSR_EP0_IN_TOGGLE_CTRL_EN);
}

/**
 * @brief   Resets the OUT data toggle of endpoint @p ep to DATA0.
 *
 * @param[in] ep          endpoint index (1..4)
 */
static inline void um32_usb_reset_out_toggle(uint32_t ep) {

  um32_usb_modify_epcsr(ep,
                        USB_EP0CSR_EP0_OUT_TOGGLE_WANT,
                        USB_EP0CSR_EP0_OUT_TOGGLE_CTRL_En);
}

/**
 * @brief   Copies @p n bytes from RAM into the 64-byte packet buffer of @p ep.
 *
 * @param[in] ep          endpoint index (0..4)
 * @param[in] src         source buffer
 * @param[in] n           number of bytes to write (0..64)
 */
static inline void um32_usb_write_pma(uint32_t ep,
                                      const uint8_t *src,
                                      size_t n) {
  uintptr_t addr;
  volatile uint32_t *wptr;
  volatile uint8_t *bptr;
  size_t i;

  addr = (uintptr_t)USB + UM32_USB_PMA_OFFSET +
         ((uintptr_t)ep * UM32_USB_PMA_STRIDE);
  wptr = (volatile uint32_t *)addr;
  for (i = 0U; (i + sizeof(uint32_t)) <= n; i += sizeof(uint32_t)) {
    uint32_t word;

    memcpy(&word, &src[i], sizeof(word));
    wptr[i >> 2U] = word;
  }
  bptr = (volatile uint8_t *)addr;
  for (; i < n; i++) {
    bptr[i] = src[i];
  }
}

/**
 * @brief   Copies @p n bytes from the 64-byte packet buffer of @p ep into RAM.
 *
 * @param[in] ep          endpoint index (0..4)
 * @param[out] dst        destination buffer
 * @param[in] n           number of bytes to read (0..64)
 */
static inline void um32_usb_read_pma(uint32_t ep,
                                     uint8_t *dst,
                                     size_t n) {
  uintptr_t addr;
  const volatile uint32_t *wptr;
  const volatile uint8_t *bptr;
  size_t i;

  addr = (uintptr_t)USB + UM32_USB_PMA_OFFSET +
         ((uintptr_t)ep * UM32_USB_PMA_STRIDE);
  wptr = (const volatile uint32_t *)addr;
  for (i = 0U; (i + sizeof(uint32_t)) <= n; i += sizeof(uint32_t)) {
    uint32_t word;

    word = wptr[i >> 2U];
    memcpy(&dst[i], &word, sizeof(word));
  }
  bptr = (const volatile uint8_t *)addr;
  for (; i < n; i++) {
    dst[i] = bptr[i];
  }
}

/**
 * @brief   Reads the 8-byte SETUP packet from @p SETUP03DATA / @p SETUP47DATA.
 *
 * @param[out] buf        8-byte destination buffer
 */
static inline void um32_usb_read_setup_regs(uint8_t *buf) {
  uint32_t low;
  uint32_t high;

  low  = USB->SETUP03DATA;
  high = USB->SETUP47DATA;

  buf[0] = (uint8_t)(low & 0xFFU);
  buf[1] = (uint8_t)((low >> 8U) & 0xFFU);
  buf[2] = (uint8_t)((low >> 16U) & 0xFFU);
  buf[3] = (uint8_t)((low >> 24U) & 0xFFU);
  buf[4] = (uint8_t)(high & 0xFFU);
  buf[5] = (uint8_t)((high >> 8U) & 0xFFU);
  buf[6] = (uint8_t)((high >> 16U) & 0xFFU);
  buf[7] = (uint8_t)((high >> 24U) & 0xFFU);
}

/**
 * @brief   Initializes the UM324xF USB controller registers (disconnected).
 */
static inline void um32_usb_hw_init(void) {
  uint32_t ep;

  USB->WORKINGMODE = USB_WORKINGMODE_USB_FORCE_RST;
  um32_usb_reset_hold();
  USB->WORKINGMODE = 0U;
  um32_usb_reset_hold();

  USB->WORKINGMODE     = UM32_USB_WORKINGMODE_ACTIVE;
  USB->ADDR            = 0U;
  USB->EPADDR          = UM32_USB_EPADDR_RESET;
  USB->STATUSDETECTCNT = UM32_USB_STATUSDETECT_RESET;

  for (ep = 0U; ep < UM32_USB_ENDPOINT_COUNT; ep++) {
    USB->EPxCSR[ep]    = USB_EP0CSR_EP0_EN |
                         USB_EP0CSR_EP0_FIFOCLR |
                         USB_EP0CSR_EP0_SEND_STALL_DONE;
    USB->EPxSENDBN[ep] = 0U;
  }

  USB->INTEN  = 0U;
  USB->INTCLR = UM32_USB_IT_ALL;
}

/**
 * @brief   Resets and disconnects the UM324xF USB controller registers.
 */
static inline void um32_usb_hw_deinit(void) {
  uint32_t ep;

  USB->INTEN = 0U;
  USB->WORKINGMODE = USB_WORKINGMODE_USB_FORCE_RST;
  um32_usb_reset_hold();
  USB->WORKINGMODE = UM32_USB_WORKINGMODE_RESET;
  um32_usb_reset_hold();

  for (ep = 0U; ep < UM32_USB_ENDPOINT_COUNT; ep++) {
    USB->EPxCSR[ep]    = USB_EP0CSR_EP0_EN | USB_EP0CSR_EP0_SEND_STALL_DONE;
    USB->EPxSENDBN[ep] = 0U;
  }

  USB->ADDR            = 0U;
  USB->EPADDR          = UM32_USB_EPADDR_RESET;
  USB->STATUSDETECTCNT = UM32_USB_STATUSDETECT_RESET;
  USB->INTCLR          = UM32_USB_IT_ALL;
}

/**
 * @brief   Re-initializes all endpoints and clears flags on a USB bus reset.
 */
static inline void um32_usb_hw_bus_reset(void) {
  uint32_t ep;

  for (ep = 0U; ep < UM32_USB_ENDPOINT_COUNT; ep++) {
    um32_usb_modify_epcsr(ep,
                          USB_EP0CSR_EP0_SEND_STALL,
                          USB_EP0CSR_EP0_EN |
                          USB_EP0CSR_EP0_FIFOCLR |
                          USB_EP0CSR_EP0_SEND_STALL_DONE);
    USB->EPxSENDBN[ep] = 0U;
  }

  USB->WORKINGMODE &= ~USB_WORKINGMODE_USB_REMOTE_WAKEUP;
  USB->INTCLR       = UM32_USB_IT_ALL;
}

#endif /* UM32_USB_H */

/** @} */
