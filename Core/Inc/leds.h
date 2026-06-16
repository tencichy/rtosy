//
// Created by Microsoft Surface on 17.06.2026.
//

#ifndef RTOSY_LEDS_H
#define RTOSY_LEDS_H
#include <stdint.h>

#define UI_LED_CLIP_L   (1U << 7)
#define UI_LED_CLIP_R   (1U << 6)

void UI_Leds_Init(void);
void UI_Leds_Set(uint8_t led_mask);
void UI_Leds_Clear(uint8_t led_mask);
void UI_Leds_WriteMask(uint8_t led_mask);

#endif //RTOSY_LEDS_H