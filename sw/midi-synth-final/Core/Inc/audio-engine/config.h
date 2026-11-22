/*
 * config.h
 *
 *  Created on: Nov 15, 2026
 *      Author: sjablons
 */

#ifndef INC_AUDIO_ENGINE_CONFIG_H_
#define INC_AUDIO_ENGINE_CONFIG_H_

#define AUDIO_SAMPLE_RATE_HZ 	96000.0f
#define AUDIO_BLOCK_SIZE 		64u // samples rendered per call
#define AUDIO_NUM_CHANNELS		2u
#define AUDIO_NUM_VOICES 		8u
#define TUNING_A4_FREQ_HZ		440.0f

/* Config defines of CC MIDI message */
#define CC_OSC_SINE			20u
#define CC_OSC_SAW			21u
#define CC_OSC_SQUARE		22u
#define CC_OSC_TRIANGLE		23u

#define CC_ENV_ATTACK 		73u
#define CC_ENV_DECAY		75u
#define CC_ENV_SUSTAIN		79u
#define CC_ENV_RELEASE		72u

/* Envelope time range reachable from a CC knob (quadratic curve) */
#define ENV_CC_TIME_MIN_S	0.001f
#define ENV_CC_TIME_MAX_S	5.0f

#endif /* INC_AUDIO_ENGINE_CONFIG_H_ */
