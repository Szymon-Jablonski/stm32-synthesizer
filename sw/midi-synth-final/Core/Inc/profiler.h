/*
 * profiler.h
 *
 *  Created on: Nov 25, 2026
 *      Author: sjablons
 */

#ifndef INC_PROFILER_H_
#define INC_PROFILER_H_

#include <stdint.h>
#include <stdbool.h>
#include "stm32h7xx.h"	// CMSIS: DWT, CoreDebug

/* Execution time measurement with the DWT cycle counter (CYCCNT).
 * 1 cycle = 1 / SystemCoreClock (480 MHz -> 2.08 ns).
 * CYCCNT is 32-bit: it wraps after ~8.9 s, intervals shorter than that are correct.
 *
 * Read in the debugger (Live Expressions), e.g.:
 *   prof_render.max / 480.0                  -> worst case in us
 *   prof_render.sum / prof_render.count      -> average in cycles
 */
typedef struct {
	uint32_t start;		// CYCCNT at Profiler_Start / previous Profiler_Mark
	uint32_t last;		// cycles
	uint32_t min;		// cycles
	uint32_t max;		// cycles
	uint32_t count;		// number of measurements
	uint64_t sum;		// cycles, for the average
	bool started;		// false until the first Start / Mark
} Profiler;

// Enables the DWT cycle counter - call once, before any measurement
void Profiler_EnableCounter(void);

// Constructor
void Profiler_Init(Profiler *prof);

// Methods
void Profiler_Start(Profiler *prof);	// begin of the measured code
void Profiler_Stop(Profiler *prof);		// end of the measured code
void Profiler_Mark(Profiler *prof);		// time between consecutive calls (period)

#endif /* INC_PROFILER_H_ */
