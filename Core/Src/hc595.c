//
// Created by Microsoft Surface on 15.06.2026.
//

#include "hc595.h"

#include "main.h"
#include "stm32f4xx_hal_gpio.h"

static void HC595_DelayShort(void) {
    for (volatile int i = 0; i < 100; i++);
}

static void HC595_Pulse(GPIO_TypeDef *port, uint16_t pin) {
    HAL_GPIO_WritePin(port, pin, GPIO_PIN_SET);
    HC595_DelayShort();

    HAL_GPIO_WritePin(port, pin, GPIO_PIN_RESET);
    HC595_DelayShort();
}

void HC595_OutputEnable(uint8_t enable) {
    if (enable) {
        HAL_GPIO_WritePin(HC595_OE_GPIO_Port, HC595_OE_Pin, GPIO_PIN_RESET);
    } else {
        HAL_GPIO_WritePin(HC595_OE_GPIO_Port, HC595_OE_Pin, GPIO_PIN_SET);
    }
}

void HC595_Write(uint8_t value) {
    HAL_GPIO_WritePin(HC595_LATCH_GPIO_Port, HC595_LATCH_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(HC595_CLK_GPIO_Port, HC595_CLK_Pin, GPIO_PIN_RESET);

    for (int8_t i = 7; i >= 0; i--)
    {
        GPIO_PinState bit_state =
            (value & (1U << i)) ? GPIO_PIN_SET : GPIO_PIN_RESET;

        HAL_GPIO_WritePin(HC595_DS_GPIO_Port, HC595_DS_Pin, bit_state);

        HC595_Pulse(HC595_CLK_GPIO_Port, HC595_CLK_Pin);
    }

    HC595_Pulse(HC595_LATCH_GPIO_Port, HC595_LATCH_Pin);
}

void HC595_InitSafe(void) {

    HC595_OutputEnable(0);

    HAL_GPIO_WritePin(HC595_DS_GPIO_Port, HC595_DS_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(HC595_CLK_GPIO_Port, HC595_CLK_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(HC595_LATCH_GPIO_Port, HC595_LATCH_Pin, GPIO_PIN_RESET);

    HAL_Delay(1);

    HC595_Write(0x00);

    HAL_Delay(1);

    HC595_OutputEnable(1);
}