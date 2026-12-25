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
 * @file    USBv1/hal_usb_lld.h
 * @brief   UM324xF XHAL USB subsystem low level driver header.
 *
 * @addtogroup USB
 * @{
 */

#ifndef HAL_USB_LLD_H
#define HAL_USB_LLD_H

#if HAL_USE_USB || defined(__DOXYGEN__)

#include "um32_usb.h"

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Maximum endpoint address (EP0 plus EP1..EP4).
 * @note    Each endpoint owns a single 64-byte hardware buffer shared by IN
 *          and OUT directions; assign distinct endpoint numbers to concurrent
 *          IN and OUT pipes of an interface.
 */
#define USB_MAX_ENDPOINTS                   UM32_USB_MAX_ENDPOINTS

/**
 * @brief   Status stage handling method.
 */
#define USB_EP0_STATUS_STAGE                USB_EP0_STATUS_STAGE_SW

/**
 * @brief   Address assignment mode.
 * @note    The UM324xF controller completes the @p SET_ADDRESS status stage
 *          and updates @p USB_ADDR in hardware.
 */
#define USB_SET_ADDRESS_MODE                USB_EARLY_SET_ADDRESS

/**
 * @brief   Hardware status stage acknowledge for @p SET_ADDRESS.
 */
#define USB_SET_ADDRESS_ACK_HANDLING        USB_SET_ADDRESS_ACK_HW

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    Configuration options
 * @{
 */
/**
 * @brief   USB1 driver enable switch.
 */
#if !defined(UM32_USB_USE_USB1) || defined(__DOXYGEN__)
#define UM32_USB_USE_USB1                   FALSE
#endif

/**
 * @brief   USB1 interrupt priority level setting.
 */
#if !defined(UM32_USB_USB1_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define UM32_USB_USB1_IRQ_PRIORITY          14
#endif

/**
 * @brief   Host wake-up procedure K-state duration in milliseconds (2..15).
 */
#if !defined(UM32_USB_HOST_WAKEUP_DURATION) || defined(__DOXYGEN__)
#define UM32_USB_HOST_WAKEUP_DURATION       2
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if UM32_USB_USE_USB1 && !UM32_HAS_USB
#error "USB not present in the selected device"
#endif

#if !UM32_USB_USE_USB1
#error "USB driver activated but no USB peripheral assigned"
#endif

#if UM32_USB_USE_USB1 &&                                                    \
    !CH_IRQ_IS_VALID_KERNEL_PRIORITY(UM32_USB_USB1_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to USB1"
#endif

#if !defined(UM32_USB_HANDLER)
#error "UM32_USB_HANDLER not defined"
#endif

#if !defined(UM32_USB_NUMBER)
#error "UM32_USB_NUMBER not defined"
#endif

#if UM32_USB_USE_USB1
#if defined(UM32_USB1_IS_USED)
#error "USBD1 requires USB1 but it is already used"
#else
#define UM32_USB1_IS_USED
#endif
#endif

#if (UM32_USB_HOST_WAKEUP_DURATION < 2) ||                                  \
    (UM32_USB_HOST_WAKEUP_DURATION > 15)
#error "invalid UM32_USB_HOST_WAKEUP_DURATION setting, it must be between 2 and 15"
#endif

#if !UM32_NO_INIT && (UM32_USBCLK != 48000000U)
#error "the UM324xF USBv1 driver requires an exact 48 MHz UM32_USBCLK"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   No USB-specific hardware configuration fields.
 */
#define usb_lld_config_fields

/**
 * @brief   USB low level driver fields.
 */
#define usb_lld_driver_fields                                               \
  /* Bit mask of endpoints with an armed IN packet.*/                       \
  uint8_t                      in_armed;                                    \
  /* Bit mask of endpoints with an armed OUT buffer.*/                      \
  uint8_t                      out_armed;                                   \
  /* Bit mask of expected OUT data toggles recorded at arming time.*/       \
  uint8_t                      out_toggle;                                  \
  /* EP0 one-shot STALL already queued for the current request.*/           \
  uint8_t                      ep0_stalled;                                 \
  /* Non-zero while executing inside the USB ISR handler loop.*/            \
  uint8_t                      in_handler;                                  \
  /* EP0 worker waiting on hardware SET_ADDRESS status stage completion.*/  \
  uint8_t                      setaddr_pending;                             \
  /* Hardware SETADDR flag observed for the current request.*/              \
  uint8_t                      setaddr_done;                                \
  /* Coalesced EP0CSR action bits pending commit.*/                         \
  uint32_t                     ep0_pending

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Returns the current 11-bit frame number.
 */
#define usb_lld_get_frame_number(usbp)                                      \
  ((uint16_t)(USB->CURRENTFRAMENUMBER &                                     \
              USB_CURRENTFRAMENUMBER_CURRENT_FRAME_NUMBER))

/**
 * @brief   Returns the exact size of a receive transaction.
 */
#define usb_lld_get_transaction_size(usbp, ep)                              \
  ((usbp)->epc[ep]->out_state->rxcnt)

/**
 * @brief   Connects the USB device by enabling both DP pull-up resistors.
 */
#if !defined(usb_lld_connect_bus)
#define usb_lld_connect_bus(usbp)                                           \
  do {                                                                      \
    syssts_t sts = chSysGetStatusAndLockX();                                \
    (void)(usbp);                                                           \
    USB->WORKINGMODE |= UM32_USB_DPPU_MASK;                                 \
    chSysRestoreStatusX(sts);                                               \
  } while (false)
#endif

/**
 * @brief   Disconnects the USB device by disabling both DP pull-up resistors.
 */
#if !defined(usb_lld_disconnect_bus)
#define usb_lld_disconnect_bus(usbp)                                        \
  do {                                                                      \
    syssts_t sts = chSysGetStatusAndLockX();                                \
    (void)(usbp);                                                           \
    USB->WORKINGMODE &= ~UM32_USB_DPPU_MASK;                                \
    chSysRestoreStatusX(sts);                                               \
  } while (false)
#endif

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if UM32_USB_USE_USB1 && !defined(__DOXYGEN__)
extern hal_usb_driver_c USBD1;
#endif

#if (USB_USE_CONFIGURATIONS == TRUE) && !defined(__DOXYGEN__)
extern usb_configurations_t usb_configurations;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void usb_lld_init(void);
  const hal_usb_config_t *usb_lld_setcfg(hal_usb_driver_c *usbp,
                                         const hal_usb_config_t *config);
  const hal_usb_config_t *usb_lld_selcfg(hal_usb_driver_c *usbp,
                                         unsigned cfgnum);
  msg_t usb_lld_start(hal_usb_driver_c *usbp);
  void usb_lld_stop(hal_usb_driver_c *usbp);
  void usb_lld_reset(hal_usb_driver_c *usbp);
  void usb_lld_set_address(hal_usb_driver_c *usbp);
  void usb_lld_wakeup_host(hal_usb_driver_c *usbp);
  void usb_lld_init_endpoint(hal_usb_driver_c *usbp, usbep_t ep);
  void usb_lld_disable_endpoints(hal_usb_driver_c *usbp);
  usbepstatus_t usb_lld_get_status_in(hal_usb_driver_c *usbp, usbep_t ep);
  usbepstatus_t usb_lld_get_status_out(hal_usb_driver_c *usbp, usbep_t ep);
  void usb_lld_read_setup(hal_usb_driver_c *usbp, usbep_t ep, uint8_t *buf);
  void usb_lld_start_out(hal_usb_driver_c *usbp, usbep_t ep);
  void usb_lld_start_in(hal_usb_driver_c *usbp, usbep_t ep);
  void usb_lld_stall_out(hal_usb_driver_c *usbp, usbep_t ep);
  void usb_lld_stall_in(hal_usb_driver_c *usbp, usbep_t ep);
  void usb_lld_clear_out(hal_usb_driver_c *usbp, usbep_t ep);
  void usb_lld_clear_in(hal_usb_driver_c *usbp, usbep_t ep);
  void usb_lld_serve_interrupt(hal_usb_driver_c *usbp);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_USB */

#endif /* HAL_USB_LLD_H */

/** @} */
