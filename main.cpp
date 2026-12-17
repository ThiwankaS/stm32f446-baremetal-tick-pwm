#include <cstdint>
#include <iterator>
#include "clock.hpp"
#include "gpio.hpp"
#include "memory_map.hpp"
#include "register.hpp"

namespace {
    using RCC_AHB1ENR   = Register<stm32f446::regs::RCC_AHB1ENR_ADDRESS>;
    using RCC_APB1ENR   = Register<stm32f446::regs::RCC_APB1ENR_ADDRESS>;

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

    constexpr std::uint8_t LED_PIN1 =    5U;    // PA5 (LD2)
    constexpr std::uint8_t LED_PIN2 =    6U;    // PA6 (External LED, TIM3_CH1)
    constexpr std::uint8_t USR_BTN1 =   13U;    // PC13 (B1, active-low)

    constexpr std::uint32_t DUTY_LEVELS[] =  { 100U, 500U, 900U }; // // 10%, 50%, 90% of ARR+1

    constexpr std::uint32_t GPIO_PORT_A             = 1U << 0U;
    constexpr std::uint32_t GPIO_PORT_C             = 1U << 2U;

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
    using pin_led1 = GPIO_Pin<stm32f446::regs::GPIOA_BASE_ADDRESS, LED_PIN1>;
    using pin_led2 = GPIO_Pin<stm32f446::regs::GPIOA_BASE_ADDRESS, LED_PIN2>;
    using btn_user = GPIO_Pin<stm32f446::regs::GPIOC_BASE_ADDRESS, USR_BTN1>;

    pin_led1::set_output();
    pin_led2::set_AFR_function(2U);
    btn_user::set_no_pull();
    btn_user::set_input();
    
    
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
            pin_led1::write(led1_on);
        }

        // Poll & debounce PC13 (B1) -> cycle TIM3_CCR1 between 100, 500, 900
        const bool pressed = !btn_user::read();
        if(pressed) {
            if(debounce_ms < 20U) {
                debounce_ms++;
            } else if (!button_latched) {
                button_latched = true;
                duty_index = static_cast<std::uint8_t>((duty_index + 1U) % std::size(DUTY_LEVELS));
                TIM3_CCR1::write(DUTY_LEVELS[duty_index]);
            }
        } else {
            debounce_ms = 0U;
            button_latched = false;
        }
    }

    return 0;
}