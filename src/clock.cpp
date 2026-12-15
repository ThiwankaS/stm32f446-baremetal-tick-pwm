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

// RM0390 Official Register Bit Definitions
constexpr std::uint32_t RCC_APB1ENR_PWREN       = (1U << 28U);

constexpr std::uint32_t PWR_CR_VOS              = (0b11U << 14U);
constexpr std::uint32_t PWR_CR_ODEN             = (1U << 16U);
constexpr std::uint32_t PWR_CR_ODSWEN           = (1U << 17U);

constexpr std::uint32_t PWR_CSR_ODRDY           = (1U << 16U);
constexpr std::uint32_t PWR_CSR_ODSWRDY         = (1U << 17U);

constexpr std::uint32_t FLASH_ACR_LATENCY       = (0b1111U << 0U);
constexpr std::uint32_t FLASH_ACR_LATENCY_5WS   = (5U << 0U);
constexpr std::uint32_t FLASH_ACR_PRFTEN        = (1U << 8U);
constexpr std::uint32_t FLASH_ACR_ICEN          = (1U << 9U);
constexpr std::uint32_t FLASH_ACR_DCEN          = (1U << 10U);

constexpr std::uint32_t RCC_PLLCFGR_PLLM        = (8U << 0U);
constexpr std::uint32_t RCC_PLLCFGR_PLLN        = (180U << 6U);
constexpr std::uint32_t RCC_PLLCFGR_PLLP        = (0b00U << 16U);
constexpr std::uint32_t RCC_PLLCFGR_PLLSRC_HSI  = (0U << 22U);
constexpr std::uint32_t RCC_PLLCFGR_PLLQ        = (8U << 24U);

constexpr std::uint32_t RCC_CR_PLLON            = (1U << 24U);
constexpr std::uint32_t RCC_CR_PLLRDY           = (1U << 25U);

constexpr std::uint32_t RCC_CFGR_SW             = (0b11U << 0U);
constexpr std::uint32_t RCC_CFGR_SW_PLL         = (0b10U << 0U);
constexpr std::uint32_t RCC_CFGR_SWS            = (0b11U << 2U);
constexpr std::uint32_t RCC_CFGR_SWS_PLL        = (0b10U << 2U);
constexpr std::uint32_t RCC_CFGR_HPRE           = (0b1111U << 4U);
constexpr std::uint32_t RCC_CFGR_HPRE_DIV1      = (0b0000U << 4U);
constexpr std::uint32_t RCC_CFGR_PPRE1          = (0b111U << 10U);
constexpr std::uint32_t RCC_CFGR_PPRE1_DIV4     = (0b101U << 10U);
constexpr std::uint32_t RCC_CFGR_PPRE2          = (0b111U << 13U);
constexpr std::uint32_t RCC_CFGR_PPRE2_DIV2     = (0b100U << 13U);

} // namespace

namespace stm32f446::clock {

void init_pll_180mhz() noexcept {
    // 1. Enable PWR peripheral clock and select Voltage Scale 1 (VOS[15:14] = 0b11)
    RCC_APB1ENR::bit_set(RCC_APB1ENR_PWREN);
    static_cast<void>(RCC_APB1ENR::read());
    PWR_CR::bit_modify(PWR_CR_VOS, PWR_CR_VOS);

    // 2. Enable Over-Drive mode (required > 168 MHz) and wait for ODRDY & ODSWRDY
    PWR_CR::bit_set(PWR_CR_ODEN);
    while (!PWR_CSR::bit_is_set(PWR_CSR_ODRDY)) {}

    PWR_CR::bit_set(PWR_CR_ODSWEN);
    while (!PWR_CSR::bit_is_set(PWR_CSR_ODSWRDY)) {}

    // 3. Configure Flash latency (5 WS for 180 MHz @ 3.3V) and enable Prefetch + I/D-Caches
    FLASH_ACR::bit_modify(
        FLASH_ACR_LATENCY | FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN,
        FLASH_ACR_LATENCY_5WS | FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN
    );
    static_cast<void>(FLASH_ACR::read());

    // 4. Configure main PLL: HSI (16 MHz) / PLLM(8) * PLLN(180) / PLLP(2) = 180 MHz
    constexpr std::uint32_t pll_cfg = RCC_PLLCFGR_PLLM
                                    | RCC_PLLCFGR_PLLN
                                    | RCC_PLLCFGR_PLLP
                                    | RCC_PLLCFGR_PLLSRC_HSI
                                    | RCC_PLLCFGR_PLLQ;
    RCC_PLLCFGR::write(pll_cfg);
    static_cast<void>(RCC_PLLCFGR::read());

    // 5. Enable main PLL and wait until PLLRDY (bit 25) is set
    RCC_CR::bit_set(RCC_CR_PLLON);
    while (!RCC_CR::bit_is_set(RCC_CR_PLLRDY)) {}

    // 6. Configure bus prescalers: HPRE = /1 (180 MHz), PPRE1 = /4 (45 MHz), PPRE2 = /2 (90 MHz)
    constexpr std::uint32_t cfgr_mask  = RCC_CFGR_PPRE2 | RCC_CFGR_PPRE1 | RCC_CFGR_HPRE;
    constexpr std::uint32_t cfgr_value = RCC_CFGR_PPRE2_DIV2 | RCC_CFGR_PPRE1_DIV4 | RCC_CFGR_HPRE_DIV1;
    RCC_CFGR::bit_modify(cfgr_mask, cfgr_value);

    // 7. Switch SYSCLK source to PLL_P (0b10) and wait until SWS[3:2] confirms active
    RCC_CFGR::bit_modify(RCC_CFGR_SW, RCC_CFGR_SW_PLL);
    while ((RCC_CFGR::read() & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {}
}

} // namespace stm32f446::clock