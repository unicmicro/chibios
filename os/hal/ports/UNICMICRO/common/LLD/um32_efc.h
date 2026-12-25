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
 * @file    common/LLD/um32_efc.h
 * @brief   UM324xF EFC embedded flash helpers shared between HAL and XHAL.
 *
 * @addtogroup HAL_EFL
 * @{
 */

#ifndef UM32_EFC_H
#define UM32_EFC_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @name    EFC keys and masks
 * @{
 */
#define UM32_EFC_UNLOCK_KEY                 0x55AAAA55U
#define UM32_EFC_LOCK_KEY                   0x55AA0000U
#define UM32_EFC_INTSTATUS_ALL              (EFC_INTSTATUS_OPDS  |          \
                                             EFC_INTSTATUS_VDDLS |          \
                                             EFC_INTSTATUS_PVFS  |          \
                                             EFC_INTSTATUS_EVFS)
#define UM32_EFC_LINE_MASK                  (UM32_FLASH_LINE_SIZE - 1U)
#define UM32_EFC_FLASH_SIZE                 (UM32_FLASH_SECTORS_COUNT *     \
                                             UM32_FLASH_SECTOR_SIZE)
#define UM32_EFC_RDY_POLL_LIMIT             20000000U
#define UM32_EFC_CACHE_POLL_LIMIT           100000U
/** @} */

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Waits until @p EFC_STATUS.RDYS indicates the controller is idle.
 *
 * @param[in] efcp      pointer to the @p EFC_TypeDef register block
 * @return              The wait status.
 * @retval true         if @p EFC_STATUS.RDYS is set.
 * @retval false        if the poll budget expired.
 *
 * @notapi
 */
static inline bool um32_efc_wait_ready(const EFC_TypeDef *efcp) {
  uint32_t polls;

  for (polls = UM32_EFC_RDY_POLL_LIMIT; polls > 0U; polls--) {
    if ((efcp->STATUS & EFC_STATUS_RDYS) != 0U) {
      return true;
    }
  }
  return false;
}

/**
 * @brief   Restarts an enabled Flash instruction or data cache to flush lines.
 * @note    UM324xF @p ICACHE and @p DCACHE do not snoop @p EFC program or
 *          erase operations and must be toggled off/on after modifying Flash.
 *
 * @param[in] cachep    pointer to the @p CACHE_TypeDef register block
 *
 * @notapi
 */
static inline void um32_efc_restart_one_cache(CACHE_TypeDef *cachep) {
  uint32_t polls;

  if ((cachep->CTRL & CACHE_CTRL_CACHE_EN) == 0U) {
    return;
  }

  cachep->CTRL &= ~CACHE_CTRL_CACHE_EN;
  for (polls = UM32_EFC_CACHE_POLL_LIMIT; polls > 0U; polls--) {
    if ((cachep->STATUS & CACHE_STATUS_CACHE_STATUS) == 0U) {
      break;
    }
  }

  cachep->CTRL |= CACHE_CTRL_CACHE_EN;
  for (polls = UM32_EFC_CACHE_POLL_LIMIT; polls > 0U; polls--) {
    if ((cachep->STATUS & CACHE_STATUS_CACHE_STATUS) ==
        CACHE_STATUS_CACHE_STATUS_1) {
      break;
    }
  }
}

/**
 * @brief   Invalidates both @p ICACHE and @p DCACHE after Flash modification.
 *
 * @notapi
 */
static inline void um32_efc_restart_caches(void) {

  um32_efc_restart_one_cache(ICACHE);
  um32_efc_restart_one_cache(DCACHE);
  __DSB();
  __ISB();
}

/**
 * @brief   Resets transient @p EFC control/status flags and locks @p EFC_SEC.
 * @note    @p EFC_TIME is intentionally preserved so Flash wait states match
 *          the active @p HCLK frequency.
 *
 * @param[in] efcp      pointer to the @p EFC_TypeDef register block
 *
 * @notapi
 */
static inline void um32_efc_reset_state(EFC_TypeDef *efcp) {

  (void)um32_efc_wait_ready(efcp);
  efcp->CTRL      = 0U;
  efcp->INTSTATUS = UM32_EFC_INTSTATUS_ALL;
  efcp->SEC       = UM32_EFC_LOCK_KEY;
}

