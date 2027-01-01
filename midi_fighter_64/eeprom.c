// EEPROM functions for DJTechTools Midifighter 64
// Reconstructed from 2017 source + 2026 disassembly (0x1efc..0x2318)

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

#include "key.h"
#include "midi.h"
#include "display.h"
#include "eeprom.h"
#include "constants.h"

uint8_t G_EE_COMBOS_ENABLE;
uint8_t G_EE_MIDI_OUTPUT_MODE;
uint8_t G_EE_FOUR_BANKS_MODE;
uint8_t G_EE_TILT_MODE;
uint8_t G_EE_TILT_MASK;
uint8_t G_EE_ANIMATIONS;
uint8_t G_EE_DEVICE_MODE;
uint8_t G_EE_TILT_SENSITIVITY;
uint8_t G_EE_PITCH_SENSITIVITY;
uint8_t G_EE_TILT_RANGE;
uint8_t G_EE_PITCH_RANGE;
uint8_t G_EE_TILT_DEADZONE;
uint8_t G_EE_PITCH_DEADZONE;
uint8_t G_EE_TILT_AXIS;
uint8_t G_EE_PICK_SENSITIVITY;
uint8_t G_EE_SLEEP_TIME;
uint8_t G_EE_TILT_TYPE;
uint8_t G_EE_SIDE_BANK;

// New 2026 persistent settings (EEPROM 0x0019..0x001C)
uint8_t G_EE_ROTATE_180;
uint8_t G_EE_IDLE_ANIMATION;
uint8_t G_EE_NOTE_OFFSET;
uint8_t G_EE_NOTE_LAYOUT;

// Read from EE_FIRST_BOOT_CHECK (0x0001); 0xAB marks factory button test passed
uint8_t g_self_test_passed;

extern uint8_t default_bank_inactive[2][64 * 3];
extern uint8_t default_bank_active[2][64 * 3];

// EEPROM low-level read/write (0x1efc, 0x1f12 — unchanged from 2017) ----------

void eeprom_write(uint16_t address, uint8_t data)
{
    while (EECR & (1 << EEPE)) {}
    EEAR = address & 0x0fff;
    EEDR = data;
    cli();
    EECR |= (1 << EEMPE);
    EECR |= (1 << EEPE);
    sei();
}

uint8_t eeprom_read(uint16_t address)
{
    while (EECR & (1 << EEPE)) {}
    EEAR = address;
    EECR |= (1 << EERE);
    return EEDR;
}

// EEPROM settings ------------------------------------------------------------

// Matches 2026 eeprom_setup @ 0x213c..0x2318
void eeprom_setup(void)
{
    if (eeprom_read(EE_EEPROM_VERSION) != EEPROM_LAYOUT) {
        eeprom_factory_reset();
    }

    g_self_test_passed     = eeprom_read(EE_FIRST_BOOT_CHECK);
    G_EE_MIDI_CHANNEL      = eeprom_read(EE_MIDI_CHANNEL);
    G_EE_MIDI_VELOCITY     = eeprom_read(EE_MIDI_VELOCITY);
    G_EE_COMBOS_ENABLE     = eeprom_read(EE_COMBOS_ENABLE);
    G_EE_MIDI_OUTPUT_MODE  = eeprom_read(EE_MIDI_OUTPUT_MODE);
    G_EE_FOUR_BANKS_MODE   = eeprom_read(EE_FOUR_BANKS_MODE);
    G_EE_TILT_MODE         = eeprom_read(EE_TILT_MODE);
    G_EE_TILT_MASK         = eeprom_read(EE_TILT_MASK);
    G_EE_ANIMATIONS        = eeprom_read(EE_ANIMATIONS);
    G_EE_TILT_SENSITIVITY  = eeprom_read(EE_TILT_SENSITIVITY);
    G_EE_PITCH_SENSITIVITY = eeprom_read(EE_PITCH_SENSITIVITY);
    G_EE_TILT_RANGE        = eeprom_read(EE_TILT_RANGE);
    G_EE_PITCH_RANGE       = eeprom_read(EE_PITCH_RANGE);
    G_EE_TILT_DEADZONE     = eeprom_read(EE_TILT_DEADZONE);
    G_EE_PITCH_DEADZONE    = eeprom_read(EE_PITCH_DEADZONE);
    G_EE_TILT_AXIS         = eeprom_read(EE_TILT_AXIS);
    G_EE_SIDE_BANK         = eeprom_read(EE_SIDE_BANK);

    // 2026 additions (0x222c..0x2284): read & validate new EEPROM settings
    G_EE_ROTATE_180        = eeprom_read(EE_ROTATE_180);
    G_EE_IDLE_ANIMATION    = eeprom_read(EE_IDLE_ANIMATION);

    uint8_t note_offset = eeprom_read(EE_NOTE_OFFSET);
    if (note_offset <= MIDI_NOTE_OFFSET_MAX) {
        G_EE_NOTE_OFFSET = note_offset;
    } else {
        G_EE_NOTE_OFFSET = MIDI_BASENOTE; // 36 (0x24)
        eeprom_write(EE_NOTE_OFFSET, MIDI_BASENOTE);
    }

    uint8_t note_layout = eeprom_read(EE_NOTE_LAYOUT);
    if (note_layout < 2) {
        G_EE_NOTE_LAYOUT = note_layout;
    } else {
        G_EE_NOTE_LAYOUT = NOTE_LAYOUT_MF64;
        eeprom_write(EE_NOTE_LAYOUT, NOTE_LAYOUT_MF64);
    }

    G_EE_PICK_SENSITIVITY  = eeprom_read(EE_PICK_SENSITIVITY);
    G_EE_SLEEP_TIME        = eeprom_read(EE_SLEEP_TIME);

    for (uint16_t bank = 0; bank < NUM_BANKS; ++bank) {
        uint8_t *colors = default_bank_inactive[bank];
        for (uint16_t i = 0; i < 64 * 3; ++i) {
            colors[i] = eeprom_read(EE_COLORS_IDLE + (NUM_BUTTONS * 3 * bank) + i);
        }
        colors = default_bank_active[bank];
        for (uint16_t i = 0; i < 64 * 3; ++i) {
            colors[i] = eeprom_read(EE_COLORS_ACTIVE + (NUM_BUTTONS * 3 * bank) + i);
        }
    }
}

