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
	OSC_SINE,
	OSC_SAW,
	OSC_SQUARE,
	OSC_TRIANGLE
} OscType;

typedef struct {
	/* Waveform parameters*/
	OscType type;
	float amplitude;		// linear gain, from MIDI control knob
	float frequency;		// Hz, from MIDI
	float pulse_width;		// relevant only for square (0.05...0.95) *TO BE DECIDED*

	/* Internal parameters*/
	float phase;			// normalized phase [0...1)
	float phase_increment;  // f/f_s
} Oscillator;

// Constructor
void Oscillator_Init(Oscillator *osc);

// Methods
void Oscillator_SetType(Oscillator *osc, OscType type);
void Oscillator_SetAmplitude(Oscillator *osc, float amplitude);
void Oscillator_SetFrequency(Oscillator *osc, float frequency);
void Oscillator_SetPulseWidth(Oscillator *osc, float pulse_width); // *TO BE DECIDED*
void Oscillator_Reset(Oscillator *osc);

void Oscillator_Process(Oscillator *osc, float *osc_buffer);
//float Oscillator_ProcessSingle(Oscillator *osc); // Generate single sample *TO BE DECIDED*

#endif /* INC_AUDIO_ENGINE_OSCILLATOR_H_ */
