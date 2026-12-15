/**
 * @file gpio_pin.hpp
 * @brief Zero-overhead, compile-time bound GPIO pin abstraction for STM32F4.
 *
 * Provides type-safe, stateless configuration helpers for individual STM32
 * GPIO pins built on top of `Register<Address>`.
 */

#pragma once

#include <cstdint>
#include "register.hpp"

/**
 * @brief Stateless abstraction for a single STM32 GPIO port pin.
 *
 * Automatically resolves port-relative register offsets (such as `AFRL` vs.
 * `AFRH`) at compile time based on the pin index.
 *
 * @tparam base_address Base physical address of the GPIO port (e.g., `0x40020000U` for `GPIOA`).
 * @tparam pin          Zero-based pin index within the port (`0` through `15`).
 *
 * @note The peripheral clock for the target GPIO port must be enabled in
 *       `RCC_AHB1ENR` before invoking any configuration methods.
 */
template <std::uint32_t base_address, std::uint8_t pin>
struct GPIO_Pin {
    static_assert(pin < 16U, "STM32 ports only have pins 0...15!");

    /// GPIO port mode register (`GPIOx_MODER`).
    using MODER = Register<base_address + 0x00U>;

    /// GPIO alternate function low (`GPIOx_AFRL`, pins 0–7) or high (`GPIOx_AFRH`, pins 8–15) register.
    using AFR   = Register<base_address + (pin < 8U ? 0x20U : 0x24U)>;

    /**
     * @brief Configures the pin for Alternate Function mode and selects its AF index.
     *
     * Programs the 4-bit alternate function nibble in `AFRL`/`AFRH` before
     * switching `MODER` to Alternate Function (`0b10`), preventing transient
     * routing to an unintended peripheral function.
     *
     * @param afr Alternate function selection (`0` through `15`, e.g., `2U` for `AF2`).
     */
    static void set_AFR_function(std::uint8_t afr) noexcept {
        constexpr std::uint32_t afr_shift  = (pin % 8U) * 4U;
        constexpr std::uint32_t mode_shift = pin * 2U;

        AFR::bit_modify(0b1111U << afr_shift, static_cast<std::uint32_t>(afr & 0b1111U) << afr_shift);
        MODER::bit_modify(0b11U << mode_shift, 0b10U << mode_shift);
    }
};