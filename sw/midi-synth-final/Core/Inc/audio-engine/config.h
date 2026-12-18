/*
 * config.h
 *
 *  Created on: Nov 15, 2026
 *      Author: sjablons
 */

#ifndef INC_AUDIO_ENGINE_CONFIG_H_
#define INC_AUDIO_ENGINE_CONFIG_H_

/* Audio format */
#define AUDIO_SAMPLE_RATE_HZ		96000.0f
#define AUDIO_BLOCK_SIZE			64u			// samples rendered per call
#define AUDIO_NUM_CHANNELS			2u
#define AUDIO_NUM_VOICES			8u
#define TUNING_A4_FREQ_HZ			440.0f

/* 1 = build with the measurement hooks of synth_test.h (naive oscillators, noise
 * source, parameters set from Live Expressions). 0 = normal firmware. */
#ifndef SYNTH_TEST_MODE
#define SYNTH_TEST_MODE				1
#endif

/* MIDI CC map: controller numbers sent by the keyboard knobs and pads */
#define CC_OSC_SINE					20u			// pad
#define CC_OSC_SAW					21u			// pad
#define CC_OSC_SQUARE				22u			// pad
#define CC_OSC_TRIANGLE				23u			// pad

#define CC_ENV_ATTACK				73u
#define CC_ENV_DECAY				75u
#define CC_ENV_SUSTAIN				79u
#define CC_ENV_RELEASE				72u

#define CC_FILTER_CUTOFF			74u			// MIDI standard "Brightness"
#define CC_FILTER_RESONANCE			71u			// MIDI standard "Timbre / Harmonic Intensity"
#define CC_FILTER_MODE_NEXT			70u			// pad: LP -> BP -> HP -> LP ...

#define CC_LFO_RATE					76u			// MIDI standard "Sound Controller 7" (default: vibrato rate)
#define CC_LFO_DEPTH				77u			// MIDI standard "Sound Controller 8" (default: vibrato depth)
#define CC_LFO_SHAPE_NEXT			24u			// pad: sine -> saw -> square -> triangle -> sine ...
#define CC_LFO_TARGET_NEXT			25u			// pad: off -> tremolo -> vibrato -> filter -> off ...

/* CC knob ranges */
#define ENV_CC_TIME_MIN_S			0.001f		// quadratic curve
#define ENV_CC_TIME_MAX_S			5.0f

#define FILTER_CC_CUTOFF_MIN_HZ		20.0f		// exponential curve
#define FILTER_CC_CUTOFF_MAX_HZ		20000.0f

#define LFO_CC_RATE_MIN_HZ			0.1f		// exponential curve
#define LFO_CC_RATE_MAX_HZ			20.0f

/* Modulation ranges (at full wheel / full LFO depth) */
#define PITCH_BEND_RANGE_ST			2.0f		// +/- semitones (MIDI default = 2)
#define LFO_TREMOLO_RANGE_DB		30.0f		// volume dip at the LFO bottom (0 dB at the top)
#define LFO_VIBRATO_RANGE_ST		1.0f		// +/- semitones
#define LFO_FILTER_RANGE_OCT		2.0f		// +/- octaves around the cutoff knob

#endif /* INC_AUDIO_ENGINE_CONFIG_H_ */
