# OMO Firmware Workspace

修改前请先阅读项目规则 [`AGENTS.md`](AGENTS.md)。

## Contents

- `01_vendor/FMD/2026-08-21_package/`: Original FMD development package supplied for this project. It contains Windows installers; they have not been run.
- `01_vendor/FMD/FT61F14x_examples/`: FMD FT61F14x C-language example package and its extracted projects.
- `01_vendor/FMD/manuals/`: FMD compiler, programmer, FMD LINK and FT61F14x application-note references.
- `02_hardware/source/`: Versioned hardware source used as the current firmware pin-map baseline.
- `02_hardware/datasheets/`: Device datasheets matched against the current hardware export where an exact part number is available.
- `02_hardware/datasheets/legacy_superseded/`: Historical datasheets retained for traceability; do not use as the current part reference without checking the active export.
- `03_firmware/`: Firmware build scripts, reference source and development notes.
- `OMO-SOURCECODE/OMO-QUIN/`: Current user-created FMDIDE project and flat OMO firmware modules.
- `04_test/`: Bench and production test records.
- `05_release/`: Approved firmware binaries and release records.

## Hardware baseline

The current local baseline is `02_hardware/source/Netlist_OMO_SCH_V00R00P01_2026-11-30.asc` (exported 2026-11-30). SHA-256: `be8f6bc8e31c9ecfd3b53b070d9235206b8a44d895c86f5f8b987359081c6e19`. The pin map is in `03_firmware/docs/MCU_Pin_Map_2026-11-30.md` and is cross-referenced to `02_hardware/datasheets/FT61F145-TRB.pdf`.

This baseline is the newest local export, not an owner-approved release. Refresh the pin map and hash whenever the schematic export changes. The netlist identifies D1/D2 as TPD1E0B04DPYR-TP, D3/D5 as SS14 (LCSC C2480), and D4 as BAT54C-7-F; their current-reference datasheets are in `02_hardware/datasheets/`. The project still needs a released BOM/schematic revision to make the hardware baseline formally approved.

The FMD examples target the FT61F14x family. The supplied development package contains Windows `.exe` installers and has not been installed or used to build an OMO image. Confirm compiler/IDE version, exact device selection, programmer configuration and configuration words before establishing a reproducible production build.

## Suggested development records

1. Owner-approved schematic/netlist revision and BOM.
2. Approved behavior for button timing, startup/shutdown, charging indication, NTC limits/fault response, fan PWM and wake sources.
3. MCU clock, reset/MCLR, brown-out/LVD, watchdog, ADC and timer/PWM configuration based on the FT61F145 datasheet and chosen toolchain.
4. Reproducible build instructions with exact IDE/compiler versions, project options and configuration words.
5. Bench test plan and results for startup, USB/battery transitions, soft-off current, NTC fault cases, fan load, watchdog recovery and programming.
6. Release record linking source revision, generated HEX, checksum, programming procedure and hardware revision.

The current FMDIDE project is `OMO-SOURCECODE/OMO-QUIN/OMO-QUIN.prj`. It contains the application state machine, button handling and charge policy modules, plus a temporary hardware bring-up entry point for LED, fan PWM and current-sense ADC checks. See `OMO-SOURCECODE/OMO-QUIN/HARDWARE_BRINGUP.md` for test prerequisites and bench steps. The bring-up image has not been compiled or run on hardware; the product state machine is not yet connected to the board adapters.
