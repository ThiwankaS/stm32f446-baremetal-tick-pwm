#include <cstdint>
#include "clock.hpp"
#include "gpio.hpp"
#include "memory_map.hpp"
#include "register.hpp"

namespace {
    using RCC_AHB1ENR   = Register<stm32f446::regs::RCC_AHB1ENR_ADDRESS>;
    using RCC_APB1ENR   = Register<stm32f446::regs::RCC_APB1ENR_ADDRESS>;

    using GPIOA_AFRL    = Register<stm32f446::regs::GPIOA_AFRL_ADDRESS>;
    using GPIOA_BSRR    = Register<stm32f446::regs::GPIOA_BSRR_ADDRESS>;
    using GPIOA_MODER   = Register<stm32f446::regs::GPIOA_MODER_ADDRESS>;

    using GPIOC_PUPDR   = Register<stm32f446::regs::GPIOC_PUPDR_ADDRESS>;
    using GPIOC_MODER   = Register<stm32f446::regs::GPIOC_MODER_ADDRESS>;
    using GPIOC_IDR     = Register<stm32f446::regs::GPIOC_IDR_ADDRESS>;

    using TIM6_CR1      = Register<stm32f446::regs::TIM6_CR1>;
    using TIM6_SR       = Register<stm32f446::regs::TIM6_SR>;
    using TIM6_EGR      = Register<stm32f446::regs::TIM6_EGR>;
    using TIM6_PSC      = Register<stm32f446::regs::TIM6_PSC>;
    using TIM6_ARR      = Register<stm32f446::regs::TIM6_ARR>;

    using TIM3_CR1      = Register<stm32f446::regs::TIM3_CR1>;
    using TIM3_EGR      = Register<stm32f446::regs::TIM3_EGR>;
    using TIM3_CCMR1    = Register<stm32f446::regs::TIM3_CCMR1>;
    using TIM3_CCER     = Register<stm32f446::regs::TIM3_CCER>;
    using TIM3_CCR1     = Register<stm32f446::regs::TIM3_CCR1>;
    using TIM3_PSC      = Register<stm32f446::regs::TIM3_PSC>;
    using TIM3_ARR      = Register<stm32f446::regs::TIM3_ARR>;

    constexpr std::uint8_t LED_PIN1 =    5U;    // PA5 (LD2
    constexpr std::uint8_t LED_PIN2 =    6U;    // PA6 (External LED, TIM3_CH1)
    constexpr std::uint8_t USR_BTN1 =   13U;    // PC13 (B1, active-low)

    constexpr std::uint32_t DUTY_LEVELS[] =  { 100U, 500U, 900U }; // // 10%, 50%, 90% of ARR+1

    constexpr std::uint32_t GPIO_PORT_A             = 1U << 0U;
    constexpr std::uint32_t GPIO_PORT_C             = 1U << 2U;

    constexpr std::uint32_t PIN_PA5_OUTPUT_CLR      = 0b11U << (2U *  LED_PIN1);
    constexpr std::uint32_t PIN_PA5_OUTPUT_SET      = 0b01U << (2U *  LED_PIN1);
    constexpr std::uint32_t PIN_PA6_ALT_CLR         = 0b11U << (2U *  LED_PIN2);
    constexpr std::uint32_t PIN_PA6_ALT_SET         = 0b10U << (2U *  LED_PIN2);
    constexpr std::uint32_t PIN_PC13_INPUT_CLR      = 0b11U << (2U * USR_BTN1);
    constexpr std::uint32_t PIN_PC13_INPUT_SET      = 0b00U << (2U * USR_BTN1);
    constexpr std::uint32_t PIN_PC13_PUPDR_CLR      = 0b11U << (2U * USR_BTN1);
    constexpr std::uint32_t PIN_PC13_PUPDR_SET      = 0b00U << (2U * USR_BTN1);
    constexpr std::uint32_t PIN_PA6_AFR_LOW_AF2_CLR = 0b1111U << (4U * LED_PIN2);
    constexpr std::uint32_t PIN_PA6_AFR_LOW_AF2_SET = 0b0010U << (4U * LED_PIN2);

    constexpr std::uint32_t TIM6_APB1ENR_EN         = 1U << 4U;
    constexpr std::uint32_t TIM3_APB1ENR_EN         = 1U << 1U;
    
    constexpr std::uint32_t TIM_CR1_CEN             = 1U << 0U;
    constexpr std::uint32_t TIM_SR_UIF              = 1U << 0U;
    constexpr std::uint32_t TIM_SR_UIF_RESET        = 0U;
    constexpr std::uint32_t TIM_EGR_UG              = 1U << 0U;
    constexpr std::uint32_t TIM_CCMR1_OC1M_PWM1     = 0b110U << 4U;
    constexpr std::uint32_t TIM_CCMR1_OC1PE         = 1U << 3U;
    constexpr std::uint32_t TIM_CCER_CC1E           = 1U << 0U;
    
