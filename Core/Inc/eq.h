//
// Created by Microsoft Surface on 16.06.2026.
//

#ifndef RTOSY_EQ_H
#define RTOSY_EQ_H

#include <stdint.h>

#define EQ_BANDS       5
#define EQ_SAMPLE_RATE 48000.0f

typedef enum
{
    EQ_TYPE_PEAK = 0,
    EQ_TYPE_LOW_CUT,
    EQ_TYPE_HIGH_CUT
} EqFilterType;

typedef struct
{
    EqFilterType type;
    float freq_hz;
    float q;
    float gain_db;
    uint8_t enabled;
} EqBandParams;

void EQ_Init(void);
void EQ_ResetState(void);

void EQ_SetBand(uint8_t band, EqBandParams params);
EqBandParams EQ_GetBand(uint8_t band);

void EQ_ProcessStereo(float *left, float *right);

#endif //RTOSY_EQ_H