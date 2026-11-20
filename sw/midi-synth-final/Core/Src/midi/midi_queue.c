/*
 * midi_queue.c
 *
 *  Created on: Nov 20, 2026
 *      Author: sjablons
 */

#include "midi_queue.h"
#include "FreeRTOS.h"
#include "queue.h"

/* Static allocation -> no heap use */
static StaticQueue_t queue_buffer;
static uint8_t queue_storage[MIDI_QUEUE_LENGTH * sizeof(MidiEvent)];
static QueueHandle_t queue_handle;

/*** PUBLIC API ***/
void MidiQueue_Init(void)
{
	queue_handle = xQueueCreateStatic(MIDI_QUEUE_LENGTH, sizeof(MidiEvent), queue_storage, &queue_buffer);
}

void MidiQueue_Push(const MidiEvent *event)
{
	xQueueSend(queue_handle, event, 0); // timeout 0: never block the USB stack
}

bool MidiQueue_Pop(MidiEvent *event)
{
	return xQueueReceive(queue_handle, event, 0) == pdPASS; // timeout 0: never block audio
}
