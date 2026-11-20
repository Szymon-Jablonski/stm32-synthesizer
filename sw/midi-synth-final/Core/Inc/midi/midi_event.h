/*
 * midi_event.h
 *
 *  Created on: Nov 20, 2026
 *      Author: sjablons
 */

#ifndef INC_MIDI_MIDI_EVENT_H_
#define INC_MIDI_MIDI_EVENT_H_

#include <stdint.h>

// Defines
/* MIDI status byte = [message type : 4 bits][channel : 4 bits] */
#define MIDI_STATUS_TYPE_MASK		0xF0u
#define MIDI_STATUS_CHANNEL_MASK	0x0Fu
#define MIDI_DATA_MASK				0x7Fu	// data bytes are 7-bit

#define MIDI_STATUS_NOTE_OFF		0x80u
#define MIDI_STATUS_NOTE_ON			0x90u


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
