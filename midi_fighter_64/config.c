// Configuration & SysEx command handlers for Midifighter 64
// Reconstructed from 2017 config.c + 2026 disassembly (0x0678..0x0d7c)

#include <util/delay.h>
#include <string.h>
#include <avr/wdt.h>
#include <avr/boot.h>

#include "config.h"
#include "sysex.h"
#include "eeprom.h"
#include "led.h"
#include "display.h"
#include "key.h"
#include "midi.h"
#include "combo.h"
#include "features_20260917.h"

// SysEx command constants (installed in config_setup @ 0x0d40..0x0d7c)
#define SYSEX_COMMAND_PUSH_CONF    0x1
#define SYSEX_COMMAND_PULL_CONF    0x2
#define SYSEX_COMMAND_SYSTEM       0x3
#define SYSEX_COMMAND_BULK_XFER    0x4
#define SYSEX_COMMAND_GET_SERIAL   0x5  // Added in 2026 (unk_06dc)
#define SYSEX_COMMAND_HOST_MODE    0x6  // Added in 2026 (0x06d8 -> unk_2498)

uint8_t g_auto_update = 0;

// Command structure — expanded from 24 (2017) to 28 bytes (2026)
#define TV_TABLE_SIZE 28
typedef union {
    struct {
        // BASIC
        uint8_t midiChannel;        // 0
        uint8_t midiVelocity;       // 1
        uint8_t keypressLeds;       // 2
        uint8_t fourBanksMode;      // 3
        uint8_t expansionDigital;   // 4
        uint8_t expansionAnalog;    // 5
        uint8_t autoUpdate;         // 6
        uint8_t softwareMode;       // 7
        uint8_t combos;             // 8
        uint8_t multiplexer;        // 9

        // DISPLAY
        uint8_t animation;          // 10

        // MOTION (legacy MF3D tags kept for Utility compatibility)
        uint8_t rotation;           // 11
        uint8_t tilt;               // 12
        uint8_t tiltMode;           // 13
        uint8_t tiltSens;           // 14
        uint8_t pitchSens;          // 15
        uint8_t tiltRange;          // 16
        uint8_t pitchRange;         // 17
        uint8_t tiltDead;           // 18
        uint8_t pitchDead;          // 19
        uint8_t tiltAxis;           // 20
        uint8_t pickSens;           // 21
        uint8_t sleepTime;          // 22
        uint8_t sideBank;           // 23

        // 2026 ADDITIONS (tags 24..27)
        uint8_t rotate180;          // 24 -> G_EE_ROTATE_180     (EEPROM 0x19)
        uint8_t idleAnimation;      // 25 -> G_EE_IDLE_ANIMATION (EEPROM 0x1A)
        uint8_t noteOffset;         // 26 -> G_EE_NOTE_OFFSET    (EEPROM 0x1B, <=64)
        uint8_t noteLayout;         // 27 -> G_EE_NOTE_LAYOUT    (EEPROM 0x1C, 0/1)
    };
    uint8_t bytes[TV_TABLE_SIZE];
} tvtable_t;

// Matches 2026 tv_table_decode @ 0x0982..0x09bc (cpi r18, 0x1C = 28)
void tv_table_decode(tvtable_t *table, uint8_t *buffer, uint8_t size)
{
    uint8_t idx = 0;
    uint8_t tag;
    while (idx < size - 1) {
        tag = buffer[idx++];
        if (tag < TV_TABLE_SIZE) {
            table->bytes[tag] = buffer[idx];
        }
        ++idx;
    }
}

