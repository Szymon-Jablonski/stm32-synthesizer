/*
 * ui.h
 *
 *  Created on: Nov 22, 2026
 *      Author: sjablons
 */

#ifndef INC_UI_UI_H_
#define INC_UI_UI_H_

#include <stdbool.h>
#include "audio_engine.h"

/* OLED 128x64 (SSD1306 over SPI1): oscillator and filter in the header,
 * ADSR envelope on the left, LFO on the right. Pixel layout: see ui.c */
typedef struct {
	SynthParams shown;	// settings currently on the screen
	bool valid;			// false until the first frame is drawn
} Ui;

// Constructor - resets and clears the display (blocks ~120 ms in HAL_Delay)
void Ui_Init(Ui *ui);

// Methods
void Ui_Update(Ui *ui, const SynthParams *params);	// redraws only if params changed

#endif /* INC_UI_UI_H_ */
