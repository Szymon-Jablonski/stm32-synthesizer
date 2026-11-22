/*
 * audioTask.h
 *
 *  Created on: Nov 22, 2026
 *      Author: sjablons
 */

#ifndef INC_AUDIOTASK_H_
#define INC_AUDIOTASK_H_

#include "audio_engine.h"

// Copy of the current synth settings - safe to call from any task (not from an ISR)
void AudioTask_GetParams(SynthParams *params);

#endif /* INC_AUDIOTASK_H_ */
