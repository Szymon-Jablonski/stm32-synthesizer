/*
 * audio_engine.c
 *
 *  Created on: Nov 19, 2026
 *      Author: sjablons
 */

#include "audio_engine.h"
#include "dsp_utils.h"
#include <stddef.h> // NULL
#include <math.h>	// powf, exp2f

#if SYNTH_TEST_MODE
#include "synth_test.h"

/* Initial values = "no override"; see synth_test.h */
volatile SynthTest synth_test = {
	.naive = 0, .noise = 0, .note = 0,
	.cutoff_hz = 0.0f, .resonance = -1.0f, .filter_mode = 0xFFu,
	.sustain = -1.0f, .master_volume = 0.0f
};
#endif

#define DB_PER_OCTAVE	6.0206f		// 20*log10(2): gain change of one doubling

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

/* CC value 0...127 -> level 0...1, linear */
static float cc_to_level(uint8_t value)
{
	return (float)value * (1.0f / 127.0f);
}

/* CC value 0...127 -> time in seconds, quadratic curve (fine control of short times) */
static float cc_to_time(uint8_t value)
{
	const float x = cc_to_level(value);
	return ENV_CC_TIME_MIN_S + (ENV_CC_TIME_MAX_S - ENV_CC_TIME_MIN_S) * x * x;
}

/* CC value 0...127 -> min...max, exponential curve: equal knob steps = equal musical intervals.
 * Cutoff 20 Hz...20 kHz = ~10 octaves (one CC step = ~1 semitone), LFO rate 0.1...20 Hz = ~7.6 octaves */
static float cc_to_exp(uint8_t value, float min, float max)
{
	return min * powf(max / min, cc_to_level(value));
}

/* Pitch bend LSB, MSB -> semitones. 14-bit value (0...16383) = (MSB << 7) | LSB
 * Down side has 8192 steps, up side 8191: separate scales so that both ends of
 * the wheel reach exactly -/+ PITCH_BEND_RANGE_ST */
static float bend_to_semitones(uint8_t lsb, uint8_t msb)
{
	const int32_t bend = (int32_t)(((uint32_t)msb << 7) | lsb) - MIDI_PITCH_BEND_CENTER;	// -8192...+8191
	const float scale = (bend < 0) ? (PITCH_BEND_RANGE_ST / 8192.0f) : (PITCH_BEND_RANGE_ST / 8191.0f);
	return (float)bend * scale;
}

/* All voices (also free ones) get the ratio, so a note started while the wheel
 * is held starts already bent. One exp2f per call, shared by all voices. */
static void set_voices_pitch(AudioEngine *engine, float semitones)
{
	const float ratio = semitones_to_ratio(semitones);

	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
		Oscillator_SetPitchRatio(&engine->voices[i].osc, ratio);
}

static void set_voices_cutoff(AudioEngine *engine, float cutoff_hz)
{
	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
		Filter_SetCutoff(&engine->voices[i].filter, cutoff_hz);	// clamps to its valid range
}

/* One LFO value per block, routed to the selected target before the voices render.
 * Returns the tremolo gain: 1 when tremolo is not the target. */
static float apply_lfo(AudioEngine *engine)
{
	const float lfo = Lfo_Process(&engine->lfo);	// [-depth...+depth]

	switch (engine->params.lfo_target)
	{
		case LFO_TREMOLO:	// 0 dB at the LFO top, -LFO_TREMOLO_RANGE_DB * depth at the bottom
			return exp2f((lfo - engine->params.lfo_depth) * (0.5f * LFO_TREMOLO_RANGE_DB / DB_PER_OCTAVE));
		case LFO_VIBRATO:
			set_voices_pitch(engine, engine->pitch_bend + lfo * LFO_VIBRATO_RANGE_ST);
			break;
		case LFO_FILTER:
			set_voices_cutoff(engine, engine->params.cutoff * exp2f(lfo * LFO_FILTER_RANGE_OCT));
			break;
		default:
			break;
	}

	return 1.0f;
}

