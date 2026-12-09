# OMO Product Application Entry

## Runtime flow

`OMO-QUIN.c` is the FMDIDE entry point. It initializes the board, fan PWM,
application state and button filter, then repeatedly:

1. Samples USB and button inputs.
2. Updates debounce/short/long press events.
3. Samples three raw NTC ADC channels once per diagnostic interval. No
   temperature conversion or validity classification is performed.
4. Calls `omo_app_step()` to select USB/battery/shutdown state and fan level.
5. Applies fan PWM, charger status LEDs and power-hold request via `omo_board.*`.
6. Emits one TX-only diagnostic line per second, then waits the configured
   main-loop interval.

UART is 9600 baud nominal, 8N1, TX only. The FMD official FT61F14x UART example
uses 16 MHz and divisor 104 (actual baud about 9615). `SYS_TX` is PA6/U5.2 and
routes to H5.5; connect a 3.3 V-compatible USB-UART RX and common ground at H5.1.
RX is disabled because PA7 is committed to NTC_COM_ANA. Firmware sends
`OMO,BOOT` at startup and one comma-separated ASCII status line per second;
NTC values are four-digit hexadecimal raw ADC counts. TX uses polling in the
main loop, so the log briefly blocks application processing.

The policy is modeled after BUTTON_THREE's coordinator pattern: transition
policy is in `omo_app.c`; button timing is in `omo_button.c`; hardware register
operations remain in `omo_board.c`.

## Board mapping and logic evidence

The current user-provided local netlist is
`~/Downloads/Netlist_OMO_SCH_V00R00P01_2026-12-09.asc` (exported 2026-12-09
20:44:27). It is a local connectivity reference, not an owner-approved release.
The project pin-map document remains the 2026-11-30 baseline until the new
export is formally incorporated.

- `BUTTON`: U5 PC1, tied to D4.2 and R10.2. U1.4 is on `BTN`; D4.1 joins the
  Q2/Q3 gate node and D4.3 joins the BTN-side network. The BAT54C datasheet
  identifies a common-cathode device; pressed polarity is implemented active
  low from this clamp/switch topology and must still be confirmed on the board.
- `USB_DETECT`: U5 PB2, with R3 from VUSB and R6 to GND. USB-present is high.
- `POWER_HOLD`: U5 PB7 drives Q3 base. Q3 emitter is GND and collector is Q2
  gate; Q2 is AO3401A P-channel, source VSYS_SW, drain VSYS. PB7 high turns Q3
  on and holds VSYS; low releases the hold.
- `CHG_EN`: U5 PB3 directly shares U2 CE through R29 to VUSB and R30 to GND.
  MSTP4056H CE is active high. MCU drives high while firmware runs; the
  divider also biases CE while MCU is not running.
- `CHRG#` / `STDBY#`: U2 open-drain status pins feed PB4/PB0; the charger
  asserts each low when its corresponding status is active. PB0 weak pull-up
  is enabled. CHRG# has its board pull-up path.
- `NTC_EN`: PB5 drives Q1 gate; Q1 is P-channel with source VSYS_SW and drain
  NTC_COM_ANA. Low enables the shared analog bias path. The firmware samples
  NTC1/2/3 as AN0/AN2/AN1 on PB1/PA4/PA3 and the common node as AN4 on PA7.
- `ISENSE`: PC0/AN5. The FT61F145 datasheet requires TRISC.0 input and the
  ANSELA AN5 bit set. MCLRB must be disabled in the FMDIDE config words.
- `LED_R/G`: PA0/PA1 drive NPN sink transistors Q4/Q5; high turns the transistor
  and LED channel on. `MCU_PWM_F`: PA5 TIM2_CH1 commands the fan MOSFET, open-loop.

## Product behavior and outstanding approval

- Button/app behavior currently reused from the existing modules: 100 ms
  debounce, 3 s long press, short press cycles stop/low/high, battery-mode long
  press requests shutdown, USB-mode long press stops the fan, and 10 s idle
  requests shutdown. A 3 s long press in shutdown wakes to battery run mode.
  These timings/actions remain provisional pending product approval.
- Fan PWM is open-loop at configured compare percentages 0/80/100. RPM is not
  inferred or closed-loop controlled.
- Three NTC channels are raw diagnostics only. Temperature curve, disconnected/
  shorted sensor limits, charging cutoff and recovery policy are not approved
  or applied. CHG_EN is initialized high and held enabled by MCU firmware until that policy is
  approved; the charge-policy module is not fed fabricated temperature data.
- PC1 is multiplexed with OSC1 and PB7 with OSC2. Device config must select an
  internal clock/GPIO-capable mode that permits these pins. PC0 is multiplexed
  with MCLRB and likewise requires the matching GPIO configuration. Verify
  these options in FMDIDE before treating the image as a product build.

## Verification status

The source has not been built with FMDIDE in this environment and has not been
run on a board after these changes. Required bench checks include BUTTON/USB
levels, charger status and CE, NTC bias/raw channels, LED polarity, POWER_HOLD,
PWM frequency/duty at TP10, and UART TX at H5.5. Serial reception has not yet
been verified with Holdcom.
