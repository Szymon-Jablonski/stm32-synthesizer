/*
 * oscillator.h
 *
 *  Created on: Nov 12, 2026
 *      Author: sjablons
 */

#ifndef INC_AUDIO_ENGINE_OSCILLATOR_H_
#define INC_AUDIO_ENGINE_OSCILLATOR_H_

#include <stdint.h>

typedef enum {
	OSC_SINE = 0,
	OSC_SAW,
	OSC_SQUARE,
	OSC_TRIANGLE
} OscType;

typedef struct {
	/* Waveform parameters */
	OscType type;
	float amplitude;		// linear gain
	float frequency;		// Hz, note frequency before pitch_ratio
	float pulse_width;		// square only, fixed 0.5 (set in Oscillator_Init)
	float pitch_ratio;		// frequency multiplier: pitch bend + vibrato, 1 = none

	/* Internal parameters */
	float phase;			// normalized phase [0...1)
	float phase_increment;	// frequency * pitch_ratio / f_s
} Oscillator;

// Constructor
void Oscillator_Init(Oscillator *osc);

// Setters
void Oscillator_SetType(Oscillator *osc, OscType type);
void Oscillator_SetAmplitude(Oscillator *osc, float amplitude);
void Oscillator_SetFrequency(Oscillator *osc, float frequency);
void Oscillator_SetPitchRatio(Oscillator *osc, float pitch_ratio);

// Methods
void Oscillator_Reset(Oscillator *osc);

void Oscillator_Process(Oscillator *osc, float *osc_buffer);	// fills AUDIO_BLOCK_SIZE samples

#endif /* INC_AUDIO_ENGINE_OSCILLATOR_H_ */
