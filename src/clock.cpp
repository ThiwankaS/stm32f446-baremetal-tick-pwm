/**
 * @file clock.cpp
 * @brief System clock and PLL configuration implementation for STM32F446RE.
 */

#include "clock.hpp"
#include <cstdint>
#include "memory_map.hpp"
#include "register.hpp"

namespace {

using RCC_CR      = Register<stm32f446::regs::RCC_CR_ADDRESS>;
using RCC_CFGR    = Register<stm32f446::regs::RCC_CFGR_ADDRESS>;
using RCC_PLLCFGR = Register<stm32f446::regs::RCC_PLLCFGR_ADDRESS>;
using RCC_APB1ENR = Register<stm32f446::regs::RCC_APB1ENR_ADDRESS>;

using PWR_CR      = Register<stm32f446::regs::PWR_CR_ADDRESS>;
using PWR_CSR     = Register<stm32f446::regs::PWR_CSR_ADDRESS>;
using FLASH_ACR   = Register<stm32f446::regs::FLASH_ACR_ADDRESS>;

} // namespace

namespace stm32f446::clock {

void init_pll_180mhz() noexcept {
    // 1. Enable PWR peripheral clock and select Voltage Scale 1 (VOS[15:14] = 0b11)
    RCC_APB1ENR::bit_set(1U << 28U);
    static_cast<void>(RCC_APB1ENR::read());
    PWR_CR::bit_modify(0b11U << 14U, 0b11U << 14U);

    // 2. Enable Over-Drive mode (required > 168 MHz) and wait for ODRDY & ODSWRDY
    PWR_CR::bit_set(1U << 16U);
    while (!PWR_CSR::bit_is_set(1U << 16U)) {}

    PWR_CR::bit_set(1U << 17U);
    while (!PWR_CSR::bit_is_set(1U << 17U)) {}

    // 3. Configure Flash latency (5 WS for 180 MHz @ 3.3V) and enable Prefetch + I/D-Caches
    FLASH_ACR::bit_modify(0xFU | (0b111U << 8U), 5U | (1U << 8U) | (1U << 9U) | (1U << 10U));
    static_cast<void>(FLASH_ACR::read());

    // 4. Configure main PLL: HSI (16 MHz) / PLLM(8) * PLLN(180) / PLLP(2) = 180 MHz
    constexpr std::uint32_t pll_cfg = (8U    << 0U)   // PLLM = 8 (2 MHz VCO input)
                                    | (180U  << 6U)   // PLLN = 180 (360 MHz VCO output)
                                    | (0b00U << 16U)  // PLLP = /2 (180 MHz SYSCLK)
                                    | (0U    << 22U)  // PLLSRC = HSI (16 MHz)
                                    | (8U    << 24U); // PLLQ = /8 (45 MHz)
    RCC_PLLCFGR::write(pll_cfg);
    static_cast<void>(RCC_PLLCFGR::read());

    // 5. Enable main PLL and wait until PLLRDY (bit 25) is set
    RCC_CR::bit_set(1U << 24U);
    while (!RCC_CR::bit_is_set(1U << 25U)) {}

    // 6. Configure bus prescalers: HPRE = /1 (180 MHz), PPRE1 = /4 (45 MHz), PPRE2 = /2 (90 MHz)
    constexpr std::uint32_t cfgr_mask  = (0b111U << 13U) | (0b111U << 10U) | (0b1111U << 4U);
    constexpr std::uint32_t cfgr_value = (0b100U << 13U) | (0b101U << 10U) | (0b0000U << 4U);
    RCC_CFGR::bit_modify(cfgr_mask, cfgr_value);

    // 7. Switch SYSCLK source to PLL_P (0b10) and wait until SWS[3:2] confirms active
    RCC_CFGR::bit_modify(0b11U, 0b10U);
    while (((RCC_CFGR::read() >> 2U) & 0b11U) != 0b10U) {}
}

} // namespace stm32f446::clock