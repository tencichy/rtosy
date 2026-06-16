//
// Created by Microsoft Surface on 15.06.2026.
//

#ifndef RTOSY_LCD1602_H
#define RTOSY_LCD1602_H
#include <stdint.h>

void LCD1602_Init(void);
void LCD1602_Clear(void);
void LCD1602_SetCursor(uint8_t row, uint8_t col);
void LCD1602_Print(const char *text);
void LCD1602_WriteChar(uint8_t ch);
void LCD1602_CreateChar(uint8_t location, const uint8_t charmap[8]);

#endif //RTOSY_LCD1602_H