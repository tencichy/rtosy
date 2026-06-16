//
// Created by Microsoft Surface on 15.06.2026.
//

#ifndef RTOSY_HC595_H
#define RTOSY_HC595_H

#include <stdint.h>

void HC595_InitSafe(void);
void HC595_Write(uint8_t value);
void HC595_OutputEnable(uint8_t enable);

#endif //RTOSY_HC595_H