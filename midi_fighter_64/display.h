// LED Displays for DJTechTools Midifighter 64 (2026 reconstruction)

#ifndef _DISPLAY_H_INCLUDED
#define _DISPLAY_H_INCLUDED

#include <stdint.h>
#include <stdbool.h>
#include <avr/pgmspace.h>

// Constants ------------------------------------------------------------------
#define ENABLE_RGB_TEST 0

#define SIXTEENTH_FLASH_STATE   0x01

#define DISPLAY_SCALING_COLOR_IN_MAX_VALUE 48
#define DISPLAY_SCALING_COLOR_OUT_MAX_VALUE 127

// Geometric Animations
#define GEOMETRIC_ANIMATION_ROWS 8
#define GEOMETRIC_ANIMATION_COLS 8
#define GEOMETRIC_ANIMATION_G_LED_IDX 3
#define GEOMETRIC_ANIMATION_G_LED_LIMIT 0x70

#define GEOMETRIC_ANIMATION_TYPES 4
#define GEOMETRIC_ANIMATION_TYPE_SQUARE 0
#define GEOMETRIC_ANIMATION_TYPE_CIRCLE 1
#define GEOMETRIC_ANIMATION_TYPE_STAR 2
#define GEOMETRIC_ANIMATION_TYPE_TRIANGLE 3

#define GEOMETRIC_ANIMATION_STEPS_SQUARE 8
#define GEOMETRIC_ANIMATION_STEPS_CIRCLE 14
#define GEOMETRIC_ANIMATION_STEPS_STAR 11
#define GEOMETRIC_ANIMATION_STEPS_TRIANGLE 15

#define GEOMETRIC_STAR_MAX_TAIL_LENGTH 3

// Globals --------------------------------------------------------------------
extern uint8_t g_display_buffer[64 * 3];
extern uint16_t g_level_display_mask;
extern const uint8_t default_color[20][3] PROGMEM;

// Functions ------------------------------------------------------------------
uint8_t flip_button_index(uint8_t button_id);

void load_default_colors(void);
void default_display_run(void);

// 2026 Host-mode direct-RGB LED buffer helpers (0x1e90..0x1efc)
void host_led_clear(void);
void host_led_set_rgb(uint8_t button_id, uint8_t red, uint8_t green, uint8_t blue);
void host_led_set_palette(uint8_t button_id, uint8_t velocity);

// Animations
uint8_t pulse_animation(uint8_t pulse_rate);
bool flash_animation(uint8_t flash_rate);
void start_geometric_square_animation(uint8_t button_id);
void start_geometric_circle_animation(uint8_t button_id);
void start_geometric_star_animation(uint8_t button_id);
void start_geometric_triangle_animation(uint8_t button_id);
void start_geometric_animation(uint8_t button_id, uint8_t animation_id);
uint8_t get_button_id_from_row_column(uint8_t button_row, uint8_t button_column);

// 2026 Idle animations
void rainbow_wave_animation_run(uint8_t *buffer);
void radial_pulse_animation_setup(void);
void radial_pulse_animation_run(uint8_t *buffer);

#endif // _DISPLAY_H_INCLUDED
