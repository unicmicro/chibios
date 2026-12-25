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
 * @file    TRNGv1/hal_trng_lld.c
 * @brief   UM324xF TRNG subsystem low level driver source.
 *
 * @addtogroup TRNG
 * @{
 */

#include "hal.h"

#if (HAL_USE_TRNG == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   TRNGD1 driver identifier.
 */
#if (UM32_TRNG_USE_RNG1 == TRUE) || defined(__DOXYGEN__)
TRNGDriver TRNGD1;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Default TRNG configuration (runtime jitter-mixed seed).
 */
static const TRNGConfig default_cfg = {
  .seed       = 0U,
  .fixed_seed = false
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
 * @brief   Low level TRNG driver initialization.
 *
 * @notapi
 */
void trng_lld_init(void) {

#if UM32_TRNG_USE_RNG1 == TRUE
  trngObjectInit(&TRNGD1);
  TRNGD1.rng = RNG;
#endif
}

/**
 * @brief   Configures and activates the TRNG peripheral.
 *
 * @param[in] trngp      pointer to the @p TRNGDriver object
 *
 * @notapi
 */
void trng_lld_start(TRNGDriver *trngp) {

  if (trngp->config == NULL) {
    trngp->config = &default_cfg;
  }

  um32_rng_configure_hw(trngp->rng,
                        trngp->config->seed,
                        trngp->config->fixed_seed);
}

/**
 * @brief   Deactivates the TRNG peripheral.
 *
 * @param[in] trngp      pointer to the @p TRNGDriver object
 *
 * @notapi
 */
void trng_lld_stop(TRNGDriver *trngp) {

  if (trngp->state == TRNG_READY) {
    um32_rng_stop_hw(trngp->rng);
  }
}

/**
 * @brief   Random numbers generator.
 *
 * @param[in]  trngp     pointer to the @p TRNGDriver object
 * @param[in]  size      size of output buffer, zero is allowed
 * @param[out] out       output buffer
 * @return               The operation status.
 * @retval false         if random data has been generated.
 *
 * @notapi
 */
bool trng_lld_generate(TRNGDriver *trngp, size_t size, uint8_t *out) {

  um32_rng_generate_hw(trngp->rng, size, out);

  return false;
}

#endif /* HAL_USE_TRNG == TRUE */

/** @} */