// Matches 2026 sysExCmdPushConfig @ 0x0af0..0x0c62:
// Uses 0x80 sentinel per byte so partial config pushes only overwrite fields
// that were actually present in the SysEx payload (7-bit values have bit 7 == 0).
void sysExCmdPushConfig(uint8_t length, uint8_t *buffer)
{
    uint8_t side_bank_prev_state = G_EE_SIDE_BANK;
    wdt_disable();

    tvtable_t config;
    memset(&config, 0x80, sizeof(config));
    tv_table_decode(&config, buffer, length);

    if (!(config.midiChannel & 0x80))   { G_EE_MIDI_CHANNEL     = config.midiChannel - 1; }
    if (!(config.midiVelocity & 0x80))  { G_EE_MIDI_VELOCITY    = config.midiVelocity; }
    if (!(config.fourBanksMode & 0x80)) { G_EE_FOUR_BANKS_MODE  = config.fourBanksMode; }
    if (!(config.softwareMode & 0x80))  { G_EE_MIDI_OUTPUT_MODE = config.softwareMode; }
    if (!(config.combos & 0x80))        { G_EE_COMBOS_ENABLE    = config.combos; }
    if (!(config.animation & 0x80))     { G_EE_ANIMATIONS       = config.animation; }
    if (!(config.tilt & 0x80) && !(config.rotation & 0x80)) {
        G_EE_TILT_MASK = (uint8_t)((config.tilt << 4) | config.rotation);
    }
    if (!(config.tiltMode & 0x80))      { G_EE_TILT_MODE        = config.tiltMode + 1; }
    if (!(config.tiltSens & 0x80))      { G_EE_TILT_SENSITIVITY = config.tiltSens; }
    if (!(config.tiltRange & 0x80))     { G_EE_TILT_RANGE       = config.tiltRange; }
    if (!(config.pitchRange & 0x80))    { G_EE_PITCH_RANGE      = config.pitchRange; }
    if (!(config.tiltDead & 0x80))      { G_EE_TILT_DEADZONE    = config.tiltDead; }
    if (!(config.tiltAxis & 0x80))      { G_EE_TILT_AXIS        = config.tiltAxis; }
    if (!(config.pickSens & 0x80))      { G_EE_PICK_SENSITIVITY = config.pickSens; }
    if (!(config.sleepTime & 0x80))     { G_EE_SLEEP_TIME       = config.sleepTime; }
    if (!(config.sideBank & 0x80))      { G_EE_SIDE_BANK        = config.sideBank; }

    // 2026 tags 24..27 (0x0be0..0x0c0f)
    if (!(config.rotate180 & 0x80))     { G_EE_ROTATE_180       = config.rotate180; }
    if (!(config.idleAnimation & 0x80)) { G_EE_IDLE_ANIMATION   = config.idleAnimation; }
    if (!(config.noteOffset & 0x80)) {
        G_EE_NOTE_OFFSET = (config.noteOffset > MIDI_NOTE_OFFSET_MAX)
                           ? MIDI_NOTE_OFFSET_MAX : config.noteOffset;
    }
    if (!(config.noteLayout & 0x80)) {
        G_EE_NOTE_LAYOUT = (config.noteLayout < 2) ? config.noteLayout : NOTE_LAYOUT_MF64;
    }

    if (G_EE_SIDE_BANK != side_bank_prev_state) {
        if (!G_EE_SIDE_BANK) {
            change_bank(0);
        }
    }

    start_geometric_animation(0, GEOMETRIC_ANIMATION_TYPE_TRIANGLE);

    eeprom_save_edits();
    send_config_data();
    eeprom_setup();

    wdt_enable(WDTO_2S);
}

