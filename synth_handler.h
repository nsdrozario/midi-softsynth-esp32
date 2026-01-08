#pragma once 
#include "softsynth.h"
#define NUM_VOICES 8

typedef enum {
    AS_AVAILABLE,
    REPLACE_OLDEST,
} replacement_policy;

typedef struct {
    oscillator_t voices[NUM_VOICES];

    // edit these before calling synth_loop
    bool voice_on[NUM_VOICES];
    bool voice_off[NUM_VOICES];
    uint8_t desired_note[NUM_VOICES];
    uint8_t note_which_voice[128];

    bool playing_voices[NUM_VOICES];

    float current_samples[NUM_VOICES];
    float out_sample;

    uint8_t replacement_voice;

} synth_t;

void note_on(synth_t *s, uint8_t midiNote);
                                                                 
void note_off(synth_t *s, uint8_t midiNote);

void synth_setup(synth_t *s);
void synth_loop(synth_t *s, float dt);