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
//#include "midi_parser.h"

typedef struct {
	Voice voices[AUDIO_NUM_VOICES];

	float master_volume;

	uint32_t note_on_count; // increments on every NoteOn, used as voice age for stealing

} AudioEngine;

//Constructor
void AudioEngine_Init(AudioEngine *engine);

//Methods
//void AudioEngine_ProcessMIDI(AudioEngine *engine, midi_event_t *midi_event); // TODO: MIDI step
void AudioEngine_NoteOn(AudioEngine *engine, uint8_t midi_note, uint8_t velocity);
void AudioEngine_NoteOff(AudioEngine *engine, uint8_t midi_note);
void AudioEngine_AllNotesOff(AudioEngine *engine);

void AudioEngine_Process(AudioEngine *engine, float *dac_buffer); // fills AUDIO_BLOCK_SIZE samples

#endif /* INC_AUDIO_ENGINE_AUDIO_ENGINE_H_ */
