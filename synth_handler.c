#include "synth_handler.h"
 
static float midiNoteFrequencies[128];
static bool freqLookupTableInitialized = false;


void synth_setup(synth_t *s) {

    if (!freqLookupTableInitialized) {
        for (int i = 0; i < 128; i++) {
            midiNoteFrequencies[i] = powf(2.f, (i-69.f) * 0.08333333333f) * 440.f;
            s->note_which_voice[i] = 0;
        }
        freqLookupTableInitialized = true;
    }

    for (int i = 0; i < 128; i++) {
        s->note_which_voice[i] = 0;
    }

    for (int i = 0; i < NUM_VOICES; i++) {
        s->voices[i].time = 0.f;
        s->voices[i].frequency = 440.f;
        s->voices[i].envelope.attack_size = 0.005f;
        s->voices[i].envelope.state = OFF;
        s->voices[i].envelope.release_size = 0.3f;
        s->voices[i].gain = 0.125f;
        s->voice_off[i] = 0;
        s->voice_on[i] = 0;
        s->current_samples[i] = 0;
    }

    s->replacement_voice = 0;
    s->out_sample = 0;
}

void note_on(synth_t *s, uint8_t midiNote) {
    // 0. check if the note in question already is playing
    uint8_t vN = (s->note_which_voice[midiNote])-1;
    
    if (s->note_which_voice[midiNote] == 0) {
        // 1. find an unused voice
        while (vN < NUM_VOICES && s->playing_voices[vN])
            vN++;

        // if no unused voice, kick off the designated voice
        if (vN >= NUM_VOICES) {
            vN = s->replacement_voice;
            s->replacement_voice = (s->replacement_voice + 1) % NUM_VOICES;
        }
    }
    // mark the note to be played for the next iteration of synth_loop()
    s->desired_note[vN] = midiNote;
    s->voice_on[vN] = 1;

    // mark this current note in use (with 1-indexing so we can use 0 to indicate 'not used')
    s->note_which_voice[midiNote] = vN+1;
}

void note_off(synth_t *s, uint8_t midiNote) {
    uint8_t vN = s->note_which_voice[midiNote];
    if (vN != 0) {
        s->note_which_voice[midiNote] = 0;
        s->voice_off[vN-1] = 1;
    }
}

void synth_loop(synth_t *s, float dt) {
    s->out_sample = 0;
    for (int i = 0; i < NUM_VOICES; i++) {
        oscillator_t *voice = &(s->voices[i]);
        if (s->voice_on[i]) {
            voice->frequency = midiNoteFrequencies[s->desired_note[i]];
            osc_on(voice);
            s->voice_on[i] = 0;
            s->playing_voices[i] = 1;
        }
        if (s->voice_off[i]) {
            osc_off(voice);
            s->voice_off[i] = 0;
            s->playing_voices[i] = 0;
        }
        s->current_samples[i] = triangle_osc(voice, dt, 44100);
        s->out_sample += s->current_samples[i];
    }
}