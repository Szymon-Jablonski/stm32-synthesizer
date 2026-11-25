/*
 * filter.h
 *
 *  Created on: Nov 22, 2026
 *      Author: sjablons
 */

#ifndef INC_AUDIO_ENGINE_FILTER_H_
#define INC_AUDIO_ENGINE_FILTER_H_

#include <stdint.h>

#define FILTER_NUM_MODES	3u	// number of FilterMode values - update when adding a mode

typedef enum {
	FILTER_LOWPASS = 0,
	FILTER_BANDPASS,
	FILTER_HIGHPASS,
} FilterMode;

/* 2-pole (12 dB/oct) resonant LP / BP / HP filter: state variable filter (SVF) in TPT /
 * zero-delay-feedback form (A. Simper, Cytomic; V. Zavalishin, "The Art of VA Filter
 * Design"). The one-sample equations are solved high-pass first, as given by J. O. Smith,
 * instead of Simper's band/low-first form - better noise floor in single precision.
 * Stays stable and in tune for any cutoff below Nyquist, even while it is modulated. */
typedef struct {
	/* Filter parameters */
	FilterMode mode;		// which SVF output goes to the buffer
	float cutoff;			// Hz
	float resonance;		// [0...1], 0 = no peak, 1 = max peak

	/* Precomputed coefficients (set via setters) */
	float g;				// integrator gain = tan(pi*fc/fs), pre-warped cutoff
	float k;				// damping = 1/Q (2 = no peak, -> 0 = self-oscillation)
	float a1;				// 1/(1 + g*(g + k)), solves the zero-delay feedback loop

	/* Internal state - the two trapezoidal integrators */
	float s1;				// band-pass integrator state
	float s2;				// low-pass integrator state
} Filter;

// Constructor
void Filter_Init(Filter *filter);

// Setters
void Filter_SetMode(Filter *filter, FilterMode mode);
void Filter_SetCutoff(Filter *filter, float cutoff);
void Filter_SetResonance(Filter *filter, float resonance);

// Methods
void Filter_Reset(Filter *filter);					// clear the state (may click)

void Filter_Process(Filter *filter, float *buffer);	// filters AUDIO_BLOCK_SIZE samples in place

#endif /* INC_AUDIO_ENGINE_FILTER_H_ */
