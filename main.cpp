#include <cstddef>
#include <cstdint>
#include <iterator>
#include "clock.hpp"
#include "gpio.hpp"
#include "memory_map.hpp"
#include "register.hpp"
#include "timer.hpp"

namespace {
    using RCC_AHB1ENR   = Register<stm32f446::regs::RCC_AHB1ENR_ADDRESS>;
    using RCC_APB1ENR   = Register<stm32f446::regs::RCC_APB1ENR_ADDRESS>;

    constexpr std::uint8_t LED_PIN1 =    5U;    // PA5 (LD2)
    constexpr std::uint8_t LED_PIN2 =    6U;    // PA6 (External LED, TIM3_CH1)
    constexpr std::uint8_t USR_BTN1 =   13U;    // PC13 (B1, active-low)

    constexpr std::uint32_t DUTY_LEVELS[] =  { 100U, 500U, 900U }; // 10%, 50%, 90% of ARR+1

    constexpr std::uint32_t GPIO_PORT_A             = 1U << 0U;
    constexpr std::uint32_t GPIO_PORT_C             = 1U << 2U;

    constexpr std::uint32_t TIM6_APB1ENR_EN         = 1U << 4U;
    constexpr std::uint32_t TIM3_APB1ENR_EN         = 1U << 1U;
    
    constexpr std::uint32_t PSC_DIV                 = 89U;
    constexpr std::uint32_t ARR_COUNT               = 999U;
} // namespace


int main() {

    stm32f446::clock::init_pll_180mhz();

    // Initialize TIM6 for 1 ms tick (90 MHz -> PSC = 89, ARR = 999)
    RCC_APB1ENR::bit_set(TIM6_APB1ENR_EN);
    static_cast<void>(RCC_APB1ENR::read()); // Dummy read for clock synchronizing

    using TickerTimer = BasicTimer<stm32f446::regs::TIM6_BASE_ADDRESS>;
    TickerTimer::init_ticks(PSC_DIV, ARR_COUNT);

    // Initialize TIM3 for 1 kHz PWM on CH1 (90 MHz -> PSC = 89, ARR = 999, CCR1 = 100)
    RCC_APB1ENR::bit_set(TIM3_APB1ENR_EN);
    static_cast<void>(RCC_APB1ENR::read()); // Dummy read for clock synchronizing

    using PWMTimer = GeneralTimer<stm32f446::regs::TIM3_BASE_ADDRESS>;
    PWMTimer::init_pwm(PSC_DIV, ARR_COUNT, DUTY_LEVELS[0]);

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

    std::uint32_t ms_ticks      = 0U;
    bool led1_on                = false;
    std::uint8_t duty_index     = 0U;
    std::uint8_t debounce_ms    = 0U;
    bool button_latched         = false;

    while (true) {
        // Wait 1 ms using TIM6
        TickerTimer::wait_ticks(1U);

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
                duty_index = static_cast<std::uint8_t>((duty_index + 1U) % std::size_t(DUTY_LEVELS));
                PWMTimer::set_duty(DUTY_LEVELS[duty_index]);
            }
        } else {
            debounce_ms = 0U;
            button_latched = false;
        }
    }

    return 0;
}