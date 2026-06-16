//
// Created by Microsoft Surface on 16.06.2026.
//

#include "menu.h"
#include "lcd1602.h"
#include "eq.h"
#include "audio_engine.h"
#include "FreeRTOS.h"
#include "task.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define LCD_CH_SELECT   1
#define LCD_CH_EDIT     2
#define LCD_CH_UP       3

#define UI_TOP_BYPASS_INDEX     0
#define UI_TOP_INPUT_INDEX      1
#define UI_TOP_FIRST_BAND_INDEX 2
#define UI_TOP_OUTPUT_INDEX     (UI_TOP_FIRST_BAND_INDEX + EQ_BANDS)
#define UI_TOP_COUNT            (EQ_BANDS + 3)

typedef enum {
    UI_PAGE_TOP = 0,
    UI_PAGE_BAND,
    UI_PAGE_GAIN
} UiPage;

typedef enum {
    UI_GAIN_INPUT = 0,
    UI_GAIN_OUTPUT
} UiGainPage;

typedef enum {
    UI_BAND_ITEM_FREQ = 0,
    UI_BAND_ITEM_CUT,
    UI_BAND_ITEM_GAIN,
    UI_BAND_ITEM_Q,
    UI_BAND_ITEM_EXIT
} UiBandItem;

static UiPage page = UI_PAGE_TOP;

static uint8_t top_index = 0;
static uint8_t current_band = 0;
static uint8_t band_index = 0;

static UiGainPage gain_page = UI_GAIN_INPUT;
static uint8_t gain_index = 0;

static uint8_t edit_mode = 0;
static uint8_t ui_dirty = 1;

static EqBandParams ui_bands[EQ_BANDS];

static float ui_input_gain_db = 0.0f;
static float ui_output_gain_db = 0.0f;

static uint8_t ui_bypass = 0;

static volatile uint32_t ui_dirty_band_mask = 0;

static const uint8_t char_select[8] = {
    0b00000,
    0b00100,
    0b00110,
    0b11111,
    0b00110,
    0b00100,
    0b00000,
    0b00000
};

static const uint8_t char_edit[8] = {
    0b00100,
    0b01110,
    0b10101,
    0b00100,
    0b00100,
    0b10101,
    0b01110,
    0b00100
};

static const uint8_t char_up[8] = {
    0b00100,
    0b01110,
    0b10101,
    0b00100,
    0b00100,
    0b00100,
    0b00000,
    0b00000
};

static float ui_clampf(float x, float min_val, float max_val) {
    if (x < min_val) return min_val;
    if (x > max_val) return max_val;
    return x;
}

static uint8_t wrap_index(int32_t value, uint8_t count) {
    while (value < 0) {
        value += count;
    }

    while (value >= count) {
        value -= count;
    }

    return (uint8_t)value;
}

static int32_t round_float_to_int(float x) {
    if (x >= 0.0f) {
        return (int32_t)(x + 0.5f);
    }
    return (int32_t)(x - 0.5f);
}

static void format_db(char *buf, uint8_t size, const char *prefix, float db) {
    int32_t tenth = round_float_to_int(db * 10.0f);

    char sign = '+';

    if (tenth < 0) {
        sign = '-';
        tenth = -tenth;
    }

    snprintf(buf, size, "%s %c%ld.%lddB", prefix, sign, (long)(tenth / 10), (long)(tenth % 10));
}

static void format_q(char *buf, uint8_t size, float q) {
    int32_t hundred = round_float_to_int(q * 100.0f);

    if (hundred < 0) {
        hundred = 0;
    }

    snprintf(buf, size, "Q %ld.%02ld", (long)(hundred / 100), (long)(hundred % 100));
}

static void lcd_write_padded(const char *text, uint8_t width) {
    uint8_t i = 0;

    while (i < width && text[i] != '\0') {
        LCD1602_WriteChar((uint8_t)text[i]);
        i++;
    }

    while (i < width) {
        LCD1602_WriteChar(' ');
        i++;
    }
}

static void lcd_clear_row(uint8_t row) {
    LCD1602_SetCursor(row, 0);
    lcd_write_padded("", 16);
}

