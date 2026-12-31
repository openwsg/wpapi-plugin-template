#ifndef STARTER_GAIN_LAYOUT_H
#define STARTER_GAIN_LAYOUT_H

#include <math.h>
#include <stdint.h>
#include "plugin_spec.h"
#include "parameter_ids.h"

#define PROJECT_LATENCY PLUGIN_LATENCY

/* The Linux environment pointer is opaque. Carry the control rate in Coefs. */
typedef struct {
    float amplitude;
    uint32_t ramp_samples;
    uint32_t mode;
    uint32_t sample_rate;
} ProjectCoefficients;

/* The SDK replay probe needs a rejected rate in an otherwise valid packet. */
#define PROJECT_SET_TEST_RATE(ptr, hz) ((ptr)->sample_rate = (hz))

typedef struct {
    float current;
    float target;
    float increment;
    uint32_t left;
    uint64_t validated; /* Zero on first use; exact key of the last valid Coefs. */
} ProjectHistory;

#define PROJECT_VALID_RATE(rate) \
    ((rate) == 44100u || (rate) == 48000u || (rate) == 88200u || (rate) == 96000u)

#define PROJECT_ACCEPTS(entry, main, side, out, rate) \
    ((main) == (out) && ((main) == 1 || (main) == 2) && (side) == 0 && \
     PROJECT_VALID_RATE(rate))

static inline int project_encode(
    ProjectCoefficients* p,
    uint32_t rate,
    const double* values,
    uint32_t count,
    int muted,
    int bypassed
) {
    if (!p) return 0;
    /* Even a caller that reuses a rejected record gets silence, not stale gain. */
    p->sample_rate = 0;
    p->amplitude = 0.0f;
    if (!values || count != PROJECT_PARAMETER_COUNT || !PROJECT_VALID_RATE(rate)) return 0;
    const double db = values[PARAM_GAIN_DB];
    if (!isfinite(db) || db < PLUGIN_GAIN_MIN_DB || db > PLUGIN_GAIN_MAX_DB) return 0;
    p->amplitude = powf(10.0f, (float)db / 20.0f);
    p->ramp_samples = rate / PLUGIN_RAMP_DIVISOR;
    p->mode = muted ? 2u : (bypassed ? 1u : 0u);
    p->sample_rate = rate;
    return 1;
}

#endif
