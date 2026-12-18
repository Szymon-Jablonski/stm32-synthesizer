/*
 * oscillator.c
 *
 *  Created on: Nov 12, 2026
 *      Author: sjablons
 */

#include "oscillator.h"
#include "config.h"
#include "dsp_utils.h"

/* Gain of the PolyBLEP / PolyBLAMP corrections: 1 = band-limited, 0 = trivial waveform.
 * Constant 1 in the normal build, so the compiler removes the multiplications. */
#if SYNTH_TEST_MODE
#include "synth_test.h"
#define BAND_LIMIT	(synth_test.naive ? 0.0f : 1.0f)
#else
#define BAND_LIMIT	1.0f
#endif

/*** PRIVATE FUNCTIONS ***/

static void update_phase_increment(Oscillator *osc)
{
	osc->phase_increment = osc->frequency * osc->pitch_ratio * (1.0f / AUDIO_SAMPLE_RATE_HZ);
}

/* Block rendering functions */
static void generate_sine(Oscillator *osc, float *output_buffer)
{
	float phase = osc->phase;
	const float phase_increment = osc->phase_increment;
	const float amplitude = osc->amplitude;

	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++)
	{
		output_buffer[i] = amplitude * sine_polynomial(phase);
		phase = wrap_phase(phase + phase_increment);
	}

	osc->phase = phase;
}

static void generate_saw(Oscillator *osc, float *output_buffer)
{
	float phase = osc->phase;
	const float phase_increment = osc->phase_increment;
	const float inv_phase_increment = 1.0f / phase_increment;
	const float amplitude = osc->amplitude;
	const float band_limit = BAND_LIMIT;

	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++)
	{
		float sample = 2.0f * phase - 1.0f; // y=2x-1, x = [0, 1) - naive saw generation
		sample -= band_limit * poly_blep(phase, phase_increment, inv_phase_increment);
		output_buffer[i] = amplitude * sample;
		phase = wrap_phase(phase + phase_increment);
	}

	osc->phase = phase;
}

static void generate_square(Oscillator *osc, float *output_buffer)
{
	float phase = osc->phase;
	const float phase_increment = osc->phase_increment;
	const float inv_phase_increment = 1.0f / phase_increment;
	const float amplitude = osc->amplitude;
	const float pulse_width = osc->pulse_width;
	const float band_limit = BAND_LIMIT;

	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++)
	{
		const float phase_from_fall = wrap_phase(phase + 1.0f - pulse_width);
		float sample = (phase < pulse_width) ? 1.0f : -1.0f;
		sample += band_limit * poly_blep(phase, 			 phase_increment, inv_phase_increment);
		sample -= band_limit * poly_blep(phase_from_fall, phase_increment, inv_phase_increment);
		output_buffer[i] = amplitude * sample;
		phase = wrap_phase(phase + phase_increment);
	}

	osc->phase = phase;
}

static void generate_triangle(Oscillator *osc, float *output_buffer)
{
	float phase = osc->phase;
	const float phase_increment = osc->phase_increment;
	const float inv_phase_increment = 1.0f / phase_increment;
	const float amplitude = osc->amplitude;

	/* Slope is +/-4 per cycle = +/-4*phase_inc per sample, so each corner changes
	 * the slope by 8*phase_inc. poly_blamp() is normalized to a change of 2. */
	const float corner_scale = BAND_LIMIT * 4.0f * phase_increment;

	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++)
	{
		/* phase measured from the top corner at phase == 0.5 */
		const float phase_from_top = wrap_phase(phase + 0.5f);
		float sample = (phase < 0.5f) ? (4.0f * phase - 1.0f) : (3.0f - 4.0f * phase);
		sample += corner_scale * poly_blamp(phase,          phase_increment, inv_phase_increment); /* bottom corner */
		sample -= corner_scale * poly_blamp(phase_from_top, phase_increment, inv_phase_increment); /* top corner    */
		output_buffer[i] = amplitude * sample;
		phase = wrap_phase(phase + phase_increment);
	}

	osc->phase = phase;
}

#if SYNTH_TEST_MODE
/* White noise for the filter measurement: xorshift32, uniform in [-1, 1).
 * One generator shared by all voices - enough for a test signal. */
static void generate_noise(Oscillator *osc, float *output_buffer)
{
	static uint32_t state = 2463534242u;	// any non-zero seed
	const float amplitude = osc->amplitude;

	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++)
	{
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		output_buffer[i] = amplitude * ((float)(int32_t)state * (1.0f / 2147483648.0f));
	}
}
#endif

/*** PUBLIC API ***/

void Oscillator_Init(Oscillator *osc)
{
	/* Waveform parameters */
	osc->type = OSC_SAW;
	osc->amplitude = 1.0f;
	osc->pulse_width = 0.5f;
	osc->pitch_ratio = 1.0f;

	/* Internal parameters */
	osc->phase = 0.0f;
	Oscillator_SetFrequency(osc, TUNING_A4_FREQ_HZ); // sets frequency and phase_increment
}

void Oscillator_SetType(Oscillator *osc, OscType type)
{
	osc->type = type;
}

void Oscillator_SetAmplitude(Oscillator *osc, float amplitude)
{
	osc->amplitude = amplitude;
}

void Oscillator_SetFrequency(Oscillator *osc, float frequency)
{
	osc->frequency = frequency;
	update_phase_increment(osc);
}

void Oscillator_SetPitchRatio(Oscillator *osc, float pitch_ratio)
{
	osc->pitch_ratio = pitch_ratio;
	update_phase_increment(osc);
}

void Oscillator_Reset(Oscillator *osc)
{
	osc->phase = 0.0f;
}

void Oscillator_Process(Oscillator *osc, float *osc_buffer)
{
#if SYNTH_TEST_MODE
	if (synth_test.noise)
	{
		generate_noise(osc, osc_buffer);
		return;
	}
#endif

	switch (osc->type)
	{
		case OSC_SINE:
			generate_sine(osc, osc_buffer);
			break;
		case OSC_SAW:
			generate_saw(osc, osc_buffer);
			break;
		case OSC_SQUARE:
			generate_square(osc, osc_buffer);
			break;
		case OSC_TRIANGLE:
			generate_triangle(osc, osc_buffer);
			break;
		default:
			break;
	}
}
