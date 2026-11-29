/*
 * profiler.c
 *
 *  Created on: Nov 25, 2026
 *      Author: sjablons
 */

#include "profiler.h"

#define DWT_LAR_UNLOCK_KEY	0xC5ACCE55u		// Cortex-M7: DWT registers are write-locked after reset

/*** PRIVATE FUNCTIONS ***/

static void add_sample(Profiler *prof, uint32_t cycles)
{
	prof->last = cycles;
	if (cycles < prof->min)	prof->min = cycles;
	if (cycles > prof->max)	prof->max = cycles;
	prof->sum += cycles;
	prof->count++;
}

/*** PUBLIC API ***/

void Profiler_EnableCounter(void)
{
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;	// power up DWT (also without a debugger)
	DWT->LAR = DWT_LAR_UNLOCK_KEY;
	DWT->CYCCNT = 0;
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

void Profiler_Init(Profiler *prof)
{
	prof->start   = 0;
	prof->last    = 0;
	prof->min     = UINT32_MAX;
	prof->max     = 0;
	prof->count   = 0;
	prof->sum     = 0;
	prof->started = false;
}

void Profiler_Start(Profiler *prof)
{
	prof->start = DWT->CYCCNT;
	prof->started = true;
}

void Profiler_Stop(Profiler *prof)
{
	const uint32_t now = DWT->CYCCNT;
	if (prof->started)
		add_sample(prof, now - prof->start);	// unsigned subtraction handles the wrap
}

void Profiler_Mark(Profiler *prof)
{
	const uint32_t now = DWT->CYCCNT;
	if (prof->started)
		add_sample(prof, now - prof->start);
	prof->start = now;
	prof->started = true;
}
