#include "softsynth.h"
#include <math.h>

void osc_on(oscillator_t *osc) {
    osc->envelope.state = ATTACK;
    osc->envelope.time = 0.f;
}

void osc_off(oscillator_t *osc) {
    osc->envelope.state = RELEASE;
    osc->envelope.time = 0.f;
}

float fixed_saw_wave(float t) {
    t = t - (floorf(t));
    return (2 * t) - 1;
    
}

float fixed_triangle_wave(float t) {
    t = t - (floorf(t));
    if (t < 0.25f) {
        return 4.f * t;
    } else if (t < 0.75f) {
        return 1.f - (4.f * (t-0.25f));
    } else {
        return -1.f  + (4.f * (t-0.75f));
    }
}

float triangle_osc(oscillator_t *osc, float dt, float sample_rate) {

    const float invFs = 1.0f/sample_rate;

    if (osc->envelope.state == OFF)
        return 0.f;
    if (osc->envelope.state == RELEASE && osc->envelope.time >= osc->envelope.release_size) {
        osc->envelope.state = OFF;
        osc->time = 0.f;
        return 0.f;
    }

    float result;
    if (osc->frequency >= 770.f)
        result = fixed_triangle_wave(osc->time * osc->frequency) * osc->gain;
    else
        result = fixed_saw_wave(osc->time * osc->frequency) * osc->gain;
    
    if (osc->envelope.state == ATTACK) {
        result *= (osc->envelope.time / osc->envelope.attack_size);
    } else if (osc->envelope.state == RELEASE) {
        result *= ((osc->envelope.release_size - osc->envelope.time) / osc->envelope.release_size);
    }   

    osc->time += dt;
    osc->envelope.time += dt;

    if (osc->envelope.state == ATTACK && osc->envelope.time >= osc->envelope.attack_size) {
        osc->envelope.state = SUSTAIN;
        osc->envelope.time = 0;
    }

    return result;
}