//
// Created by Microsoft Surface on 16.06.2026.
//

#include "eq.h"
#include "FreeRTOS.h"
#include "task.h"
#include <math.h>
#include <string.h>

#define EQ_PI 3.14159265358979323846f

typedef struct {
    float b0;
    float b1;
    float b2;
    float a1;
    float a2;
} BiquadCoeff;

typedef struct {
    float z1;
    float z2;
} BiquadState;

typedef struct {
    EqBandParams params;
    BiquadCoeff coeff;
    BiquadState left;
    BiquadState right;
} EqBand;

static EqBand bands[EQ_BANDS];

static float clampf_local(float x, float min_val, float max_val) {
    if (x < min_val) {
        return min_val;
    }
    if (x > max_val) {
        return max_val;
    }
    return x;
}

static float biquad_process(float x, const BiquadCoeff *c, BiquadState *s) {
    float y = c->b0 * x + s->z1;
    s->z1 = c->b1 * x - c->a1 * y + s->z2;
    s->z2 = c->b2 * x - c->a2 * y;
    return y;
}

static BiquadCoeff make_bypass_coeff(void) {
    BiquadCoeff c;
    c.b0 = 1.0f;
    c.b1 = 0.0f;
    c.b2 = 0.0f;
    c.a1 = 0.0f;
    c.a2 = 0.0f;
    return c;
}

static BiquadCoeff calculate_coeff(EqBandParams p) {
    BiquadCoeff c;

    if (!p.enabled) {
        return make_bypass_coeff();
    }

    p.freq_hz = clampf_local(p.freq_hz, 20.0f, 20000.0f);
    p.q = clampf_local(p.q, 0.20f, 10.0f);
    p.gain_db = clampf_local(p.gain_db, -24.0f, 24.0f);

    float w0 = 2.0f * EQ_PI * p.freq_hz / EQ_SAMPLE_RATE;
    float cos_w0 = cosf(w0);
    float sin_w0 = sinf(w0);
    float alpha = sin_w0 / (2.0f * p.q);

    float b0, b1, b2, a0, a1, a2;

    if (p.type == EQ_TYPE_PEAK) {
        float A = powf(10.0f, p.gain_db / 40.0f);

        b0 = 1.0f + alpha * A;
        b1 = -2.0f * cos_w0;
        b2 = 1.0f - alpha * A;

        a0 = 1.0f + alpha / A;
        a1 = -2.0f * cos_w0;
        a2 = 1.0f - alpha / A;
    } else if (p.type == EQ_TYPE_LOW_CUT) {
        b0 =  (1.0f + cos_w0) * 0.5f;
        b1 = -(1.0f + cos_w0);
        b2 =  (1.0f + cos_w0) * 0.5f;

        a0 = 1.0f + alpha;
        a1 = -2.0f * cos_w0;
        a2 = 1.0f - alpha;
    } else {
        b0 =  (1.0f - cos_w0) * 0.5f;
        b1 =   1.0f - cos_w0;
        b2 =  (1.0f - cos_w0) * 0.5f;

        a0 = 1.0f + alpha;
        a1 = -2.0f * cos_w0;
        a2 = 1.0f - alpha;
    }

    c.b0 = b0 / a0;
    c.b1 = b1 / a0;
    c.b2 = b2 / a0;
    c.a1 = a1 / a0;
    c.a2 = a2 / a0;

    return c;
}

void EQ_Init(void) {
    EqBandParams defaults[EQ_BANDS] = {
        { EQ_TYPE_LOW_CUT,   80.0f,    0.707f,  0.0f, 1 },
        { EQ_TYPE_PEAK,     250.0f,   1.000f,  0.0f, 1 },
        { EQ_TYPE_PEAK,     1000.0f,  1.000f,  0.0f, 1 },
        { EQ_TYPE_PEAK,     4000.0f,  1.000f,  0.0f, 1 },
        { EQ_TYPE_HIGH_CUT, 16000.0f, 0.707f,  0.0f, 1 }
    };

    memset(bands, 0, sizeof(bands));

    for (uint8_t i = 0; i < EQ_BANDS; i++) {
        bands[i].params = defaults[i];
        bands[i].coeff = calculate_coeff(defaults[i]);
    }
}

void EQ_ResetState(void) {
    taskENTER_CRITICAL();

    for (uint8_t i = 0; i < EQ_BANDS; i++) {
        bands[i].left.z1 = 0.0f;
        bands[i].left.z2 = 0.0f;
        bands[i].right.z1 = 0.0f;
        bands[i].right.z2 = 0.0f;
    }

    taskEXIT_CRITICAL();
}

void EQ_SetBand(uint8_t band, EqBandParams params) {
    if (band >= EQ_BANDS) {
        return;
    }

    if (band == 0) {
        if (params.type != EQ_TYPE_LOW_CUT && params.type != EQ_TYPE_PEAK) {
            params.type = EQ_TYPE_LOW_CUT;
        }
    } else if (band == 4) {
        if (params.type != EQ_TYPE_HIGH_CUT && params.type != EQ_TYPE_PEAK) {
            params.type = EQ_TYPE_HIGH_CUT;
        }
    } else {
        params.type = EQ_TYPE_PEAK;
    }

    params.freq_hz = clampf_local(params.freq_hz, 20.0f, 20000.0f);
    params.q = clampf_local(params.q, 0.20f, 10.0f);
    params.gain_db = clampf_local(params.gain_db, -24.0f, 24.0f);

    BiquadCoeff new_coeff = calculate_coeff(params);

    taskENTER_CRITICAL();

    bands[band].params = params;
    bands[band].coeff = new_coeff;

    taskEXIT_CRITICAL();
}

EqBandParams EQ_GetBand(uint8_t band) {
    EqBandParams p = { EQ_TYPE_PEAK, 1000.0f, 1.0f, 0.0f, 0 };

    if (band >= EQ_BANDS) {
        return p;
    }

    taskENTER_CRITICAL();
    p = bands[band].params;
    taskEXIT_CRITICAL();

    return p;
}

void EQ_ProcessStereo(float *left, float *right) {
    float l = *left;
    float r = *right;

    for (uint8_t i = 0; i < EQ_BANDS; i++) {
        const BiquadCoeff *c = &bands[i].coeff;
        l = biquad_process(l, c, &bands[i].left);
        r = biquad_process(r, c, &bands[i].right);
    }

    *left = l;
    *right = r;
}