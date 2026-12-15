/**
 * @file    stm32f446_regs.hpp
 * @brief   Bare-metal memory-mapped register addresses for STM32F446RE.
 *
 * @details Reference Documentation:
 *          - [RM0390] STM32F446xx Reference Manual (Peripheral memory map & register offsets)
 *          - [PM0214] STM32 Cortex-M4 MCUs and MPUs Programming Manual (Core PPB / SysTick registers)
 */

#pragma once

#include <cstdint>

namespace stm32f446::regs {

    // ============================================================================
    // 1. Peripheral & Core Base Addresses
    // ============================================================================

    /// @brief APB1 Peripheral Base Addresses [RM0390, Section 2.2.2, Table 1]
    constexpr std::uint32_t PWR_BASE_ADDRESS        = 0x4000'7000U; // Power controller (PWR)

    /// @brief AHB1 Peripheral Base Addresses [RM0390, Section 2.2.2, Table 1]
    constexpr std::uint32_t GPIOA_BASE_ADDRESS      = 0x4002'0000U; // General-purpose I/O Port A (GPIOA)
    constexpr std::uint32_t RCC_BASE_ADDRESS        = 0x4002'3800U; // Reset and clock control (RCC)
    constexpr std::uint32_t FLASH_BASE_ADDRESS      = 0x4002'3C00U; // Flash interface registers

    /// @brief Cortex-M4 Private Peripheral Bus (PPB) Base Addresses [PM0214, Section 4.4]
    constexpr std::uint32_t SYST_CLOCK_BASE_ADDRESS = 0xE000'E010U; // System timer (SysTick)


    // ============================================================================
    // 2. Power Control Registers (PWR) — [RM0390, Section 5.4]
    // ============================================================================
    constexpr std::uint32_t PWR_CR_ADDRESS          = PWR_BASE_ADDRESS + 0x00U; // Power control register [RM0390, 5.4.1]
    constexpr std::uint32_t PWR_CSR_ADDRESS         = PWR_BASE_ADDRESS + 0x04U; // Power control/status register [RM0390, 5.4.2]


    // ============================================================================
    // 3. Flash Interface Registers (FLASH) — [RM0390, Section 3.9]
    // ============================================================================
    constexpr std::uint32_t FLASH_ACR_ADDRESS       = FLASH_BASE_ADDRESS + 0x00U; // Flash access control register [RM0390, 3.9.1]


    // ============================================================================
    // 4. Reset and Clock Control Registers (RCC) — [RM0390, Section 6.3]
    // ============================================================================
    constexpr std::uint32_t RCC_CR_ADDRESS          = RCC_BASE_ADDRESS + 0x00U; // Clock control register [RM0390, 6.3.1]
    constexpr std::uint32_t RCC_PLLCFGR_ADDRESS     = RCC_BASE_ADDRESS + 0x04U; // PLL configuration register [RM0390, 6.3.2]
    constexpr std::uint32_t RCC_CFGR_ADDRESS        = RCC_BASE_ADDRESS + 0x08U; // Clock configuration register [RM0390, 6.3.3]
    constexpr std::uint32_t RCC_AHB1ENR_ADDRESS     = RCC_BASE_ADDRESS + 0x30U; // AHB1 peripheral clock enable [RM0390, 6.3.10]
    constexpr std::uint32_t RCC_APB1ENR_ADDRESS     = RCC_BASE_ADDRESS + 0x40U; // APB1 peripheral clock enable [RM0390, 6.3.13]


    // ============================================================================
    // 5. General-Purpose I/O Port A Registers (GPIOA) — [RM0390, Section 7.4]
    // ============================================================================
    constexpr std::uint32_t GPIOA_MODER_ADDRESS     = GPIOA_BASE_ADDRESS + 0x00U; // Port mode register [RM0390, 7.4.1]
    constexpr std::uint32_t GPIOA_OSPEEDR_ADDRESS   = GPIOA_BASE_ADDRESS + 0x08U; // Port out put speed register [RM0390, 7.4.3]
    constexpr std::uint32_t GPIOA_BSRR_ADDRESS      = GPIOA_BASE_ADDRESS + 0x18U; // Port bit set/reset register [RM0390, 7.4.7]
    constexpr std::uint32_t GPIOA_AFRH_ADDRESS      = GPIOA_BASE_ADDRESS + 0x20U; // Port alternate function high register [RM0390, 7.4.9]


    // ============================================================================
    // 6. Cortex-M4 SysTick Timer Registers — [PM0214, Section 4.4]
    // ============================================================================
    constexpr std::uint32_t SYST_CLOCK_CTRL_ADDRESS   = SYST_CLOCK_BASE_ADDRESS + 0x00U; // SysTick control & status (STK_CTRL) [PM0214, 4.4.1]
    constexpr std::uint32_t SYST_CLOCK_RELOAD_ADDRESS = SYST_CLOCK_BASE_ADDRESS + 0x04U; // SysTick reload value (STK_LOAD) [PM0214, 4.4.2]
    constexpr std::uint32_t SYST_CLOCK_CURVAL_ADDRESS = SYST_CLOCK_BASE_ADDRESS + 0x08U; // SysTick current value (STK_VAL) [PM0214, 4.4.3]

} // namespace stm32f446::regs