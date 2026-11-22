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
	Envelope_Init(&voice->env);
	Filter_Init(&voice->filter);

	voice->midi_note = 0;
	voice->active = 0;
	voice->velocity = 0.0f;
	voice->age = 0;
}

void Voice_NoteOn(Voice *voice, uint8_t midi_note, uint8_t midi_velocity) {
	voice->midi_note = midi_note;
	voice->velocity = (float)midi_velocity * (1.0f / 127.0f);
	Oscillator_SetFrequency(&voice->osc, midi_to_frequency(midi_note));
	Envelope_NoteOn(&voice->env); // attack starts from current level -> no click on retrigger/steal
	// Filter state is kept (not reset) -> no click on retrigger/steal
	// TODO: key tracking - Filter_SetCutoff() relative to the note frequency

	voice->active = 1;
}

/* Key released: enter release phase. The voice stays active until the
 * envelope reaches 0 (handled in Voice_Process). */
void Voice_NoteOff(Voice *voice)
{
	Envelope_NoteOff(&voice->env);
}

void Voice_Process(Voice *voice, float *voice_buffer) {
	if (voice->active != 1)
		return;

	// Generation of samples
	float osc_buffer[AUDIO_BLOCK_SIZE];
	Oscillator_Process(&voice->osc, osc_buffer);
	// Filter (in place) - before the envelope, as in an analog VCO -> VCF -> VCA chain
	// TODO: filter envelope - modulate cutoff here, once per block
	Filter_Process(&voice->filter, osc_buffer);
	// Amplitude envelope (in place)
	Envelope_Process(&voice->env, osc_buffer);
	// Getter of velocity
	const float velocity = voice->velocity;
	// Mixing - apply velocity
	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++)
	{
		voice_buffer[i] += osc_buffer[i] * velocity;
	}

	// Release finished -> free the voice for the allocator
	if (!Envelope_IsActive(&voice->env))
		voice->active = 0;
}
