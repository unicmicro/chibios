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
EFlashDriver EFLD1;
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
/* Driver interrupt handlers.                                                */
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
  EFLD1.descriptor = &efl_lld_desc;
#endif
}

/**
 * @brief   Configures and activates the Embedded Flash peripheral.
 *
 * @param[in] eflp      pointer to a @p EFlashDriver structure
 *
 * @notapi
 */
void efl_lld_start(EFlashDriver *eflp) {

  um32_efc_reset_state(eflp->efc);
}

/**
 * @brief   Deactivates the Embedded Flash peripheral.
 *
 * @param[in] eflp      pointer to a @p EFlashDriver structure
 *
 * @notapi
 */
void efl_lld_stop(EFlashDriver *eflp) {

  um32_efc_reset_state(eflp->efc);
}

/**
 * @brief   Gets the flash descriptor structure.
 *
 * @param[in] instance  pointer to a @p EFlashDriver instance
 * @return              A flash device descriptor.
 *
 * @notapi
 */
const flash_descriptor_t *efl_lld_get_descriptor(void *instance) {
  EFlashDriver *devp = (EFlashDriver *)instance;

  return devp->descriptor;
}

/**
 * @brief   Read operation.
 *
 * @param[in]  instance pointer to a @p EFlashDriver instance
 * @param[in]  offset   offset within full flash address space
 * @param[in]  n        number of bytes to be read
 * @param[out] rp       pointer to the data buffer
 * @return              An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_read(void *instance, flash_offset_t offset,
                           size_t n, uint8_t *rp) {
  EFlashDriver *devp = (EFlashDriver *)instance;
  const flash_descriptor_t *descp;
  uintptr_t src_addr;

  osalDbgCheck((instance != NULL) && (rp != NULL) && (n > 0U));

  descp = efl_lld_get_descriptor(instance);
  osalDbgCheck(((size_t)offset <= (size_t)descp->size) &&
               (n <= ((size_t)descp->size - (size_t)offset)));
  osalDbgAssert((devp->state == FLASH_READY) || (devp->state == FLASH_ERASE),
                "invalid state");

  if (devp->state == FLASH_ERASE) {
    return FLASH_BUSY_ERASING;
  }

  devp->state = FLASH_READ;
  src_addr = (uintptr_t)descp->address + (uintptr_t)offset;
  memcpy((void *)rp, (const void *)src_addr, n);
  devp->state = FLASH_READY;

  return FLASH_NO_ERROR;
}

/**
 * @brief   Program operation.
 * @note    Each 32-bit Flash word can be programmed once after erasure.
 *
 * @param[in] instance  pointer to a @p EFlashDriver instance
 * @param[in] offset    offset within full flash address space
 * @param[in] n         number of bytes to be programmed
 * @param[in] pp        pointer to the data buffer
 * @return              An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_program(void *instance, flash_offset_t offset,
                              size_t n, const uint8_t *pp) {
  EFlashDriver *devp = (EFlashDriver *)instance;
  const flash_descriptor_t *descp;
  flash_error_t err = FLASH_NO_ERROR;
  bool modified = false;

  osalDbgCheck((instance != NULL) && (pp != NULL) && (n > 0U));

  descp = efl_lld_get_descriptor(instance);
  osalDbgCheck(((size_t)offset <= (size_t)descp->size) &&
               (n <= ((size_t)descp->size - (size_t)offset)));
  osalDbgAssert((devp->state == FLASH_READY) || (devp->state == FLASH_ERASE),
                "invalid state");

  if (devp->state == FLASH_ERASE) {
    return FLASH_BUSY_ERASING;
  }

  devp->state = FLASH_PGM;

  while (n > 0U) {
    uintptr_t word_addr;
    union {
      uint32_t w;
      uint8_t  b[UM32_FLASH_LINE_SIZE];
    } line;

    line.w = 0xFFFFFFFFU;
    word_addr = (uintptr_t)descp->address +
                (uintptr_t)(offset & ~UM32_EFC_LINE_MASK);

    do {
      line.b[offset & UM32_EFC_LINE_MASK] = *pp;
      offset++;
      n--;
      pp++;
    } while ((n > 0U) && ((offset & UM32_EFC_LINE_MASK) != 0U));

    if (line.w != 0xFFFFFFFFU) {
      err = um32_efc_program_word(devp->efc, word_addr, line.w);
      modified = true;
      if (err != FLASH_NO_ERROR) {
        break;
      }
    }
  }

  if (modified) {
    um32_efc_restart_caches();
  }

  devp->state = FLASH_READY;

  return err;
}

/**
 * @brief   Starts a whole-device erase operation.
 * @note    Single-bank mass erase is not supported while executing from
 *          internal Flash.
 *
 * @param[in] instance  pointer to a @p EFlashDriver instance
 * @return              An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_start_erase_all(void *instance) {
  EFlashDriver *devp = (EFlashDriver *)instance;

  osalDbgCheck(instance != NULL);
  osalDbgAssert((devp->state == FLASH_READY) || (devp->state == FLASH_ERASE),
                "invalid state");

  if (devp->state == FLASH_ERASE) {
    return FLASH_BUSY_ERASING;
  }

  return FLASH_ERROR_UNIMPLEMENTED;
}

/**
 * @brief   Starts a sector erase operation.
 *
 * @param[in] instance  pointer to a @p EFlashDriver instance
 * @param[in] sector    sector index (0..63)
 * @return              An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_start_erase_sector(void *instance,
                                         flash_sector_t sector) {
  EFlashDriver *devp = (EFlashDriver *)instance;
  const flash_descriptor_t *descp;
  uintptr_t page_addr;
  flash_error_t err;

  osalDbgCheck(instance != NULL);

  descp = efl_lld_get_descriptor(instance);
  osalDbgCheck(sector < descp->sectors_count);
  osalDbgAssert((devp->state == FLASH_READY) || (devp->state == FLASH_ERASE),
                "invalid state");

  if (devp->state == FLASH_ERASE) {
    return FLASH_BUSY_ERASING;
  }

  devp->state = FLASH_ERASE;
  page_addr = (uintptr_t)descp->address +
              (uintptr_t)flashGetSectorOffset(getBaseFlash(devp), sector);

  err = um32_efc_erase_page(devp->efc, page_addr);
  if (err != FLASH_NO_ERROR) {
    devp->state = FLASH_READY;
  }

  return err;
}

/**
 * @brief   Queries the driver for erase operation progress.
 *
 * @param[in]  instance pointer to a @p EFlashDriver instance
 * @param[out] msec     recommended retry delay in milliseconds, or @p NULL
 * @return              An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_query_erase(void *instance, uint32_t *msec) {
  EFlashDriver *devp = (EFlashDriver *)instance;

  osalDbgCheck(instance != NULL);

  if (devp->state == FLASH_ERASE) {
    if ((devp->efc->STATUS & EFC_STATUS_RDYS) != 0U) {
      devp->state = FLASH_READY;
      return FLASH_NO_ERROR;
    }

    if (msec != NULL) {
      *msec = UM32_FLASH_WAIT_TIME_MS;
    }
    return FLASH_BUSY_ERASING;
  }

  return FLASH_NO_ERROR;
}

/**
 * @brief   Returns the erase state of a sector.
 *
 * @param[in] instance  pointer to a @p EFlashDriver instance
 * @param[in] sector    sector to be verified
 * @return              An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_verify_erase(void *instance, flash_sector_t sector) {
  EFlashDriver *devp = (EFlashDriver *)instance;
  const flash_descriptor_t *descp;
  const volatile uint32_t *wordp;
  uintptr_t page_addr;
  uint32_t sector_size;
  uint32_t i;
  flash_error_t err = FLASH_NO_ERROR;

  osalDbgCheck(instance != NULL);

  descp = efl_lld_get_descriptor(instance);
  osalDbgCheck(sector < descp->sectors_count);
  osalDbgAssert((devp->state == FLASH_READY) || (devp->state == FLASH_ERASE),
                "invalid state");

  if (devp->state == FLASH_ERASE) {
    return FLASH_BUSY_ERASING;
  }

  devp->state = FLASH_READ;
  page_addr = (uintptr_t)descp->address +
              (uintptr_t)flashGetSectorOffset(getBaseFlash(devp), sector);
  wordp = (const volatile uint32_t *)page_addr;
  sector_size = flashGetSectorSize(getBaseFlash(devp), sector);

  for (i = 0U; i < (sector_size / sizeof (uint32_t)); i++) {
    if (wordp[i] != 0xFFFFFFFFU) {
      err = FLASH_ERROR_VERIFY;
      break;
    }
  }

  devp->state = FLASH_READY;

  return err;
}

#endif /* HAL_USE_EFL == TRUE */

/** @} */