static void lcd_draw_normal_row(uint8_t row, uint8_t selected, const char *text) {
    LCD1602_SetCursor(row, 0);

    if (selected) {
        if (edit_mode) {
            LCD1602_WriteChar(LCD_CH_EDIT);
        } else {
            LCD1602_WriteChar(LCD_CH_SELECT);
        }
    } else {
        LCD1602_WriteChar(' ');
    }

    lcd_write_padded(text, 15);
}

static void lcd_draw_exit_row(uint8_t row, uint8_t selected) {
    LCD1602_SetCursor(row, 0);

    if (selected) {
        LCD1602_WriteChar(LCD_CH_SELECT);
    } else {
        LCD1602_WriteChar(' ');
    }

    LCD1602_WriteChar(LCD_CH_UP);
    lcd_write_padded(" Exit", 14);
}

static uint8_t band_is_edge(uint8_t band) {
    return (band == 0 || band == 4);
}

static uint8_t band_is_cut(uint8_t band) {
    if (band == 0 && ui_bands[band].type == EQ_TYPE_LOW_CUT) {
        return 1;
    }
    if (band == 4 && ui_bands[band].type == EQ_TYPE_HIGH_CUT) {
        return 1;
    }
    return 0;
}

static void set_band_cut(uint8_t band, uint8_t cut) {
    if (band == 0) {
        ui_bands[band].type = cut ? EQ_TYPE_LOW_CUT : EQ_TYPE_PEAK;
    } else if (band == 4) {
        ui_bands[band].type = cut ? EQ_TYPE_HIGH_CUT : EQ_TYPE_PEAK;
    }
}

static uint8_t get_band_item_count(uint8_t band) {
    if (!band_is_edge(band)) {
        return 4;
    }

    if (band_is_cut(band)) {
        return 3;
    }

    return 5;
}

static UiBandItem get_band_item_type(uint8_t band, uint8_t index) {
    if (!band_is_edge(band)) {
        if (index == 0) {
            return UI_BAND_ITEM_FREQ;
        }
        if (index == 1) {
            return UI_BAND_ITEM_GAIN;
        }
        if (index == 2) {
            return UI_BAND_ITEM_Q;
        }
        return UI_BAND_ITEM_EXIT;
    }

    if (index == 0) {
        return UI_BAND_ITEM_FREQ;
    }
    if (index == 1) {
        return UI_BAND_ITEM_CUT;
    }

    if (band_is_cut(band)) {
        return UI_BAND_ITEM_EXIT;
    }

    if (index == 2) {
        return UI_BAND_ITEM_GAIN;
    }
    if (index == 3) {
        return UI_BAND_ITEM_Q;
    }

    return UI_BAND_ITEM_EXIT;
}

static float freq_step_for(float freq){
    if (freq < 100.0f) {
        return 5.0f;
    }
    if (freq < 1000.0f) {
        return 10.0f;
    }
    if (freq < 5000.0f) {
        return 50.0f;
    }
    return 100.0f;
}

static void adjust_frequency(EqBandParams *p, int32_t steps) {
    while (steps > 0) {
        p->freq_hz += freq_step_for(p->freq_hz);
        steps--;
    }

    while (steps < 0) {
        p->freq_hz -= freq_step_for(p->freq_hz);
        steps++;
    }

    p->freq_hz = ui_clampf(p->freq_hz, 20.0f, 20000.0f);
}

static void request_band_update(uint8_t band) {
    if (band >= EQ_BANDS) {
        return;
    }

    taskENTER_CRITICAL();
    ui_dirty_band_mask |= (1UL << band);
    taskEXIT_CRITICAL();
}

uint32_t Menu_GetDirtyBandMask(void) {
    uint32_t mask;

    taskENTER_CRITICAL();
    mask = ui_dirty_band_mask;
    ui_dirty_band_mask = 0;
    taskEXIT_CRITICAL();

    return mask;
}

EqBandParams Menu_GetBandCopy(uint8_t band) {
    EqBandParams p = { EQ_TYPE_PEAK, 1000.0f, 1.0f, 0.0f, 0 };

    if (band >= EQ_BANDS) {
        return p;
    }

    taskENTER_CRITICAL();
    p = ui_bands[band];
    taskEXIT_CRITICAL();

    return p;
}

static void apply_current_band(void) {
    request_band_update(current_band);
}

