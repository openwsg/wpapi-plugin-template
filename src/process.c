#ifndef __linux__
#error "Pure SoundGrid Server: DSP sources must compile exclusively on Linux"
#endif
#include "native/wsg_process.h"
#include "native/wsg_rt_guard.h"
#include "layout.h"
#include <string.h>

/* Mono and stereo instances each advance a single gain ramp per frame. */
static int render_gain(const WsgAudioBuffer* in, int64_t ni, int64_t frames,
                       WsgAudioBuffer* out, int64_t no, const char* coef, char* state) {
    if (!coef || !state || ni != no || (ni != 1 && ni != 2) ||
        !wsg_descriptor_span(in, ni, frames) || !wsg_descriptor_span(out, no, frames) ||
        !wsg_check_audio(in, (unsigned)ni, out, (unsigned)no, (uint32_t)frames, (unsigned)ni))
        return 0;

    ProjectCoefficients k;
    ProjectHistory h;
    memcpy(&k, coef, sizeof k);
    memcpy(&h, state, sizeof h);
    const float gain = wsg_sanitize_float(k.amplitude);
    if (!PROJECT_VALID_RATE(k.sample_rate) || k.mode > 2u ||
        k.ramp_samples != k.sample_rate / PLUGIN_RAMP_DIVISOR ||
        gain < PLUGIN_MIN_AMPLITUDE || gain > PLUGIN_MAX_AMPLITUDE)
        return 0;

    /* A cached ramp can span a rate change. Bound it across all supported rates. */
    const float max_step = PLUGIN_MAX_AMPLITUDE / (PLUGIN_MIN_SAMPLE_RATE / PLUGIN_RAMP_DIVISOR);
    if (!(h.current > 0.0f && h.current <= PLUGIN_MAX_AMPLITUDE &&
          h.target >= PLUGIN_MIN_AMPLITUDE && h.target <= PLUGIN_MAX_AMPLITUDE &&
          fabsf(h.increment) <= max_step && h.left <= PLUGIN_MAX_SAMPLE_RATE / PLUGIN_RAMP_DIVISOR))
        h.validated = 0;

    /* Ramp length follows rate, so rate, mode and gain form an exact key. */
    uint32_t gain_bits;
    memcpy(&gain_bits, &k.amplitude, sizeof gain_bits);
    const uint64_t key = ((uint64_t)k.sample_rate << 34) | ((uint64_t)k.mode << 32) | gain_bits;
    if (key != h.validated) {
        if (!h.validated) {
            h.current = h.target = gain;
            h.increment = 0.0f;
            h.left = 0;
        } else if (h.target != gain) {
            h.target = gain;
            h.left = k.ramp_samples;
            h.increment = (h.target - h.current) / (float)h.left;
        }
        h.validated = key;
    }

    for (uint32_t i = 0; i < (uint32_t)frames; ++i) {
        if (h.left) {
            h.current += h.increment;
            if (!--h.left) h.current = h.target;
        }
        for (int64_t c = 0; c < ni; ++c) {
            /* Mask bad input and gain overflow before conversion, including PCM16. */
            const float x = wsg_sanitize_float(wsg_load_sample(in + c, i));
            const float y = k.mode == 2u ? 0.0f : (k.mode == 1u ? x : x * h.current);
            wsg_store_sample(out + c, i, wsg_sanitize_float(y));
        }
    }
    memcpy(state, &h, sizeof h);
    return 1;
}

void SFTP(const WsgAudioBuffer* in, int64_t ni, int64_t frames,
          WsgAudioBuffer* out, int64_t no, WsgLinuxEnvironment* env,
          const char* coef, char* state, WsgExternal* ext, const WsgLinuxTime* timing) {
    (void)env;
    (void)ext;
    (void)timing;
    const uint32_t saved = wsg_fp_guard_enter();
    if (!render_gain(in, ni, frames, out, no, coef, state))
        wsg_zero_outputs(out, no, frames);
    wsg_fp_guard_leave(saved);
}
