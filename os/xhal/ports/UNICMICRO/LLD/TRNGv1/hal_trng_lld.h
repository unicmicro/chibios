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
 * @file    TRNGv1/hal_trng_lld.h
 * @brief   UM324xF TRNG subsystem low level driver header.
 * @note    The UM324xF RNG is a time-drifting 32-bit hardware LFSR without
 *          entropy health status flags; do not use it directly for
 *          cryptographic key generation.
 *
 * @addtogroup TRNG
 * @{
 */

#ifndef HAL_TRNG_LLD_H
#define HAL_TRNG_LLD_H

#if HAL_USE_TRNG || defined(__DOXYGEN__)

#include "um32_rng.h"

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    UM324xF configuration options
 * @{
 */
/**
 * @brief   TRNGD1 driver enable switch.
 * @details If set to @p TRUE the support for @p TRNGD1 (RNG) is included.
 * @note    The default is @p FALSE.
 */
#if !defined(UM32_TRNG_USE_RNG1) || defined(__DOXYGEN__)
#define UM32_TRNG_USE_RNG1                  FALSE
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if UM32_TRNG_USE_RNG1 && !UM32_HAS_RNG
#error "RNG not present in the selected device"
#endif

#if !UM32_TRNG_USE_RNG1
#error "TRNG driver activated but no RNG peripheral assigned"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Low level fields of the TRNG configuration structure.
 */
#define trng_lld_config_fields                                              \
  /* Seed written to RNG_SEED (mixed with runtime jitter by default).*/     \
  uint32_t                  seed;                                           \
  /* When true, writes seed verbatim without mixing runtime jitter.*/       \
  bool                      fixed_seed

/**
 * @brief   Low level fields of the TRNG driver structure.
 */
#define trng_lld_driver_fields                                              \
  /* Pointer to the RNG registers block.*/                                  \
  RNG_TypeDef               *rng

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if UM32_TRNG_USE_RNG1 && !defined(__DOXYGEN__)
extern TRNGDriver TRNGD1;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void trng_lld_init(void);
  msg_t trng_lld_start(TRNGDriver *trngp);
  void trng_lld_stop(TRNGDriver *trngp);
  const TRNGConfig *trng_lld_setcfg(TRNGDriver *trngp,
                                    const TRNGConfig *config);
  const TRNGConfig *trng_lld_selcfg(TRNGDriver *trngp, unsigned cfgnum);
  msg_t trng_lld_generate(TRNGDriver *trngp, size_t size, uint8_t *out);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_TRNG */

#endif /* HAL_TRNG_LLD_H */

/** @} */
