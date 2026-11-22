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

#endif /* INC_AUDIO_ENGINE_CONFIG_H_ */
