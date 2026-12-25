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
 * @file    common/LLD/um32_rng.h
 * @brief   UM324xF RNG low-level helpers shared between HAL and XHAL.
 * @note    The UM324xF RNG is an always-clocked 32-bit hardware LFSR with
 *          automatic time-varying seed drift (@p RNG_CR_EN) and no health
 *          status register. It is suitable for non-cryptographic randomness
 *          and jitter seeding, not cryptographic key generation.
 *
 * @addtogroup TRNG
 * @{
 */

#ifndef UM32_RNG_H
#define UM32_RNG_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Golden-ratio mixing constant for runtime jitter seeding.
 */
#define UM32_RNG_SEED_MIX                   0x9E3779B9U

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Enables and seeds the UM324xF RNG peripheral.
 * @note    Per the UM324xF reference manual, @p RNG_CR.EN must be set before
 *          writing @p RNG_SEED.
 *
 * @param[in] rngp        pointer to the @p RNG_TypeDef register block
 * @param[in] seed        caller seed value
 * @param[in] fixed_seed  write @p seed verbatim when @p true, or mix runtime
 *                        counter jitter when @p false
 *
 * @notapi
 */
static inline void um32_rng_configure_hw(RNG_TypeDef *rngp,
                                         uint32_t seed,
                                         bool fixed_seed) {
  uint32_t eff_seed;

  rngp->CR |= RNG_CR_EN;
  if (fixed_seed) {
    eff_seed = seed;
  }
  else {
    eff_seed = seed ^ DWT->CYCCNT ^ (uint32_t)SysTick->VAL ^
               rngp->DATA ^ UM32_RNG_SEED_MIX;
  }
  rngp->SEED = eff_seed;
}

/**
 * @brief   Disables the UM324xF RNG peripheral and clears its seed register.
 *
 * @param[in] rngp        pointer to the @p RNG_TypeDef register block
 *
 * @notapi
 */
static inline void um32_rng_stop_hw(RNG_TypeDef *rngp) {

  rngp->CR &= ~RNG_CR_EN;
  rngp->SEED = 0U;
}

/**
 * @brief   Fills an output buffer from @p RNG_DATA.
 *
 * @param[in]  rngp       pointer to the @p RNG_TypeDef register block
 * @param[in]  size       number of bytes to generate
 * @param[out] out        destination byte buffer
 *
 * @notapi
 */
static inline void um32_rng_generate_hw(const RNG_TypeDef *rngp,
                                        size_t size,
                                        uint8_t *out) {

  while (size > 0U) {
    uint32_t r;
    size_t i;

    r = rngp->DATA;
    for (i = 0U; (i < sizeof (uint32_t)) && (size > 0U); i++) {
      *out++ = (uint8_t)r;
      r >>= 8U;
      size--;
    }
  }
}

#endif /* UM32_RNG_H */

/** @} */
