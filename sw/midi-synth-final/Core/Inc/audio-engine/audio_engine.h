/*
 * audio_engine.h
 *
 *  Created on: Nov 19, 2026
 *      Author: sjablons
 */

#ifndef INC_AUDIO_ENGINE_AUDIO_ENGINE_H_
#define INC_AUDIO_ENGINE_AUDIO_ENGINE_H_

#include "voice.h"
#include "config.h"
#include "midi_event.h"

/* Current user settings, common for all voices (read by the UI) */
typedef struct {
	OscType osc_type;
	float attack;		// s
	float decay;		// s
	float sustain;		// level [0...1]
	float release;		// s
	float cutoff;		// Hz
	float resonance;	// [0...1]
	FilterMode filter_mode;
} SynthParams;

typedef struct {
	Voice voices[AUDIO_NUM_VOICES];
	SynthParams params;		// updated by the setters below

	float master_volume;

	uint32_t note_on_count; // increments on every NoteOn, used as voice age for stealing

} AudioEngine;

//Constructor
void AudioEngine_Init(AudioEngine *engine);

//Methods
void AudioEngine_ProcessMIDI(AudioEngine *engine, const MidiEvent *event);
void AudioEngine_NoteOn(AudioEngine *engine, uint8_t midi_note, uint8_t velocity);
void AudioEngine_NoteOff(AudioEngine *engine, uint8_t midi_note);
void AudioEngine_ControlChange(AudioEngine *engine, uint8_t controller, uint8_t value);
/*void AudioEngine_AllNotesOff(AudioEngine *engine);*/

//Setters
void AudioEngine_SetOscType(AudioEngine *engine, OscType type);

void AudioEngine_SetAttack(AudioEngine *engine, float seconds);
void AudioEngine_SetDecay(AudioEngine *engine, float seconds);
void AudioEngine_SetSustain(AudioEngine *engine, float level);
void AudioEngine_SetRelease(AudioEngine *engine, float seconds);

void AudioEngine_SetCutoff(AudioEngine *engine, float cutoff);
void AudioEngine_SetResonance(AudioEngine *engine, float resonance);
void AudioEngine_SetFilterMode(AudioEngine *engine, FilterMode mode);


void AudioEngine_Process(AudioEngine *engine, float *dac_buffer); // fills AUDIO_BLOCK_SIZE samples

#endif /* INC_AUDIO_ENGINE_AUDIO_ENGINE_H_ */
