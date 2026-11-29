/*
 * audio_engine.h
 *
 *  Created on: Nov 19, 2026
 *      Author: sjablons
 */

#ifndef INC_AUDIO_ENGINE_AUDIO_ENGINE_H_
#define INC_AUDIO_ENGINE_AUDIO_ENGINE_H_

#include "voice.h"
#include "lfo.h"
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

	LfoShape lfo_shape;
	LfoTarget lfo_target;
	float lfo_rate;		// Hz
	float lfo_depth;	// [0...1]
} SynthParams;

typedef struct {
	Voice voices[AUDIO_NUM_VOICES];
	Lfo lfo;

	SynthParams params;		// updated by the setters below

	/* Engine state, not shown on the UI */
	float master_volume;
	float pitch_bend;		// semitones from the wheel, vibrato is added on top
	float output_gain;		// master_volume * tremolo of the last block = start of the next gain ramp
	uint32_t note_on_count;	// increments on every NoteOn, used as voice age for stealing
} AudioEngine;

// Constructor
void AudioEngine_Init(AudioEngine *engine);

// Methods
void AudioEngine_ProcessMIDI(AudioEngine *engine, const MidiEvent *event);
void AudioEngine_NoteOn(AudioEngine *engine, uint8_t midi_note, uint8_t velocity);
void AudioEngine_NoteOff(AudioEngine *engine, uint8_t midi_note);
void AudioEngine_AllNotesOff(AudioEngine *engine);
void AudioEngine_ControlChange(AudioEngine *engine, uint8_t controller, uint8_t value);

// Setters
void AudioEngine_SetOscType(AudioEngine *engine, OscType type);

void AudioEngine_SetAttack(AudioEngine *engine, float seconds);
void AudioEngine_SetDecay(AudioEngine *engine, float seconds);
void AudioEngine_SetSustain(AudioEngine *engine, float level);
void AudioEngine_SetRelease(AudioEngine *engine, float seconds);

void AudioEngine_SetCutoff(AudioEngine *engine, float cutoff_hz);
void AudioEngine_SetResonance(AudioEngine *engine, float resonance);
void AudioEngine_SetFilterMode(AudioEngine *engine, FilterMode mode);

void AudioEngine_SetPitchBend(AudioEngine *engine, float semitones);

void AudioEngine_SetLfoShape(AudioEngine *engine, LfoShape shape);
void AudioEngine_SetLfoTarget(AudioEngine *engine, LfoTarget target);
void AudioEngine_SetLfoRate(AudioEngine *engine, float rate_hz);
void AudioEngine_SetLfoDepth(AudioEngine *engine, float depth);

// Audio processing
void AudioEngine_Process(AudioEngine *engine, float *dac_buffer); // fills AUDIO_BLOCK_SIZE samples

#endif /* INC_AUDIO_ENGINE_AUDIO_ENGINE_H_ */
