//
// Created by Microsoft Surface on 16.06.2026.
//

#ifndef RTOSY_AUDIO_ENGINE_H
#define RTOSY_AUDIO_ENGINE_H

#define AUDIO_CLIP_IN_L     (1U << 0)
#define AUDIO_CLIP_IN_R     (1U << 1)
#define AUDIO_CLIP_OUT_L    (1U << 2)
#define AUDIO_CLIP_OUT_R    (1U << 3)

#include <stdint.h>

void AudioEngine_Init(void);
void AudioEngine_ProcessBlock(int32_t *rx, int32_t *tx, uint32_t length);

void AudioEngine_SetInputGainDb(float gain_db);
void AudioEngine_SetOutputGainDb(float gain_db);

uint32_t AudioEngine_GetAndClearClipFlags(void);

void AudioEngine_SetBypass(uint8_t enabled);
uint8_t AudioEngine_GetBypass(void);

#endif //RTOSY_AUDIO_ENGINE_H