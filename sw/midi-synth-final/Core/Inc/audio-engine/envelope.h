/*
 * envelope.h
 *
 *  Created on: Nov 12, 2026
 *      Author: sjablons
 */

#ifndef INC_AUDIO_ENGINE_ENVELOPE_H_
#define INC_AUDIO_ENGINE_ENVELOPE_H_

#include <stdint.h>
#include <stdbool.h>

typedef enum {
	ENV_IDLE,
	ENV_ATTACK,
	ENV_DECAY,
	ENV_SUSTAIN,
	ENV_RELEASE
} EnvelopeState;

typedef struct {
	/* Parameters - precomputed per-sample steps (set via setters) */
	float attack_step;		// level increment per sample, 0 -> 1
	float decay_coef;		// 1 / decay_samples
	float decay_step;		// level decrement per sample, 1 -> sustain
	float release_coef;		// 1 / release_samples
	float sustain;			// sustain level [0...1]

	/* Internal parameters */
	float release_step;		// level decrement per sample, computed at NoteOff
	float level;			// current envelope output [0...1]
	EnvelopeState state;
} Envelope;

// Constructor
void Envelope_Init(Envelope *env);

// Setters
void Envelope_SetAttack(Envelope *env, float seconds);
void Envelope_SetDecay(Envelope *env, float seconds);
void Envelope_SetSustain(Envelope *env, float level);
void Envelope_SetRelease(Envelope *env, float seconds);

// Methods
void Envelope_NoteOn(Envelope *env);
void Envelope_NoteOff(Envelope *env);
void Envelope_Reset(Envelope *env);				// hard cut to IDLE (may click)
bool Envelope_IsActive(const Envelope *env);	// false once release has finished -> voice can be freed

void Envelope_Process(Envelope *env, float *buffer); // multiplies AUDIO_BLOCK_SIZE samples in place

#endif /* INC_AUDIO_ENGINE_ENVELOPE_H_ */
