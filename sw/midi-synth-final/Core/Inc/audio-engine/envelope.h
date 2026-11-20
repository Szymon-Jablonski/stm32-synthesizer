/*
 * envelope.h
 *
 *  Created on: Nov 12, 2026
 *      Author: sjablons
 */

#ifndef INC_AUDIO_ENGINE_ENVELOPE_H_
#define INC_AUDIO_ENGINE_ENVELOPE_H_

typedef enum {
	ENV_IDLE,
	ENV_ATTACK,
	ENV_DECAY,
	ENV_SUSTAIN,
	ENV_RELEASE
} EnvelopeState;

typedef struct {
	float attack;
	float decay;
	float sustain;
	float release;

	float level;
	float sample_rate;

	EnvelopeState state;
} Envelope;

//Constructor
void Envelope_Init(Envelope *env, float sample_rate);

//Methods
void Envelope_NoteOn(Envelope *env);
void Envelope_NoteOff(Envelope* env);

float Envelope_Process(Envelope *env);

#endif /* INC_AUDIO_ENGINE_ENVELOPE_H_ */
