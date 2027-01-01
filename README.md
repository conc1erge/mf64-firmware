# Midi Fighter 64 -- a Firmware Reconstruction of the 2026 MF64 firmware (`mf64-firmware`)

A clean, buildable C reconstruction of the **September 17, 2026 Midi Fighter 64 firmware** (`64_0006000120260917.hex`), rebuilt on top of the open-source 2017 MF64 codebase and LUFA-151115.

---

> [!CAUTION]
> **AI Disclosure:** This project was 100% AI-assisted (disassembly, reverse engineering, and C reconstruction) using **Gemini** through **Antigravity**. Except this README. I'm someone who'd want to use AI sparingly and would want to use it as a supplemental tool, not as *the* option.

> [!NOTE]
> **Notice to DJ TechTools:** If you would like me to make this repository private, please reach out to me on Discord (`@conc1erge`), via PM on the DJ TechTools forum (`conc1erge`), or through any other means necessary to get in touch! I'm happy to talk and take it down promptly.

---

## Overview

DJ TechTools open-sourced the original 2017 Midi Fighter 64 firmware, though it wasn't hosted under the DJ TechTools GitHub organization and instead lived on a personal GitHub repository of someone who was/is(?) at DJ TechTools. The repository contained the **July 20, 2017** firmware, which was supposedly the last time the MF64 got an update. 

