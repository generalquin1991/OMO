# OMO MCU Pin Map

## Baseline

| Field | Value |
|---|---|
| Netlist export | `02_hardware/source/Netlist_OMO_SCH_V00R00P01_2026-11-30.asc` |
| Export remark | `OMO_V00R00P01 -- 2026-11-30 17:33:01` |
| SHA-256 | `be8f6bc8e31c9ecfd3b53b070d9235206b8a44d895c86f5f8b987359081c6e19` |
| MCU | U5, FT61F145-TRB, TSSOP-20 |
| Pin-function source | `02_hardware/datasheets/FT61F145-TRB.pdf`, Rev. 1.06 |

The net column records connectivity from the current export. Peripheral names are the MCU datasheet functions for the package pin. Direction, reset state, thresholds, timing and configuration-word values remain open until the exact firmware requirements and device configuration are approved.

## Package pin map

| Pin | Port / datasheet functions | Connected net | Board-level role |
|---:|---|---|---|
| 1 | PA5 / TIM2_CH1 / UART_CK / LVDOUT | `MCU_PWM_F` | Fan PWM command |
| 2 | PA6 / UART_TX / AN3 | `SYS_TX` | Serial transmit/debug |
| 3 | PA7 / CLKO / TIM1_CH4 remap / UART_RX / AN4 | `NTC_COM_ANA` | Shared NTC analog-bias node |
| 4 | PC0 / TIM1_CH1N / MCLRB / AN5 | `ISENSE` | Fan current-sense input |
| 5 | PC1 / OSC1 | `BUTTON` | Power button input |
| 6 | PB7 / OSC2 | `POWER_HOLD` | System power-hold control |
| 8 | PB6 / UART_TX remap / ISPDAT / AN6 | `ISP_DAT` | Programming data |
| 10 | PB5 / LVDOUT / TIM2_CH3 | `NTC_EN` | NTC bias enable control |
| 11 | PB4 / LVDOUT / TIM1_BKIN | `CHRG#` | Charger status input |
| 12 | PB3 / LVDOUT / ADC_ETR / TIM1_ETR | `CHG_EN` | Charger CE control |
| 13 | PB2 / TIM1_CH3 | `VUSB_DETECT` | USB-present sense |
| 14 | PB1 / TIM1_CH2N / TIM1_CH4 / CLKO / AN0 | `NTC1` | Battery 1 temperature ADC |
| 15 | PB0 / TIM1_CH2 remap / TIM2_CH1 remap / TIM1_CH3N | `STDBY#` | Charger status input |
| 16 | PA0 / TIM1_CH1 / VREFN | `LED_R` | Red indicator control |
| 17 | PA1 / TIM1_CH2 / VREFP | `LED_G` | Green indicator control |
| 18 | PA2 / TIM1_CH4 remap / ISPCK / UART_RX remap | `ISP_CK` | Programming clock |
| 19 | PA3 / TIM2_CH3 remap / AN1 | `NTC3` | Battery 3 temperature ADC |
| 20 | PA4 / TIM2_CH2 / ADC_ETR / AN2 | `NTC2` | Battery 2 temperature ADC |

Pins 7 and 9 are GND and VDD respectively. All 18 GPIO-capable package pins have a net assignment in this export; the programmer pins are also brought to H5.

## Hardware relationships

- U2 MSTP4056H pin 8 (CE) shares `CHG_EN` with U5 pin 12. U2 status outputs CHRG and STDBY connect to U5 pins 11 and 15. The owner has specified that CE is enabled by default while the MCU is not running; firmware must preserve that intended behavior.
- H1/H2/H3 provide separate `NTC1`/`NTC2`/`NTC3` inputs. Q1 and `NTC_EN` switch the shared `NTC_COM_ANA` bias path.
- U5 pin 4 is multiplexed with MCLRB; confirm the required MCLR configuration before using it as an ADC input. U5 pins 5 and 6 are multiplexed with OSC1/OSC2; confirm the clock configuration that permits their button and power-hold roles.
- U5 pin 1 drives the fan control path through the board circuitry. Fan RPM is open-loop. Fan startup/stall supply margin is reserved for hardware testing, per owner direction.
- `CHRG#` and `STDBY#` are active-low signal names; verify device output behavior and MCU input bias against the charger datasheet and schematic before coding.

## Still needed before application firmware

- Approved hardware release and matching BOM.
- MCU oscillator/reset/configuration-word choices and compiler project settings.
- Product-approved button timing, charge-status indication behavior, NTC decision thresholds/fault policy, and fan PWM frequency/duty policy.
- Confirmed FMD IDE/compiler/programmer versions and a successful clean build using the intended FT61F145 device selection.
