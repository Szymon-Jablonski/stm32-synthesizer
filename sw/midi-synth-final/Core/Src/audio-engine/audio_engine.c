/*
 * audio_engine.c
 *
 *  Created on: Nov 19, 2026
 *      Author: sjablons
 */

#include "audio_engine.h"
#include <stddef.h> // NULL

/*** PRIVATE FUNCTIONS ***/

/* Pick a voice for a new note:
 * 1) the voice already playing this note (retrigger),
 * 2) else the first free voice,
 * 3) else steal the oldest voice (lowest age). */
static Voice *allocate_voice(AudioEngine *engine, uint8_t midi_note)
{
	Voice *free_voice = NULL;
	Voice *oldest_voice = &engine->voices[0];

	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
	{
		Voice *voice = &engine->voices[i];

		if (voice->active && voice->midi_note == midi_note)
			return voice;
		if (!voice->active && free_voice == NULL)
			free_voice = voice;
		if (voice->age < oldest_voice->age)
			oldest_voice = voice;
	}

	return (free_voice != NULL) ? free_voice : oldest_voice;
}

/*** PUBLIC API ***/

void AudioEngine_Init(AudioEngine *engine)
{
	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
		Voice_Init(&engine->voices[i]);
	engine->master_volume = 0.2f;
	engine->note_on_count = 0;
}

/* TODO: MIDI step
void AudioEngine_ProcessMIDI(AudioEngine *engine, midi_event_t *midi_event)
{
	switch (midi_event->type)
	{
		case MIDI_EVENT_NOTE_ON:
			AudioEngine_NoteOn(engine, midi_event->data1, midi_event->data2);
			break;
		case MIDI_EVENT_NOTE_OFF:
			AudioEngine_NoteOff(engine, midi_event->data1);
			break;
		default:
			break;
	}
}
*/

void AudioEngine_NoteOn(AudioEngine *engine, uint8_t midi_note, uint8_t velocity)
{
	Voice *voice = allocate_voice(engine, midi_note);

	voice->age = engine->note_on_count++;
	Voice_NoteOn(voice, midi_note, velocity);
}

void AudioEngine_NoteOff(AudioEngine *engine, uint8_t midi_note)
{
	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
	{
		Voice *voice = &engine->voices[i];
		if (voice->active && voice->midi_note == midi_note)
			Voice_NoteOff(voice);
	}
}

void AudioEngine_Process(AudioEngine *engine, float *dac_buffer)
{
	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++)
		dac_buffer[i] = 0.0f;

	for (uint32_t v = 0; v < AUDIO_NUM_VOICES; v++)
		Voice_Process(&engine->voices[v], dac_buffer);

	const float master_volume = engine->master_volume;

	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++)
		dac_buffer[i] *= master_volume;
}

void AudioEngine_AllNotesOff(AudioEngine *engine)
{
	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
		Voice_NoteOff(&engine->voices[i]);
}
