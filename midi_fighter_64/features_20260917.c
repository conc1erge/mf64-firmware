// Reconstructed 2026 MF64 features module
// Binary address range: 0x2334..0x2822 (linked between eeprom.o and jumptoboot.o)

#include <avr/io.h>
#include <util/delay.h>

#include "features_20260917.h"
#include "constants.h"
#include "eeprom.h"
#include "display.h"
#include "led.h"
#include "key.h"
#include "midi.h"

// Static state ---------------------------------------------------------------

// SRAM 0x0173: non-zero when Host / Direct-RGB programmer mode is active
static uint8_t g_host_mode = 0;

// SRAM 0x016B..0x0172 (8 bytes = 64-bit mask): tracks buttons pressed while in
// host mode so their Note Off is still matched even if host mode exits mid-hold
static uint8_t g_host_key_pressed_mask[8];

// ============================================================================
// Grid / Note Mapping (0x2334..0x2398)
// ============================================================================

// unk_2334 (0x2334..0x2358, 36 B):
// Converts MF64 physical button ID (two 4x8 halves: 0..31 left, 32..63 right)
// into row-major 8x8 linear grid index: row*8 + col.
uint8_t button_to_grid_index(uint8_t button_id)
{
    uint8_t row = (button_id >> 2) & 0x07;
    uint8_t col = (button_id & 0x03) + ((button_id >= 32) ? 4 : 0);
    return (row * 8) + col;
}

// unk_2358 (0x2358..0x2370, 24 B):
// Maps logical button ID (post-rotation) to outgoing MIDI note number using
// G_EE_NOTE_LAYOUT (0=MF64 quadrant, 1=8x8 linear) and G_EE_NOTE_OFFSET.
uint8_t button_to_midi_note(uint8_t button_id)
{
    if (G_EE_NOTE_LAYOUT == NOTE_LAYOUT_LINEAR_8X8) {
        button_id = button_to_grid_index(button_id);
    }
    return button_id + G_EE_NOTE_OFFSET;
}

// unk_2370 (0x2370..0x2398, 40 B):
// Inverse of button_to_midi_note(). Returns physical/logical MF64 button ID
// (0..63), or 0xFF if note is outside [G_EE_NOTE_OFFSET, G_EE_NOTE_OFFSET+63].
uint8_t midi_note_to_button(uint8_t note)
{
    if (note < G_EE_NOTE_OFFSET) {
        return 0xFF;
    }
    uint8_t idx = note - G_EE_NOTE_OFFSET;
    if (idx >= NUM_BUTTONS) {
        return 0xFF;
    }
    if (G_EE_NOTE_LAYOUT == NOTE_LAYOUT_LINEAR_8X8) {
        return get_button_id_from_row_column(idx >> 3, idx & 0x07);
    }
    return idx;
}

// ============================================================================
// Host / Direct-RGB Programmer Mode (0x2398..0x2524)
// ============================================================================

// 0x2398 (6 B)
uint8_t host_mode_is_active(void)
{
    return g_host_mode;
}

// 0x239e (20 B)
void host_mode_set(uint8_t enable)
{
    if (g_host_mode != enable) {
        g_host_mode = enable;
        if (enable) {
            host_led_clear();
        }
    }
}

// 0x23b2 (8 B) — called from EVENT_USB_Device_Disconnect()
void host_mode_reset(void)
{
    g_host_mode = 0;
    host_led_clear();
}

// unk_23ba (0x23ba..0x2404, 74 B):
// When host mode is active, intercepts key press, records bit in mask, and
// emits a Note On on G_EE_MIDI_CHANNEL using row-major 8x8 note (36..99).
uint8_t host_mode_handle_key_down(uint8_t button_id)
{
    uint8_t active = g_host_mode;
    if (active) {
        g_host_key_pressed_mask[button_id >> 3] |= (uint8_t)(1U << (button_id & 0x07));
        uint8_t note = MIDI_BASENOTE + button_to_grid_index(flip_button_index(button_id));
        midi_stream_note_ch(G_EE_MIDI_CHANNEL, note, true);
    }
    return active;
}

