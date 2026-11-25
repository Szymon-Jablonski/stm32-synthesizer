/*
 * audio_engine.c
 *
 *  Created on: Nov 19, 2026
 *      Author: sjablons
 */

#include "audio_engine.h"
#include <stddef.h> // NULL
#include <math.h>	// powf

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

/* CC value 0...127 -> time in seconds, quadratic curve (fine control of short times) */
static float cc_to_time(uint8_t value)
{
	const float x = (float)value * (1.0f / 127.0f);
	return ENV_CC_TIME_MIN_S + (ENV_CC_TIME_MAX_S - ENV_CC_TIME_MIN_S) * x * x;
}

/* CC value 0...127 -> level 0...1, linear */
static float cc_to_level(uint8_t value)
{
	return (float)value * (1.0f / 127.0f);
}

/* CC value 0...127 -> cutoff in Hz, exponential curve: equal knob steps = equal musical
 * intervals (20 Hz...20 kHz = ~10 octaves, one CC step = ~1 semitone) */
static float cc_to_cutoff(uint8_t value)
{
	const float x = (float)value * (1.0f / 127.0f);
	return FILTER_CC_CUTOFF_MIN_HZ * powf(FILTER_CC_CUTOFF_MAX_HZ / FILTER_CC_CUTOFF_MIN_HZ, x);
}


/*** PUBLIC API ***/

void AudioEngine_Init(AudioEngine *engine)
{
	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
		Voice_Init(&engine->voices[i]);
	engine->master_volume = 0.2f;
	engine->note_on_count = 0;

	/* Default settings (same as Oscillator_Init / Envelope_Init / Filter_Init),
	 * set through the setters so that engine->params matches the voices */
	AudioEngine_SetOscType(engine, OSC_SAW);
	AudioEngine_SetAttack(engine, 0.01f);
	AudioEngine_SetDecay(engine, 0.2f);
	AudioEngine_SetSustain(engine, 0.7f);
	AudioEngine_SetRelease(engine, 0.3f);
	AudioEngine_SetCutoff(engine, FILTER_CC_CUTOFF_MAX_HZ);	// open
	AudioEngine_SetResonance(engine, 0.3f);
	AudioEngine_SetFilterMode(engine, FILTER_LOWPASS);
}

void AudioEngine_ProcessMIDI(AudioEngine *engine, const MidiEvent *event)
{
	switch (event->type)
	{
		case MIDI_NOTE_ON:
			AudioEngine_NoteOn(engine, event->data1, event->data2);
			break;
		case MIDI_NOTE_OFF:
			AudioEngine_NoteOff(engine, event->data1);
			break;
		case MIDI_CC:
			AudioEngine_ControlChange(engine, event->data1, event->data2);
			break;
		default:
			break;
	}
}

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

/*void AudioEngine_AllNotesOff(AudioEngine *engine)
{
	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
		Voice_NoteOff(&engine->voices[i]);
}*/

/* CC message: data1 = controller number (which knob), data2 = value 0...127 */
void AudioEngine_ControlChange(AudioEngine *engine, uint8_t controller, uint8_t value)
{
	switch (controller)
	{
		case CC_OSC_SINE:
			if (value != 0) // Pad sends two CC messages - on (127) and off (0). Does not make sense to run this routine twice.
				AudioEngine_SetOscType(engine, OSC_SINE);
			break;
		case CC_OSC_SAW:
			if (value != 0)
				AudioEngine_SetOscType(engine, OSC_SAW);
			break;
		case CC_OSC_SQUARE:
			if (value != 0)
				AudioEngine_SetOscType(engine, OSC_SQUARE);
			break;
		case CC_OSC_TRIANGLE:
			if (value != 0)
				AudioEngine_SetOscType(engine, OSC_TRIANGLE);
			break;
		case CC_ENV_ATTACK:
			AudioEngine_SetAttack(engine, cc_to_time(value));
			break;
		case CC_ENV_DECAY:
			AudioEngine_SetDecay(engine, cc_to_time(value));
			break;
		case CC_ENV_SUSTAIN:
			AudioEngine_SetSustain(engine, cc_to_level(value));
			break;
		case CC_ENV_RELEASE:
			AudioEngine_SetRelease(engine, cc_to_time(value));
			break;
		case CC_FILTER_CUTOFF:
			AudioEngine_SetCutoff(engine, cc_to_cutoff(value));
			break;
		case CC_FILTER_RESONANCE:
			AudioEngine_SetResonance(engine, cc_to_level(value));
			break;
		case CC_FILTER_MODE_NEXT:
			if (value != 0)	// pad press only, ignore the release (0)
				AudioEngine_SetFilterMode(engine, (FilterMode)((engine->params.filter_mode + 1) % FILTER_NUM_MODES));
			break;
		default:
			break;
	}
}

/* SETTERS FOR CC messages*/
void AudioEngine_SetOscType(AudioEngine *engine, OscType type)
{
	engine->params.osc_type = type;

	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
		Oscillator_SetType(&engine->voices[i].osc, type);
}

void AudioEngine_SetAttack(AudioEngine *engine, float seconds)
{
	engine->params.attack = seconds;

	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
		Envelope_SetAttack(&engine->voices[i].env, seconds);
}

void AudioEngine_SetDecay(AudioEngine *engine, float seconds)
{
	engine->params.decay = seconds;

	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
		Envelope_SetDecay(&engine->voices[i].env, seconds);
}

void AudioEngine_SetSustain(AudioEngine *engine, float level)
{
	engine->params.sustain = level;

	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
		Envelope_SetSustain(&engine->voices[i].env, level);
}

void AudioEngine_SetRelease(AudioEngine *engine, float seconds)
{
	engine->params.release = seconds;

	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
		Envelope_SetRelease(&engine->voices[i].env, seconds);
}

void AudioEngine_SetCutoff(AudioEngine *engine, float cutoff)
{
	engine->params.cutoff = cutoff;

	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
		Filter_SetCutoff(&engine->voices[i].filter, cutoff);
}

void AudioEngine_SetResonance(AudioEngine *engine, float resonance)
{
	engine->params.resonance = resonance;

	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
		Filter_SetResonance(&engine->voices[i].filter, resonance);
}

void AudioEngine_SetFilterMode(AudioEngine *engine, FilterMode mode)
{
	engine->params.filter_mode = mode;

	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
		Filter_SetMode(&engine->voices[i].filter, mode);
}


/* Main processing loop*/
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