// Matches 2026 eeprom_save_edits @ 0x1f20..0x20b6
void eeprom_save_edits(void)
{
    eeprom_write(EE_MIDI_CHANNEL,      G_EE_MIDI_CHANNEL);
    eeprom_write(EE_MIDI_VELOCITY,     G_EE_MIDI_VELOCITY);
    eeprom_write(EE_COMBOS_ENABLE,     G_EE_COMBOS_ENABLE);
    eeprom_write(EE_MIDI_OUTPUT_MODE,  G_EE_MIDI_OUTPUT_MODE);
    eeprom_write(EE_FOUR_BANKS_MODE,   G_EE_FOUR_BANKS_MODE);
    eeprom_write(EE_TILT_MODE,         G_EE_TILT_MODE);
    eeprom_write(EE_TILT_MASK,         G_EE_TILT_MASK);
    eeprom_write(EE_ANIMATIONS,        G_EE_ANIMATIONS);
    eeprom_write(EE_TILT_SENSITIVITY,  G_EE_TILT_SENSITIVITY);
    eeprom_write(EE_PITCH_SENSITIVITY, G_EE_PITCH_SENSITIVITY);
    eeprom_write(EE_TILT_RANGE,        G_EE_TILT_RANGE);
    eeprom_write(EE_PITCH_RANGE,       G_EE_PITCH_RANGE);
    eeprom_write(EE_TILT_DEADZONE,     G_EE_TILT_DEADZONE);
    eeprom_write(EE_PITCH_DEADZONE,    G_EE_PITCH_DEADZONE);
    eeprom_write(EE_TILT_AXIS,         G_EE_TILT_AXIS);
    eeprom_write(EE_PICK_SENSITIVITY,  G_EE_PICK_SENSITIVITY);
    eeprom_write(EE_SLEEP_TIME,        G_EE_SLEEP_TIME);
    eeprom_write(EE_SIDE_BANK,         G_EE_SIDE_BANK);

    // 2026 additions (0x200c..0x203b)
    eeprom_write(EE_ROTATE_180,        G_EE_ROTATE_180);
    eeprom_write(EE_IDLE_ANIMATION,    G_EE_IDLE_ANIMATION);
    eeprom_write(EE_NOTE_OFFSET,       G_EE_NOTE_OFFSET);
    eeprom_write(EE_NOTE_LAYOUT,       G_EE_NOTE_LAYOUT);

    for (uint16_t bank = 0; bank < NUM_BANKS; ++bank) {
        uint8_t *colors = default_bank_inactive[bank];
        for (uint16_t i = 0; i < 64 * 3; ++i) {
            eeprom_write(EE_COLORS_IDLE + (64 * 3 * bank) + i, colors[i]);
        }
        colors = default_bank_active[bank];
        for (uint16_t i = 0; i < 64 * 3; ++i) {
            eeprom_write(EE_COLORS_ACTIVE + (64 * 3 * bank) + i, colors[i]);
        }
    }
}

// Matches 2026 eeprom_factory_reset @ 0x20b6..0x213c
void eeprom_factory_reset(void)
{
    eeprom_write(EE_EEPROM_VERSION, EEPROM_LAYOUT);

    g_self_test_passed     = 0xff;
    G_EE_MIDI_CHANNEL      = 2;    // MIDI channel 3 (0-indexed)
    G_EE_MIDI_VELOCITY     = 127;
    G_EE_COMBOS_ENABLE     = 0x01;
    G_EE_MIDI_OUTPUT_MODE  = MIDI_OUTPUT_MODE_NOTES_ONLY;
    G_EE_FOUR_BANKS_MODE   = 0x00;
    G_EE_TILT_MODE         = 0x02;
    G_EE_TILT_MASK         = 0xF1;
    G_EE_ANIMATIONS        = GEOMETRIC_ANIMATION_TYPES;
    G_EE_TILT_SENSITIVITY  = 0x1E;
    G_EE_PITCH_SENSITIVITY = 0x7F;
    G_EE_TILT_RANGE        = 0x46;
    G_EE_PITCH_RANGE       = 0x3C;
    G_EE_TILT_DEADZONE     = 0x0C;
    G_EE_PITCH_DEADZONE    = 0x7F;
    G_EE_TILT_AXIS         = 0x00;
    G_EE_PICK_SENSITIVITY  = 0x40;
    G_EE_SIDE_BANK         = 0x00;
    G_EE_SLEEP_TIME        = 0x3C;

    // 2026 defaults (0x2122..0x2133)
    G_EE_ROTATE_180        = 0x00;
    G_EE_IDLE_ANIMATION    = IDLE_ANIM_RAINBOW_WAVE;
    G_EE_NOTE_OFFSET       = MIDI_BASENOTE; // 36
    G_EE_NOTE_LAYOUT       = NOTE_LAYOUT_MF64;

    load_default_colors();
    eeprom_save_edits();
}
