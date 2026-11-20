/*
 * voice.c
 *
 *  Created on: Nov 12, 2026
 *      Author: sjablons
 */


#include "voice.h"
#include "config.h"
#include <math.h>

/*** PRIVATE FUNCTIONS ***/

static float midi_to_frequency(uint8_t midi_note)
{
	return TUNING_A4_FREQ_HZ * powf(2.0f, ((float)midi_note - 69.0f) * (1.0f / 12.0f));
	// TODO: table with already calculated frequencies, or do it at the init!!!
}

/*** PUBLIC API ***/

void Voice_Init(Voice *voice) {
	Oscillator_Init(&voice->osc);
	//Envelope_Init(&voice->env);
	//Filter_Init(&voice->filter);

	voice->midi_note = 0;
	voice->active = 0;
	voice->velocity = 0.0f;
	voice->age = 0;
}

void Voice_NoteOn(Voice *voice, uint8_t midi_note, uint8_t midi_velocity) {
	voice->midi_note = midi_note;
	voice->velocity = (float)midi_velocity * (1.0f / 127.0f);
	Oscillator_SetFrequency(&voice->osc, midi_to_frequency(midi_note));

	voice->active = 1;
}

void Voice_NoteOff(Voice *voice)
{
	voice->active = 0;
}

void Voice_Process(Voice *voice, float *voice_buffer) {
	if (voice->active != 1)
		return;

	// Generation of samples
	float osc_buffer[AUDIO_BLOCK_SIZE];
	Oscillator_Process(&voice->osc, osc_buffer);
	// Getter of velocity
	const float velocity = voice->velocity;
	// Mixing - apply velocity //TODO: Envelope, etc....
	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++)
	{
		voice_buffer[i] += osc_buffer[i] * velocity;
	}
}
