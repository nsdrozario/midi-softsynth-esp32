/*
    Author: Nathaniel D'Rozario

    THIS IS MEANT TO BE RUN ON AN ESP32!
    Uses 16-bit fixed point audio (from -65536 to 65535)
*/
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <float.h>

typedef enum { 
    ATTACK,
    SUSTAIN,
    RELEASE,
    OFF
} adsr_state;

// ASR envelope (for now)
typedef struct {
    float attack_size;
    float release_size;
    adsr_state state;
    float time;
} envelope_t;

typedef struct {
    envelope_t envelope;
    float frequency;
    float time;
    float gain;
} oscillator_t;

void osc_on(oscillator_t *osc);

void osc_off(oscillator_t *off);

float triangle_osc(oscillator_t *osc, float dt, float sample_rate);