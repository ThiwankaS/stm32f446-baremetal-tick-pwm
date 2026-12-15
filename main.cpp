#include <cstdint>
#include "clock.hpp"
#include "gpio_pin.hpp"
#include "memory_map.hpp"
#include "register.hpp"

int main() {
    stm32f446::clock::init_pll_180mhz();

    // 1. Enable GPIOA & GPIOC clocks in RCC_AHB1ENR
    // 2. Configure PA5 as output (LD2), PA6 as AF2 (TIM3_CH1), PC13 as input (B1)
    // 3. Initialize TIM6 for 1 ms tick (90 MHz -> PSC = 89, ARR = 999)
    // 4. Initialize TIM3 for 1 kHz PWM on CH1 (90 MHz -> PSC = 89, ARR = 999, CCR1 = 100)

    while (true) {
        // Wait 1 ms using TIM6
        // Every 500 ms -> toggle PA5 (LD2)
        // Poll & debounce PC13 (B1) -> cycle TIM3_CCR1 between 100, 500, 900
    }
}