// unk_2404 (0x2404..0x244e, 74 B):
// If button_id was pressed while in host mode, clears mask bit, emits matching
// Note Off on G_EE_MIDI_CHANNEL, and returns 1 (handled).
uint8_t host_mode_handle_key_up(uint8_t button_id)
{
    uint8_t mask = (uint8_t)(1U << (button_id & 0x07));
    uint8_t idx  = button_id >> 3;
    if (g_host_key_pressed_mask[idx] & mask) {
        g_host_key_pressed_mask[idx] &= (uint8_t)~mask;
        uint8_t note = MIDI_BASENOTE + button_to_grid_index(flip_button_index(button_id));
        midi_stream_note_ch(G_EE_MIDI_CHANNEL, note, false);
        return 1;
    }
    return 0;
}

// unk_244e (0x244e..0x2498, 74 B):
// In host mode, incoming CC 64..127 (0x40..0x7F) on G_EE_MIDI_CHANNEL maps
// (cc - 64) as an 8x8 row-major index and sets that LED to Ableton palette[val].
uint8_t host_mode_handle_midi_in(uint8_t channel, uint8_t data1, uint8_t data2, uint8_t is_cc)
{
    if (!g_host_mode) {
        return 0;
    }
    if (!is_cc || channel != G_EE_MIDI_CHANNEL) {
        return 0;
    }
    uint8_t idx = (uint8_t)(data1 - 64);
    if (idx >= NUM_BUTTONS) {
        return 0;
    }
    uint8_t btn = get_button_id_from_row_column(idx >> 3, idx & 0x07);
    if (btn != 0xFF) {
        host_led_set_palette(flip_button_index(btn), data2);
    }
    return 1;
}

// unk_2498 (0x2498..0x2524, 140 B) — SysEx Command 6 (0xF0 00 01 79 06 ... F7):
//   Subcmd 0x00, len 2: [0x00, enable] -> host_mode_set(enable != 0)
//   Subcmd 0x01, len 6: [0x01, 0x01, grid_idx(0..63), r7, g7, b7]
//                       -> host_led_set_rgb(flip(btn), r7*2, g7*2, b7*2)
void host_mode_sysex_handler(uint8_t length, uint8_t *buffer)
{
    if (length == 0) {
        return;
    }
    if (buffer[length - 1] == 0xF7) {
        length--;
        if (length == 0) {
            return;
        }
    }

    uint8_t subcmd = buffer[0];
    if (subcmd == 0x00) {
        if (length == 2) {
            host_mode_set(buffer[1] != 0 ? 1 : 0);
        }
    } else if (subcmd == 0x01) {
        if (length == 6 && buffer[1] == 0x01 && buffer[2] < NUM_BUTTONS) {
            uint8_t idx = buffer[2];
            uint8_t btn = get_button_id_from_row_column(idx >> 3, idx & 0x07);
            if (btn != 0xFF) {
                host_led_set_rgb(flip_button_index(btn),
                                 (uint8_t)(buffer[3] << 1),
                                 (uint8_t)(buffer[4] << 1),
                                 (uint8_t)(buffer[5] << 1));
            }
        }
    }
}

// ============================================================================
// LED Power Budgeting (0x2524..0x25a0)
// ============================================================================

// unk_2524 (0x2524..0x253e, 26 B):
// Sums all 192 RGB/BRG channel bytes of a 64-button frame buffer.
uint16_t led_sum_brightness(const uint8_t *buffer)
{
    uint16_t sum = 0;
    for (uint8_t i = 0; i < (NUM_BUTTONS * 3); ++i) {
        sum += buffer[i];
    }
    return sum;
}

// unk_253e (0x253e..0x2562, 36 B):
// Returns Q8 fixed-point brightness scale (256 = 1.0). If total <= 4608 (0x1200),
// returns 256; otherwise returns floor((4608 << 8) / total).
uint16_t led_calc_power_scale(uint16_t total_brightness)
{
    if (total_brightness <= LED_MAX_TOTAL_BRIGHTNESS) {
        return 256;
    }
    return (uint16_t)(((uint32_t)LED_MAX_TOTAL_BRIGHTNESS << 8) / total_brightness);
}

// unk_2562 (0x2562..0x25a0, 62 B):
// Caps a single 3-byte RGB pixel so R+G+B <= 72 (0x48), proportionally scaling
// each channel if exceeded. Called by SysEx bulk color transfer.
void led_clamp_pixel_power(uint8_t *rgb)
{
    uint16_t sum = (uint16_t)rgb[0] + rgb[1] + rgb[2];
    if (sum > LED_MAX_PIXEL_SUM) {
        for (uint8_t i = 0; i < 3; ++i) {
            rgb[i] = (uint8_t)(((uint16_t)rgb[i] * LED_MAX_PIXEL_SUM) / sum);
        }
    }
}