/* Gain ramped linearly across the block, from the last block's gain to gain_end:
 * the gain changes only once per block, a step would be heard as zipper noise
 * (or a click for a square LFO) */
static void apply_output_gain(AudioEngine *engine, float *buffer, float gain_end)
{
	const float gain_step = (gain_end - engine->output_gain) * (1.0f / AUDIO_BLOCK_SIZE);
	float gain = engine->output_gain;

	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++)
	{
		gain += gain_step;
		buffer[i] *= gain;
	}

	engine->output_gain = gain_end;
}

#if SYNTH_TEST_MODE
/* Once per block: apply the synth_test fields that changed since the last block.
 * naive and noise are read directly by the oscillators. */
static void apply_test_settings(AudioEngine *engine)
{
	static SynthTest applied = {
		.naive = 0, .noise = 0, .note = 0,
		.cutoff_hz = 20000.0f, .resonance = 0.2929f, .filter_mode = 0xFFu,
		.sustain = 1.0f, .master_volume = 0.0f
	};
	const SynthTest t = synth_test;	// one consistent copy (debugger may write meanwhile)

	if (t.note != applied.note)
	{
		if (applied.note != 0)
			AudioEngine_NoteOff(engine, (uint8_t)applied.note);
		if (t.note != 0 && t.note < 128u)
			AudioEngine_NoteOn(engine, (uint8_t)t.note, 127u);
	}
	if (t.cutoff_hz != applied.cutoff_hz && t.cutoff_hz > 0.0f)
		AudioEngine_SetCutoff(engine, t.cutoff_hz);
	if (t.resonance != applied.resonance && t.resonance >= 0.0f)
		AudioEngine_SetResonance(engine, t.resonance);
	if (t.filter_mode != applied.filter_mode && t.filter_mode < FILTER_NUM_MODES)
		AudioEngine_SetFilterMode(engine, (FilterMode)t.filter_mode);
	if (t.sustain != applied.sustain && t.sustain >= 0.0f)
		AudioEngine_SetSustain(engine, t.sustain);
	if (t.master_volume != applied.master_volume && t.master_volume > 0.0f)
		engine->master_volume = t.master_volume;	// ramped by apply_output_gain()

	applied = t;
}
#endif

/*** PUBLIC API ***/

