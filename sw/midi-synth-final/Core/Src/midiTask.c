/*
 * midiTask.c
 *
 *  Created on: Nov 20, 2026
 *      Author: sjablons
 */

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "tusb.h"
#include "midi_event.h"
#include "midi_queue.h"

#define USB_MIDI_PACKET_SIZE	4u		// [cable|CIN] [status] [data1] [data2]
#define USB_MIDI_RX_BUFFER_SIZE	64u		// one Full-Speed bulk transfer = 16 USB-MIDI packets

/*** PRIVATE FUNCTIONS ***/

/* USB clock, voltage detector and OTG_HS IRQ - the CubeMX MSP code.
 * HAL_HCD_Init() is not used: TinyUSB drives the USB core itself. */
static void usb_hw_init(void)
{
	HCD_HandleTypeDef hcd = { .Instance = USB_OTG_HS };
	HAL_HCD_MspInit(&hcd);
}

static void handle_usb_packet(const uint8_t usb_packet[4])
{
	MidiEvent event;
	MidiEvent_Parse(&event, usb_packet);

	if (event.type != MIDI_NONE)
		MidiQueue_Push(&event);
}

/*** TASK ***/

void midi_task_entry(void *argument)
{
	(void)argument;

	// Here, not in main(): the USB IRQ must not fire before tusb_init()
	usb_hw_init();

	const tusb_rhport_init_t host_init = {
		.role  = TUSB_ROLE_HOST,
		.speed = TUSB_SPEED_AUTO,	// internal PHY -> Full Speed
	};
	tusb_init(BOARD_TUH_RHPORT, &host_init);

	for (;;)
	{
		/* Sleeps until the OTG_HS IRQ queues a USB event.
		 * Enumeration and all tuh_*_cb() callbacks below run inside this call. */
		tuh_task();
	}
}

/*** TinyUSB CALLBACKS (midiTask context) ***/

/* Data from the keyboard arrived: read all packets and parse each one */
void tuh_midi_rx_cb(uint8_t idx, uint32_t xferred_bytes)
{
	(void)xferred_bytes;
	uint8_t rx_buffer[USB_MIDI_RX_BUFFER_SIZE];
	uint32_t length;

	// Read until empty; returns whole 4-byte packets only
	while ((length = tuh_midi_packet_read_n(idx, rx_buffer, sizeof(rx_buffer))) > 0)
	{
		for (uint32_t i = 0; i < length; i += USB_MIDI_PACKET_SIZE)
			handle_usb_packet(&rx_buffer[i]);
	}
}

void tuh_midi_umount_cb(uint8_t idx)
{
	(void)idx;

	// Note Offs of held keys will never arrive -> release everything
	const MidiEvent event = { .type = MIDI_ALL_NOTES_OFF };
	MidiQueue_Push(&event);
}

/* Keyboard unplugged: TinyUSB frees its channels only in software. Flush the
 * USB core FIFOs and halt all channels, as ST's host stack does on disconnect,
 * so the next enumeration starts on a clean core. */
void tuh_umount_cb(uint8_t daddr)
{
	(void)daddr;
	USB_StopHost(USB_OTG_HS);	// TODO: replace with the TinyUSB-only fix once tested on hardware
}
