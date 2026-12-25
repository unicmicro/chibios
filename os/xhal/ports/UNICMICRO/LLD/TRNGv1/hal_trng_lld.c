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

#if HAL_USE_TRNG || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   TRNGD1 driver identifier.
 */
#if UM32_TRNG_USE_RNG1 || defined(__DOXYGEN__)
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
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level TRNG driver initialization.
 *
 * @notapi
 */
void trng_lld_init(void) {

#if UM32_TRNG_USE_RNG1
  trngObjectInit(&TRNGD1);
  TRNGD1.rng = RNG;
#endif
}

/**
 * @brief   Configures and activates the TRNG peripheral.
 *
 * @param[in,out] trngp         Pointer to the TRNG driver instance.
 * @return                      The operation status.
 *
 * @notapi
 */
msg_t trng_lld_start(TRNGDriver *trngp) {
  const TRNGConfig *config;

  chDbgCheck(trngp != NULL);

  config = (const TRNGConfig *)trngp->config;
  chDbgAssert(config != NULL, "config missing");

  um32_rng_configure_hw(trngp->rng, config->seed, config->fixed_seed);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the TRNG peripheral.
 *
 * @param[in,out] trngp         Pointer to the TRNG driver instance.
 *
 * @notapi
 */
void trng_lld_stop(TRNGDriver *trngp) {

  chDbgCheck(trngp != NULL);

  if (trngp->state != HAL_DRV_STATE_STOP) {
    um32_rng_stop_hw(trngp->rng);
  }
}

/**
 * @brief   Applies a configuration.
 *
 * @param[in,out] trngp         Pointer to the TRNG driver instance.
 * @param[in]     config        Pointer to the configuration structure.
 * @return                      The accepted configuration or @p NULL.
 *
 * @notapi
 */
const TRNGConfig *trng_lld_setcfg(TRNGDriver *trngp,
                                  const TRNGConfig *config) {

  chDbgCheck(trngp != NULL);

  if (config == NULL) {
    return NULL;
  }

  if (trngp->state == HAL_DRV_STATE_READY) {
    um32_rng_configure_hw(trngp->rng, config->seed, config->fixed_seed);
  }

  return config;
}

/**
 * @brief   Selects one of the predefined configurations.
 *
 * @param[in,out] trngp         Pointer to the TRNG driver instance.
 * @param[in]     cfgnum        Configuration selector.
 * @return                      The selected configuration or @p NULL.
 *
 * @notapi
 */
const TRNGConfig *trng_lld_selcfg(TRNGDriver *trngp, unsigned cfgnum) {

  chDbgCheck(trngp != NULL);
  (void)trngp;

  if (cfgnum == 0U) {
    return &default_cfg;
  }

  return NULL;
}

/**
 * @brief   Random numbers generator.
 *
 * @param[in,out] trngp         Pointer to the TRNG driver instance.
 * @param[in]     size          Size of output buffer, zero is allowed.
 * @param[out]    out           Output buffer.
 * @return                      The operation status.
 *
 * @notapi
 */
msg_t trng_lld_generate(TRNGDriver *trngp, size_t size, uint8_t *out) {

  chDbgCheck((trngp != NULL) && (out != NULL));

  um32_rng_generate_hw(trngp->rng, size, out);

  return HAL_RET_SUCCESS;
}

#endif /* HAL_USE_TRNG */

/** @} */