/**
 * @brief   Programs one 32-bit word in main Flash with hardware verify.
 * @note    Interrupts are masked while @p EFC stalls AHB Flash fetches.
 *
 * @param[in] efcp      pointer to the @p EFC_TypeDef register block
 * @param[in] addr      4-byte aligned target address in the @p 0x08000000 alias
 * @param[in] data      32-bit word to write
 * @return              An error code.
 * @retval FLASH_NO_ERROR         word programmed and verified.
 * @retval FLASH_ERROR_PROGRAM    target not erased or verify failed.
 * @retval FLASH_ERROR_HW_FAILURE controller busy timeout.
 *
 * @notapi
 */
static inline flash_error_t um32_efc_program_word(EFC_TypeDef *efcp,
                                                  uintptr_t addr,
                                                  uint32_t data) {
  volatile uint32_t * targetp = (volatile uint32_t *)addr;
  uint32_t old_val;
  uint32_t primask;
  bool ready;
  flash_error_t err = FLASH_NO_ERROR;

  old_val = *targetp;
  if (old_val == data) {
    return FLASH_NO_ERROR;
  }
  if (old_val != 0xFFFFFFFFU) {
    return FLASH_ERROR_PROGRAM;
  }
  if (!um32_efc_wait_ready(efcp)) {
    return FLASH_ERROR_HW_FAILURE;
  }

  primask = __get_PRIMASK();
  __disable_irq();

  efcp->CTRL      = EFC_CTRL_PROGS | EFC_CTRL_PROGVE;
  efcp->INTSTATUS = EFC_INTSTATUS_OPDS | EFC_INTSTATUS_PVFS;
  efcp->SEC       = UM32_EFC_UNLOCK_KEY;
  *targetp        = data;
  __DSB();
  ready = um32_efc_wait_ready(efcp);

  if (!ready) {
    err = FLASH_ERROR_HW_FAILURE;
  }
  else if ((efcp->INTSTATUS & EFC_INTSTATUS_PVFS) != 0U) {
    efcp->INTSTATUS = EFC_INTSTATUS_PVFS;
    err = FLASH_ERROR_PROGRAM;
  }

  efcp->CTRL      = 0U;
  efcp->INTSTATUS = EFC_INTSTATUS_OPDS;
  efcp->SEC       = UM32_EFC_LOCK_KEY;

  __set_PRIMASK(primask);

  return err;
}

/**
 * @brief   Erases one 8 KiB Flash sector (page) with hardware blank check.
 * @note    Interrupts are masked while @p EFC stalls AHB Flash fetches.
 *
 * @param[in] efcp      pointer to the @p EFC_TypeDef register block
 * @param[in] page_addr base address of the 8 KiB page in the @p 0x08000000 alias
 * @return              An error code.
 * @retval FLASH_NO_ERROR         page erased and verified blank.
 * @retval FLASH_ERROR_ERASE      erase verify failed.
 * @retval FLASH_ERROR_HW_FAILURE controller busy timeout.
 *
 * @notapi
 */
static inline flash_error_t um32_efc_erase_page(EFC_TypeDef *efcp,
                                                uintptr_t page_addr) {
  volatile uint32_t *pagep = (volatile uint32_t *)page_addr;
  uint32_t primask;
  bool ready;
  flash_error_t err = FLASH_NO_ERROR;

  if (!um32_efc_wait_ready(efcp)) {
    return FLASH_ERROR_HW_FAILURE;
  }

  primask = __get_PRIMASK();
  __disable_irq();

  efcp->CTRL      = EFC_CTRL_PERASES | EFC_CTRL_ERASEVE;
  efcp->INTSTATUS = EFC_INTSTATUS_OPDS | EFC_INTSTATUS_EVFS;
  efcp->SEC       = UM32_EFC_UNLOCK_KEY;
  *pagep          = 0xFFFFFFFFU;
  __DSB();
  ready = um32_efc_wait_ready(efcp);

  if (!ready) {
    err = FLASH_ERROR_HW_FAILURE;
  }
  else if ((efcp->INTSTATUS & EFC_INTSTATUS_EVFS) != 0U) {
    efcp->INTSTATUS = EFC_INTSTATUS_EVFS;
    err = FLASH_ERROR_ERASE;
  }

  efcp->CTRL      = 0U;
  efcp->INTSTATUS = EFC_INTSTATUS_OPDS;
  efcp->SEC       = UM32_EFC_LOCK_KEY;

  __set_PRIMASK(primask);
  um32_efc_restart_caches();

  return err;
}

#endif /* UM32_EFC_H */

/** @} */
