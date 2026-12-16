/*
 * dsp_utils.h
 *
 *  Created on: Nov 29, 2026
 *      Author: sjablons
 *
 *  Small DSP helpers shared by the audio-engine modules.
 *  static inline: every .c file gets its own inlined copy, no linker conflicts.
 */

#ifndef INC_AUDIO_ENGINE_DSP_UTILS_H_
#define INC_AUDIO_ENGINE_DSP_UTILS_H_

#include <math.h>	// exp2f

#define DSP_PI	3.14159265f

/* Normalized phase [0...1): wraps once, valid for increments below 1 */
static inline float wrap_phase(float phase)
{
	return (phase >= 1.0f) ? (phase - 1.0f) : phase;
}

/* Semitones -> frequency ratio (12 semitones = factor 2) */
static inline float semitones_to_ratio(float semitones)
{
	return exp2f(semitones * (1.0f / 12.0f));
}

/* sin(2*pi*phase) for phase in [0, 1).
 * Fold the phase to [-0.25, 0.25], then evaluate a 7th-order odd minimax
 * polynomial (Remez). Max error 5.9e-7 (about -124 dBFS). No tables, no sinf(). */
static inline float sine_polynomial(float phase)
{
	float x;
	if (phase < 0.25f)       x = phase;
	else if (phase < 0.75f)  x = 0.5f - phase;
	else                     x = phase - 1.0f;

	const float x_sq = x * x;
	return x * (6.28316402f + x_sq * (-41.3371429f
	                        + x_sq * (81.3407669f
	                        + x_sq * -70.9934311f)));
}

/* 2nd-order 2-point polyBLEP: smooths a step of height 2 at phase == 0 */
static inline float poly_blep(float phase, float phase_inc, float inv_phase_inc)
{
	if (phase < phase_inc)	// sample right after the edge
	{
		const float pos = phase * inv_phase_inc;
		return pos + pos - pos * pos - 1.0f;	// -(1-pos)^2
	}
	if (phase > 1.0f - phase_inc)	// sample right before the edge
	{
		const float pos = (phase - 1.0f) * inv_phase_inc;
		return pos * pos + pos + pos + 1.0f;	// (1+pos)^2
	}
	return 0.0f;
}

/* 3rd-order 2-point polyBLAMP: integral of polyBLEP above, smooths a slope change at phase == 0 */
static inline float poly_blamp(float phase, float phase_inc, float inv_phase_inc)
{
	if (phase < phase_inc)	// sample right after the corner
	{
		const float pos = 1.0f - phase * inv_phase_inc;	// 1..0
		return (1.0f / 3.0f) * pos * pos * pos;
	}
	if (phase > 1.0f - phase_inc)	// sample right before the corner
	{
		const float pos = (phase - 1.0f) * inv_phase_inc + 1.0f;	// 0..1
		return (1.0f / 3.0f) * pos * pos * pos;
	}
	return 0.0f;
}

#endif /* INC_AUDIO_ENGINE_DSP_UTILS_H_ */
