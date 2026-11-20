/*
 * oscillator.c
 *
 *  Created on: Nov 12, 2026
 *      Author: sjablons
 */

#include "oscillator.h"
#include "config.h"
//#include <math.h>

/*** PRIVATE FUNCTIONS ***/

/* Helper functions */
static inline float wrap_phase(float phase)
{
	return (phase >= 1.0f) ? (phase - 1.0f) : phase;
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


/* sinf version of the sine_polynomial function
static inline float sine_polynomial(float phase)
{
	const float two_pi = 6.28318531f;
	float angle = two_pi * phase;           [0, 2*pi)
	if (phase >= 0.5f)
		angle -= two_pi;                    [-pi, pi): smaller argument, more accurate
	return sinf(angle);
}*/

/* 2nd-order 2-point polyBLEP */
static inline float poly_blep(float phase, float phase_inc, float inv_phase_inc)
{
	if (phase < phase_inc) { // sample right after the edge
		const float pos = phase * inv_phase_inc;
		return pos + pos - pos * pos - 1.0f; // -(1-pos)^2
	}
	if (phase > 1.0f - phase_inc) { // sample right before the edge
		const float pos = (phase - 1.0f) * inv_phase_inc;
		return pos * pos + pos + 1.0f; // (1+pos)^2
	}
	return 0.0f;
}

/* 3rd-order 2-point polyBLAMP: integral of polyBLEP above */
static inline float poly_blamp(float phase, float phase_inc, float inv_phase_inc)
{
	if (phase < phase_inc) { // sample right after the ramp
		const float pos = 1.0f - phase * inv_phase_inc; // 1..0
		return (1.0f / 3.0f) * pos * pos * pos;
	}
	if (phase > 1.0f - phase_inc) { // sample right before the ramp
		const float pos = (phase - 1.0f) * inv_phase_inc + 1.0f; // 0..1
		return (1.0f / 3.0f) * pos * pos * pos;
	}
	return 0.0f;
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

	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++)
	{
		float sample = 2.0f * phase - 1.0f; // y=2x-1, x = [0, 1) - naive saw generation
		sample -= poly_blep(phase, phase_increment, inv_phase_increment);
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

	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++)
	{
		const float phase_from_fall = wrap_phase(phase + 1.0f - pulse_width);
		float sample = (phase < pulse_width) ? 1.0f : -1.0f;
		sample += poly_blep(phase, 			 phase_increment, inv_phase_increment);
		sample -= poly_blep(phase_from_fall, phase_increment, inv_phase_increment);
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
	const float corner_scale = 4.0f * phase_increment;

	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++) {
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


/*** PUBLIC API ***/
void Oscillator_Init(Oscillator *osc) {
	/* Waveform parameters*/
	osc->type = OSC_SINE;
	osc->amplitude = 1.0f;
	osc->pulse_width = 0.5f;

	/* Internal parameters*/
	osc->phase = 0.0f;
	Oscillator_SetFrequency(osc, TUNING_A4_FREQ_HZ); // sets frequency and phase_increment
}

void Oscillator_SetType(Oscillator *osc, OscType type) {
	osc->type = type;
}

void Oscillator_SetAmplitude(Oscillator *osc, float amplitude) {
	osc->amplitude = amplitude;
}

void Oscillator_SetFrequency(Oscillator *osc, float frequency) {
	osc->frequency = frequency;
	osc->phase_increment = frequency * (1.0f / AUDIO_SAMPLE_RATE_HZ); // folded to a constant at compile time
}

void Oscillator_SetPulseWidth(Oscillator *osc, float pulse_width)
{
	if(pulse_width < 0.05f)
		osc->pulse_width = 0.05f;
	else if(pulse_width > 0.95f)
		osc->pulse_width = 0.95f;
	else
		osc->pulse_width = pulse_width;
}
void Oscillator_Reset(Oscillator *osc) {
	osc->phase = 0.0f;
}

void Oscillator_Process(Oscillator *osc, float *osc_buffer)
{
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
	}
}
