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
 * @file    EFLv1/hal_efl_lld.c
 * @brief   UM324xF Embedded Flash subsystem low level driver source.
 *
 * @addtogroup HAL_EFL
 * @{
 */

#include <string.h>

#include "hal.h"

#if (HAL_USE_EFL == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   EFLD1 driver identifier.
 */
#if (UM32_EFL_USE_EFC1 == TRUE) || defined(__DOXYGEN__)
hal_efl_driver_c EFLD1;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   UM324xF internal 512 KiB Flash descriptor (64 x 8 KiB pages).
 */
static const flash_descriptor_t efl_lld_desc = {
  .attributes    = FLASH_ATTR_ERASED_IS_ONE |
                   FLASH_ATTR_MEMORY_MAPPED |
                   FLASH_ATTR_ECC_CAPABLE,
  .page_size     = UM32_FLASH_LINE_SIZE,
  .sectors_count = UM32_FLASH_SECTORS_COUNT,
  .sectors       = NULL,
  .sectors_size  = UM32_FLASH_SECTOR_SIZE,
  .address       = (uint8_t *)UM32_FLASH_BASE,
  .size          = UM32_EFC_FLASH_SIZE
};

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level Embedded Flash driver initialization.
 *
 * @notapi
 */
void efl_lld_init(void) {

#if UM32_EFL_USE_EFC1 == TRUE
  eflObjectInit(&EFLD1);
  EFLD1.efc        = EFC;
  EFLD1.descriptor = efl_lld_desc;
#endif
}

/**
 * @brief   Configures and activates the Embedded Flash peripheral.
 *
 * @param[in,out] self          Pointer to an EFL driver instance.
 * @return                      The operation status.
 *
 * @notapi
 */
msg_t efl_lld_start(hal_efl_driver_c *self) {

  um32_efc_reset_state(self->efc);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the Embedded Flash peripheral.
 *
 * @param[in,out] self          Pointer to an EFL driver instance.
 *
 * @notapi
 */
void efl_lld_stop(hal_efl_driver_c *self) {

  um32_efc_reset_state(self->efc);
}

/**
 * @brief   Read operation.
 *
 * @param[in,out] self          Pointer to an EFL driver instance.
 * @param[in]     offset        Offset within the flash address space.
 * @param[in]     n             Number of bytes to be read.
 * @param[out]    rp            Pointer to the data buffer.
 * @return                      An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_read(hal_efl_driver_c *self, flash_offset_t offset,
                           size_t n, uint8_t *rp) {
  uintptr_t src_addr;

  chDbgCheck((self != NULL) && (rp != NULL) && (n > 0U));
  chDbgCheck(((size_t)offset <= (size_t)self->descriptor.size) &&
             (n <= ((size_t)self->descriptor.size - (size_t)offset)));
  chDbgAssert(self->state == FLASH_READ, "invalid state");

  src_addr = (uintptr_t)self->descriptor.address + (uintptr_t)offset;
  memcpy((void *)rp, (const void *)src_addr, n);

  return FLASH_NO_ERROR;
}

/**
 * @brief   Program operation.
 * @note    Each 32-bit Flash word can be programmed once after erasure.
 *
 * @param[in,out] self          Pointer to an EFL driver instance.
 * @param[in]     offset        Offset within the flash address space.
 * @param[in]     n             Number of bytes to be programmed.
 * @param[in]     pp            Pointer to the data buffer.
 * @return                      An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_program(hal_efl_driver_c *self, flash_offset_t offset,
                              size_t n, const uint8_t *pp) {
  flash_error_t err = FLASH_NO_ERROR;
  bool modified = false;

  chDbgCheck((self != NULL) && (pp != NULL) && (n > 0U));
  chDbgCheck(((size_t)offset <= (size_t)self->descriptor.size) &&
             (n <= ((size_t)self->descriptor.size - (size_t)offset)));
  chDbgAssert(self->state == FLASH_PGM, "invalid state");

  while (n > 0U) {
    uintptr_t word_addr;
    union {
      uint32_t w;
      uint8_t  b[UM32_FLASH_LINE_SIZE];
    } line;

    line.w = 0xFFFFFFFFU;
    word_addr = (uintptr_t)self->descriptor.address +
                (uintptr_t)(offset & ~UM32_EFC_LINE_MASK);

    do {
      line.b[offset & UM32_EFC_LINE_MASK] = *pp;
      offset++;
      n--;
      pp++;
    } while ((n > 0U) && ((offset & UM32_EFC_LINE_MASK) != 0U));

    if (line.w != 0xFFFFFFFFU) {
      err = um32_efc_program_word(self->efc, word_addr, line.w);
      modified = true;
      if (err != FLASH_NO_ERROR) {
        break;
      }
    }
  }

  if (modified) {
    um32_efc_restart_caches();
  }

  return err;
}

/**
 * @brief   Starts a whole-device erase operation.
 * @note    Single-bank mass erase is not supported while executing from
 *          internal Flash.
 *
 * @param[in,out] self          Pointer to an EFL driver instance.
 * @return                      An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_start_erase_all(hal_efl_driver_c *self) {

  chDbgCheck(self != NULL);
  chDbgAssert(self->state == FLASH_ERASE, "invalid state");

  return FLASH_ERROR_UNIMPLEMENTED;
}

/**
 * @brief   Starts a sector erase operation.
 *
 * @param[in,out] self          Pointer to an EFL driver instance.
 * @param[in]     sector        Sector index (0..63).
 * @return                      An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_start_erase_sector(hal_efl_driver_c *self,
                                         flash_sector_t sector) {
  uintptr_t page_addr;

  chDbgCheck(self != NULL);
  chDbgCheck(sector < self->descriptor.sectors_count);
  chDbgAssert(self->state == FLASH_ERASE, "invalid state");

  page_addr = (uintptr_t)self->descriptor.address +
              (uintptr_t)flashGetSectorOffset(self, sector);

  return um32_efc_erase_page(self->efc, page_addr);
}

/**
 * @brief   Queries the driver for erase operation progress.
 *
 * @param[in,out] self          Pointer to an EFL driver instance.
 * @param[out]    msec          Recommended delay before polling again.
 * @return                      An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_query_erase(hal_efl_driver_c *self, unsigned *msec) {

  chDbgCheck(self != NULL);
  chDbgAssert(self->state == FLASH_ERASE, "invalid state");

  if ((self->efc->STATUS & EFC_STATUS_RDYS) != 0U) {
    return FLASH_NO_ERROR;
  }

  if (msec != NULL) {
    *msec = (unsigned)UM32_FLASH_WAIT_TIME_MS;
  }

  return FLASH_BUSY_ERASING;
}

/**
 * @brief   Returns the erase state of a sector.
 *
 * @param[in,out] self          Pointer to an EFL driver instance.
 * @param[in]     sector        Sector to be verified.
 * @return                      An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_verify_erase(hal_efl_driver_c *self,
                                   flash_sector_t sector) {
  const volatile uint32_t *wordp;
  uintptr_t page_addr;
  uint32_t sector_size;
  uint32_t i;
  flash_error_t err = FLASH_NO_ERROR;

  chDbgCheck(self != NULL);
  chDbgCheck(sector < self->descriptor.sectors_count);
  chDbgAssert(self->state == FLASH_READ, "invalid state");

  page_addr = (uintptr_t)self->descriptor.address +
              (uintptr_t)flashGetSectorOffset(self, sector);
  wordp = (const volatile uint32_t *)page_addr;
  sector_size = flashGetSectorSize(self, sector);

  for (i = 0U; i < (sector_size / sizeof (uint32_t)); i++) {
    if (wordp[i] != 0xFFFFFFFFU) {
      err = FLASH_ERROR_VERIFY;
      break;
    }
  }

  return err;
}

#endif /* HAL_USE_EFL == TRUE */

/** @} */