// Matches 2026 send_config_data @ 0x09bc..0x0af0 (53-byte SysEx response)
void send_config_data(void)
{
    uint8_t payload[] = {
        0xf0, 0x00, MANUFACTURER_ID >> 8, MANUFACTURER_ID & 0x7f,
        SYSEX_COMMAND_PULL_CONF,
        0x1, // 0x0 = request, 0x1 = response
        0,  G_EE_MIDI_CHANNEL + 1,
        1,  G_EE_MIDI_VELOCITY,
        3,  G_EE_FOUR_BANKS_MODE,
        7,  G_EE_MIDI_OUTPUT_MODE,
        8,  G_EE_COMBOS_ENABLE,
        10, G_EE_ANIMATIONS,
        11, (G_EE_TILT_MASK) & 0x3,
        12, (G_EE_TILT_MASK >> 4) & 0xf,
        13, G_EE_TILT_MODE - 1,
        14, G_EE_TILT_SENSITIVITY,
        15, G_EE_PITCH_SENSITIVITY,
        16, G_EE_TILT_RANGE,
        17, G_EE_PITCH_RANGE,
        18, G_EE_TILT_DEADZONE,
        19, G_EE_PITCH_DEADZONE,
        20, G_EE_TILT_AXIS,
        21, G_EE_PICK_SENSITIVITY,
        22, G_EE_SLEEP_TIME,
        23, G_EE_SIDE_BANK,
        // 2026 additions (tags 24..27)
        24, G_EE_ROTATE_180,
        25, G_EE_IDLE_ANIMATION,
        26, G_EE_NOTE_OFFSET,
        27, G_EE_NOTE_LAYOUT,
        0xf7
    };
    midi_stream_sysex(sizeof(payload), payload);
}

// Matches 2026 sysExCmdPullConfig @ 0x0c62..0x0c74
void sysExCmdPullConfig(uint8_t length, uint8_t *buffer)
{
    if (length > 0 && *buffer == 0x0) {
        send_config_data();
    }
}

void Jump_To_Bootloader(void);
void eeprom_factory_reset(void);

// Matches 2026 sysExCmdSystem @ 0x0c74..0x0d40
void sysExCmdSystem(uint8_t length, uint8_t *buffer)
{
    if (length == 0) return;

    switch (*buffer) {
    case 0:
        break;
    case 1:
        wdt_disable();
        led_set_state_dfu();
        Jump_To_Bootloader();
        break;
    case 2:
        wdt_disable();
        eeprom_factory_reset();

        led_set_state(0xffff, 0x00ffffff);
        _delay_ms(100);
        led_set_state(0x0000, 0x00ffffff);
        _delay_ms(100);
        led_set_state(0xffff, 0x00ffffff);
        _delay_ms(100);

        send_config_data();
        wdt_enable(WDTO_2S);
        break;
    default:
        break;
    }
}

// unk_0678 (0x0678..0x06d6, 94 B):
// Replaces 2017 adjust_*_bank_leds_for_power(). Scales 7-bit SysEx color bytes
// (0..127) to MF64 0..48 LED range with rounding, then clamps each RGB triple
// so R+G+B <= 72 via led_clamp_pixel_power().
static void scale_and_clamp_sysex_colors(uint8_t *dest, uint8_t size, const uint8_t *src)
{
    for (uint8_t i = 0; i < size; ++i) {
        dest[i] = (uint8_t)(((uint16_t)src[i] * DISPLAY_SCALING_COLOR_IN_MAX_VALUE + 63)
                            / DISPLAY_SCALING_COLOR_OUT_MAX_VALUE);
    }
    for (uint8_t i = 0; i < size; i += 3) {
        led_clamp_pixel_power(&dest[i]);
    }
}

// unk_06dc (0x06dc..0x0766, 138 B) — SysEx Command 5:
// Request:  F0 00 01 79 05 00 F7
// Response: F0 00 01 79 05 01 <8 ATmega32U4 signature-row serial bytes 0x0E..0x15> F7
static void sysExCmdGetSerial(uint8_t length, uint8_t *buffer)
{
    if (length == 0 || buffer[0] != 0x00) {
        return;
    }

    uint8_t payload[15] = {
        0xf0, 0x00, MANUFACTURER_ID >> 8, MANUFACTURER_ID & 0x7f,
        SYSEX_COMMAND_GET_SERIAL, 0x01,
        0, 0, 0, 0, 0, 0, 0, 0,
        0xf7
    };
    const uint8_t sig_addrs[8] = {
        0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15
    };

    for (uint8_t i = 0; i < 8; ++i) {
        payload[6 + i] = boot_signature_byte_get(sig_addrs[i]);
    }

    midi_stream_sysex(sizeof(payload), payload);
}

