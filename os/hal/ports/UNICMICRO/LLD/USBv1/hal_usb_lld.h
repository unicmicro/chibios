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
 * @brief   UM324xF USB subsystem low level driver header.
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
    !OSAL_IRQ_IS_VALID_PRIORITY(UM32_USB_USB1_IRQ_PRIORITY)
#error "Invalid IRQ priority assigned to USB1"
#endif

#if !defined(UM32_USB_HANDLER)
#error "UM32_USB_HANDLER not defined"
#endif

#if !defined(UM32_USB_NUMBER)
#error "UM32_USB_NUMBER not defined"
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
 * @brief   Type of an IN endpoint state structure.
 */
typedef struct {
  /**
   * @brief   Requested transmit transfer size.
   */
  size_t                        txsize;
  /**
   * @brief   Transmitted bytes so far.
   */
  size_t                        txcnt;
  /**
   * @brief   Pointer to the transmission linear buffer.
   */
  const uint8_t                 *txbuf;
#if (USB_USE_WAIT == TRUE) || defined(__DOXYGEN__)
  /**
   * @brief   Waiting thread.
   */
  thread_reference_t            thread;
#endif
  /* End of the mandatory fields.*/
  /**
   * @brief   Size of the packet currently loaded in hardware.
   */
  size_t                        txlast;
} USBInEndpointState;

/**
 * @brief   Type of an OUT endpoint state structure.
 */
typedef struct {
  /**
   * @brief   Requested receive transfer size.
   */
  size_t                        rxsize;
  /**
   * @brief   Received bytes so far.
   */
  size_t                        rxcnt;
  /**
   * @brief   Pointer to the receive linear buffer.
   */
  uint8_t                       *rxbuf;
#if (USB_USE_WAIT == TRUE) || defined(__DOXYGEN__)
  /**
   * @brief   Waiting thread.
   */
  thread_reference_t            thread;
#endif
  /* End of the mandatory fields.*/
} USBOutEndpointState;

/**
 * @brief   Type of an USB endpoint configuration structure.
 */
typedef struct {
  /**
   * @brief   Type and mode of the endpoint.
   */
  uint32_t                      ep_mode;
  /**
   * @brief   Setup packet notification callback.
   */
  usbepcallback_t               setup_cb;
  /**
   * @brief   IN endpoint notification callback.
   */
  usbepcallback_t               in_cb;
  /**
   * @brief   OUT endpoint notification callback.
   */
  usbepcallback_t               out_cb;
  /**
   * @brief   IN endpoint maximum packet size (up to 64 bytes).
   */
  uint16_t                      in_maxsize;
  /**
   * @brief   OUT endpoint maximum packet size (up to 64 bytes).
   */
  uint16_t                      out_maxsize;
  /**
   * @brief   @p USBInEndpointState associated to the IN endpoint.
   */
  USBInEndpointState            *in_state;
  /**
   * @brief   @p USBOutEndpointState associated to the OUT endpoint.
   */
  USBOutEndpointState           *out_state;
  /* End of the mandatory fields.*/
  /**
   * @brief   Number of endpoint packet buffers (reserved, set to 1).
   */
  uint16_t                      ep_buffers;
  /**
   * @brief   Optional setup packet buffer pointer (unused by hardware).
   */
  uint8_t                       *setup_buf;
} USBEndpointConfig;

/**
 * @brief   Type of an USB driver configuration structure.
 */
typedef struct {
  /**
   * @brief   USB events callback.
   */
  usbeventcb_t                  event_cb;
  /**
   * @brief   Device GET_DESCRIPTOR request callback.
   */
  usbgetdescriptor_t            get_descriptor_cb;
#if (USB_USE_EP0_THREAD == FALSE) || defined(__DOXYGEN__)
  /**
   * @brief   Requests hook callback.
   */
  usbreqhandler_t               requests_hook_cb;
#endif
  /**
   * @brief   Start Of Frame callback.
   */
  usbcallback_t                 sof_cb;
  /* End of the mandatory fields.*/
} USBConfig;

/**
 * @brief   Structure representing an USB driver.
 */
