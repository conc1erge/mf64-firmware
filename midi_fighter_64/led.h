// LED functions for DJTechTools Midifighter 64 (2026 reconstruction)

#ifndef _LED_H_INCLUDED
#define _LED_H_INCLUDED

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/delay.h>
#include <avr/wdt.h>

#include "constants.h"

#define LED_CONFIGURATION_SINGLE_STRAND 0
#define LED_CONFIGURATION_FOUR_STRANDS  1
#define LED_CONFIGURATION LED_CONFIGURATION_FOUR_STRANDS

// Animation counters
extern uint16_t g_led_counter[4];
extern uint8_t display_cycle_counter;
extern uint16_t display_flash_counter;
extern uint16_t midi_clock_counter;
extern uint16_t half_ms_counter;
extern uint8_t one_second_counter;
extern uint8_t one_minute_counter;
extern uint8_t sleep_minute_counter;

// Basic functions
void led_setup(void);
void led_disable(void);
void led_enable(void);
void led_update_pixels(uint8_t *buffer);

// Strand drivers (unscaled + 2026 Q8 brightness-scaled)
void led_update_pixel_group0(uint8_t *buffer);
void led_update_pixel_group1(uint8_t *buffer);
void led_update_pixel_group2(uint8_t *buffer);
void led_update_pixel_group3(uint8_t *buffer);
void led_update_pixel_group0_scaled(const uint8_t *buffer, uint16_t scale);
void led_update_pixel_group1_scaled(const uint8_t *buffer, uint16_t scale);
void led_update_pixel_group2_scaled(const uint8_t *buffer, uint16_t scale);
void led_update_pixel_group3_scaled(const uint8_t *buffer, uint16_t scale);

void led_set_state(uint16_t new_state, uint32_t color);
void led_set_state_dfu(void);

// Background effects
void ball_demo_setup(void);
void ball_demo_run(uint8_t *buffer);

#if ENABLE_TEST_IN_LED_CALIBRATION > 0
void led_calibration_test(void);
void led_set_test_colors(uint8_t red, uint8_t green, uint8_t blue);
#endif

#endif // _LED_H_INCLUDED
