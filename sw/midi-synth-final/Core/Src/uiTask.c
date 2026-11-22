/*
 * uiTask.c
 *
 *  Created on: Nov 22, 2026
 *      Author: sjablons
 */

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "audioTask.h"
#include "ui.h"

#define UI_REFRESH_PERIOD_MS	50u		// 20 Hz is enough for knob movements

/*** TASK ***/
void ui_task_entry(void *argument)
{
	(void)argument;
	Ui ui;

	// Here, not in main(): ssd1306_Init() waits with HAL_Delay
	Ui_Init(&ui);

	for (;;)
	{
		SynthParams params;
		AudioTask_GetParams(&params);
		Ui_Update(&ui, &params);

		// TODO: read encoder / buttons here
		vTaskDelay(pdMS_TO_TICKS(UI_REFRESH_PERIOD_MS));
	}
}
