/*
 * lfo.h
 *
 *  Created on: Nov 28, 2026
 *      Author: sjablons
 */

#ifndef INC_AUDIO_ENGINE_LFO_H_
#define INC_AUDIO_ENGINE_LFO_H_

typedef enum {
	LFO_SINE = 0,
	LFO_SAW,		// rising ramp
	LFO_SQUARE,
	LFO_TRIANGLE
} LfoShape;

#define LFO_NUM_SHAPES	4u	// number of LfoShape values - update when adding a shape

/* What the LFO modulates (the routing itself is done by the AudioEngine) */
typedef enum {
	LFO_OFF = 0,
	LFO_TREMOLO,	// amplitude
	LFO_VIBRATO,	// pitch
	LFO_FILTER		// filter cutoff
} LfoTarget;

#define LFO_NUM_TARGETS	4u	// number of LfoTarget values - update when adding a target

/* Low frequency oscillator. Runs at control rate: one value per audio block
 * (fs / AUDIO_BLOCK_SIZE = 1500 Hz), which is plenty for rates up to ~20 Hz.
 * No anti-aliasing needed: the LFO is not heard directly, it only moves a parameter. */
typedef struct {
	/* LFO parameters */
	LfoShape shape;
	float rate;				// Hz
	float depth;			// [0...1], output amplitude

	/* Internal parameters */
	float phase;			// normalized phase [0...1)
	float phase_increment;	// per block: rate * AUDIO_BLOCK_SIZE / f_s
} Lfo;

// Constructor
void Lfo_Init(Lfo *lfo);

// Setters
void Lfo_SetShape(Lfo *lfo, LfoShape shape);
void Lfo_SetRate(Lfo *lfo, float rate);
void Lfo_SetDepth(Lfo *lfo, float depth);

// Methods
void Lfo_Reset(Lfo *lfo);

float Lfo_Process(Lfo *lfo);	// next value [-depth...+depth], call once per block

#endif /* INC_AUDIO_ENGINE_LFO_H_ */
