/**
 * @file clock.hpp
 * @brief System clock and PLL configuration interface for STM32F446RE.
 *
 * Declares clock tree initialization routines for switching to the external
 * ST-LINK HSE bypass clock and configuring the main PLL for 180 MHz SYSCLK.
 */

#pragma once

#include <cstdint>

namespace stm32f446::clock {

/**
 * @brief Switches SYSCLK to the external 8 MHz ST-LINK MCO clock in HSE bypass mode.
 *
 * Enables `HSEBYP` and `HSEON` in `RCC_CR`, polls `HSERDY` up to a bounded
 * timeout, and switches the system clock mux (`RCC_CFGR::SW`) to HSE. If HSE
 * fails to stabilize within the timeout window, HSE is disabled cleanly.
 *
 * @return `1U` if SYSCLK successfully switched to HSE; `0U` on timeout.
 */
[[nodiscard]] std::uint32_t switch_to_hse_bypass() noexcept;

/**
 * @brief Configures the main PLL and bus prescalers for 180 MHz operation.
 *
 * Sets Flash wait states, enables Power Over-Drive mode (required above
 * 168 MHz on STM32F446), configures AHB/APB1/APB2 prescalers (`HCLK = 180 MHz`,
 * `PCLK1 = 45 MHz`, `PCLK2 = 90 MHz`), and locks the main PLL from the 8 MHz
 * HSE input.
 *
 * @pre `switch_to_hse_bypass()` must succeed before calling this function.
 */
void init_pll_180mhz() noexcept;

} // namespace stm32f446::clock