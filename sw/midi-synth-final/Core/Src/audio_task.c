/*
 * audio_task.c
 *
 *  Created on: Nov 11, 2026
 *      Author: sjablons
 */

#include "main.h"
#include "cmsis_os2.h"
#include <math.h>
#include <stdint.h>

extern SAI_HandleTypeDef hsai_BlockA1;

#define AUDIO_SAMPLE_RATE_HZ   96000u
#define TEST_TONE_HZ           440u
#define TEST_FRAMES            (AUDIO_SAMPLE_RATE_HZ / TEST_TONE_HZ)  /* 96 = exactly one period */
#define AUDIO_CHANNELS         2u

#define TEST_AMPLITUDE         0.05f          /* -26 dBFS, about 0.1 Vrms out of the PCM5102A */
#define FULL_SCALE_32BIT       2147483647.0f  /* 2^31 - 1 */

/* Interleaved L,R; 32-bit signed sample, whole word is sent MSB first. */
static int32_t test_tone[TEST_FRAMES * AUDIO_CHANNELS];

/* Watch in Live Expressions: loops should grow ~1000/s, errors should stay 0. */
volatile uint32_t audio_test_loops;
volatile uint32_t audio_test_errors;

static void fill_test_tone(void)
{
    for (uint32_t i = 0; i < TEST_FRAMES; i++) {
        float s = TEST_AMPLITUDE * sinf(2.0f * (float)M_PI * (float)i / (float)TEST_FRAMES);
        int32_t v = (int32_t)(s * FULL_SCALE_32BIT);
        test_tone[2u * i]      = v;   /* left  */
        test_tone[2u * i + 1u] = v;   /* right */
    }
}

void audio_task_entry(void *argument)
{
    (void)argument;

    fill_test_tone();

    for (;;) {
        if (HAL_SAI_Transmit(&hsai_BlockA1, (uint8_t *)test_tone,
                             TEST_FRAMES * AUDIO_CHANNELS, 10) != HAL_OK) {
            audio_test_errors++;
        } else {
            audio_test_loops++;
        }
    }
}