static void adjust_current_band_value(int32_t steps) {
    EqBandParams *p = &ui_bands[current_band];
    UiBandItem item = get_band_item_type(current_band, band_index);

    if (item == UI_BAND_ITEM_FREQ) {
        adjust_frequency(p, steps);
    }
    else if (item == UI_BAND_ITEM_CUT) {
        if (steps > 0) {
            set_band_cut(current_band, 1);
        } else if (steps < 0) {
            set_band_cut(current_band, 0);
        }

        uint8_t count = get_band_item_count(current_band);

        if (band_index >= count) {
            band_index = count - 1;
        }
    } else if (item == UI_BAND_ITEM_GAIN) {
        p->gain_db += (float)steps * 0.5f;
        p->gain_db = ui_clampf(p->gain_db, -24.0f, 24.0f);
    } else if (item == UI_BAND_ITEM_Q) {
        p->q += (float)steps * 0.10f;
        p->q = ui_clampf(p->q, 0.20f, 10.0f);
    }

    apply_current_band();
}

static void adjust_gain_value(int32_t steps) {
    if (gain_page == UI_GAIN_INPUT) {
        ui_input_gain_db += (float)steps * 0.5f;
        ui_input_gain_db = ui_clampf(ui_input_gain_db, -24.0f, 24.0f);
        AudioEngine_SetInputGainDb(ui_input_gain_db);
    } else {
        ui_output_gain_db += (float)steps * 0.5f;
        ui_output_gain_db = ui_clampf(ui_output_gain_db, -24.0f, 12.0f);
        AudioEngine_SetOutputGainDb(ui_output_gain_db);
    }
}

static void make_top_text(uint8_t index, char *buf, uint8_t size) {
    if (index == UI_TOP_BYPASS_INDEX) {
        snprintf(buf, size, "BYPASS %s", ui_bypass ? "ON" : "OFF");
        return;
    }

    if (index == UI_TOP_INPUT_INDEX) {
        format_db(buf, size, "IN", ui_input_gain_db);
        return;
    }

    if (index == UI_TOP_OUTPUT_INDEX) {
        format_db(buf, size, "OUT", ui_output_gain_db);
        return;
    }

    uint8_t band = index - UI_TOP_FIRST_BAND_INDEX;

    if (band == 0 && ui_bands[band].type == EQ_TYPE_LOW_CUT) {
        snprintf(buf, size, "LOW CUT");
    } else if (band == 4 && ui_bands[band].type == EQ_TYPE_HIGH_CUT) {
        snprintf(buf, size, "HIGH CUT");
    } else {
        snprintf(buf, size, "BAND %u", (unsigned)(band + 1));
    }
}

static void adjust_top_value(int32_t steps) {
    if (top_index == UI_TOP_INPUT_INDEX) {
        ui_input_gain_db += (float)steps * 0.5f;
        ui_input_gain_db = ui_clampf(ui_input_gain_db, -24.0f, 24.0f);
        AudioEngine_SetInputGainDb(ui_input_gain_db);
    } else if (top_index == UI_TOP_OUTPUT_INDEX) {
        ui_output_gain_db += (float)steps * 0.5f;
        ui_output_gain_db = ui_clampf(ui_output_gain_db, -24.0f, 12.0f);
        AudioEngine_SetOutputGainDb(ui_output_gain_db);
    }
}

static void make_band_text(uint8_t band, uint8_t index, char *buf, uint8_t size) {
    EqBandParams *p = &ui_bands[band];
    UiBandItem item = get_band_item_type(band, index);

    if (item == UI_BAND_ITEM_FREQ) {
        snprintf(buf, size, "Freq %ldHz", (long)round_float_to_int(p->freq_hz));
    } else if (item == UI_BAND_ITEM_CUT) {
        snprintf(buf, size, "CUT %s", band_is_cut(band) ? "true" : "false");
    } else if (item == UI_BAND_ITEM_GAIN) {
        format_db(buf, size, "Gain", p->gain_db);
    } else if (item == UI_BAND_ITEM_Q) {
        format_q(buf, size, p->q);
    } else {
        snprintf(buf, size, "Exit");
    }
}

static void render_top(void) {
    char text[16];

    uint8_t first = (top_index / 2) * 2;

    for (uint8_t row = 0; row < 2; row++) {
        uint8_t item = first + row;

        if (item >= UI_TOP_COUNT) {
            lcd_clear_row(row);
            continue;
        }

        make_top_text(item, text, sizeof(text));
        lcd_draw_normal_row(row, item == top_index, text);
    }
}

