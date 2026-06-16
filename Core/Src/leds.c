//
// Created by Microsoft Surface on 17.06.2026.
//

#include "leds.h"
#include "hc595.h"
#include "FreeRTOS.h"
#include "task.h"

static uint8_t led_state = 0;

static void UI_Leds_Apply(void) {
    HC595_Write(led_state);
}

void UI_Leds_Init(void) {
    led_state = 0;
    UI_Leds_Apply();
}

void UI_Leds_WriteMask(uint8_t led_mask) {
    taskENTER_CRITICAL();
    led_state = led_mask;
    UI_Leds_Apply();
    taskEXIT_CRITICAL();
}

void UI_Leds_Set(uint8_t led_mask) {
    taskENTER_CRITICAL();
    led_state |= led_mask;
    UI_Leds_Apply();
    taskEXIT_CRITICAL();
}

void UI_Leds_Clear(uint8_t led_mask) {
    taskENTER_CRITICAL();
    led_state &= (uint8_t)~led_mask;
    UI_Leds_Apply();
    taskEXIT_CRITICAL();
}