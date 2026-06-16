//
// Created by Microsoft Surface on 16.06.2026.
//

#include "audio_engine.h"
#include <math.h>

#include "eq.h"
#include "FreeRTOS.h"
#include "task.h"

#define AUDIO_24_MAX_F     8388607.0f
#define AUDIO_24_MIN_F    (-8388608.0f)
#define AUDIO_CLIP_LEVEL   (0.95f * AUDIO_24_MAX_F)

static volatile float input_gain_lin = 1.0f;
static volatile float output_gain_lin = 1.0f;

static volatile uint32_t clip_flags = 0;

static volatile uint8_t audio_bypass_enabled = 0;

static int32_t Audio_SignExtend24(int32_t sample) {
    sample &= 0x00FFFFFF;
    if (sample & 0x00800000) {
        sample |= 0xFF000000;
    }
    return sample;
}

static int32_t Audio_Saturate24(float x, uint32_t clip_flag) {
    if (x > AUDIO_24_MAX_F) {
        clip_flags |= clip_flag;
        return 0x007FFFFF;
    }
    if (x < AUDIO_24_MIN_F) {
        clip_flags |= clip_flag;
        return (int32_t)0xFF800000;
    }
    return (int32_t)x;
}

static float DbToLinear(float db) {
    return powf(10.0f, db / 20.0f);
}

void AudioEngine_Init(void) {
    input_gain_lin = 1.0f;
    output_gain_lin = 1.0f;
    clip_flags = 0;
    audio_bypass_enabled = 0;
    EQ_Init();
}

void AudioEngine_SetInputGainDb(float gain_db) {
    input_gain_lin = DbToLinear(gain_db);
}

void AudioEngine_SetOutputGainDb(float gain_db) {
    output_gain_lin = DbToLinear(gain_db);
}

uint32_t AudioEngine_GetAndClearClipFlags(void) {
    uint32_t flags;
    taskENTER_CRITICAL();
    flags = clip_flags;
    clip_flags = 0;
    taskEXIT_CRITICAL();
    return flags;
}

void AudioEngine_ProcessBlock(int32_t *rx, int32_t *tx, uint32_t length) {
    if (audio_bypass_enabled) {
        uint32_t local_clip_flags = 0;
        for (uint32_t i = 0; i < length; i += 2) {
            int32_t raw_l = Audio_SignExtend24(rx[i]);
            int32_t raw_r = Audio_SignExtend24(rx[i + 1]);

            if ((float)raw_l > AUDIO_CLIP_LEVEL || (float)raw_l < -AUDIO_CLIP_LEVEL) {
                local_clip_flags |= AUDIO_CLIP_IN_L;
            }
            if ((float)raw_r > AUDIO_CLIP_LEVEL || (float)raw_r < -AUDIO_CLIP_LEVEL) {
                local_clip_flags |= AUDIO_CLIP_IN_R;
            }

            tx[i] = rx[i];
            tx[i + 1] = rx[i + 1];
        }

        if (local_clip_flags) {
            taskENTER_CRITICAL();
            clip_flags |= local_clip_flags;
            taskEXIT_CRITICAL();
        }

        return;
    }

    float in_gain = input_gain_lin;
    float out_gain = output_gain_lin;

    for (uint32_t i = 0; i < length; i += 2) {
        int32_t raw_l = Audio_SignExtend24(rx[i]);
        int32_t raw_r = Audio_SignExtend24(rx[i + 1]);

        float x_l = (float)raw_l * in_gain;
        float x_r = (float)raw_r * in_gain;

        if (x_l > AUDIO_CLIP_LEVEL || x_l < -AUDIO_CLIP_LEVEL){
            clip_flags |= AUDIO_CLIP_IN_L;
        }
        if (x_r > AUDIO_CLIP_LEVEL || x_r < -AUDIO_CLIP_LEVEL) {
            clip_flags |= AUDIO_CLIP_IN_R;
        }

        EQ_ProcessStereo(&x_l, &x_r);

        x_l *= out_gain;
        x_r *= out_gain;

        tx[i] = Audio_Saturate24(x_l, AUDIO_CLIP_OUT_L);
        tx[i + 1] = Audio_Saturate24(x_r, AUDIO_CLIP_OUT_R);
    }
}

void AudioEngine_SetBypass(uint8_t enabled) {
    audio_bypass_enabled = enabled ? 1 : 0;
}

uint8_t AudioEngine_GetBypass(void) {
    return audio_bypass_enabled;
}