I looked into it, and despite DJ TechTools having their own GitHub organization, the only one that was being maintained and had a proper repository was the [**Midi Fighter Twister**](https://github.com/DJ-TechTools/Midi_Fighter_Twister_Open_Source).

Then suddenly, DJTT released a set of firmware updates that was built on **September 17, 2026** for multiple devices like the Twister, Spectra and the 64! 9 years without an update!

Since it's a compiled HEX binary and the ATmega32U4 binary is unencrypted. It shares (guesstimatedly) 80% of its code with the 2017 release. This project bridges the 2017 C source, the 2017 production `.hex`, and the 2026 `.hex` to reconstruct the exact C logic added from the new 2026 firmware.

The result is a readable, modifiable C codebase that serves both as living documentation of the 2026 firmware and as a clean base for future custom firmware work on the MF64.

### What changed between the original and now?

| Area | 2017 Open-Source | 2026 Reconstruction |
|---|---|---|
| **USB Identity** | `iSerial = NO_DESCRIPTOR`, `"www.djtechtools.com®"` | `iSerial = USE_INTERNAL_SERIAL (0xDC)`, `"DJ TechTools"` |
| **EEPROM Layout** | Version `1` (tags `0..23`) | Version `2` + tags `24..27` (180° flip, idle anim, note offset, 8×8 layout) |
| **SysEx Commands** | `0x01`–`0x04` (full-table push) | Partial-push `0x80` sentinel + `0x05` Get Silicon Serial + `0x06` Host Direct-RGB Mode |
| **LED Driver & Power** | 4 sequential strands, single `cli/sei`, 20-color snap | 4 sequential strands with per-strand `sei/nop/cli` + dynamic Q8 power scaling (`<= 4608`) & pixel clamp (`R+G+B <= 72`) |
| **Idle Animations** | Bouncing balls only | 3 modes: Diagonal Rainbow Wave (`0`), Bouncing Balls (`1`), Fixed-Point Radial Pulse (`2+`, uses `sintable()`) |
| **Memory** | Color palettes in SRAM `.data` | `ableton_midi_feedback_colors` + `default_color` moved to `PROGMEM` (**-444 B SRAM**) |
| **Boot Self-Test** | Unused (`g_self_test_passed` ignored) | Interactive 64-button LED test on fresh EEPROM (`!= 0xAB`) or holding button 1 at boot (or even upgrading from the 2017 firmware to the new one) |

### Build Comparison from the 2017 and 2026 binary

| Build | Compiler | Raw Flash (`.bin`) | `.hex` Size | SRAM (`data + bss`) |
|---|---|---:|---:|---:|
| **Official** (`64_0006000120260917.hex`) | Atmel GCC (4.9/5.4) | 22,122 B | 62,236 B | ~2,031 B |
| **Rebuilt** (`midifighter64.hex`) | `avr-gcc` 16.1.0 (`-Os`) | 21,094 B | 59,348 B | 2,094 B |

## SysEx Reference
### Native Mode 
Or otherwise internally known as Host Mode.
This is pretty interesting, as it functions similarly to the Programmer Mode on the Novation Launchpad Pro MK1 or Launchpad MK2.
Compared to Novation's Programmer Mode:
- the layout isn't stuck to the XY layout, it's defined whatever's set on the Utility whether it's Drum Rack or "Keyboard" mode (it's XY layout xd)
- uses 7-bit instead of 6-bit RGB, 1 SysEx message per LED. It isn't batched like the Launchpads, but it's no FastLED stuff which mat1jaczyyy's [Apollo Studio](https://github.com/mat1jaczyyy/apollo-studio) or [lpp-performance-cfw](https://github.com/mat1jaczyyy/lpp-performance-cfw) uses.

While in Host Mode, the following are disabled:
- Supercombos
- Bank Switching
- Sleep animations or any animations whatsoever
- Any device saved lights

But the only thing that isn't affected is the **Device Orientation** (180° flip) toggle, which is also new for the 64, originally exclusive to the now discontinued MF3D.

```text
# Enable / Disable Host Direct-RGB Mode (Cmd 0x06, Subcmd 0x00)
TX: F0 00 01 79 06 00 01 F7   # Enable (00 = disable)

# Set Direct 7-bit RGB LED in Host Mode (Cmd 0x06, Subcmd 0x01)
TX: F0 00 01 79 06 01 01 <grid_idx 0..63> <R 0..127> <G 0..127> <B 0..127> F7

# Set Palette LED in Host Mode via MIDI CC (Ch = G_EE_MIDI_CHANNEL)
CC 64..127  Value 0..127  -> Ableton palette color on row-major pad (CC - 64)
```

### Raw Silicon
Debugging, but also serves as a unique device ID for cases when more than 1 MF64 is connected.
```text
# Get 8-byte ATmega32U4 silicon serial (Cmd 0x05)
TX: F0 00 01 79 05 00 F7
RX: F0 00 01 79 05 01 <8 signature-row bytes> F7 
```

---

## Building

### Installation & Prerequisites

You only need the AVR toolchain and `make` (you don't need Atmel Studio or Microchip Studio):

- **`avr-gcc` / `avr-binutils`** (`avr-objcopy`, `avr-objdump`, `avr-size`, `avr-nm`)
- **GNU `make`**
- **`LUFA-151115/`** located at `../LUFA-151115` (already included in this repo)

### Build the Firmware

```bash
cd mf64-firmware/midi_fighter_64
make all disasm
```

Outputs `midifighter64.elf`, `midifighter64.hex`, `midifighter64.map`, and `midifighter64.lss`, with all of the other files in the generated `../build` directory.

### Flash the Firmware

Flashing it to a real MF64 can be done through:
- the device's Bootloader Mode (Atmel DFU Bootloader)
    - [**Midi Fighter Utility**](https://store.djtechtools.com/pages/utility) by GUI
        - Open the Utility and under the Menu Bar: select **Tools** -> **Load Custom Firmware** -> **For a 64** 
    - [**dfu-programmer**](https://github.com/dfu-programmer/dfu-programmer) by CLI
        - First, your MF64 must already be in Bootloader Mode by:
            - the Midi Fighter Utility, click **Tools** -> **Enter Bootloader Mode**,
            - manually sending SysEx code: `F0 00 01 79 03 01 F7` or 
            - holding the 4 corners of the bottom left quadrant of the MF64 before plugging it in
        - Then, write these commands:
        ```bash
        dfu-programmer atmega32u4 erase --force
        dfu-programmer atmega32u4 flash midifighter64.hex
        dfu-programmer atmega32u4 reset
        ```
- or by an ISP chip programmer with [**avrdude**](https://github.com/avrdudes/avrdude) if you bricked your MF64 lmao
    - Follow the steps through ZephyrCodesStuff's Rust-focused CFW for the MF64: [rf64](https://github.com/zephyrcodesstuff/rf64#-using-the-icsp-6-pin-header-on-the-pcb) 

---

## Feedback & Contributing

Found a problem? Create an issue and describe the problem! 
If you're technologically adept (or if you're a vibecoder with an AI agent lol), just chuck in a PR. 
Otherwise if you want direct communication, add me over on Discord __**@conc1erge**__!

---

## License & Credits

- Based on the old [wunnation **DJ TechTools Midi Fighter 64** firmware](https://github.com/wunnation/Midi_Fighter_64) codebase (personal/non-commercial license per upstream source headers).
- USB stack powered by **[LUFA-151115](https://www.fourwalledcubicle.com/LUFA.php)** by Dean Camera (MIT License).
- Reconstructed for firmware preservation and for my interest (and classes :/) in embedded systems!