// ============================================================================
// Factory Hardware Self-Test Mode (0x25a0..0x2822)
// ============================================================================

// unk_25a0 (0x25a0..0x260a, 106 B):
// Called if a button times out during factory_self_test(). Blinks the failing
// button RED (BRG = {0, 48, 0}) at 250 ms intervals forever.
static void factory_test_fail_loop(uint8_t button_id)
{
    uint8_t *px = g_display_buffer + (button_id * 3);
    for (;;) {
        px[0] = 0;
        px[1] = 48; // Red in BRG order
        px[2] = 0;
        led_update_pixels(g_display_buffer);
        _delay_ms(250);

        px[0] = 0;
        px[1] = 0;
        px[2] = 0;
        led_update_pixels(g_display_buffer);
        _delay_ms(250);
    }
}

// unk_260a (0x260a..0x2822, 536 B):
// Interactive 64-button manufacturing test entered from main() when
// g_self_test_passed != 0xAB or button 1 (g_key_state & 0x02) is held at boot.
void factory_self_test(void)
{
    // Clear all 64 LEDs
    for (uint8_t i = 0; i < NUM_BUTTONS; ++i) {
        g_display_buffer[i * 3 + 0] = 0;
        g_display_buffer[i * 3 + 1] = 0;
        g_display_buffer[i * 3 + 2] = 0;
    }
    led_update_pixels(g_display_buffer);
    key_read();
    key_calc();

    // Test each button 0..63 sequentially
    for (uint8_t i = 0; i < NUM_BUTTONS; ++i) {
        uint8_t *px = g_display_buffer + (i * 3);
        uint64_t mask = (uint64_t)1ULL << i;

        // Light target button dim white (BRG = {24, 24, 24})
        px[0] = 24;
        px[1] = 24;
        px[2] = 24;
        led_update_pixels(g_display_buffer);

        // Wait up to 5000 ms (5001 iterations x 1 ms) for press (g_key_down)
        uint16_t timeout = 5001;
        while ((g_key_down & mask) == 0) {
            key_read();
            key_calc();
            _delay_ms(1);
            if (--timeout == 0) {
                factory_test_fail_loop(i);
            }
        }

        // Wait up to 1000 ms (1001 iterations x 1 ms) for release (g_key_state)
        timeout = 1001;
        while ((g_key_state & mask) != 0) {
            key_read();
            key_calc();
            _delay_ms(1);
            if (--timeout == 0) {
                factory_test_fail_loop(i);
            }
        }

        // Flash button GREEN (BRG = {0, 0, 48}) for 100 ms, then turn off
        px[0] = 0;
        px[1] = 0;
        px[2] = 48;
        led_update_pixels(g_display_buffer);
        _delay_ms(100);

        px[0] = 0;
        px[1] = 0;
        px[2] = 0;
    }

    // Persist pass marker (0xAB) to EEPROM address 0x0001
    eeprom_write(EE_FIRST_BOOT_CHECK, EE_SELF_TEST_PASSED_MAGIC);

    // Blink all 64 LEDs GREEN 4 times (150 ms on / 150 ms off)
    for (uint8_t blink = 0; blink < 4; ++blink) {
        for (uint8_t i = 0; i < NUM_BUTTONS; ++i) {
            g_display_buffer[i * 3 + 0] = 0;
            g_display_buffer[i * 3 + 1] = 0;
            g_display_buffer[i * 3 + 2] = 48;
        }
        led_update_pixels(g_display_buffer);
        _delay_ms(150);

        for (uint8_t i = 0; i < NUM_BUTTONS; ++i) {
            g_display_buffer[i * 3 + 0] = 0;
            g_display_buffer[i * 3 + 1] = 0;
            g_display_buffer[i * 3 + 2] = 0;
        }
        led_update_pixels(g_display_buffer);
        _delay_ms(150);
    }

    // Soft-reset to vector 0x0000 (matches `jmp 0` at 0x27FA)
    ((void (*)(void))0)();
}
