/*
 * midi_event.h
 *
 *  Created on: Nov 20, 2026
 *      Author: sjablons
 */

#ifndef INC_MIDI_MIDI_EVENT_H_
#define INC_MIDI_MIDI_EVENT_H_

#include <stdint.h>
#include <stdbool.h>

// Defines
#define USB_MIDI_CABLE			0u		// keyboard sends everything on cable 0

#define MIDI_TYPE_NOTE_OFF		8u
#define MIDI_TYPE_NOTE_ON		9u

typedef enum {
	MIDI_NONE, // not-handled message type (yet)
	MIDI_NOTE_OFF,
	MIDI_NOTE_ON
} MidiEventType;

typedef struct {
	MidiEventType type;
	uint8_t channel;	// 0...15
	uint8_t data1;		// note number 0...127
	uint8_t data2;		// velocity 0...127
} MidiEvent;

// Constructor
void MidiEvent_Parse(MidiEvent *event, const uint8_t usb_packet[4]); // from one 4-byte USB-MIDI packet

#endif /* INC_MIDI_MIDI_EVENT_H_ */
