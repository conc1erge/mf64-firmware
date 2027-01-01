// Reconstructed 2026 MF64 features module (binary block 0x2334..0x2822)
// Covers:
//  - Note layout / grid coordinate mapping (0x2334..0x2398)
//  - Host / direct-RGB programmer mode & SysEx command 6 (0x2398..0x2524)
//  - Dynamic LED power budgeting & pixel clamping (0x2524..0x25a0)
//  - Factory button/LED hardware self-test mode (0x25a0..0x2822)

#ifndef _FEATURES_20260917_H_INCLUDED
#define _FEATURES_20260917_H_INCLUDED

#include <stdint.h>
#include <stdbool.h>

// Grid / Note Mapping --------------------------------------------------------
uint8_t button_to_grid_index(uint8_t button_id);
uint8_t button_to_midi_note(uint8_t button_id);
uint8_t midi_note_to_button(uint8_t note);

// Host / Direct-RGB Programmer Mode (SysEx Cmd 6) ----------------------------
uint8_t host_mode_is_active(void);
void host_mode_set(uint8_t enable);
void host_mode_reset(void);
uint8_t host_mode_handle_key_down(uint8_t button_id);
uint8_t host_mode_handle_key_up(uint8_t button_id);
uint8_t host_mode_handle_midi_in(uint8_t channel, uint8_t data1, uint8_t data2, uint8_t is_cc);
void host_mode_sysex_handler(uint8_t length, uint8_t *buffer);

// LED Power Budgeting --------------------------------------------------------
uint16_t led_sum_brightness(const uint8_t *buffer);
uint16_t led_calc_power_scale(uint16_t total_brightness);
void led_clamp_pixel_power(uint8_t *rgb);

// Factory Self-Test ----------------------------------------------------------
void factory_self_test(void);

#endif // _FEATURES_20260917_H_INCLUDED
