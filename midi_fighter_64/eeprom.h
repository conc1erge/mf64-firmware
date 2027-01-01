// EEPROM functions for DJTechTools Midifighter 64 (2026 firmware reconstruction)

#ifndef _EEPROM_H_INCLUDED
#define _EEPROM_H_INCLUDED

#include <stdint.h>

// Device settings (persisted in EEPROM)
extern uint8_t G_EE_COMBOS_ENABLE;
extern uint8_t G_EE_GRID_ROTATION;
extern uint8_t G_EE_FOUR_BANKS_MODE;
extern uint8_t G_EE_TILT_MODE;
extern uint8_t G_EE_TILT_MASK;
extern uint8_t G_EE_ANIMATIONS;
extern uint8_t G_EE_MIDI_OUTPUT_MODE;
extern uint8_t G_EE_TILT_SENSITIVITY;
extern uint8_t G_EE_PITCH_SENSITIVITY;
extern uint8_t G_EE_TILT_RANGE;
extern uint8_t G_EE_PITCH_RANGE;
extern uint8_t G_EE_TILT_DEADZONE;
extern uint8_t G_EE_PITCH_DEADZONE;
extern uint8_t G_EE_TILT_AXIS;
extern uint8_t G_EE_PICK_SENSITIVITY;
extern uint8_t G_EE_SLEEP_TIME;
extern uint8_t G_EE_SIDE_BANK;

// Added in 2026 firmware (SRAM 0x06A8, 0x06B9, 0x06AB, 0x06AE)
extern uint8_t G_EE_ROTATE_180;
extern uint8_t G_EE_IDLE_ANIMATION;
extern uint8_t G_EE_NOTE_OFFSET;
extern uint8_t G_EE_NOTE_LAYOUT;

// Self-test status byte read from EE_FIRST_BOOT_CHECK (SRAM 0x06B5; 0xAB = passed)
extern uint8_t g_self_test_passed;

// EEPROM functions -----------------------------------------------
void eeprom_write(uint16_t address, uint8_t data);
uint8_t eeprom_read(uint16_t address);
void eeprom_factory_reset(void);
void eeprom_setup(void);
void eeprom_save_edits(void);

#endif // _EEPROM_H_INCLUDED
