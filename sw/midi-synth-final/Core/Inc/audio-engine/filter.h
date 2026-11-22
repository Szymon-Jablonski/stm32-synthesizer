/*
 * filter.h
 *
 *  Created on: Nov 22, 2026
 *      Author: sjablons
 */

#ifndef INC_AUDIO_ENGINE_FILTER_H_
#define INC_AUDIO_ENGINE_FILTER_H_

#include <stdint.h>

/* 2-pole (12 dB/oct) resonant low-pass filter: state variable filter in TPT /
 * zero-delay-feedback form (Zavalishin, "The Art of VA Filter Design"; A. Simper, Cytomic).
 * Stays stable and in tune for any cutoff below Nyquist, even while it is modulated. */
typedef struct {
	/* Filter parameters */
	float cutoff;			// Hz
	float resonance;		// [0...1], 0 = no peak, 1 = max peak

	/* Precomputed coefficients (set via setters) */
	float k;				// damping = 1/Q
	float a1, a2, a3;		// solved one-sample equations

	/* Internal state - the two integrators (trapezoidal) */
	float ic1eq;
	float ic2eq;
} Filter;

// Constructor
void Filter_Init(Filter *filter);

// Setters
void Filter_SetCutoff(Filter *filter, float cutoff);
void Filter_SetResonance(Filter *filter, float resonance);

// Methods
void Filter_Reset(Filter *filter);					// clear the state (may click)

void Filter_Process(Filter *filter, float *buffer);	// filters AUDIO_BLOCK_SIZE samples in place

#endif /* INC_AUDIO_ENGINE_FILTER_H_ */