    constexpr std::uint32_t PSC_DIV                 = 89U;
    constexpr std::uint32_t ARR_COUNT               = 999U;
    constexpr std::uint32_t USER_BTTN_PRESSED       = 1U << USR_BTN1;
} // namespace

static void tim6_init() noexcept {
    RCC_APB1ENR::bit_set(TIM6_APB1ENR_EN);
    static_cast<void>(RCC_APB1ENR::read()); // Dummy read for clock synchronizing

    TIM6_PSC::write(PSC_DIV);
    TIM6_ARR::write(ARR_COUNT);
    TIM6_EGR::bit_set(TIM_EGR_UG);
    TIM6_SR::write(TIM_SR_UIF_RESET);
    TIM6_CR1::bit_set(TIM_CR1_CEN);
}

static void tim3_init() noexcept {
    RCC_APB1ENR::bit_set(TIM3_APB1ENR_EN);
    static_cast<void>(RCC_APB1ENR::read()); // Dummy read for clock synchronizing

    TIM3_PSC::write(PSC_DIV);
    TIM3_ARR::write(ARR_COUNT);
    TIM3_CCMR1::write(TIM_CCMR1_OC1M_PWM1 | TIM_CCMR1_OC1PE);
    TIM3_CCER::write(TIM_CCER_CC1E);
    TIM3_CCR1::write(DUTY_LEVELS[0]);
    TIM3_EGR::write(TIM_EGR_UG);
    TIM3_CR1::bit_set(TIM_CR1_CEN);
}

static void wait_ms(std::uint32_t delay_time) noexcept {
    for(std::uint32_t i = 0; i < delay_time; i++) {
        // Wait until the Update Interrupt Flag (UIF, bit 0) is set by hardware
        while (!TIM6_SR::bit_is_set(TIM_SR_UIF)) {
            // exact 1 ms hardware delay
        }
        TIM6_SR::write(TIM_SR_UIF_RESET);
    }
}

int main() {

    stm32f446::clock::init_pll_180mhz();

    // Enable GPIOA & GPIOC clocks in RCC_AHB1ENR
    RCC_AHB1ENR::bit_set(GPIO_PORT_A | GPIO_PORT_C);
    static_cast<void>(RCC_AHB1ENR::read()); // Dummy read for clock synchronizing

    // Configure PA5 as output, PA6 as AF2 (TIM3_CH1), PC13 as input (no internal pull)
    GPIOA_MODER::bit_modify(PIN_PA5_OUTPUT_CLR, PIN_PA5_OUTPUT_SET);
    GPIOA_AFRL::bit_modify(PIN_PA6_AFR_LOW_AF2_CLR, PIN_PA6_AFR_LOW_AF2_SET);
    GPIOA_MODER::bit_modify(PIN_PA6_ALT_CLR, PIN_PA6_ALT_SET);

    GPIOC_MODER::bit_modify(PIN_PC13_INPUT_CLR, PIN_PC13_INPUT_SET);
    GPIOC_PUPDR::bit_modify(PIN_PC13_PUPDR_CLR, PIN_PC13_PUPDR_SET);
    

    // Initialize TIM6 for 1 ms tick (90 MHz -> PSC = 89, ARR = 999)
    tim6_init();

    // Initialize TIM3 for 1 kHz PWM on CH1 (90 MHz -> PSC = 89, ARR = 999, CCR1 = 100)
    tim3_init();

    std::uint32_t ms_ticks      = 0U;
    bool led1_on                = false;
    std::uint8_t duty_index     = 0U;
    std::uint8_t debounce_ms    = 0U;
    bool button_latched         = false;

    while (true) {
        // Wait 1 ms using TIM6
        wait_ms(1U);

        // Every 500 ms -> toggle PA5 (LD2)
        if(++ms_ticks >= 500U) {
            ms_ticks = 0U;
            led1_on = !led1_on;
            GPIOA_BSRR::write(led1_on ? (1U << LED_PIN1) : (1U << (LED_PIN1 + 16U)));
        }

        // Poll & debounce PC13 (B1) -> cycle TIM3_CCR1 between 100, 500, 900
        const bool pressed = !GPIOC_IDR::bit_is_set(USER_BTTN_PRESSED);
        if(pressed) {
            if(debounce_ms < 20U) {
                debounce_ms++;
            } else if (!button_latched) {
                button_latched = true;
                duty_index = static_cast<std::uint8_t>((duty_index + 1U) % 3U);
                TIM3_CCR1::write(DUTY_LEVELS[duty_index]);
            }
        } else {
            debounce_ms = 0U;
            button_latched = false;
        }
    }

    return 0;
}