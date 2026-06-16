//
// Created by Damian Matwiszyn on 29.03.2026.
//

#include "ak4620a.h"
#include "main.h"
#include "stm32f4xx_hal.h"

static void short_delay(void){
    for (volatile int i = 0; i < 80; i++);
}

void AK4620a_WriteRegister(uint8_t reg_addr, uint8_t data){
    uint16_t word = (0b10 << 14) | (1 << 13) | ((reg_addr & 0x1F) << 8) | data;
    __disable_irq();

    CSN_GPIO_Port->BSRR = (uint32_t)CSN_Pin << 16;

    for (int i = 15; i >= 0; i--) {
        if (word & (1 << i)) {
            CDTI_GPIO_Port->BSRR = CDTI_Pin;
        }else {
            CDTI_GPIO_Port->BSRR = (uint32_t)CDTI_Pin << 16;
        }

        CCLK_GPIO_Port->BSRR = CCLK_Pin;
        short_delay();
        CCLK_GPIO_Port->BSRR = (uint32_t)CCLK_Pin << 16;
        short_delay();
    }

    CSN_GPIO_Port->BSRR = CSN_Pin;
    for (volatile int i = 0; i < 5; i++);

    __enable_irq();
}

void AK4620a_init() {
    HAL_GPIO_WritePin(PDN_GPIO_Port, PDN_Pin, GPIO_PIN_RESET);
    HAL_Delay(10);

    HAL_GPIO_WritePin(PDN_GPIO_Port, PDN_Pin, GPIO_PIN_SET);
    HAL_Delay(10);

    // 02H: 24-bit I2S, normal speed, MCLK = 256fs
    AK4620a_WriteRegister(CLOCK_AND_FORMAT_CONTROL_REG, 0x60);

    // 00H: VREF + ADC + DAC power up
    AK4620a_WriteRegister(POWER_DOWN_CONTROL_REG, 0x07);

    // 03H: default: de-emphasis OFF, HPF enabled, no soft mute
    AK4620a_WriteRegister(DEEM_AND_VOLUME_CONTROL_REG, 0x19);

    // 04H/05H: ADC input gain 0 dB
    AK4620a_WriteRegister(LCH_IPGA_CONTROL_REG, 0x9C); //A4 +18dB, 80 0dB
    AK4620a_WriteRegister(RCH_IPGA_CONTROL_REG, 0x9C);

    // 06H/07H: DAC output attenuation 0 dB
    AK4620a_WriteRegister(LCH_ATT_CONTROL_REG, 0xFF);
    AK4620a_WriteRegister(RCH_ATT_CONTROL_REG, 0xFF);

    // 01H: release ADC and DAC reset, PCM mode, single-ended by AML/AMR=0
    AK4620a_WriteRegister(RESET_CONTROL_REG, 0x03);

    HAL_Delay(20);
}