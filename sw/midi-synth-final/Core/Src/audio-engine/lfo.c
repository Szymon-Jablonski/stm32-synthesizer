/*
 * lfo.c
 *
 *  Created on: Nov 28, 2026
 *      Author: sjablons
 */

#include "lfo.h"
#include "config.h"
#include "dsp_utils.h"

/*** PRIVATE FUNCTIONS ***/

static void update_phase_increment(Lfo *lfo)
{
	lfo->phase_increment = lfo->rate * ((float)AUDIO_BLOCK_SIZE / AUDIO_SAMPLE_RATE_HZ);	// per block, not per sample
}

/* Naive waveform value [-1...1] at the given phase */
static float shape_value(LfoShape shape, float phase)
{
	switch (shape)
	{
		case LFO_SINE:
			return sine_polynomial(phase);
		case LFO_SAW:
			return 2.0f * phase - 1.0f;
		case LFO_SQUARE:
			return (phase < 0.5f) ? 1.0f : -1.0f;
		case LFO_TRIANGLE:
			return (phase < 0.5f) ? (4.0f * phase - 1.0f) : (3.0f - 4.0f * phase);
		default:
			return 0.0f;
	}
}

/*** PUBLIC API ***/

void Lfo_Init(Lfo *lfo)
{
	lfo->shape = LFO_SINE;
	lfo->depth = 0.5f;

	lfo->phase = 0.0f;
	Lfo_SetRate(lfo, 5.0f);	// sets rate and phase_increment
}

void Lfo_SetShape(Lfo *lfo, LfoShape shape)
{
	lfo->shape = shape;
}

void Lfo_SetRate(Lfo *lfo, float rate)
{
	lfo->rate = rate;
	update_phase_increment(lfo);
}

void Lfo_SetDepth(Lfo *lfo, float depth)
{
	if (depth < 0.0f)
		lfo->depth = 0.0f;
	else if (depth > 1.0f)
		lfo->depth = 1.0f;
	else
		lfo->depth = depth;
}

void Lfo_Reset(Lfo *lfo)
{
	lfo->phase = 0.0f;
}

float Lfo_Process(Lfo *lfo)
{
	const float value = lfo->depth * shape_value(lfo->shape, lfo->phase);

	lfo->phase = wrap_phase(lfo->phase + lfo->phase_increment);

	return value;
}
