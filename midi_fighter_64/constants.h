// Constant values shared by all subsystems for DJTechTools Midifighter 64.
// Reconstructed from 2017 MF64 source + 2026-09-17 firmware (64_0006000120260917.hex).

#ifndef _CONSTANTS_H_INCLUDED
#define _CONSTANTS_H_INCLUDED

// Hardware Counts
#define NUM_BUTTONS 64
#define BUTTON_ID_FLAGS 0x3F

#define MIDI_CHANNEL_INDEX_CONTROL_BANKS 0
#define MIDI_CHANNEL_INDEX_ANIMATIONS 1

// Device Configuration Constants
// - USB Backend
#define USE_LUFA_2015 1

// - USB Receive - Wait and Catch
#define USB_RX_ONCE_PER_MAINLOOP 0
#define USB_RX_PERIODICALLY 1
#define USB_RX_METHOD USB_RX_ONCE_PER_MAINLOOP

#if USB_RX_METHOD < USB_RX_PERIODICALLY
#define USB_RX_FAIL_LIMIT 120
#define USB_RX_PACKET_LIMIT 512
#else
#define USB_RX_FAIL_LIMIT 160
#define USB_RX_PACKET_LIMIT 2
#endif

#define ENABLE_LUFA_2015_LARGE_PACKET_UPGRADE 0

// - MIDI Feedback
#define ENABLE_NOTE_OFF_FEEDBACK_DELAY 1
#define NOTE_OFF_FEEDBACK_DELAY_LIMIT 2
#define DEBOUNCE_BUFFER_SIZE 10

#define MIDI_FEEDBACK_MF3D_MODE 0
#define MIDI_FEEDBACK_ABLETON_MODE 1
#define MIDI_FEEDBACK_MODE MIDI_FEEDBACK_ABLETON_MODE

// - BANKING
#define NUM_BANKS 2
#define G_BANK_SELECT_COUNTER_LIMIT 1000

// - Metric Testing
#define ENABLE_TEST_OUT_MAINLOOP_COUNT 0
#define ENABLE_TEST_OUT_LED_REFRESH_COUNT 0
#define ENABLE_TEST_OUT_USB_RECEIVE 0
#define ENABLE_TEST_OUT_NOTE_COUNTERS 0
#define ENABLE_TEST_OUT_USB_PACKETS_PER_INTERVAL 0
#define ENABLE_TEST_IN_LED_CALIBRATION 0

// CPU port constants ---------------------------------------------------------

#define LED_ASYNC          _BV(PC6)
#define LED_ASYNC_GROUP0   _BV(PB6)
#define LED_ASYNC_GROUP1   _BV(PC6)
#define LED_ASYNC_GROUP2   _BV(PB5)
#define LED_ASYNC_GROUP3   _BV(PB4)

#define LED_LATCH  _BV(PB0)
#define LED_CLOCK  _BV(PB1)
#define LED_MOSI   _BV(PB2)
#define LED_MISO   _BV(PB3)
#define LED_MODE   _BV(PB7)

#define LED_BLANK  _BV(PC6)
#define LED_PWM    _BV(PC7)

// MF64 reads keys from a single pin.
#define KEY_BIT    _BV(PC7)
#define KEY_CLOCK  _BV(PD7)
#define KEY_LATCH  _BV(PD6)

// Device ID constants --------------------------------------------------------

// 14-bit device family ID, LSB first
#define DEVICE_FAMILY_LSB   0x06 // 5 is twister, 6 is 64
#define DEVICE_FAMILY_MSB   0x00
#define DEVICE_FAMILY       DEVICE_FAMILY_LSB, DEVICE_FAMILY_MSB

// 14-bit device model ID, LSB first
#define DEVICE_MODEL_LSB    0x01
#define DEVICE_MODEL_MSB    0x00
#define DEVICE_MODEL        DEVICE_MODEL_LSB, DEVICE_MODEL_MSB

// 2026 firmware release date (verified from .data Identity Reply @ 0x564A):
// F0 7E 7F 06 02 00 01 79 06 00 01 00 20 26 09 17 F7
#define DEVICE_VERSION_YEAR     0x2026
#define DEVICE_VERSION_YEAR_LSB 0x26
#define DEVICE_VERSION_YEAR_MSB 0x20
#define DEVICE_VERSION_MONTH    0x09
#define DEVICE_VERSION_DAY      0x17
#define DEVICE_VERSION          ((DEVICE_VERSION_YEAR << 16) | (DEVICE_VERSION_MONTH << 8) | DEVICE_VERSION_DAY)

// How many minutes of inactivity before sleep?
#define SLEEP_TIME_PERIOD    60
#define USAGE_DATA_PERIOD    1

// MIDI map constants ---------------------------------------------------------

