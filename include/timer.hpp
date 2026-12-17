/**
 * @file timer.hpp
 * @brief Zero-overhead, compile-time bound timer abstractions for STM32F4.
 *
 * Provides type-safe, stateless wrappers for basic timers (`TIM6`/`TIM7`) and
 * general-purpose PWM output on channel 1 (`TIM2`–`TIM5`) built on top of
 * `Register<Address>`.
 */

#pragma once

#include "register.hpp"
#include <cstdint>

/**
 * @brief Stateless abstraction for an STM32 basic timer (e.g., `TIM6`, `TIM7`).
 *
 * Provides core counter, prescaler, auto-reload, and update-event polling
 * helpers using register offsets common to STM32F4 timers.
 *
 * @tparam base_address Base physical address of the timer peripheral
 *                      (e.g., `0x40001000U` for `TIM6`).
 *
 * @note The peripheral clock for the target timer must be enabled in
 *       `RCC_APB1ENR` (or `RCC_APB2ENR`) before invoking any methods.
 */
template <std::uint32_t base_address>
struct BasicTimer {
   
    /// Timer control register 1 (`TIMx_CR1`)
    using CR1   = Register<base_address + 0x00U>;
    /// Timer status register (`TIMx_SR`)
    using SR    = Register<base_address + 0x10U>;
    /// Timer event generation register (`TIMx_EGR`)
    using EGR   = Register<base_address + 0x14U>;
    /// Timer prescaler register (`TIMx_PSC`)
    using PSC   = Register<base_address + 0x28U>;
    /// Timer auto-reload register (`TIMx_ARR`)
    using ARR   = Register<base_address + 0x2CU>;

    /// Counter enable bit (`TIMx_CR1::CEN`)
    static constexpr std::uint32_t CR1_CEN    = 1U << 0U;
    /// Update interrupt flag bit (`TIMx_SR::UIF`)
    static constexpr std::uint32_t SR_UIF     = 1U << 0U;
    /// Value written to `TIMx_SR` to clear `UIF` (`rc_w0`)
    static constexpr std::uint32_t SR_UIF_CLR = 0U;
    /// Update generation bit (`TIMx_EGR::UG`)
    static constexpr std::uint32_t EGR_UG     = 1U << 0U;

    /**
     * @brief Configures the timer for periodic update ticks and starts counting.
     *
     * Loads `PSC` and `ARR`, forces an update event (`EGR::UG`) so the shadow
     * registers latch immediately, clears the resulting `UIF` flag, and enables
     * the counter (`CR1::CEN`).
     *
     * @param psc Prescaler value (`TIMx_PSC`, actual divider is `psc + 1`).
     * @param arr Auto-reload value (`TIMx_ARR`, period is `arr + 1` timer clocks).
     */
    static void init_ticks(std::uint32_t psc, std::uint32_t arr) noexcept {
        PSC::write(psc);
        ARR::write(arr);
        EGR::write(EGR_UG);
        SR::write(SR_UIF_CLR);
        CR1::bit_set(CR1_CEN);
    }

    /**
     * @brief Blocks until the specified number of timer update events occur.
     *
     * Polls `TIMx_SR::UIF` and clears it with a direct write after each period.
     *
     * @param ticks Number of timer overflow/update periods to wait.
     */
    static void wait_ticks(std::uint32_t ticks) noexcept {

        for(std::uint32_t i = 0; i < ticks; ++i) {
            // Wait until the Update Interrupt Flag (UIF, bit 0) is set by hardware
            while (!SR::bit_is_set(SR_UIF)) {
                // Wait for the update event flag (UIF)
            }
            SR::write(SR_UIF_CLR);
        }
    }
};

/**
 * @brief Stateless abstraction for an STM32 general-purpose timer configured for CH1 PWM.
 *
 * Extends `BasicTimer` with capture/compare registers (`CCMR1`, `CCER`, `CCR1`)
 * for PWM Mode 1 output on channel 1.
 *
 * @tparam base_address Base physical address of the timer peripheral
 *                      (e.g., `0x40000400U` for `TIM3`).
 *
 * @note The timer peripheral clock must be enabled and the corresponding GPIO
 *       pin must be configured to the timer's Alternate Function before use.
 */
template <std::uint32_t base_address>
struct GeneralTimer : BasicTimer<std::uint32_t base_address> {

    /// Capture/compare mode register 1 (`TIMx_CCMR1`)
    using CCMR1 = Register<base_address + 0x18U>;
    /// Capture/compare enable register (`TIMx_CCER`)
    using CCER  = Register<base_address + 0x20U>;
    /// Capture/compare register 1 (`TIMx_CCR1`)
    using CCR1  = Register<base_address + 0x34U>;

    /// Output compare 1 mode: PWM mode 1 (`0b110` in `OC1M`)
    static constexpr std::uint32_t CCMR1_OC1M_PWM1     = 0b110U << 4U;
    /// Output compare 1 preload enable (`TIMx_CCMR1::OC1PE`)
    static constexpr std::uint32_t CCMR1_OC1PE         = 1U << 3U;
    /// Capture/compare 1 output enable (`TIMx_CCER::CC1E`)
    static constexpr std::uint32_t CCER_CC1E           = 1U << 0U;

    /**
     * @brief Configures channel 1 for PWM Mode 1 output and starts the counter.
     *
     * Sets `PSC`, `ARR`, PWM1 mode with preload enabled, enables the CH1 output
     * in `CCER`, writes the initial compare value (`CCR1`), generates an update
     * event (`EGR::UG`), and starts the counter (`CR1::CEN`).
     *
     * @param psc  Prescaler value (`TIMx_PSC`, actual divider is `psc + 1`).
     * @param arr  Auto-reload value (`TIMx_ARR`, period is `arr + 1` timer clocks).
     * @param ccr1 Initial compare value (`TIMx_CCR1`, duty cycle is `ccr1 / (arr + 1)`).
     */
    static void init_pwm(std::uint32_t psc, std::uint32_t arr, std::uint32_t ccr1) noexcept {
        BasicTimer<base_address>::PSC::write(psc);
        BasicTimer<base_address>::ARR::write(arr);
        CCMR1::write(CCMR1_OC1M_PWM1 | CCMR1_OC1PE);
        CCER::write(CCER_CC1E);
        CCR1::write(ccr1);
        BasicTimer<base_address>::EGR::write(BasicTimer<base_address>::EGR_UG);
        BasicTimer<base_address>::CR1::bit_set(BasicTimer<base_address>::CR1_CEN);
    }

    /**
     * @brief Updates the PWM channel 1 compare value (`TIMx_CCR1`).
     *
     * With `OC1PE` enabled, the new duty cycle takes effect at the next update event.
     *
     * @param ccr1 New compare value (`0` to `ARR + 1`).
     */
    static void set_duty(std::uint32_t ccr1) noexcept {
        CCR1::write(ccr1);
    }

};