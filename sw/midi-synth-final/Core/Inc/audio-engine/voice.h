/*
 * voice.h
 *
 *  Created on: Nov 12, 2026
 *      Author: sjablons
 */

#ifndef INC_AUDIO_ENGINE_VOICE_H_
#define INC_AUDIO_ENGINE_VOICE_H_

#include <stdbool.h>
#include "oscillator.h"
#include "envelope.h"
#include "filter.h"

typedef struct {
	Oscillator osc;
	Envelope env;
	Filter filter;

	uint8_t midi_note;
	bool active;

	float velocity;

	uint32_t age;			// engine->note_on_count at NoteOn; lowest = oldest
} Voice;

// Constructor
void Voice_Init(Voice *voice);

// Methods
void Voice_NoteOn(Voice *voice, uint8_t midi_note, uint8_t velocity);
void Voice_NoteOff(Voice *voice);

void Voice_Process(Voice *voice, float *voice_buffer); // adds AUDIO_BLOCK_SIZE samples into voice_buffer

#endif /* INC_AUDIO_ENGINE_VOICE_H_ */
