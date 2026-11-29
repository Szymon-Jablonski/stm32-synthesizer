/*
 * audioTask.c
 *
 *  Created on: Nov 11, 2026
 *      Author: sjablons
 */

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "audioTask.h"
#include "midi_queue.h"
#include "profiler.h"

/* Zero-wait-state DTCM, see .dtcm in STM32H723ZGTX_FLASH.ld.
 * Not zeroed at startup -> only for variables initialized in code. DMA cannot reach it. */
#define DTCM_DATA					__attribute__((section(".dtcm")))

#define FULL_SCALE_32BIT			2147483520.0f	// largest float below 2^31: 1.0f cannot overflow int32

extern SAI_HandleTypeDef hsai_BlockA1;	// main.c (CubeMX)

/* Circular DMA buffer: two halves (ping-pong), each AUDIO_BLOCK_SIZE stereo frames.
 * DMA plays one half while the task renders the other.
 * Interleaved L,R; 32-bit signed. Static -> .bss in RAM_D1 (AXI SRAM), reachable by DMA1/2. */
static int32_t sai_buffer[2u * AUDIO_BLOCK_SIZE * AUDIO_NUM_CHANNELS];

static AudioEngine engine DTCM_DATA;					// set up in AudioEngine_Init()
static float mono_buffer[AUDIO_BLOCK_SIZE] DTCM_DATA;	// overwritten every block
static TaskHandle_t audio_task_handle;

/* Timing measurements - global (not static), so Live Expressions can show them.
 * Budget per block: AUDIO_BLOCK_SIZE / AUDIO_SAMPLE_RATE_HZ = 64 / 96 kHz = 666.7 us = 320 000 cycles */
Profiler prof_render;		// one render_block() call
Profiler prof_dma_period;	// between DMA half/full callbacks = time the DMA needs to send one half

/*** PRIVATE FUNCTIONS ***/

static int32_t float_to_int32(float sample)
{
	if (sample > 1.0f)	sample = 1.0f;
	if (sample < -1.0f)	sample = -1.0f;
	return (int32_t)(sample * FULL_SCALE_32BIT);
}

/* Apply all MIDI events that arrived since the last block.
 * At most MIDI_QUEUE_LENGTH per block, so time per block stays bounded. */
static void process_midi_events(void)
{
	MidiEvent event;
	for (uint32_t i = 0; i < MIDI_QUEUE_LENGTH && MidiQueue_Pop(&event); i++)
		AudioEngine_ProcessMIDI(&engine, &event);
}

/* Fill one half of sai_buffer */
static void render_block(int32_t *output)
{
	AudioEngine_Process(&engine, mono_buffer);

	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++)
	{
		const int32_t sample = float_to_int32(mono_buffer[i]);
		output[2u * i]      = sample;	// left
		output[2u * i + 1u] = sample;	// right
	}
}

/* Wake the audio task and tell it which half is free (ISR context) */
static void notify_audio_task(uint32_t free_half)
{
	Profiler_Mark(&prof_dma_period);

	BaseType_t higher_priority_woken = pdFALSE;
	xTaskNotifyFromISR(audio_task_handle, free_half, eSetValueWithOverwrite, &higher_priority_woken);
	portYIELD_FROM_ISR(higher_priority_woken);
}

/*** TASK ***/

void audio_task_entry(void *argument)
{
	(void)argument;
	audio_task_handle = xTaskGetCurrentTaskHandle();

	AudioEngine_Init(&engine);
	Profiler_Init(&prof_render);
	Profiler_Init(&prof_dma_period);

	// sai_buffer is zero (silence) at start; size is counted in 32-bit words
	HAL_SAI_Transmit_DMA(&hsai_BlockA1, (uint8_t *)sai_buffer,
	                     2u * AUDIO_BLOCK_SIZE * AUDIO_NUM_CHANNELS);

	for (;;)
	{
		uint32_t free_half;		// 0 = first half, 1 = second half
		xTaskNotifyWait(0, 0, &free_half, portMAX_DELAY);

		process_midi_events();
		Profiler_Start(&prof_render);
		render_block(&sai_buffer[free_half * AUDIO_BLOCK_SIZE * AUDIO_NUM_CHANNELS]);
		Profiler_Stop(&prof_render);
	}
}

/*** PUBLIC API ***/

/* Called from lower-priority tasks (UI). Only audioTask writes engine.params,
 * so the reader just must not be preempted by it in the middle of the copy. */
void AudioTask_GetParams(SynthParams *params)
{
	taskENTER_CRITICAL();
	*params = engine.params;
	taskEXIT_CRITICAL();
}

/*** DMA CALLBACKS (ISR context) ***/

/* DMA finished sending the first half -> first half is free */
void HAL_SAI_TxHalfCpltCallback(SAI_HandleTypeDef *hsai)
{
	if (hsai == &hsai_BlockA1)
		notify_audio_task(0);
}

/* DMA finished sending the second half -> second half is free */
void HAL_SAI_TxCpltCallback(SAI_HandleTypeDef *hsai)
{
	if (hsai == &hsai_BlockA1)
		notify_audio_task(1);
}