extern uint8_t default_bank_inactive[2][64 * 3];
extern uint8_t default_bank_active[2][64 * 3];

// Matches 2026 sysExCmdBulkXfer @ 0x0766..0x0982
void sysExCmdBulkXfer(uint8_t length, uint8_t *buffer)
{
    if (length > 2) {
        uint8_t command = *buffer++;
        uint8_t tag     = *buffer++;

        if (command == 0) { // PUSH
            if (length > 5) {
                if (tag == 0x0) return;
                uint8_t part  = *buffer++;
                if (part == 0) return;
                uint8_t total = *buffer++;
                (void)total;
                uint8_t size  = *buffer++;
                if (size > length - 5) return;
                if (part > 16) return;
                if (size > 24) return; // 2026 guard (cpi r22, 0x19 @ 0x07da)

                uint8_t bank   = (part - 1) >> 3;
                uint8_t offset = ((part - 1) & 0x07) * 24;

                if (tag == 1) {
                    scale_and_clamp_sysex_colors(&default_bank_inactive[bank][offset], size, buffer);
                } else if (tag == 2) {
                    scale_and_clamp_sysex_colors(&default_bank_active[bank][offset], size, buffer);
                }
            }
        } else if (command == 1) { // PULL (unchanged from 2017)
            uint8_t *source;
            if (tag == 1) {
                source = (uint8_t *)default_bank_inactive;
            } else if (tag == 2) {
                source = (uint8_t *)default_bank_active;
            } else {
                return;
            }

            uint16_t bytes_remaining = NUM_BANKS * NUM_BUTTONS * 3;
            uint16_t total = bytes_remaining / 24;
            uint16_t index = 0;
            for (uint16_t part = 1; part <= total; ++part) {
                uint16_t size = bytes_remaining > 24 ? 24 : bytes_remaining;
                bytes_remaining -= 24;
                uint8_t payload[] = {
                    0xf0, 0x00, MANUFACTURER_ID >> 8, MANUFACTURER_ID & 0x7f,
                    SYSEX_COMMAND_BULK_XFER,
                    0x0,
                    tag,
                    (uint8_t)part,
                    (uint8_t)total,
                    (uint8_t)size,
                    0xf7, 0xf7, 0xf7, 0xf7, 0xf7, 0xf7, 0xf7, 0xf7,
                    0xf7, 0xf7, 0xf7, 0xf7, 0xf7, 0xf7, 0xf7, 0xf7,
                    0xf7, 0xf7, 0xf7, 0xf7, 0xf7, 0xf7, 0xf7, 0xf7,
                    0xf7
                };
                for (uint8_t idx = 10; idx < size + 10; ++idx) {
                    uint16_t this_color = source[index++];
                    this_color = this_color * DISPLAY_SCALING_COLOR_OUT_MAX_VALUE
                                 / DISPLAY_SCALING_COLOR_IN_MAX_VALUE;
                    payload[idx] = (uint8_t)this_color;
                }

                midi_stream_sysex(11 + size, payload);
                MIDI_Device_Flush(g_midi_interface_info);
            }
        }
    }
}

// Matches 2026 config_setup @ 0x0d40..0x0d7c (6 SysEx commands installed)
void config_setup(void)
{
    sysex_install(SYSEX_COMMAND_PUSH_CONF,  sysExCmdPushConfig);
    sysex_install(SYSEX_COMMAND_PULL_CONF,  sysExCmdPullConfig);
    sysex_install(SYSEX_COMMAND_SYSTEM,     sysExCmdSystem);
    sysex_install(SYSEX_COMMAND_BULK_XFER,  sysExCmdBulkXfer);
    sysex_install(SYSEX_COMMAND_GET_SERIAL, sysExCmdGetSerial);
    sysex_install(SYSEX_COMMAND_HOST_MODE,  host_mode_sysex_handler);
}
