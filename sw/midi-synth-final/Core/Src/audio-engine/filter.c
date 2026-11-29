/*
 * filter.c
 *
 *  Created on: Nov 22, 2026
 *      Author: sjablons
 *
 *  State variable filter (SVF), linear trapezoidal / zero-delay-feedback form
 *  (A. Simper, Cytomic), solved high-pass first after J. O. Smith.
 */

#include "filter.h"
#include "config.h"
#include "dsp_utils.h"
#include <math.h>	// tanf

#define FILTER_MIN_CUTOFF_HZ	20.0f							// DSP limit; the knob range is in config.h
#define FILTER_MAX_CUTOFF_HZ	(0.45f * AUDIO_SAMPLE_RATE_HZ)	// tan() blows up at Nyquist (0.5 * fs)
#define FILTER_MAX_RESONANCE	0.96f	// Q = 12.5; higher -> near self-oscillation (no saturation yet)

/*** PRIVATE FUNCTIONS ***/

/* g = tan(pi*fc/fs) is the bilinear pre-warp: the analog cutoff lands exactly at fc.
 * a1 = 1/(1 + g*(g + k)) is the denominator of yh, precomputed so the audio loop
 * multiplies instead of dividing. */
static void update_coefficients(Filter *filter)
{
	const float g = tanf(DSP_PI * filter->cutoff * (1.0f / AUDIO_SAMPLE_RATE_HZ));

	filter->g = g;
	filter->a1 = 1.0f / (1.0f + g * (g + filter->k));
}

/*** PUBLIC API ***/

void Filter_Init(Filter *filter)
{
	filter->mode = FILTER_LOWPASS;
	filter->cutoff = FILTER_MAX_CUTOFF_HZ;	// fully open: no audible change until the knob moves
	Filter_SetResonance(filter, 0.0f);		// ~Butterworth (Q = 0.71); computes k, g, a1

	Filter_Reset(filter);
}

void Filter_SetMode(Filter *filter, FilterMode mode)
{
	if (mode >= FILTER_NUM_MODES)
		mode = FILTER_LOWPASS;

	filter->mode = mode;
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
	filter->s1 = 0.0f;
	filter->s2 = 0.0f;
}

/* J. O. Smith, Digital State-Variable Filters (2026); section 7.2. high-pass solved first:
 *   yh = (u - (g + k)*s1 - s2) / (1 + g*(g + k))
 *   yb = g*yh + s1
 *   yl = g*yb + s2
 *   s1 <- yb + g*yh
 *   s2 <- yl + g*yb
 * Note: yb peaks at 1/k = Q at the cutoff (+22 dB at max resonance). */
void Filter_Process(Filter *filter, float *buffer)
{
	/* Local copies - same reason as in Envelope_Process (buffer may alias the struct) */
	const FilterMode mode = filter->mode;
	float s1 = filter->s1;
	float s2 = filter->s2;
	const float g = filter->g;
	const float a1 = filter->a1;		// 1/(1 + g*(g + k))
	const float gk = g + filter->k;		// g + k, constant for the whole block

	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++)
	{
		const float u = buffer[i];

		const float yh = (u - gk * s1 - s2) * a1;	// high
		const float yb = g * yh + s1;				// band
		const float yl = g * yb + s2;				// low

		s1 = yb + g * yh;
		s2 = yl + g * yb;

		switch (mode)
		{
			case FILTER_HIGHPASS:	buffer[i] = yh;	break;
			case FILTER_BANDPASS:	buffer[i] = yb;	break;
			case FILTER_LOWPASS:
			default:				buffer[i] = yl;	break;
		}
	}

	filter->s1 = s1;
	filter->s2 = s2;
}
