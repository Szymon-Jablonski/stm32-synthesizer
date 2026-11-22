/*
 * filter.c
 *
 *  Created on: Nov 22, 2026
 *      Author: sjablons
 */

#include "filter.h"
#include "config.h"
#include <math.h>

#define FILTER_MIN_CUTOFF_HZ	20.0f
#define FILTER_MAX_CUTOFF_HZ	(0.45f * AUDIO_SAMPLE_RATE_HZ)	// tan() blows up at Nyquist (0.5 * fs)
#define FILTER_MAX_RESONANCE	0.96f	// Q = 12.5; higher -> near self-oscillation (no saturation yet)

/*** PRIVATE FUNCTIONS ***/

/* g = tan(pi*fc/fs) is the bilinear pre-warp: the analog cutoff lands exactly at fc.
 * a1..a3 solve the zero-delay feedback loop for one sample in advance. */
static void update_coefficients(Filter *filter)
{
	const float g = tanf(3.14159265f * filter->cutoff * (1.0f / AUDIO_SAMPLE_RATE_HZ));
	const float k = filter->k;

	filter->a1 = 1.0f / (1.0f + g * (g + k));
	filter->a2 = g * filter->a1;
	filter->a3 = g * filter->a2;
}


/*** PUBLIC API ***/

void Filter_Init(Filter *filter)
{
	filter->cutoff = FILTER_MAX_CUTOFF_HZ;	// fully open: no audible change until the knob moves
	Filter_SetResonance(filter, 0.3f);		// ~Butterworth (Q = 0.71); computes k, a1..a3

	Filter_Reset(filter);
}

void Filter_SetCutoff(Filter *filter, float cutoff)
{
	if (cutoff < FILTER_MIN_CUTOFF_HZ)
		cutoff = FILTER_MIN_CUTOFF_HZ;
	else if (cutoff > FILTER_MAX_CUTOFF_HZ)
		cutoff = FILTER_MAX_CUTOFF_HZ;

	filter->cutoff = cutoff;
	update_coefficients(filter);
}

/* resonance 0...1 -> k = 1/Q = 2*(1 - resonance)
 * 0 -> Q = 0.5, 0.3 -> Q = 0.71, 0.5 -> Q = 1, 0.9 -> Q = 5, 0.96 -> Q = 12.5 */
void Filter_SetResonance(Filter *filter, float resonance)
{
	if (resonance < 0.0f)
		resonance = 0.0f;
	else if (resonance > FILTER_MAX_RESONANCE)
		resonance = FILTER_MAX_RESONANCE;

	filter->resonance = resonance;
	filter->k = 2.0f * (1.0f - resonance);
	update_coefficients(filter);
}

void Filter_Reset(Filter *filter)
{
	filter->ic1eq = 0.0f;
	filter->ic2eq = 0.0f;
}

void Filter_Process(Filter *filter, float *buffer)
{
	/* Local copies - same reason as in Envelope_Process (buffer may alias the struct) */
	float ic1eq = filter->ic1eq;
	float ic2eq = filter->ic2eq;
	const float a1 = filter->a1, a2 = filter->a2, a3 = filter->a3;

	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++)
	{
		const float v0 = buffer[i];
		const float v3 = v0 - ic2eq;
		const float v1 = a1 * ic1eq + a2 * v3;			// band (internal, carries the resonance)
		const float v2 = ic2eq + a2 * ic1eq + a3 * v3;	// low

		ic1eq = 2.0f * v1 - ic1eq;
		ic2eq = 2.0f * v2 - ic2eq;

		buffer[i] = v2;
	}

	filter->ic1eq = ic1eq;
	filter->ic2eq = ic2eq;
}
