//
// Created by Microsoft Surface on 16.06.2026.
//

#ifndef RTOSY_MENU_H
#define RTOSY_MENU_H

#include <stdint.h>
#include "eq.h"

void Menu_Init(void);
void Menu_Rotate(int32_t steps);
void Menu_Click(void);
void Menu_Tick(void);

uint32_t Menu_GetDirtyBandMask(void);
EqBandParams Menu_GetBandCopy(uint8_t band);

#endif //RTOSY_MENU_H