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

/* USB-MIDI / MIDI 1.0 constants */
#define USB_MIDI_CABLE					0u		// keyboard sends everything on cable 0

#define MIDI_TYPE_NOTE_OFF				0x8u	// upper nibble of the status byte
#define MIDI_TYPE_NOTE_ON				0x9u
//#define MIDI_TYPE_POLY_AFTERTOUCH		0xAu
#define MIDI_TYPE_CC					0xBu
//#define MIDI_TYPE_CHANNEL_AFTERTOUCH	0xDu
#define MIDI_TYPE_PITCH_BEND			0xEu

#define MIDI_PITCH_BEND_CENTER			8192	// 14-bit value with the wheel at rest (MSB 64, LSB 0)

typedef enum {
	MIDI_NONE = 0,		// invalid packet or not-handled message type (yet)
	MIDI_NOTE_OFF,
	MIDI_NOTE_ON,
	MIDI_CC,
	MIDI_PITCH_BEND,
	MIDI_ALL_NOTES_OFF	// internal: sent by midiTask when the keyboard is unplugged
} MidiEventType;

typedef struct {
	MidiEventType type;
	uint8_t channel;	// 0...15
	uint8_t data1;		// note number / CC number / pitch bend LSB; 0...127
	uint8_t data2;		// note velocity / CC value / pitch bend MSB; 0...127
} MidiEvent;

// Constructor
void MidiEvent_Parse(MidiEvent *event, const uint8_t usb_packet[4]); // from one 4-byte USB-MIDI packet

#endif /* INC_MIDI_MIDI_EVENT_H_ */