struct USBDriver {
  /**
   * @brief   Driver state.
   */
  usbstate_t                    state;
  /**
   * @brief   Current configuration data.
   */
  const USBConfig               *config;
  /**
   * @brief   Bit map of the transmitting IN endpoints.
   */
  uint16_t                      transmitting;
  /**
   * @brief   Bit map of the receiving OUT endpoints.
   */
  uint16_t                      receiving;
  /**
   * @brief   Active endpoints configurations.
   */
  const USBEndpointConfig       *epc[USB_MAX_ENDPOINTS + 1U];
  /**
   * @brief   Application-defined fields, one per IN endpoint (1..4).
   */
  void                          *in_params[USB_MAX_ENDPOINTS];
  /**
   * @brief   Application-defined fields, one per OUT endpoint (1..4).
   */
  void                          *out_params[USB_MAX_ENDPOINTS];
  /**
   * @brief   Endpoint 0 state.
   */
  usbep0state_t                 ep0state;
  /**
   * @brief   Next position in the buffer to be transferred through EP0.
   */
  uint8_t                       *ep0next;
  /**
   * @brief   Number of bytes yet to be transferred through EP0.
   */
  size_t                        ep0n;
  /**
   * @brief   Endpoint 0 end transaction callback.
   */
  usbcallback_t                 ep0endcb;
#if (USB_USE_EP0_THREAD == TRUE) || defined(__DOXYGEN__)
  /**
   * @brief   Waiting thread for EP0 operations.
   */
  thread_reference_t            ep0thread;
  /**
   * @brief   Current EP0 sequence number.
   */
  uint8_t                       ep0seq;
  /**
   * @brief   EP0 sequence number owned by the worker thread.
   */
  uint8_t                       ep0rseq;
  /**
   * @brief   Pending setup notification for the worker thread.
   */
  uint8_t                       ep0setup;
  /**
   * @brief   Pending reset notification for the worker thread.
   */
  uint8_t                       ep0reset;
#endif
  /**
   * @brief   Setup packet buffer.
   */
  uint8_t                       setup[8];
  /**
   * @brief   Current USB device status.
   */
  uint16_t                      status;
  /**
   * @brief   Assigned USB address.
   */
  uint8_t                       address;
  /**
   * @brief   Current USB device configuration.
   */
  uint8_t                       configuration;
  /**
   * @brief   State of the driver when a suspend happened.
   */
  usbstate_t                    saved_state;
#if defined(USB_DRIVER_EXT_FIELDS)
  USB_DRIVER_EXT_FIELDS
#endif
  /* End of the mandatory fields.*/
  /**
   * @brief   Bit mask of endpoints with an armed IN packet.
   */
  uint8_t                       in_armed;
  /**
   * @brief   Bit mask of endpoints with an armed OUT buffer.
   */
  uint8_t                       out_armed;
  /**
   * @brief   Bit mask of expected OUT data toggles recorded at arming time.
   */
  uint8_t                       out_toggle;
  /**
   * @brief   EP0 one-shot STALL already queued for the current request.
   */
  uint8_t                       ep0_stalled;
  /**
   * @brief   Non-zero while executing inside the USB ISR handler loop.
   */
  uint8_t                       in_handler;
  /**
   * @brief   EP0 worker thread waiting on hardware @p SET_ADDRESS completion.
   */
  uint8_t                       setaddr_pending;
  /**
   * @brief   Hardware @p SETADDR flag observed for the current request.
   */
  uint8_t                       setaddr_done;
  /**
   * @brief   Coalesced @p EP0CSR action bits pending commit.
   */
  uint32_t                      ep0_pending;
};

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
    syssts_t sts = osalSysGetStatusAndLockX();                              \
    (void)(usbp);                                                           \
    USB->WORKINGMODE |= UM32_USB_DPPU_MASK;                                 \
    osalSysRestoreStatusX(sts);                                             \
  } while (false)
#endif

/**
 * @brief   Disconnects the USB device by disabling both DP pull-up resistors.
 */
#if !defined(usb_lld_disconnect_bus)
#define usb_lld_disconnect_bus(usbp)                                        \
  do {                                                                      \
    syssts_t sts = osalSysGetStatusAndLockX();                              \
    (void)(usbp);                                                           \
    USB->WORKINGMODE &= ~UM32_USB_DPPU_MASK;                                \
    osalSysRestoreStatusX(sts);                                             \
  } while (false)
#endif

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if UM32_USB_USE_USB1 && !defined(__DOXYGEN__)
extern USBDriver USBD1;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void usb_lld_init(void);
  void usb_lld_start(USBDriver *usbp);
  void usb_lld_stop(USBDriver *usbp);
  void usb_lld_reset(USBDriver *usbp);
  void usb_lld_set_address(USBDriver *usbp);
  void usb_lld_wakeup_host(USBDriver *usbp);
  void usb_lld_init_endpoint(USBDriver *usbp, usbep_t ep);
  void usb_lld_disable_endpoints(USBDriver *usbp);
  usbepstatus_t usb_lld_get_status_in(USBDriver *usbp, usbep_t ep);
  usbepstatus_t usb_lld_get_status_out(USBDriver *usbp, usbep_t ep);
  void usb_lld_read_setup(USBDriver *usbp, usbep_t ep, uint8_t *buf);
  void usb_lld_start_out(USBDriver *usbp, usbep_t ep);
  void usb_lld_start_in(USBDriver *usbp, usbep_t ep);
  void usb_lld_stall_out(USBDriver *usbp, usbep_t ep);
  void usb_lld_stall_in(USBDriver *usbp, usbep_t ep);
  void usb_lld_clear_out(USBDriver *usbp, usbep_t ep);
  void usb_lld_clear_in(USBDriver *usbp, usbep_t ep);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_USB */

#endif /* HAL_USB_LLD_H */

/** @} */