void AudioEngine_Init(AudioEngine *engine)
{
	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
		Voice_Init(&engine->voices[i]);
	Lfo_Init(&engine->lfo);
	engine->master_volume = 0.03f;
	engine->output_gain = engine->master_volume;
	engine->note_on_count = 0;

	/* Default settings. The module Init()s only leave each object in a safe state;
	 * the defaults are set here, through the setters, so that engine->params matches the voices */
	AudioEngine_SetOscType(engine, OSC_SAW);
	AudioEngine_SetAttack(engine, 0.01f);
	AudioEngine_SetDecay(engine, 0.2f);
	AudioEngine_SetSustain(engine, 0.7f);
	AudioEngine_SetRelease(engine, 0.3f);
	AudioEngine_SetCutoff(engine, FILTER_CC_CUTOFF_MAX_HZ);	// open
	AudioEngine_SetResonance(engine, 0.0f);
	AudioEngine_SetFilterMode(engine, FILTER_LOWPASS);
	AudioEngine_SetPitchBend(engine, 0.0f);	// wheel centred

	AudioEngine_SetLfoShape(engine, LFO_SINE);
	AudioEngine_SetLfoTarget(engine, LFO_OFF);
	AudioEngine_SetLfoRate(engine, 5.0f);
	AudioEngine_SetLfoDepth(engine, 0.0f);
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
		case MIDI_PITCH_BEND:
			AudioEngine_SetPitchBend(engine, bend_to_semitones(event->data1, event->data2));
			break;
		case MIDI_ALL_NOTES_OFF:
			AudioEngine_AllNotesOff(engine);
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

void AudioEngine_AllNotesOff(AudioEngine *engine)
{
	for (uint32_t i = 0; i < AUDIO_NUM_VOICES; i++)
		Voice_NoteOff(&engine->voices[i]);
}

/* CC message: data1 = controller number (which knob), data2 = value 0...127.
 * Pads send press (127) and release (0): pad CCs act on the press only. */
void AudioEngine_ControlChange(AudioEngine *engine, uint8_t controller, uint8_t value)
{
	switch (controller)
	{
		/* Oscillator */
		case CC_OSC_SINE:
			if (value != 0)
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

		/* Envelope */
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

		/* Filter */
		case CC_FILTER_CUTOFF:
			AudioEngine_SetCutoff(engine, cc_to_exp(value, FILTER_CC_CUTOFF_MIN_HZ, FILTER_CC_CUTOFF_MAX_HZ));
			break;
		case CC_FILTER_RESONANCE:
			AudioEngine_SetResonance(engine, cc_to_level(value));
			break;
		case CC_FILTER_MODE_NEXT:
			if (value != 0)
				AudioEngine_SetFilterMode(engine,
						(FilterMode)((engine->params.filter_mode + 1) % FILTER_NUM_MODES));
			break;

		/* LFO */
		case CC_LFO_RATE:
			AudioEngine_SetLfoRate(engine, cc_to_exp(value, LFO_CC_RATE_MIN_HZ, LFO_CC_RATE_MAX_HZ));
			break;
		case CC_LFO_DEPTH:
			AudioEngine_SetLfoDepth(engine, cc_to_level(value));
			break;
		case CC_LFO_SHAPE_NEXT:
			if (value != 0)
				AudioEngine_SetLfoShape(engine,
						(LfoShape)((engine->params.lfo_shape + 1) % LFO_NUM_SHAPES));
			break;
		case CC_LFO_TARGET_NEXT:
			if (value != 0)
				AudioEngine_SetLfoTarget(engine,
						(LfoTarget)((engine->params.lfo_target + 1) % LFO_NUM_TARGETS));
			break;

		default:
			break;
	}
}

/*** SETTERS ***/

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

void AudioEngine_SetCutoff(AudioEngine *engine, float cutoff_hz)
{
	engine->params.cutoff = cutoff_hz;
	set_voices_cutoff(engine, cutoff_hz);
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

void AudioEngine_SetPitchBend(AudioEngine *engine, float semitones)
{
	engine->pitch_bend = semitones;
	set_voices_pitch(engine, semitones);
}

void AudioEngine_SetLfoShape(AudioEngine *engine, LfoShape shape)
{
	engine->params.lfo_shape = shape;
	Lfo_SetShape(&engine->lfo, shape);
}

/* The previous target gets its unmodulated value back. Tremolo needs nothing:
 * its gain is 1 whenever it is not the target. */
void AudioEngine_SetLfoTarget(AudioEngine *engine, LfoTarget target)
{
	engine->params.lfo_target = target;

	set_voices_cutoff(engine, engine->params.cutoff);
	set_voices_pitch(engine, engine->pitch_bend);
}

void AudioEngine_SetLfoRate(AudioEngine *engine, float rate_hz)
{
	engine->params.lfo_rate = rate_hz;
	Lfo_SetRate(&engine->lfo, rate_hz);
}

void AudioEngine_SetLfoDepth(AudioEngine *engine, float depth)
{
	engine->params.lfo_depth = depth;
	Lfo_SetDepth(&engine->lfo, depth);
}

/*** AUDIO PROCESSING ***/

void AudioEngine_Process(AudioEngine *engine, float *dac_buffer)
{
#if SYNTH_TEST_MODE
	apply_test_settings(engine);
#endif
	const float tremolo = apply_lfo(engine);

	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++)
		dac_buffer[i] = 0.0f;

	for (uint32_t v = 0; v < AUDIO_NUM_VOICES; v++)
		Voice_Process(&engine->voices[v], dac_buffer);

	apply_output_gain(engine, dac_buffer, engine->master_volume * tremolo);
}
