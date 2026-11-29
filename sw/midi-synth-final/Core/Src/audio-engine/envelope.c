/*
 * envelope.c
 *
 *  Created on: Nov 12, 2026
 *      Author: sjablons
 */

#include "envelope.h"
#include "config.h"

#define ENV_MIN_TIME_S	0.001f	// DSP limit: shortest segment, avoids div by 0 and clicks (knob range: config.h)

/*** PRIVATE FUNCTIONS ***/

/* seconds -> 1 / (number of samples) */
static float time_to_coef(float seconds)
{
	if (seconds < ENV_MIN_TIME_S)
		seconds = ENV_MIN_TIME_S;
	return 1.0f / (seconds * AUDIO_SAMPLE_RATE_HZ);
}

/*** PUBLIC API ***/

void Envelope_Init(Envelope *env)
{
	env->sustain = 0.7f; // must be set before SetDecay (decay_step depends on it)
	Envelope_SetAttack(env, 0.01f);
	Envelope_SetDecay(env, 0.2f);
	Envelope_SetRelease(env, 0.3f);

	env->release_step = 0.0f;
	env->level = 0.0f;
	env->state = ENV_IDLE;
}

void Envelope_SetAttack(Envelope *env, float seconds)
{
	env->attack_step = time_to_coef(seconds);
}

void Envelope_SetDecay(Envelope *env, float seconds)
{
	env->decay_coef = time_to_coef(seconds);
	env->decay_step = (1.0f - env->sustain) * env->decay_coef;
}

void Envelope_SetSustain(Envelope *env, float level)
{
	if (level < 0.0f)
		level = 0.0f;
	else if (level > 1.0f)
		level = 1.0f;

	env->sustain = level;
	env->decay_step = (1.0f - level) * env->decay_coef;
}

void Envelope_SetRelease(Envelope *env, float seconds)
{
	env->release_coef = time_to_coef(seconds);
}

void Envelope_NoteOn(Envelope *env)
{
	env->state = ENV_ATTACK; // starts from current level -> no click on retrigger
}

void Envelope_NoteOff(Envelope *env)
{
	if (env->state == ENV_IDLE)
		return;

	env->release_step = env->level * env->release_coef; // reach 0 in exactly 'release' seconds
	env->state = ENV_RELEASE;
}

void Envelope_Reset(Envelope *env)
{
	env->level = 0.0f;
	env->state = ENV_IDLE;
}

bool Envelope_IsActive(const Envelope *env)
{
	return env->state != ENV_IDLE;
}

void Envelope_Process(Envelope *env, float *buffer)
{
	/* Local copies - float *buffer may alias the struct fields, so without these
	 * the compiler would reload/store env->level on every sample. */
	float level = env->level;
	EnvelopeState state = env->state;
	const float attack_step = env->attack_step;
	const float decay_step = env->decay_step;
	const float release_step = env->release_step;
	const float sustain = env->sustain;

	for (uint32_t i = 0; i < AUDIO_BLOCK_SIZE; i++)
	{
		switch (state)
		{
			case ENV_ATTACK:
				level += attack_step;
				if (level >= 1.0f)
				{
					level = 1.0f;
					state = ENV_DECAY;
				}
				break;
			case ENV_DECAY:
				level -= decay_step;
				if (level <= sustain)
				{
					level = sustain;
					state = ENV_SUSTAIN;
				}
				break;
			case ENV_SUSTAIN:
				level = sustain; // follows live sustain changes
				break;
			case ENV_RELEASE:
				level -= release_step;
				if (level <= 0.0f)
				{
					level = 0.0f;
					state = ENV_IDLE;
				}
				break;
			case ENV_IDLE:
			default:
				level = 0.0f;
				break;
		}

		buffer[i] *= level;
	}

	env->level = level;
	env->state = state;
}
