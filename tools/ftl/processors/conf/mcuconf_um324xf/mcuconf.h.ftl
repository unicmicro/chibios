[#ftl]
[#--
    ChibiOS - Copyright (C) 2006-2026 Giovanni Di Sirio.

    This file is part of ChibiOS.

    ChibiOS is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation version 3 of the License.

    ChibiOS is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
  --]
[@pp.dropOutputFile /]
[#import "/@lib/libutils.ftl" as utils /]
[#import "/@lib/liblicense.ftl" as license /]
[@pp.changeOutputFile name="mcuconf.h" /]
/*
[@license.EmitLicenseAsText /]
*/

/*
 * UM324xF drivers configuration.
 * The following settings override the default settings present in
 * the various device driver implementation headers.
 * Note that the settings for each driver only have effect if the whole
 * driver is enabled in halconf.h.
 *
 * IRQ priorities:
 * 15...0       Lowest...Highest.
 */

#ifndef MCUCONF_H
#define MCUCONF_H

#define UM324xF_MCUCONF
#define UM3241F_MCUCONF
#define UM3247F_MCUCONF

/*
 * HAL driver system settings.
 */
#define UM32_NO_INIT                        ${doc.UM32_NO_INIT!"FALSE"}
#define UM32_ALLOW_OVERCLOCK                ${doc.UM32_ALLOW_OVERCLOCK!"FALSE"}
#define UM32_PLL0_DM                        ${doc.UM32_PLL0_DM!"(UM32_XTHCLK / 1000000U)"}
#define UM32_PLL0_DN                        ${doc.UM32_PLL0_DN!"576U"}
#define UM32_PLL0_DP                        ${doc.UM32_PLL0_DP!"2U"}
#define UM32_HPRE                           ${doc.UM32_HPRE!"UM32_HPRE_DIV1"}
#define UM32_PPRE0                          ${doc.UM32_PPRE0!"UM32_PPRE0_DIV2"}
#define UM32_PPRE1                          ${doc.UM32_PPRE1!"UM32_PPRE1_DIV1"}
#define UM32_PPRE2                          ${doc.UM32_PPRE2!"UM32_PPRE2_DIV1"}
#define UM32_PPRE3                          ${doc.UM32_PPRE3!"UM32_PPRE3_DIV4"}
#define UM32_TIM_CLK_SEL1                   ${doc.UM32_TIM_CLK_SEL1!"UM32_TIM_CLK_SEL1_PCLK1"}
#define UM32_TIM_CLK_SEL2                   ${doc.UM32_TIM_CLK_SEL2!"UM32_TIM_CLK_SEL2_PCLK2"}

/*
 * IRQ system settings.
 */
#define UM32_IRQ_EXTI_PRIORITY              ${doc.UM32_IRQ_EXTI_PRIORITY!"6"}
#define UM32_IRQ_TIM1_BRK_TIM9_PRIORITY     ${doc.UM32_IRQ_TIM1_BRK_TIM9_PRIORITY!"7"}
#define UM32_IRQ_TIM1_UP_TIM10_PRIORITY     ${doc.UM32_IRQ_TIM1_UP_TIM10_PRIORITY!"7"}
#define UM32_IRQ_TIM1_TRG_COM_TIM11_PRIORITY ${doc.UM32_IRQ_TIM1_TRG_COM_TIM11_PRIORITY!"7"}
#define UM32_IRQ_TIM1_CC_PRIORITY           ${doc.UM32_IRQ_TIM1_CC_PRIORITY!"7"}
#define UM32_IRQ_TIM2_PRIORITY              ${doc.UM32_IRQ_TIM2_PRIORITY!"7"}
#define UM32_IRQ_TIM3_PRIORITY              ${doc.UM32_IRQ_TIM3_PRIORITY!"7"}
#define UM32_IRQ_TIM4_PRIORITY              ${doc.UM32_IRQ_TIM4_PRIORITY!"7"}
#define UM32_IRQ_TIM5_PRIORITY              ${doc.UM32_IRQ_TIM5_PRIORITY!"7"}
#define UM32_IRQ_TIM6_PRIORITY              ${doc.UM32_IRQ_TIM6_PRIORITY!"7"}
#define UM32_IRQ_TIM7_PRIORITY              ${doc.UM32_IRQ_TIM7_PRIORITY!"7"}
#define UM32_IRQ_TIM8_BRK_TIM12_PRIORITY    ${doc.UM32_IRQ_TIM8_BRK_TIM12_PRIORITY!"7"}
#define UM32_IRQ_TIM8_UP_TIM13_PRIORITY     ${doc.UM32_IRQ_TIM8_UP_TIM13_PRIORITY!"7"}
#define UM32_IRQ_TIM8_TRG_COM_TIM14_PRIORITY ${doc.UM32_IRQ_TIM8_TRG_COM_TIM14_PRIORITY!"7"}
#define UM32_IRQ_TIM8_CC_PRIORITY           ${doc.UM32_IRQ_TIM8_CC_PRIORITY!"7"}

/*
 * ADC driver system settings.
 */
#define UM32_ADC_USE_ADC1                   ${doc.UM32_ADC_USE_ADC1!"FALSE"}
#define UM32_ADC_USE_ADC2                   ${doc.UM32_ADC_USE_ADC2!"FALSE"}
#define UM32_ADC_ADC1_IRQ_PRIORITY          ${doc.UM32_ADC_ADC1_IRQ_PRIORITY!"5"}
#define UM32_ADC_ADC2_IRQ_PRIORITY          ${doc.UM32_ADC_ADC2_IRQ_PRIORITY!"5"}

/*
 * CAN driver system settings.
 */
#define UM32_CAN_USE_CAN1                   ${doc.UM32_CAN_USE_CAN1!"FALSE"}
#define UM32_CAN_USE_CAN2                   ${doc.UM32_CAN_USE_CAN2!"FALSE"}
#define UM32_CAN_REPORT_ALL_ERRORS          ${doc.UM32_CAN_REPORT_ALL_ERRORS!"FALSE"}
#define UM32_CAN_CAN1_IRQ_PRIORITY          ${doc.UM32_CAN_CAN1_IRQ_PRIORITY!"11"}
#define UM32_CAN_CAN2_IRQ_PRIORITY          ${doc.UM32_CAN_CAN2_IRQ_PRIORITY!"11"}

/*
 * CRY driver system settings.
 */
#define UM32_CRY_USE_AES1                   ${doc.UM32_CRY_USE_AES1!"FALSE"}
#define UM32_CRY_USE_SHA1                   ${doc.UM32_CRY_USE_SHA1!"FALSE"}

/*
 * DAC driver system settings.
 */
#define UM32_DAC_DUAL_MODE                  ${doc.UM32_DAC_DUAL_MODE!"FALSE"}
#define UM32_DAC_USE_DAC1_CH1               ${doc.UM32_DAC_USE_DAC1_CH1!"FALSE"}
#define UM32_DAC_USE_DAC1_CH2               ${doc.UM32_DAC_USE_DAC1_CH2!"FALSE"}
#define UM32_DAC_IRQ_PRIORITY               ${doc.UM32_DAC_IRQ_PRIORITY!"10"}
#define UM32_DAC_DAC1_CH1_DMA_PRIORITY      ${doc.UM32_DAC_DAC1_CH1_DMA_PRIORITY!"2"}
#define UM32_DAC_DAC1_CH2_DMA_PRIORITY      ${doc.UM32_DAC_DAC1_CH2_DMA_PRIORITY!"2"}
#define UM32_DAC_DAC1_CH1_DMA_IRQ_PRIORITY  ${doc.UM32_DAC_DAC1_CH1_DMA_IRQ_PRIORITY!"10"}
#define UM32_DAC_DAC1_CH2_DMA_IRQ_PRIORITY  ${doc.UM32_DAC_DAC1_CH2_DMA_IRQ_PRIORITY!"10"}

/*
 * EFL driver system settings.
 */
#define UM32_EFL_USE_EFC1                   ${doc.UM32_EFL_USE_EFC1!"FALSE"}
#define UM32_FLASH_WAIT_TIME_MS             ${doc.UM32_FLASH_WAIT_TIME_MS!"10"}

/*
 * GPT driver system settings.
 */
#define UM32_GPT_USE_TIM1                   ${doc.UM32_GPT_USE_TIM1!"FALSE"}
#define UM32_GPT_USE_TIM2                   ${doc.UM32_GPT_USE_TIM2!"FALSE"}
#define UM32_GPT_USE_TIM3                   ${doc.UM32_GPT_USE_TIM3!"FALSE"}
#define UM32_GPT_USE_TIM4                   ${doc.UM32_GPT_USE_TIM4!"FALSE"}
#define UM32_GPT_USE_TIM5                   ${doc.UM32_GPT_USE_TIM5!"FALSE"}
#define UM32_GPT_USE_TIM6                   ${doc.UM32_GPT_USE_TIM6!"FALSE"}
#define UM32_GPT_USE_TIM7                   ${doc.UM32_GPT_USE_TIM7!"FALSE"}
#define UM32_GPT_USE_TIM8                   ${doc.UM32_GPT_USE_TIM8!"FALSE"}
#define UM32_GPT_USE_TIM9                   ${doc.UM32_GPT_USE_TIM9!"FALSE"}
#define UM32_GPT_USE_TIM10                  ${doc.UM32_GPT_USE_TIM10!"FALSE"}
#define UM32_GPT_USE_TIM11                  ${doc.UM32_GPT_USE_TIM11!"FALSE"}
#define UM32_GPT_USE_TIM12                  ${doc.UM32_GPT_USE_TIM12!"FALSE"}
#define UM32_GPT_USE_TIM13                  ${doc.UM32_GPT_USE_TIM13!"FALSE"}
#define UM32_GPT_USE_TIM14                  ${doc.UM32_GPT_USE_TIM14!"FALSE"}

/*
 * I2C driver system settings.
 */
#define UM32_I2C_USE_I2C1                   ${doc.UM32_I2C_USE_I2C1!"FALSE"}
#define UM32_I2C_USE_I2C2                   ${doc.UM32_I2C_USE_I2C2!"FALSE"}
#define UM32_I2C_USE_I2C3                   ${doc.UM32_I2C_USE_I2C3!"FALSE"}
#define UM32_I2C_BUSY_TIMEOUT               ${doc.UM32_I2C_BUSY_TIMEOUT!"50"}
#define UM32_I2C_ADDRESS_MODE_10BIT         ${doc.UM32_I2C_ADDRESS_MODE_10BIT!"FALSE"}
#define UM32_I2C_I2C1_IRQ_PRIORITY          ${doc.UM32_I2C_I2C1_IRQ_PRIORITY!"10"}
#define UM32_I2C_I2C2_IRQ_PRIORITY          ${doc.UM32_I2C_I2C2_IRQ_PRIORITY!"10"}
#define UM32_I2C_I2C3_IRQ_PRIORITY          ${doc.UM32_I2C_I2C3_IRQ_PRIORITY!"10"}

/*
 * I2S driver system settings.
 */
#define UM32_I2S_USE_I2S1                   ${doc.UM32_I2S_USE_I2S1!"FALSE"}
#define UM32_I2S_USE_I2S2                   ${doc.UM32_I2S_USE_I2S2!"FALSE"}
#define UM32_I2S_I2S1_IRQ_PRIORITY          ${doc.UM32_I2S_I2S1_IRQ_PRIORITY!"10"}
#define UM32_I2S_I2S2_IRQ_PRIORITY          ${doc.UM32_I2S_I2S2_IRQ_PRIORITY!"10"}

/*
 * ICU driver system settings.
 */
#define UM32_ICU_USE_TIM1                   ${doc.UM32_ICU_USE_TIM1!"FALSE"}
#define UM32_ICU_USE_TIM2                   ${doc.UM32_ICU_USE_TIM2!"FALSE"}
#define UM32_ICU_USE_TIM3                   ${doc.UM32_ICU_USE_TIM3!"FALSE"}
#define UM32_ICU_USE_TIM4                   ${doc.UM32_ICU_USE_TIM4!"FALSE"}
#define UM32_ICU_USE_TIM5                   ${doc.UM32_ICU_USE_TIM5!"FALSE"}
#define UM32_ICU_USE_TIM8                   ${doc.UM32_ICU_USE_TIM8!"FALSE"}
#define UM32_ICU_USE_TIM9                   ${doc.UM32_ICU_USE_TIM9!"FALSE"}
#define UM32_ICU_USE_TIM10                  ${doc.UM32_ICU_USE_TIM10!"FALSE"}
#define UM32_ICU_USE_TIM11                  ${doc.UM32_ICU_USE_TIM11!"FALSE"}
#define UM32_ICU_USE_TIM12                  ${doc.UM32_ICU_USE_TIM12!"FALSE"}
#define UM32_ICU_USE_TIM13                  ${doc.UM32_ICU_USE_TIM13!"FALSE"}
#define UM32_ICU_USE_TIM14                  ${doc.UM32_ICU_USE_TIM14!"FALSE"}

/*
 * MAC driver system settings.
 */
#define UM32_MAC_TRANSMIT_BUFFERS           ${doc.UM32_MAC_TRANSMIT_BUFFERS!"2"}
#define UM32_MAC_RECEIVE_BUFFERS            ${doc.UM32_MAC_RECEIVE_BUFFERS!"4"}
#define UM32_MAC_BUFFERS_SIZE               ${doc.UM32_MAC_BUFFERS_SIZE!"1536"}
#define UM32_MAC_PHY_TIMEOUT                ${doc.UM32_MAC_PHY_TIMEOUT!"100"}
#define UM32_MAC_ETH1_CHANGE_PHY_STATE      ${doc.UM32_MAC_ETH1_CHANGE_PHY_STATE!"TRUE"}
#define UM32_MAC_ETH1_IRQ_PRIORITY          ${doc.UM32_MAC_ETH1_IRQ_PRIORITY!"13"}
#define UM32_MAC_IP_CHECKSUM_OFFLOAD        ${doc.UM32_MAC_IP_CHECKSUM_OFFLOAD!"0"}

/*
 * PWM driver system settings.
 */
#define UM32_PWM_USE_TIM1                   ${doc.UM32_PWM_USE_TIM1!"FALSE"}
#define UM32_PWM_USE_TIM2                   ${doc.UM32_PWM_USE_TIM2!"FALSE"}
#define UM32_PWM_USE_TIM3                   ${doc.UM32_PWM_USE_TIM3!"FALSE"}
#define UM32_PWM_USE_TIM4                   ${doc.UM32_PWM_USE_TIM4!"FALSE"}
#define UM32_PWM_USE_TIM5                   ${doc.UM32_PWM_USE_TIM5!"FALSE"}
#define UM32_PWM_USE_TIM8                   ${doc.UM32_PWM_USE_TIM8!"FALSE"}
#define UM32_PWM_USE_TIM9                   ${doc.UM32_PWM_USE_TIM9!"FALSE"}
#define UM32_PWM_USE_TIM10                  ${doc.UM32_PWM_USE_TIM10!"FALSE"}
#define UM32_PWM_USE_TIM11                  ${doc.UM32_PWM_USE_TIM11!"FALSE"}
#define UM32_PWM_USE_TIM12                  ${doc.UM32_PWM_USE_TIM12!"FALSE"}
#define UM32_PWM_USE_TIM13                  ${doc.UM32_PWM_USE_TIM13!"FALSE"}
#define UM32_PWM_USE_TIM14                  ${doc.UM32_PWM_USE_TIM14!"FALSE"}

/*
 * RTC driver system settings.
 */
#define UM32_RTC_USE_XTL                    ${doc.UM32_RTC_USE_XTL!"FALSE"}
#define UM32_RTC_TRIM_INIT                  ${doc.UM32_RTC_TRIM_INIT!"0U"}
#define UM32_RTC_TAMPCTRL_INIT              ${doc.UM32_RTC_TAMPCTRL_INIT!"0x00000030U"}
#define UM32_RTC_IRQ_PRIORITY               ${doc.UM32_RTC_IRQ_PRIORITY!"14"}

/*
 * SDC driver system settings.
 */
#define UM32_SDC_USE_SDIO1                  ${doc.UM32_SDC_USE_SDIO1!"FALSE"}
#define UM32_SDC_UNALIGNED_SUPPORT          ${doc.UM32_SDC_UNALIGNED_SUPPORT!"TRUE"}
#define UM32_SDC_READ_TIMEOUT_MS            ${doc.UM32_SDC_READ_TIMEOUT_MS!"1000"}
#define UM32_SDC_WRITE_TIMEOUT_MS           ${doc.UM32_SDC_WRITE_TIMEOUT_MS!"2500"}
#define UM32_SDC_CLOCK_DELAY_MS             ${doc.UM32_SDC_CLOCK_DELAY_MS!"10"}
#define UM32_SDC_PWRSAV                     ${doc.UM32_SDC_PWRSAV!"TRUE"}
#define UM32_SDC_IRQ_PRIORITY               ${doc.UM32_SDC_IRQ_PRIORITY!"9"}

/*
 * SERIAL driver system settings.
 */
#define UM32_SERIAL_USE_UART1               ${doc.UM32_SERIAL_USE_UART1!"FALSE"}
#define UM32_SERIAL_USE_UART2               ${doc.UM32_SERIAL_USE_UART2!"FALSE"}
#define UM32_SERIAL_USE_UART3               ${doc.UM32_SERIAL_USE_UART3!"FALSE"}
#define UM32_SERIAL_USE_UART4               ${doc.UM32_SERIAL_USE_UART4!"FALSE"}
#define UM32_SERIAL_USE_UART5               ${doc.UM32_SERIAL_USE_UART5!"FALSE"}
#define UM32_SERIAL_USE_UART6               ${doc.UM32_SERIAL_USE_UART6!"FALSE"}
#define UM32_SERIAL_USE_USART7              ${doc.UM32_SERIAL_USE_USART7!"FALSE"}
#define UM32_SERIAL_USE_USART8              ${doc.UM32_SERIAL_USE_USART8!"FALSE"}
#define UM32_SERIAL_USE_LPUART1             ${doc.UM32_SERIAL_USE_LPUART1!"FALSE"}
#define UM32_SERIAL_UART1_PRIORITY          ${doc.UM32_SERIAL_UART1_PRIORITY!"12"}
#define UM32_SERIAL_UART2_PRIORITY          ${doc.UM32_SERIAL_UART2_PRIORITY!"12"}
#define UM32_SERIAL_UART3_PRIORITY          ${doc.UM32_SERIAL_UART3_PRIORITY!"12"}
#define UM32_SERIAL_UART4_PRIORITY          ${doc.UM32_SERIAL_UART4_PRIORITY!"12"}
#define UM32_SERIAL_UART5_PRIORITY          ${doc.UM32_SERIAL_UART5_PRIORITY!"12"}
#define UM32_SERIAL_UART6_PRIORITY          ${doc.UM32_SERIAL_UART6_PRIORITY!"12"}
#define UM32_SERIAL_USART7_PRIORITY         ${doc.UM32_SERIAL_USART7_PRIORITY!"12"}
#define UM32_SERIAL_USART8_PRIORITY         ${doc.UM32_SERIAL_USART8_PRIORITY!"12"}
#define UM32_SERIAL_LPUART1_PRIORITY        ${doc.UM32_SERIAL_LPUART1_PRIORITY!"12"}

/*
 * SIO driver system settings.
 */
#define UM32_SIO_USE_UART1                  ${doc.UM32_SIO_USE_UART1!"FALSE"}
#define UM32_SIO_USE_UART2                  ${doc.UM32_SIO_USE_UART2!"FALSE"}
#define UM32_SIO_USE_UART3                  ${doc.UM32_SIO_USE_UART3!"FALSE"}
#define UM32_SIO_USE_UART4                  ${doc.UM32_SIO_USE_UART4!"FALSE"}
#define UM32_SIO_USE_UART5                  ${doc.UM32_SIO_USE_UART5!"FALSE"}
#define UM32_SIO_USE_UART6                  ${doc.UM32_SIO_USE_UART6!"FALSE"}
#define UM32_SIO_USE_USART7                 ${doc.UM32_SIO_USE_USART7!"FALSE"}
#define UM32_SIO_USE_USART8                 ${doc.UM32_SIO_USE_USART8!"FALSE"}
#define UM32_SIO_USE_LPUART1                ${doc.UM32_SIO_USE_LPUART1!"FALSE"}
#define UM32_SIO_UART1_IRQ_PRIORITY         ${doc.UM32_SIO_UART1_IRQ_PRIORITY!"12"}
#define UM32_SIO_UART2_IRQ_PRIORITY         ${doc.UM32_SIO_UART2_IRQ_PRIORITY!"12"}
#define UM32_SIO_UART3_IRQ_PRIORITY         ${doc.UM32_SIO_UART3_IRQ_PRIORITY!"12"}
#define UM32_SIO_UART4_IRQ_PRIORITY         ${doc.UM32_SIO_UART4_IRQ_PRIORITY!"12"}
#define UM32_SIO_UART5_IRQ_PRIORITY         ${doc.UM32_SIO_UART5_IRQ_PRIORITY!"12"}
#define UM32_SIO_UART6_IRQ_PRIORITY         ${doc.UM32_SIO_UART6_IRQ_PRIORITY!"12"}
#define UM32_SIO_USART7_IRQ_PRIORITY        ${doc.UM32_SIO_USART7_IRQ_PRIORITY!"12"}
#define UM32_SIO_USART8_IRQ_PRIORITY        ${doc.UM32_SIO_USART8_IRQ_PRIORITY!"12"}
#define UM32_SIO_LPUART1_IRQ_PRIORITY       ${doc.UM32_SIO_LPUART1_IRQ_PRIORITY!"12"}

/*
 * SPI driver system settings.
 */
#define UM32_SPI_USE_SPI1                   ${doc.UM32_SPI_USE_SPI1!"FALSE"}
#define UM32_SPI_USE_SPI2                   ${doc.UM32_SPI_USE_SPI2!"FALSE"}
#define UM32_SPI_USE_SPI3                   ${doc.UM32_SPI_USE_SPI3!"FALSE"}
#define UM32_SPI_USE_SPI4                   ${doc.UM32_SPI_USE_SPI4!"FALSE"}
#define UM32_SPI_SPI1_IRQ_PRIORITY          ${doc.UM32_SPI_SPI1_IRQ_PRIORITY!"10"}
#define UM32_SPI_SPI2_IRQ_PRIORITY          ${doc.UM32_SPI_SPI2_IRQ_PRIORITY!"10"}
#define UM32_SPI_SPI3_IRQ_PRIORITY          ${doc.UM32_SPI_SPI3_IRQ_PRIORITY!"10"}
#define UM32_SPI_SPI4_IRQ_PRIORITY          ${doc.UM32_SPI_SPI4_IRQ_PRIORITY!"10"}

/*
 * ST driver system settings.
 */
#define UM32_ST_IRQ_PRIORITY                ${doc.UM32_ST_IRQ_PRIORITY!"8"}
#define UM32_ST_USE_TIMER                   ${doc.UM32_ST_USE_TIMER!"2"}

/*
 * TRNG driver system settings.
 */
#define UM32_TRNG_USE_RNG1                  ${doc.UM32_TRNG_USE_RNG1!"FALSE"}

/*
 * UART driver system settings.
 */
#define UM32_UART_USE_UART1                 ${doc.UM32_UART_USE_UART1!"FALSE"}
#define UM32_UART_USE_UART2                 ${doc.UM32_UART_USE_UART2!"FALSE"}
#define UM32_UART_USE_UART3                 ${doc.UM32_UART_USE_UART3!"FALSE"}
#define UM32_UART_USE_UART4                 ${doc.UM32_UART_USE_UART4!"FALSE"}
#define UM32_UART_USE_UART5                 ${doc.UM32_UART_USE_UART5!"FALSE"}
#define UM32_UART_USE_UART6                 ${doc.UM32_UART_USE_UART6!"FALSE"}
#define UM32_UART_USE_USART7                ${doc.UM32_UART_USE_USART7!"FALSE"}
#define UM32_UART_USE_USART8                ${doc.UM32_UART_USE_USART8!"FALSE"}
#define UM32_UART_UART1_IRQ_PRIORITY        ${doc.UM32_UART_UART1_IRQ_PRIORITY!"12"}
#define UM32_UART_UART2_IRQ_PRIORITY        ${doc.UM32_UART_UART2_IRQ_PRIORITY!"12"}
#define UM32_UART_UART3_IRQ_PRIORITY        ${doc.UM32_UART_UART3_IRQ_PRIORITY!"12"}
#define UM32_UART_UART4_IRQ_PRIORITY        ${doc.UM32_UART_UART4_IRQ_PRIORITY!"12"}
#define UM32_UART_UART5_IRQ_PRIORITY        ${doc.UM32_UART_UART5_IRQ_PRIORITY!"12"}
#define UM32_UART_UART6_IRQ_PRIORITY        ${doc.UM32_UART_UART6_IRQ_PRIORITY!"12"}
#define UM32_UART_USART7_IRQ_PRIORITY       ${doc.UM32_UART_USART7_IRQ_PRIORITY!"12"}
#define UM32_UART_USART8_IRQ_PRIORITY       ${doc.UM32_UART_USART8_IRQ_PRIORITY!"12"}

/*
 * USB driver system settings.
 */
#define UM32_USB_USE_USB1                   ${doc.UM32_USB_USE_USB1!"FALSE"}
#define UM32_USB_USB1_IRQ_PRIORITY          ${doc.UM32_USB_USB1_IRQ_PRIORITY!"14"}
#define UM32_USB_HOST_WAKEUP_DURATION       ${doc.UM32_USB_HOST_WAKEUP_DURATION!"2"}

/*
 * WDG driver system settings.
 */
#define UM32_WDG_USE_IWDT                   ${doc.UM32_WDG_USE_IWDT!"FALSE"}
#define UM32_WDG_USE_WWDT                   ${doc.UM32_WDG_USE_WWDT!"FALSE"}
#define UM32_WDG_WWDT_IRQ_PRIORITY          ${doc.UM32_WDG_WWDT_IRQ_PRIORITY!"4"}

/*
 * WSPI driver system settings.
 */
#define UM32_WSPI_USE_QSPI1                 ${doc.UM32_WSPI_USE_QSPI1!"FALSE"}
#define UM32_WSPI_QSPI1_PRESCALER_VALUE     ${doc.UM32_WSPI_QSPI1_PRESCALER_VALUE!"8"}
#define UM32_WSPI_QSPI1_IRQ_PRIORITY        ${doc.UM32_WSPI_QSPI1_IRQ_PRIORITY!"10"}

#endif /* MCUCONF_H */