#define MIDI_MFR_ID_0            0x00
#define MIDI_MFR_ID_1            0x01
#define MIDI_MFR_ID_2            0x79
#define MANUFACTURER_ID          0x0179

#define MIDI_BASENOTE            36   // Default base MIDI note (0x24 = C2)
#define MIDI_NOTE_OFFSET_MAX     64   // Clamped max for G_EE_NOTE_OFFSET (2026)
#define MIDI_SIDE_BASENOTE       20
#define MIDI_MAX_NOTES           128
#define MIDI_MAX_SYSEX           64

// 2026 Note Layout Modes (G_EE_NOTE_LAYOUT, tag 27, EEPROM 0x001C)
#define NOTE_LAYOUT_MF64         0    // Classic MF64 4x4 quadrant note order a.k.a Drum Rack Layout
#define NOTE_LAYOUT_LINEAR_8X8   1    // Row-major 8x8 linear grid order a.k.a XY Layout
                                      // ^^^ this is pretty interesting stuff! -c1

// 2026 Idle / Sleep Animation Modes (G_EE_IDLE_ANIMATION, tag 25, EEPROM 0x001A)
#define IDLE_ANIM_RAINBOW_WAVE   0    // New diagonal rainbow sine wave (unk_1a9a)
#define IDLE_ANIM_BALL_DEMO      1    // Legacy bouncing balls demo (ball_demo_run)
#define IDLE_ANIM_RADIAL_PULSE   2    // New center-outward fixed-point wave (unk_1c0c)

// 2026 Power-Limiting Constants (features_2026.c / led.c / config.c)
#define LED_MAX_TOTAL_BRIGHTNESS 4608 // 0x1200: 192-byte frame sum budget (host mode)
#define LED_MAX_PIXEL_SUM        72   // 0x48: per-LED R+G+B cap during SysEx bulk push
                                      // ^^^ no more overcurrent disconnects??? woah :O -c1

// 2026 Factory Self-Test Magic (EEPROM addr 0x0001, checked in main @ 0x4CAE)
#define EE_SELF_TEST_PASSED_MAGIC 0xAB

// EEPROM constants -----------------------------------------------------------

// Bumped from 1 (2017) -> 2 (2026) for new settings at 0x0019..0x001C
#define EEPROM_LAYOUT            2

// EEPROM memory locations of persistent settings
#define EE_EEPROM_VERSION        0x0000
#define EE_FIRST_BOOT_CHECK      0x0001
#define EE_MIDI_CHANNEL          0x0002
#define EE_MIDI_VELOCITY         0x0003
#define EE_KEY_KEYPRESS_LED      0x0004
#define EE_FOUR_BANKS_MODE       0x0005
#define EE_AUTO_UPDATE           0x0008
#define EE_MIDI_OUTPUT_MODE      0x0009
#define EE_COMBOS_ENABLE         0x000A
#define EE_TILT_MODE             0x000C
#define EE_TILT_MASK             0x000D
#define EE_ANIMATIONS            0x000E
#define EE_TILT_SENSITIVITY      0x000F
#define EE_PITCH_SENSITIVITY     0x0010
#define EE_TILT_RANGE            0x0011
#define EE_PITCH_RANGE           0x0012
#define EE_TILT_DEADZONE         0x0013
#define EE_PITCH_DEADZONE        0x0014
#define EE_TILT_AXIS             0x0015
#define EE_PICK_SENSITIVITY      0x0016
#define EE_SLEEP_TIME            0x0017
#define EE_SIDE_BANK             0x0018

// Added in 2026 firmware (EEPROM 0x0019..0x001C, SysEx config tags 24..27)
#define EE_ROTATE_180            0x0019  // SRAM 0x06A8: 180-deg grid flip (bool)
#define EE_IDLE_ANIMATION        0x001A  // SRAM 0x06B9: Idle animation selector (0/1/2)
#define EE_NOTE_OFFSET           0x001B  // SRAM 0x06AB: Base MIDI note (0..64, default 36)
#define EE_NOTE_LAYOUT           0x001C  // SRAM 0x06AE: Grid layout (0=MF64, 1=8x8 linear)

#define EE_COLORS_IDLE           0x006F  // Start of idle color map, size = 2*64*3
#define EE_COLORS_ACTIVE         0x01EF  // Start of active color map, size = 2*64*3
#define EE_COLORS_LAST           0x036F
#define EE_FACTORY_RESET_FLAG    0x038F

// Device Output Modes
#define MIDI_OUTPUT_MODE_NOTES_ONLY     0x00
#define MIDI_OUTPUT_MODE_NOTES_AND_CCS  0x01
#define MIDI_OUTPUT_MODE_CCS_ONLY       0x02

#endif // _CONSTANTS_H_INCLUDED
