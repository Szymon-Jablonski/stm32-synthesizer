/*
 * midi_event.c
 *
 *  Created on: Nov 20, 2026
 *      Author: sjablons
 */

#include "midi_event.h"

/* Added to remove Note_On noise after plugging the keyboard*/

/* USB-MIDI packet, e.g. Note On, note 60, velocity 100:  09 90 3C 64
 *   byte 0 - USB header   [cable : 4][CIN     : 4]   0x09 -> cable 0, CIN 9
 *   byte 1 - MIDI status  [type  : 4][channel : 4]   0x90 -> type 9, channel 0
 *   byte 2 - data1        [0][note     : 7]          0x3C -> 60
 *   byte 3 - data2        [0][velocity : 7]          0x64 -> 100 */

/*** PRIVATE FUNCTIONS ***/

/* Byte 0: USB header */
static uint8_t header_cable(uint8_t header)		{ return (header & 0xF0u) >> 4; }
static uint8_t header_cin(uint8_t header)		{ return  header & 0x0Fu; }

/* Byte 1: MIDI status */
static uint8_t status_type(uint8_t status)		{ return (status & 0xF0u) >> 4; }
static uint8_t status_channel(uint8_t status)	{ return  status & 0x0Fu; }

/* Bytes 2, 3: bit 7 is set only in status bytes, never in data bytes */
static bool is_data_byte(uint8_t byte)			{ return (byte & 0x80u) == 0; }

/* Rejects junk: a real keyboard always sends cable 0, a CIN equal to
 * the status type (both say "Note On"), and 7-bit data bytes.
 * Random bytes pass all of these with a probability of about 1 in 8000. */
static bool is_valid_packet(const uint8_t usb_packet[4])
{
	return (header_cable(usb_packet[0]) == USB_MIDI_CABLE)
		&& (header_cin(usb_packet[0]) == status_type(usb_packet[1]))
		&& is_data_byte(usb_packet[2])
		&& is_data_byte(usb_packet[3]);
}


/*** PUBLIC API ***/

/* Parses one USB-MIDI packet. Anything not recognised as a valid
 * Note On/Off (also junk bytes after plug-in) becomes MIDI_NONE. */
void MidiEvent_Parse(MidiEvent *event, const uint8_t usb_packet[4])
{
	const uint8_t status = usb_packet[1]; // status is used for message type and channel, so it makes sense to save it as a copy, instead of accessing usb_packet[1] twice.
	event->channel = status_channel(status);
	event->data1 = usb_packet[2];
	event->data2 = usb_packet[3];

	/* Added to remove Note_On noise after plugging the keyboard*/
	if (!is_valid_packet(usb_packet))
	{
		event->type = MIDI_NONE;
		return;
	}

	switch (status_type(status))
	{
		case MIDI_TYPE_NOTE_ON:
			// MIDI spec: NoteOn with velocity 0 means NoteOff
			event->type = (event->data2 == 0) ? MIDI_NOTE_OFF : MIDI_NOTE_ON;
			break;
		case MIDI_TYPE_NOTE_OFF:
			event->type = MIDI_NOTE_OFF;
			break;
		case MIDI_TYPE_CC:
			event->type = MIDI_CC;
			break;
		default:
			event->type = MIDI_NONE;
			break;
	}
}
