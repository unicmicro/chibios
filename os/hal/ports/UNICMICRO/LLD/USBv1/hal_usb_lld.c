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
 * @file    USBv1/hal_usb_lld.c
 * @brief   UM324xF USB subsystem low level driver source.
 *
 * @addtogroup USB
 * @{
 */

#include "hal.h"

#if HAL_USE_USB || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   USB1 driver identifier.
 */
#if UM32_USB_USE_USB1 || defined(__DOXYGEN__)
USBDriver USBD1;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   EP0 IN and OUT state structures.
 */
static USBInEndpointState ep0_in_state;
static USBOutEndpointState ep0_out_state;

/**
 * @brief   EP0 initialization structure.
 */
static const USBEndpointConfig ep0config = {
  USB_EP_MODE_TYPE_CTRL,
  _usb_ep0setup,
  _usb_ep0in,
  _usb_ep0out,
  0x40U,
  0x40U,
  &ep0_in_state,
  &ep0_out_state,
  1U,
  NULL
};

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Records the expected OUT toggle bit for endpoint @p ep.
 */
static void set_recorded_toggle(USBDriver *usbp, uint32_t ep, uint8_t toggle) {
  uint8_t bit;

  bit = UM32_USB_EP_BIT(ep);
  if (toggle != 0U) {
    usbp->out_toggle |= bit;
  }
  else {
    usbp->out_toggle &= (uint8_t)~bit;
  }
}

/**
 * @brief   Returns the recorded OUT toggle bit for endpoint @p ep.
 */
static uint8_t get_recorded_toggle(const USBDriver *usbp, uint32_t ep) {

  return ((usbp->out_toggle & UM32_USB_EP_BIT(ep)) != 0U) ? 1U : 0U;
}

/**
 * @brief   Writes pending EP0 action bits to @p EP0CSR in one store.
 */
static void ep0_commit(USBDriver *usbp) {
  uint32_t bits;

  bits = usbp->ep0_pending;
  if (bits != 0U) {
    usbp->ep0_pending = 0U;
    um32_usb_modify_epcsr(0U, 0U, bits);
  }
}

/**
 * @brief   Queues EP0 action bits, committing immediately outside the ISR.
 */
static void ep0_queue(USBDriver *usbp, uint32_t bits) {

  usbp->ep0_pending |= bits;
  if (usbp->in_handler == 0U) {
    ep0_commit(usbp);
  }
}

/**
 * @brief   Clamps IN maximum packet size to the 64-byte hardware limit.
 */
static size_t ep_in_maxsize(const USBDriver *usbp, uint32_t ep) {
  size_t mps;

  mps = (size_t)usbp->epc[ep]->in_maxsize;
  if ((mps == 0U) || (mps > UM32_USB_MAX_PACKET_SIZE)) {
    return UM32_USB_MAX_PACKET_SIZE;
  }

  return mps;
}

/**
 * @brief   Clamps OUT maximum packet size to the 64-byte hardware limit.
 */
static size_t ep_out_maxsize(const USBDriver *usbp, uint32_t ep) {
  size_t mps;

  mps = (size_t)usbp->epc[ep]->out_maxsize;
  if ((mps == 0U) || (mps > UM32_USB_MAX_PACKET_SIZE)) {
    return UM32_USB_MAX_PACKET_SIZE;
  }

  return mps;
}

/**
 * @brief   Loads and arms the next IN packet on endpoint @p ep.
 */
static void transmit_packet(USBDriver *usbp, uint32_t ep) {
  USBInEndpointState *isp;
  size_t len;
  size_t mps;

  isp = usbp->epc[ep]->in_state;
  len = isp->txsize - isp->txcnt;
  mps = ep_in_maxsize(usbp, ep);
  if (len > mps) {
    len = mps;
  }
  if (len > 0U) {
    um32_usb_write_pma(ep, isp->txbuf + isp->txcnt, len);
  }
  isp->txlast = len;

  /* Zero length sends a ZLP; DATA_START also clears RECEIVED_ACK.*/
  USB->EPxSENDBN[ep] = (uint32_t)len;
  usbp->in_armed |= UM32_USB_EP_BIT(ep);

  if (ep != 0U) {
    um32_usb_modify_epcsr(ep, 0U, USB_EP0CSR_EP0_DATA_START);
  }
  else {
    ep0_queue(usbp, USB_EP0CSR_EP0_DATA_START);
  }
}

/**
 * @brief   Handles host ACK completion of an IN packet on endpoint @p ep.
 */
static void in_done(USBDriver *usbp, uint32_t ep) {
  USBInEndpointState *isp;

  isp = usbp->epc[ep]->in_state;
  isp->txcnt += isp->txlast;
  if (isp->txcnt < isp->txsize) {
    transmit_packet(usbp, ep);
  }
  else {
    usbp->in_armed &= (uint8_t)~UM32_USB_EP_BIT(ep);
    _usb_isr_invoke_in_cb(usbp, (usbep_t)ep);
  }
}

/**
 * @brief   Drains a received OUT packet of @p count bytes on endpoint @p ep.
 */
static void out_done(USBDriver *usbp, uint32_t ep, uint32_t count) {
  USBOutEndpointState *osp;
  size_t len;

  osp = usbp->epc[ep]->out_state;
  len = (size_t)count;
  if (len > (osp->rxsize - osp->rxcnt)) {
    len = osp->rxsize - osp->rxcnt;
  }
  if ((len > 0U) && (osp->rxbuf != NULL)) {
    um32_usb_read_pma(ep, osp->rxbuf + osp->rxcnt, len);
  }
  osp->rxcnt += len;

  /* Clear EPx_OUT before re-arming RECEIVED_DONE.*/
  USB->INTCLR = UM32_USB_IT_EP_OUT(ep);

  if (ep == 0U) {
    ep0_queue(usbp, USB_EP0CSR_EP0_RECEIVED_DONE);
  }

  if (((size_t)count < ep_out_maxsize(usbp, ep)) ||
      (osp->rxcnt >= osp->rxsize)) {
    usbp->out_armed &= (uint8_t)~UM32_USB_EP_BIT(ep);
    _usb_isr_invoke_out_cb(usbp, (usbep_t)ep);
  }
  else {
    set_recorded_toggle(usbp, ep, um32_usb_get_out_toggle(ep));
    if (ep != 0U) {
      um32_usb_modify_epcsr(ep, 0U, USB_EP0CSR_EP0_RECEIVED_DONE);
    }
  }
}

/**
 * @brief   Handles arrival of a new SETUP packet on EP0.
 */
static void setup_received(USBDriver *usbp) {

  if ((usbp->in_armed & UM32_USB_EP_BIT(0U)) != 0U) {
    USB->EPxSENDBN[0U] = 0U;
  }
  usbp->in_armed        &= (uint8_t)~UM32_USB_EP_BIT(0U);
  usbp->out_armed       &= (uint8_t)~UM32_USB_EP_BIT(0U);
  usbp->ep0_stalled      = 0U;
  usbp->setaddr_pending  = 0U;
  usbp->setaddr_done     = 0U;
  usbp->ep0_pending      = 0U;

  _usb_isr_invoke_setup_cb(usbp, 0U);
}

/**
 * @brief   Aborts armed hardware transfers prior to USB suspend handling.
 */
static void withdraw_transfers(USBDriver *usbp) {
  uint32_t ep;

  for (ep = 0U; ep <= USB_MAX_ENDPOINTS; ep++) {
    if ((usbp->in_armed & UM32_USB_EP_BIT(ep)) != 0U) {
      USB->EPxSENDBN[ep] = 0U;
    }
  }
  usbp->in_armed        = 0U;
  usbp->out_armed       = 0U;
  usbp->setaddr_pending = 0U;
  usbp->setaddr_done    = 0U;
  usbp->ep0_pending     = 0U;
}

/**
 * @brief   Stalls endpoint @p ep.
 */
static void stall_endpoint(USBDriver *usbp, uint32_t ep) {

  if (ep == 0U) {
    if (usbp->ep0_stalled == 0U) {
      uint32_t bits;

      bits = USB_EP0CSR_EP0_SEND_STALL;
      if ((usbp->in_armed & UM32_USB_EP_BIT(0U)) != 0U) {
        USB->EPxSENDBN[0U] = 0U;
      }
      usbp->in_armed        &= (uint8_t)~UM32_USB_EP_BIT(0U);
      usbp->out_armed       &= (uint8_t)~UM32_USB_EP_BIT(0U);
      usbp->ep0_stalled      = 1U;
      usbp->setaddr_pending  = 0U;
      usbp->ep0_pending      = 0U;

      if ((USB->EPxCSR[0U] & USB_EP0CSR_EP0_SEND_STALL_DONE) != 0U) {
        bits |= USB_EP0CSR_EP0_SEND_STALL_DONE;
      }
      ep0_queue(usbp, bits);
    }
  }
  else if (ep <= USB_MAX_ENDPOINTS) {
    uint32_t set_bits;

    set_bits = USB_EP0CSR_EP0_SEND_STALL;
    if ((USB->EPxCSR[ep] & USB_EP0CSR_EP0_SEND_STALL_DONE) != 0U) {
      set_bits |= USB_EP0CSR_EP0_SEND_STALL_DONE;
    }
    um32_usb_modify_epcsr(ep, 0U, set_bits);
  }
}

/**
 * @brief   Shared USB interrupt service routine.
 */
static void usb_serve_interrupt(USBDriver *usbp) {
  uint32_t istr;
  uint32_t ack;
  uint32_t ep;
  uint32_t work;

  usbp->in_handler = 1U;

  do {
    /* Snapshot and clear all flags except EPx_OUT and SUDAV.*/
    istr = USB->INTSTATRAW;
    USB->INTCLR = istr & ~UM32_USB_IT_KEEP;
    work = 0U;

    if ((istr & USB_INTSTATRAW_BUS_RESET_RAW) != 0U) {
      _usb_reset(usbp);
      work = 1U;
    }
    else {
      if ((istr & USB_INTSTATRAW_SUSPEND_RAW) != 0U) {
        withdraw_transfers(usbp);
        _usb_suspend(usbp);
      }
      if ((istr & USB_INTSTATRAW_RESUME_RAW) != 0U) {
        USB->WORKINGMODE &= ~USB_WORKINGMODE_USB_REMOTE_WAKEUP;
        _usb_wakeup(usbp);
      }
      if ((istr & USB_INTSTATRAW_SOF_RAW) != 0U) {
        _usb_isr_invoke_sof_cb(usbp);
      }
      if ((istr & USB_INTSTATRAW_SETADDR_RAW) != 0U) {
        usbp->setaddr_done = 1U;
      }
      if ((usbp->setaddr_pending != 0U) && (usbp->setaddr_done != 0U)) {
        usbp->setaddr_pending = 0U;
        usbp->setaddr_done    = 0U;
        in_done(usbp, 0U);
        work = 1U;
      }

      for (ep = 0U; ep <= USB_MAX_ENDPOINTS; ep++) {
        if (usbp->epc[ep] == NULL) {
          continue;
        }
        ack = istr & UM32_USB_IT_EP_ACK(ep);

        /* 1. SETUP packet on EP0 once both SUDAV and EP0_ACK are present.*/
        if ((ep == 0U) &&
            ((istr & USB_INTSTATRAW_SUDAV_RAW) != 0U) &&
            (ack != 0U)) {
          USB->INTCLR = USB_INTCLR_SUDAV_CLR;
          setup_received(usbp);
          ack  = 0U;
          work = 1U;
        }

        /* 2. Host ACK of an armed IN packet.*/
        if ((ack != 0U) &&
            ((usbp->in_armed & UM32_USB_EP_BIT(ep)) != 0U) &&
            ((USB->EPxCSR[ep] & USB_EP0CSR_EP0_RECEIVED_ACK) != 0U)) {
          in_done(usbp, ep);
          ack  = 0U;
          work = 1U;
        }

        /* 3. Received OUT packet or zero-length OUT packet.*/
        if ((usbp->out_armed & UM32_USB_EP_BIT(ep)) != 0U) {
          uint8_t cur_toggle;
          uint8_t rec_toggle;

          cur_toggle = um32_usb_get_out_toggle(ep);
          rec_toggle = get_recorded_toggle(usbp, ep);
          if (((USB->INTSTATRAW & UM32_USB_IT_EP_OUT(ep)) != 0U) &&
              ((ep != 0U) || (cur_toggle != rec_toggle))) {
            uint32_t rxbytes;

            rxbytes = USB->EPxCSR[ep] & USB_EP0CSR_EP0_RECEIVED_BYTE;
            out_done(usbp, ep, rxbytes);
            work = 1U;
          }
          else if ((ack != 0U) && (cur_toggle != rec_toggle)) {
            out_done(usbp, ep, 0U);
            work = 1U;
          }
        }
      }
    }

    ep0_commit(usbp);
  } while (work != 0U);

  usbp->in_handler = 0U;

  if ((USB->INTSTATRAW & USB->INTEN) != 0U) {
    nvicSetPending(UM32_USB_NUMBER);
  }
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if UM32_USB_USE_USB1 || defined(__DOXYGEN__)
/**
 * @brief   USB interrupt handler.
 *
 * @isr
 */
OSAL_IRQ_HANDLER(UM32_USB_HANDLER) {

  OSAL_IRQ_PROLOGUE();

  usb_serve_interrupt(&USBD1);

  OSAL_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level USB driver initialization.
 *
 * @notapi
 */
void usb_lld_init(void) {

#if UM32_USB_USE_USB1
  usbObjectInit(&USBD1);
  USBD1.in_armed        = 0U;
  USBD1.out_armed       = 0U;
  USBD1.out_toggle      = 0U;
  USBD1.ep0_stalled     = 0U;
  USBD1.in_handler      = 0U;
  USBD1.setaddr_pending = 0U;
  USBD1.setaddr_done    = 0U;
  USBD1.ep0_pending     = 0U;
#endif
}

/**
 * @brief   Configures and activates the USB peripheral.
 *
 * @param[in] usbp      pointer to the @p USBDriver object
 *
 * @notapi
 */
void usb_lld_start(USBDriver *usbp) {
  uint32_t inten;

  if (usbp->state == USB_STOP) {
#if UM32_USB_USE_USB1
    if (&USBD1 == usbp) {
      rcmEnableUSB();
      rcmResetUSB();
      um32_usb_reset_hold();

      usbp->in_armed        = 0U;
      usbp->out_armed       = 0U;
      usbp->out_toggle      = 0U;
      usbp->ep0_stalled     = 0U;
      usbp->in_handler      = 0U;
      usbp->setaddr_pending = 0U;
      usbp->setaddr_done    = 0U;
      usbp->ep0_pending     = 0U;

      um32_usb_hw_init();
      nvicEnableVector(UM32_USB_NUMBER, UM32_USB_USB1_IRQ_PRIORITY);
    }
#endif
  }

  inten = UM32_USB_IT_ENABLED;
  if (usbp->config->sof_cb != NULL) {
    inten |= USB_INTEN_SOF_EN;
  }
  USB->INTEN = inten;
}

/**
 * @brief   Deactivates the USB peripheral.
 *
 * @param[in] usbp      pointer to the @p USBDriver object
 *
 * @notapi
 */
void usb_lld_stop(USBDriver *usbp) {

  if (usbp->state != USB_STOP) {
#if UM32_USB_USE_USB1
    if (&USBD1 == usbp) {
      nvicDisableVector(UM32_USB_NUMBER);
      um32_usb_hw_deinit();
      rcmResetUSB();
      rcmDisableUSB();
    }
#endif
  }
}

/**
 * @brief   USB low level reset routine.
 *
 * @param[in] usbp      pointer to the @p USBDriver object
 *
 * @notapi
 */
void usb_lld_reset(USBDriver *usbp) {

  usbp->in_armed        = 0U;
  usbp->out_armed       = 0U;
  usbp->out_toggle      = 0U;
  usbp->ep0_stalled     = 0U;
  usbp->setaddr_pending = 0U;
  usbp->setaddr_done    = 0U;
  usbp->ep0_pending     = 0U;

  um32_usb_hw_bus_reset();

  usbp->epc[0] = &ep0config;
  usb_lld_init_endpoint(usbp, 0U);
}

/**
 * @brief   Sets the USB address.
 * @note    The controller updates @p USB_ADDR in hardware upon completing
 *          @p SET_ADDRESS.
 *
 * @param[in] usbp      pointer to the @p USBDriver object
 *
 * @notapi
 */
void usb_lld_set_address(USBDriver *usbp) {

  (void)usbp;
}

/**
 * @brief   Drives remote wake-up K signaling on the USB bus.
 *
 * @param[in] usbp      pointer to the @p USBDriver object
 *
 * @notapi
 */
void usb_lld_wakeup_host(USBDriver *usbp) {

  (void)usbp;

  osalSysLock();
  USB->WORKINGMODE = (USB->WORKINGMODE & ~USB_WORKINGMODE_USB_SUSPEND) |
                     USB_WORKINGMODE_USB_REMOTE_WAKEUP;
  osalSysUnlock();
  osalThreadSleepMilliseconds(UM32_USB_HOST_WAKEUP_DURATION);
  osalSysLock();
  USB->WORKINGMODE &= ~USB_WORKINGMODE_USB_REMOTE_WAKEUP;
  osalSysUnlock();
}

/**
 * @brief   Enables an endpoint.
 *
 * @param[in] usbp      pointer to the @p USBDriver object
 * @param[in] ep        endpoint number
 *
 * @notapi
 */
void usb_lld_init_endpoint(USBDriver *usbp, usbep_t ep) {
  uint32_t n;

  n = (uint32_t)ep;
  usbp->in_armed  &= (uint8_t)~UM32_USB_EP_BIT(n);
  usbp->out_armed &= (uint8_t)~UM32_USB_EP_BIT(n);
  if (n == 0U) {
    usbp->ep0_stalled     = 0U;
    usbp->setaddr_pending = 0U;
    usbp->setaddr_done    = 0U;
    usbp->ep0_pending     = 0U;
  }
  else if ((USB->EPxCSR[n] & USB_EP0CSR_EP0_SEND_STALL) != 0U) {
    um32_usb_modify_epcsr(n, USB_EP0CSR_EP0_SEND_STALL, 0U);
  }

  USB->EPxSENDBN[n] = 0U;
  USB->INTCLR = UM32_USB_IT_EP_OUT(n) | UM32_USB_IT_EP_ACK(n);
  um32_usb_modify_epcsr(n, 0U, USB_EP0CSR_EP0_EN);
}

/**
 * @brief   Disables all active endpoints except endpoint zero.
 * @note    Endpoints remain enabled in hardware so they answer tokens with
 *          NAK rather than causing bus timeouts.
 *
 * @param[in] usbp      pointer to the @p USBDriver object
 *
 * @notapi
 */
void usb_lld_disable_endpoints(USBDriver *usbp) {
  uint32_t ep;

  for (ep = 1U; ep <= USB_MAX_ENDPOINTS; ep++) {
    usbp->in_armed  &= (uint8_t)~UM32_USB_EP_BIT(ep);
    usbp->out_armed &= (uint8_t)~UM32_USB_EP_BIT(ep);
    USB->EPxSENDBN[ep] = 0U;
  }
}

/**
 * @brief   Returns the status of an OUT endpoint.
 *
 * @param[in] usbp      pointer to the @p USBDriver object
 * @param[in] ep        endpoint number
 * @return              The endpoint status.
 *
 * @notapi
 */
usbepstatus_t usb_lld_get_status_out(USBDriver *usbp, usbep_t ep) {

  if ((ep > USB_MAX_ENDPOINTS) || (usbp->epc[ep] == NULL)) {
    return EP_STATUS_DISABLED;
  }
  if ((ep != 0U) && ((USB->EPxCSR[ep] & USB_EP0CSR_EP0_SEND_STALL) != 0U)) {
    return EP_STATUS_STALLED;
  }

  return EP_STATUS_ACTIVE;
}

/**
 * @brief   Returns the status of an IN endpoint.
 *
 * @param[in] usbp      pointer to the @p USBDriver object
 * @param[in] ep        endpoint number
 * @return              The endpoint status.
 *
 * @notapi
 */
usbepstatus_t usb_lld_get_status_in(USBDriver *usbp, usbep_t ep) {

  return usb_lld_get_status_out(usbp, ep);
}

/**
 * @brief   Reads a setup packet from the dedicated setup registers.
 *
 * @param[in] usbp      pointer to the @p USBDriver object
 * @param[in] ep        endpoint number
 * @param[out] buf      buffer where to copy the 8-byte packet data
 *
 * @notapi
 */
void usb_lld_read_setup(USBDriver *usbp, usbep_t ep, uint8_t *buf) {

  (void)usbp;
  (void)ep;
  um32_usb_read_setup_regs(buf);
}

/**
 * @brief   Starts a receive operation on an OUT endpoint.
 *
 * @param[in] usbp      pointer to the @p USBDriver object
 * @param[in] ep        endpoint number
 *
 * @notapi
 */
void usb_lld_start_out(USBDriver *usbp, usbep_t ep) {
  uint32_t n;
  syssts_t sts;

  n = (uint32_t)ep;
  usbp->epc[n]->out_state->rxcnt = 0U;

  sts = osalSysGetStatusAndLockX();

  set_recorded_toggle(usbp, n, um32_usb_get_out_toggle(n));
  usbp->out_armed |= UM32_USB_EP_BIT(n);

  if (n == 0U) {
    if (usbp->ep0state == USB_EP0_OUT_RX) {
      /* OUT data stage after SETUP always starts on DATA1.*/
      set_recorded_toggle(usbp, 0U, 1U);
    }
    else {
      ep0_queue(usbp, USB_EP0CSR_EP0_RECEIVED_DONE);
    }
  }
  else if ((USB->INTSTATRAW & UM32_USB_IT_EP_OUT(n)) != 0U) {
    nvicSetPending(UM32_USB_NUMBER);
  }
  else {
    um32_usb_modify_epcsr(n, 0U, USB_EP0CSR_EP0_RECEIVED_DONE);
  }

  osalSysRestoreStatusX(sts);
}

/**
 * @brief   Starts a transmit operation on an IN endpoint.
 *
 * @param[in] usbp      pointer to the @p USBDriver object
 * @param[in] ep        endpoint number
 *
 * @notapi
 */
void usb_lld_start_in(USBDriver *usbp, usbep_t ep) {
  USBInEndpointState *isp;
  syssts_t sts;

  isp = usbp->epc[ep]->in_state;
  isp->txcnt = 0U;

  sts = osalSysGetStatusAndLockX();

  if ((ep == 0U) &&
      (usbp->ep0state == USB_EP0_IN_SENDING_STS) &&
      (isp->txsize == 0U) &&
      (usbp->setup[0] == (USB_RTYPE_DIR_HOST2DEV |
                          USB_RTYPE_TYPE_STD |
                          USB_RTYPE_RECIPIENT_DEVICE)) &&
      (usbp->setup[1] == USB_REQ_SET_ADDRESS)) {
    /* Hardware sends the SET_ADDRESS status ZLP and updates USB_ADDR.*/
    isp->txlast = 0U;
    usbp->setaddr_pending = 1U;
    if ((usbp->setaddr_done != 0U) ||
        ((USB->INTSTATRAW & USB_INTSTATRAW_SETADDR_RAW) != 0U)) {
      nvicSetPending(UM32_USB_NUMBER);
    }
  }
  else {
    transmit_packet(usbp, (uint32_t)ep);
  }

  osalSysRestoreStatusX(sts);
}

/**
 * @brief   Brings an OUT endpoint into the stalled state.
 *
 * @param[in] usbp      pointer to the @p USBDriver object
 * @param[in] ep        endpoint number
 *
 * @notapi
 */
void usb_lld_stall_out(USBDriver *usbp, usbep_t ep) {
  syssts_t sts;

  sts = osalSysGetStatusAndLockX();
  stall_endpoint(usbp, (uint32_t)ep);
  osalSysRestoreStatusX(sts);
}

/**
 * @brief   Brings an IN endpoint into the stalled state.
 *
 * @param[in] usbp      pointer to the @p USBDriver object
 * @param[in] ep        endpoint number
 *
 * @notapi
 */
void usb_lld_stall_in(USBDriver *usbp, usbep_t ep) {
  syssts_t sts;

  sts = osalSysGetStatusAndLockX();
  stall_endpoint(usbp, (uint32_t)ep);
  osalSysRestoreStatusX(sts);
}

/**
 * @brief   Clears stall on an OUT endpoint and resets its toggle to DATA0.
 *
 * @param[in] usbp      pointer to the @p USBDriver object
 * @param[in] ep        endpoint number
 *
 * @notapi
 */
void usb_lld_clear_out(USBDriver *usbp, usbep_t ep) {
  uint32_t clear_bits;
  uint32_t set_bits;

  if ((ep == 0U) || (ep > USB_MAX_ENDPOINTS)) {
    return;
  }

  clear_bits = USB_EP0CSR_EP0_SEND_STALL | USB_EP0CSR_EP0_OUT_TOGGLE_WANT;
  set_bits   = USB_EP0CSR_EP0_OUT_TOGGLE_CTRL_En;
  if ((USB->EPxCSR[ep] & USB_EP0CSR_EP0_SEND_STALL_DONE) != 0U) {
    set_bits |= USB_EP0CSR_EP0_SEND_STALL_DONE;
  }
  um32_usb_modify_epcsr((uint32_t)ep, clear_bits, set_bits);

  if ((usbp->receiving & (uint16_t)(1U << (unsigned)ep)) != 0U) {
    set_recorded_toggle(usbp, (uint32_t)ep, 0U);
  }
  else {
    usbp->out_armed &= (uint8_t)~UM32_USB_EP_BIT(ep);
  }
}

/**
 * @brief   Clears stall on an IN endpoint and resets its toggle to DATA0.
 *
 * @param[in] usbp      pointer to the @p USBDriver object
 * @param[in] ep        endpoint number
 *
 * @notapi
 */
void usb_lld_clear_in(USBDriver *usbp, usbep_t ep) {
  uint32_t clear_bits;
  uint32_t set_bits;

  if ((ep == 0U) || (ep > USB_MAX_ENDPOINTS)) {
    return;
  }

  clear_bits = USB_EP0CSR_EP0_SEND_STALL | USB_EP0CSR_EP0_IN_TOGGLE_VALUE;
  set_bits   = USB_EP0CSR_EP0_IN_TOGGLE_CTRL_EN;
  if ((USB->EPxCSR[ep] & USB_EP0CSR_EP0_SEND_STALL_DONE) != 0U) {
    set_bits |= USB_EP0CSR_EP0_SEND_STALL_DONE;
  }
  um32_usb_modify_epcsr((uint32_t)ep, clear_bits, set_bits);

  if ((usbp->transmitting & (uint16_t)(1U << (unsigned)ep)) == 0U) {
    usbp->in_armed &= (uint8_t)~UM32_USB_EP_BIT(ep);
    USB->EPxSENDBN[ep] = 0U;
  }
}

#endif /* HAL_USE_USB */

/** @} */
