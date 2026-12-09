# OMO Hardware Bring-up

This temporary bring-up image checks the board interfaces before the product
state machine is connected to real inputs and outputs.

## What it does

- Initializes the internal oscillator and the MCU pins used by the board checks.
- Lights red, green, then both LED channels for 250 ms each.
- Starts TIM2_CH1 on PA5 using the FMD TIM2 PWM example's timer setup and a
  50% compare value. Verify the actual frequency and polarity at TP10 with a
  scope; the board export routes PA5 through R20 to the fan MOSFET gate.
- Samples PC0/AN5 and exposes the raw ADC count as `g_omo_isense_adc_raw`.
  `g_omo_isense_current_ma` is updated only after `g_omo_isense_vdd_mv` is set
  to the measured MCU VDD in the debugger.

## Preconditions and bench sequence

1. In the FMDIDE device options, select the internal oscillator and configure
   MCLRE so PC0 is GPIO. The datasheet states that MCLRE=0 selects PC0 as GPIO;
   the firmware does not alter config words. Without these settings, PB7 power
   hold and the AN5 reading may not work as intended.
2. Power the board with the fan disconnected. Confirm the red/green LED
   sequence, then inspect TP10 for PWM frequency, duty and polarity.
3. Measure MCU VDD with a DMM and enter the result in millivolts into
   `g_omo_isense_vdd_mv` in the debugger. Read the raw ADC and calculated
   current values while the fan is disconnected; this establishes the zero
   offset.
4. Connect the fan, repeat the readings, and independently measure fan current
   with a current meter. Compare the ADC estimate with the meter before using
   the estimate for any control or protection decision.

The netlist connects ISENSE to PC0 through R22 and C12, across R23 (10 mΩ).
The conversion assumes a 12-bit ADC result and the 10 mΩ shunt value from the
2026-11-30 netlist. This is a bring-up estimate, not a calibrated measurement.
The fan runs continuously at the test PWM setting after initialization; remove
power before connecting or disconnecting the fan.

## Reference and limits

- Board connections: `03_firmware/docs/MCU_Pin_Map_2026-11-30.md` and
  `02_hardware/source/Netlist_OMO_SCH_V00R00P01_2026-11-30.asc`.
- MCU functions: `02_hardware/datasheets/FT61F145-TRB.pdf`, Rev. 1.06.
- PWM register sequence: FMD `FT61F14x_TIM2_PWM` official example.
- The BUTTON_THREE project's main loop informed the explicit init / test /
  periodic-sample sequence. Its MCU-specific register configuration was not
  copied.

The product application state machine remains separate and is not yet driven
by these hardware samples. This image has not been compiled or run on a board.
