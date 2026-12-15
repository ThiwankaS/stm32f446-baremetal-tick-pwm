# STM32F446 Bare-Metal Timebase & PWM Dimmer

Bare-metal firmware for the **STM32F446RE (NUCLEO-F446RE)** written directly against memory-mapped registers (CMSIS/HAL-free). The project combines a deterministic 1 ms hardware timebase with hardware-driven PWM LED dimming and debounced button input.

## Overview
* **Deterministic Timebase (`TIM6`):** Configured on APB1 (90 MHz timer clock) to generate an exact 1 ms tick (`PSC = 89`, `ARR = 999`), driving a 1 Hz status heartbeat on the onboard LED (`PA5`).
* **Hardware PWM Dimming (`TIM3`):** Outputs a 1 kHz PWM signal on `PA6` (`AF2`, `TIM3_CH1`) with zero CPU overhead.
* **Interactive Duty-Cycle Control (`PC13`):** Polls and debounces the user button (`B1`) using the `TIM6` tick to cycle brightness between **10%**, **50%**, and **90%** (`CCR1` = `100`, `500`, `900`).

## Hardware Connections
| Pin | Peripheral / Function | Description |
| :--- | :--- | :--- |
| **PA5** | `GPIO Output` | Onboard LED (`LD2`) — 1 Hz heartbeat |
| **PA6** | `TIM3_CH1` (`AF2`) | External LED (via current-limiting resistor) — 1 kHz PWM |
| **PC13** | `GPIO Input` | Onboard User Button (`B1`) — active-low brightness step |

## Clock & Timer Configuration
* **System Clock:** 180 MHz (PLL)
* **APB1 Timer Clock:** 90 MHz (`PCLK1` = 45 MHz × 2 timer multiplier)
* **TIM6 (1 ms tick):** `90 MHz / (89 + 1) / (999 + 1) = 1 kHz` (1 ms period)
* **TIM3 (1 kHz PWM):** `90 MHz / (89 + 1) / (999 + 1) = 1 kHz` (PWM Mode 1, preload enabled)

## Build & Flash
Requires `arm-none-eabi-gcc` and `openocd` (or `st-flash`):

```bash
make
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program build/firmware.elf verify reset exit"