static void render_band(void) {
    char text[16];

    uint8_t count = get_band_item_count(current_band);
    uint8_t first = (band_index / 2) * 2;

    for (uint8_t row = 0; row < 2; row++) {
        uint8_t item = first + row;

        if (item >= count) {
            lcd_clear_row(row);
            continue;
        }

        UiBandItem type = get_band_item_type(current_band, item);

        if (type == UI_BAND_ITEM_EXIT) {
            lcd_draw_exit_row(row, item == band_index);
        } else {
            make_band_text(current_band, item, text, sizeof(text));
            lcd_draw_normal_row(row, item == band_index, text);
        }
    }
}

static void render_gain_page(void) {
    char text[16];

    if (gain_page == UI_GAIN_INPUT) {
        format_db(text, sizeof(text), "Input", ui_input_gain_db);
    } else {
        format_db(text, sizeof(text), "Output", ui_output_gain_db);
    }

    lcd_draw_normal_row(0, gain_index == 0, text);
    lcd_draw_exit_row(1, gain_index == 1);
}

static void render(void) {
    if (page == UI_PAGE_TOP) {
        render_top();
    } else if (page == UI_PAGE_BAND) {
        render_band();
    } else {
        render_gain_page();
    }
}

void Menu_Init(void) {
    LCD1602_CreateChar(LCD_CH_SELECT, char_select);
    LCD1602_CreateChar(LCD_CH_EDIT, char_edit);
    LCD1602_CreateChar(LCD_CH_UP, char_up);

    for (uint8_t i = 0; i < EQ_BANDS; i++) {
        ui_bands[i] = EQ_GetBand(i);
    }

    ui_input_gain_db = 0.0f;
    ui_output_gain_db = 0.0f;
    ui_bypass = 0;
    AudioEngine_SetInputGainDb(ui_input_gain_db);
    AudioEngine_SetOutputGainDb(ui_output_gain_db);
    AudioEngine_SetBypass(ui_bypass);

    page = UI_PAGE_TOP;
    top_index = UI_TOP_BYPASS_INDEX;
    current_band = 0;
    band_index = 0;
    gain_index = 0;
    edit_mode = 0;

    LCD1602_Clear();

    taskENTER_CRITICAL();
    ui_dirty_band_mask = 0;

    for (uint8_t i = 0; i < EQ_BANDS; i++) {
        ui_dirty_band_mask |= (1UL << i);
    }
    taskEXIT_CRITICAL();

    ui_dirty = 1;
}

void Menu_Rotate(int32_t steps) {
    if (steps == 0)
        return;

    if (page == UI_PAGE_TOP) {
        if (edit_mode) {
            adjust_top_value(steps);
        } else {
            top_index = wrap_index((int32_t)top_index + steps, UI_TOP_COUNT);
        }
    } else if (page == UI_PAGE_BAND) {
        uint8_t count = get_band_item_count(current_band);

        if (edit_mode) {
            adjust_current_band_value(steps);
        } else {
            band_index = wrap_index((int32_t)band_index + steps, count);
        }
    }

    ui_dirty = 1;
}

void Menu_Click(void) {
    if (page == UI_PAGE_TOP) {
        if (edit_mode) {
            edit_mode = 0;
        } else if (top_index == UI_TOP_BYPASS_INDEX) {
            ui_bypass = !ui_bypass;
            AudioEngine_SetBypass(ui_bypass);
        } else if (top_index == UI_TOP_INPUT_INDEX || top_index == UI_TOP_OUTPUT_INDEX) {
            edit_mode = 1;
        } else {
            page = UI_PAGE_BAND;
            current_band = top_index - UI_TOP_FIRST_BAND_INDEX;
            band_index = 0;
            edit_mode = 0;
        }
    } else if (page == UI_PAGE_BAND) {
        UiBandItem item = get_band_item_type(current_band, band_index);

        if (item == UI_BAND_ITEM_EXIT) {
            page = UI_PAGE_TOP;
            edit_mode = 0;
        } else {
            edit_mode = !edit_mode;
        }
    }

    ui_dirty = 1;
}

void Menu_Tick(void) {
    if (ui_dirty) {
        render();
        ui_dirty = 0;
    }
}