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
6. Logs state changes immediately and one status line per second, then idles
   until the next 10 ms period on the TIM4 125 us tick (official FT61F14x_TIM4
   configuration). Each step receives the real elapsed time, so a slow step
   (for example a long log line) does not distort button or app timing.
   CPU load is the measured step time over the 1 s status window, in 0.1%
   units. Step start/end are timestamped with the TIM4 tick plus its 1 us
   counter (TIM4CNTR), so steps shorter than a tick are counted. Time spent
   inside the TIM4 interrupt itself is not counted. Busy time is accumulated
   in whole ms (remainder carried in us). Status windows are a fixed 1000 ms
   with the overshoot carried into the next window, so `cpu` is busy ms / 10
   and `loop` is the loop count; a single window can be off by a few percent,
   the long-run average is exact. No 32-bit or 16-bit multiply/divide library
   is used (decimal output uses repeated subtraction). A single step longer
   than 511 ticks (about 63.9 ms) is counted as 65.5 ms.

UART is 38400 baud nominal, 8N1, TX only. Datasheet baud = Fmaster/(16*divisor)
with integer divisors only; 16 MHz and divisor 26 gives 38462 baud (+0.16%).
115200 is not reachable within receiver tolerance (divisor 8 = 125000, 9 = 111111). `SYS_TX` is PA6/U5.2 and
routes to H5.5; connect a 3.3 V-compatible USB-UART RX and common ground at H5.1.
RX is disabled because PA7 is committed to NTC_COM_ANA. Logs use the
`[L/TAG] message` format (`OMO_LOG*` in `omo_log.h`, level set in `menu.h`).
Events carry their values, e.g. `[I/USB] absent -> present`,
`[I/APP] state RUN_USB -> SHUTDOWN`, `[I/FAN] 0% -> 80%`, `[I/CHARGER] no -> yes`.
The status line uses words for on/off signals and decimal numbers:
`[I/STAT] state=U mode=RUN_USB usb=present button=released fan=80% fan_current=113mA(adc=9.2) imax=452mA chg=done vdd=4881mV ntc1=4095 ntc2=4095 ntc3=4095 loop=97/s cpu=7.9%`
`chg` comes straight from CHRG# and STDBY#: `yes` = CHRG# asserted (charging),
`done` = STDBY# asserted (full), `no` = neither, `fault` = both read asserted.
What the MSTP4056H means by both asserted is TBD (datasheet not checked);
`fault` is a label only and triggers no action.
`state` is the detected power source, display only: `U` = USB present, `B` = no USB
and a battery pack present, `N` = neither (most likely programmer power on
H5.4 VSYS_SW). A pack counts as present when any NTC raw value is below
`OMO_NTC_OPEN_RAW` (4090): H1/H2/H3 pin 2 is pulled up by 10k from
NTC_COM_ANA (VSYS_SW via Q1), so an empty socket reads full scale. Limits:
an NTC colder than its curve allows, or a pack whose IP3036A protection has
opened VBAT-, also reads near full scale and shows `N`. The NTC part value is
not confirmed. `mode` is the application state (BOOT/RUN_USB/RUN_BATTERY/SHUTDOWN).
(NTC values are raw 12-bit ADC counts). TX is polled, so a full status line
blocks the step for about 30 ms at 38400 baud; this shows up in `cpu`.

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
  Each NTC input has R7/R8/R9 10k pull-up and C13/C14/C15 100 nF (tau 1 ms).
  Firmware enables NTC_EN one main loop (>= 10 ms) before reading and turns
  it off after the read. Earlier firmware read about 0.1 ms after enabling;
  the 2026-12-10 log showed NTC1 < NTC2 < NTC3 jumping by hundreds of codes
  (still charging), which made the U/B/N battery check flip between B and N.
  NTC_COM_ANA also reaches U2.1 through R32 2k; the U2.1 function and the
  effect of the longer bias pulse on the charger are not confirmed.
- `ISENSE`: PC0/AN5. The FT61F145 datasheet requires TRISC.0 input and the
  ANSELA AN5 bit set. MCLRB must be disabled in the FMDIDE config words.
  Circuit (2026-12-09 netlist): fan MOSFET Q7 source -> R23 10 mOhm to GND;
  R22 1 kOhm + C12 100 nF to GND filter into PC0, no amplifier. So
  V_ISENSE = I_fan x 10 mOhm (1 mV = 100 mA). Firmware uses the internal 0.5 V
  ADC reference (datasheet 0.492-0.508 V, 250 us typical settle; firmware
  waits 1 ms after switching, as for the 2.0 V VDD reference), about 12.2 mA per
  code. One conversion per 10 ms loop feeds a moving average of the last
  `OMO_ISENSE_AVG_SAMPLES` = 2^`OMO_ISENSE_AVG_SHIFT` (default 16, i.e.
  160 ms, so the sum fits 16 bits); the window is pre-filled with the first sample at boot so the mean
  is always a shift. Code-to-mA uses x * (1 + 1/2 + 1/32 - 1/256), +0.1%
  versus the exact 50000/32768. The reference re-settles
  only after the once-per-second NTC/VDD reads, and the first conversion after
  re-settling is discarded. Reported as `fan_current=...mA(adc=x.y)` (moving
  average, adc is the mean code) and `imax` (highest single sample
  since the previous status line). ADC offset (datasheet +/-3 LSB typ., about
  +/-37 mA) is not calibrated; overcurrent thresholds and action are TBD.
  Open item (bench log 2026-12-10): with the fan off (Q7 off), isolated single
  samples of roughly 200-400 mA appear every few seconds; discarding the first
  conversion after a reference switch did not remove them, so the source is
  unknown (scope on PC0 needed). Button presses produced ~2.9 A single-sample
  spikes. Any future overcurrent logic must not trip on a single sample.
- `LED_R/G`: PA0/PA1 drive NPN sink transistors Q4/Q5; high turns the transistor
  and LED channel on. `MCU_PWM_F`: PA5 TIM2_CH1 commands the fan MOSFET, open-loop.

## Product behavior and outstanding approval

- Button/app behavior currently reused from the existing modules: 100 ms
  debounce, 3 s long press, short press cycles stop/low/high, battery-mode long
  press requests shutdown, USB-mode long press stops the fan, and 10 s idle
  requests shutdown. On battery startup, the power hold remains asserted while
  the button is held; releasing before 3 s returns to shutdown, and a 3 s long
  press starts battery mode with the fan stopped. In software shutdown, short
  presses are ignored and a 3 s long press wakes into battery run mode. USB
  presence starts or wakes into USB run mode.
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
