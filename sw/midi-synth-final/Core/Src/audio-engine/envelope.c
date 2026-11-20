/*
 * envelope.c
 *
 *  Created on: Nov 12, 2026
 *      Author: sjablons
 */

#include "envelope.h"

void Envelope_Init(Envelope *env, float sample_rate) {
	env->attack = 0.01f;
	env->decay = 0.2f;
	env->sustain = 0.7f;
	env->release = 0.3f;

	env->level=0.0f;
	env->sample_rate = sample_rate;

	env_state = ENV_IDLE;
}

void Envelope_NoteOn(Envelope *env) {
	env->state = ENV_ATTACK;
}

void Envelope_NoteOff(Envelope *env) {
	if (env->state != ENV_IDLE)
		env->state = ENV_RELEASE;
}

float Envelope_Process(Envelope *env)
{
	switch (env->state)
	{

	}
}
