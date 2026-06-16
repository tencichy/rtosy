//
// Created by Damian Matwiszyn on 29.03.2026.
//

#ifndef RTOSY_AK4620A_H
#define RTOSY_AK4620A_H

#include <stdint.h>

#endif //RTOSY_AK4620A_H

#define POWER_DOWN_CONTROL_REG 0x00
#define RESET_CONTROL_REG 0x01
#define CLOCK_AND_FORMAT_CONTROL_REG 0x02
#define DEEM_AND_VOLUME_CONTROL_REG 0x03
#define LCH_IPGA_CONTROL_REG 0x04
#define RCH_IPGA_CONTROL_REG 0x05
#define LCH_ATT_CONTROL_REG 0x06
#define RCH_ATT_CONTROL_REG 0x07

void AK4620a_WriteRegister(uint8_t reg_addr, uint8_t data);
void AK4620a_init();