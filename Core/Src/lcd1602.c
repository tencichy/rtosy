//
// Created by Microsoft Surface on 15.06.2026.
//

#include "lcd1602.h"
#include <stdint.h>

#include "main.h"
#include "stm32f4xx_hal_gpio.h"

#ifndef LCD_D6_Pin
#define LCD_D6_Pin LCD_6_Pin
#define LCD_D6_GPIO_Port LCD_6_GPIO_Port
#endif

static void LCD_DelayUs(volatile uint32_t us) {
    while (us--) {
        for (volatile int i = 0; i < 20; i++);
    }
}

static void LCD_SetData(uint8_t nibble) {
    HAL_GPIO_WritePin(LCD_D4_GPIO_Port, LCD_D4_Pin, (nibble & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_D5_GPIO_Port, LCD_D5_Pin, (nibble & 0x02) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_D6_GPIO_Port, LCD_D6_Pin, (nibble & 0x04) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_D7_GPIO_Port, LCD_D7_Pin, (nibble & 0x08) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void LCD_PulseEnable(void) {
    HAL_GPIO_WritePin(LCD_EN_GPIO_Port, LCD_EN_Pin, GPIO_PIN_SET);
    LCD_DelayUs(2);
    HAL_GPIO_WritePin(LCD_EN_GPIO_Port, LCD_EN_Pin, GPIO_PIN_RESET);
    LCD_DelayUs(50);
}

static void LCD_Write4(uint8_t nibble) {
    LCD_SetData(nibble & 0x0F);
    LCD_PulseEnable();
}

static void LCD_Write8(uint8_t value, uint8_t rs) {
    HAL_GPIO_WritePin(LCD_RS_GPIO_Port, LCD_RS_Pin, rs ? GPIO_PIN_SET : GPIO_PIN_RESET);

    LCD_Write4(value >> 4);
    LCD_Write4(value & 0x0F);
}

static void LCD_Command(uint8_t cmd) {
    LCD_Write8(cmd, 0);

    if (cmd == 0x01 || cmd == 0x02) {
        HAL_Delay(2);
    }
}

static void LCD_Data(uint8_t data) {
    LCD_Write8(data, 1);
}

void LCD1602_Init(void) {
    HAL_GPIO_WritePin(LCD_RS_GPIO_Port, LCD_RS_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_EN_GPIO_Port, LCD_EN_Pin, GPIO_PIN_RESET);

    HAL_GPIO_WritePin(LCD_D4_GPIO_Port, LCD_D4_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_D5_GPIO_Port, LCD_D5_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_D6_GPIO_Port, LCD_D6_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_D7_GPIO_Port, LCD_D7_Pin, GPIO_PIN_RESET);

    HAL_Delay(50);

    HAL_GPIO_WritePin(LCD_RS_GPIO_Port, LCD_RS_Pin, GPIO_PIN_RESET);

    LCD_Write4(0x03);
    HAL_Delay(5);

    LCD_Write4(0x03);
    LCD_DelayUs(150);

    LCD_Write4(0x03);
    LCD_DelayUs(150);

    LCD_Write4(0x02);
    LCD_DelayUs(150);

    LCD_Command(0x28);
    LCD_Command(0x0C);
    LCD_Command(0x06);
    LCD_Command(0x01);
}

void LCD1602_Clear(void) {
    LCD_Command(0x01);
}

void LCD1602_SetCursor(uint8_t row, uint8_t col) {
    LCD_Command(0x80 | (row == 0 ? 0x00 + col : 0x40 + col));
}

void LCD1602_Print(const char *text) {
    while (*text) {
        LCD_Data((uint8_t)*text++);
    }
}

void LCD1602_WriteChar(uint8_t ch) {
    LCD_Data(ch);
}

void LCD1602_CreateChar(uint8_t location, const uint8_t charmap[8]) {
    location &= 0x07;

    LCD_Command(0x40 | (location << 3));

    for (uint8_t i = 0; i < 8; i++) {
        LCD_Data(charmap[i]);
    }

    LCD_Command(0x80);
}