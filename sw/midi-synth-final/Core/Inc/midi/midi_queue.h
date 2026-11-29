/*
 * midi_queue.h
 *
 *  Created on: Nov 20, 2026
 *      Author: sjablons
 */

#ifndef INC_MIDI_MIDI_QUEUE_H_
#define INC_MIDI_MIDI_QUEUE_H_

#include <stdbool.h>
#include "midi_event.h"

/* MidiEvent queue: midiTask (producer) -> audioTask (consumer).
 * Neither side ever blocks on it. */

#define MIDI_QUEUE_LENGTH	32u

// Constructor - call once before the scheduler starts
void MidiQueue_Init(void);

// Methods
void MidiQueue_Push(const MidiEvent *event);	// midiTask; drops the event if the queue is full
bool MidiQueue_Pop(MidiEvent *event);			// audioTask; false if the queue is empty

#endif /* INC_MIDI_MIDI_QUEUE_H_ */
