/*
 * midi_event.c
 *
 *  Created on: Nov 20, 2026
 *      Author: sjablons
 */


#include "midi_event.h"

/* USB-MIDI packet: [cable | CIN] [status] [data1] [data2]
 * Byte 0 (cable number, code index) is skipped - for channel messages
 * the status byte already says everything. */
void MidiEvent_Parse(MidiEvent *event, const uint8_t usb_packet[4])
{
	const uint8_t status = usb_packet[1];

	event->channel = status & MIDI_STATUS_CHANNEL_MASK;
	event->data1 = usb_packet[2] & MIDI_DATA_MASK;
	event->data2 = usb_packet[3] & MIDI_DATA_MASK;

	switch (status & MIDI_STATUS_TYPE_MASK)
	{
		case MIDI_STATUS_NOTE_ON:
			// MIDI spec: NoteOn with velocity 0 means NoteOff
			event->type = (event->data2 == 0) ? MIDI_NOTE_OFF : MIDI_NOTE_ON;
			break;
		case MIDI_STATUS_NOTE_OFF:
			event->type = MIDI_NOTE_OFF;
			break;
		default:
			event->type = MIDI_NONE;
			break;
	}
}
