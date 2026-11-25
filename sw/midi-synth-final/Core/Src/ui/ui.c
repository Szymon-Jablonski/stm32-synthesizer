/*
 * ui.c
 *
 *  Created on: Nov 22, 2026
 *      Author: sjablons
 */

#include "ui.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include <stdio.h>	// snprintf
#include <string.h>	// strlen
#include <math.h>	// sqrtf

/* Screen layout (y in pixels) */
#define WAVE_NAME_X			27u		// icon is 0...23; name max 4 chars * 7 px -> ends at x = 54
#define FILTER_Y			1u		// Font_6x8 in the 10 px header, roughly on the name's baseline
#define SEPARATOR_Y			11u
#define GRAPH_TOP			14u
#define GRAPH_BOTTOM		45u
#define LABEL_Y				48u
#define VALUE_Y				56u
#define COLUMN_WIDTH		32u		// 4 columns: A D S R

/* ADSR graph widths: A, D, R up to SEGMENT_MAX_WIDTH each, sustain fixed */
#define SEGMENT_MAX_WIDTH	35u
#define SUSTAIN_WIDTH		22u		// 3 * 35 + 22 = 127 -> fits in 128 px

#define WAVE_ICON_MAX_POINTS	9u

typedef struct {
	const char *name;
	SSD1306_VERTEX icon[WAVE_ICON_MAX_POINTS];	// polyline in a 24x10 px box at (0,0)
	uint8_t icon_points;
} WaveformInfo;

/* Indexed by OscType. Names max 4 chars - the right part of the header is the filter */
static const WaveformInfo waveforms[] = {
	[OSC_SINE]     = { "SINE", {{0,5}, {3,1}, {6,0}, {9,1}, {12,5}, {15,8}, {18,9}, {21,8}, {23,5}}, 9 },
	[OSC_SAW]      = { "SAW",  {{0,9}, {11,0}, {11,9}, {22,0}, {22,9}}, 5 },
	[OSC_SQUARE]   = { "SQR",  {{0,9}, {0,0}, {11,0}, {11,9}, {22,9}, {22,0}}, 6 },
	[OSC_TRIANGLE] = { "TRI",  {{0,9}, {11,0}, {22,9}}, 3 },
};

/* Indexed by FilterMode */
static const char *const filter_names[] = {
	[FILTER_LOWPASS]  = "LP",
	[FILTER_BANDPASS] = "BP",
	[FILTER_HIGHPASS] = "HP",
};

/*** PRIVATE FUNCTIONS ***/

static bool params_equal(const SynthParams *a, const SynthParams *b)
{
	return a->osc_type    == b->osc_type    &&
	       a->attack      == b->attack      &&
	       a->decay       == b->decay       &&
	       a->sustain     == b->sustain     &&
	       a->release     == b->release     &&
	       a->cutoff      == b->cutoff      &&
	       a->resonance   == b->resonance   &&
	       a->filter_mode == b->filter_mode;
}

/* Time -> segment width. sqrt undoes the quadratic CC curve,
 * so the width follows the knob position. */
static uint8_t time_to_width(float seconds)
{
	float x = sqrtf(seconds / ENV_CC_TIME_MAX_S);
	if (x > 1.0f)
		x = 1.0f;
	return 1u + (uint8_t)(x * (float)(SEGMENT_MAX_WIDTH - 1u));
}

/* "10ms", "999ms", "1.25s" - max 5 characters */
static void format_time(char *text, size_t size, float seconds)
{
	const unsigned long ms = (unsigned long)(seconds * 1000.0f + 0.5f);

	if (ms < 1000u)
		snprintf(text, size, "%lums", ms);
	else
		snprintf(text, size, "%lu.%02lus", ms / 1000u, (ms % 1000u) / 10u);
}

/* "20", "999", "1.2k", "12k" - max 4 characters (unit added by the caller) */
static void format_frequency(char *text, size_t size, float hz)
{
	const unsigned long rounded_hz = (unsigned long)(hz + 0.5f);
	const unsigned long tenths_khz = (rounded_hz + 50u) / 100u;

	if (rounded_hz < 1000u)
		snprintf(text, size, "%lu", rounded_hz);
	else if (tenths_khz < 100u)		// below 10.0k after rounding
		snprintf(text, size, "%lu.%luk", tenths_khz / 10u, tenths_khz % 10u);
	else
		snprintf(text, size, "%luk", (rounded_hz + 500u) / 1000u);
}

static void draw_waveform(OscType type)
{
	if ((unsigned)type >= sizeof(waveforms) / sizeof(waveforms[0]))
		return;

	const WaveformInfo *wave = &waveforms[type];
	ssd1306_Polyline(wave->icon, wave->icon_points, White);
	ssd1306_SetCursor(WAVE_NAME_X, 0);
	ssd1306_WriteString((char *)wave->name, Font_7x10, White);
}

/* Right-aligned in the header: "LP 1.2k 45%" - max 12 chars ("HP 1.2k 100%") * 6 px = 72 px
 * -> starts at x >= 56, right after the wave name (ends at x = 55). No "Hz" - no room for it. */
static void draw_filter(const SynthParams *params)
{
	char cutoff[12];	// 4 chars shown, extra room keeps -Wformat-truncation quiet
	char text[24];
	const char *mode = ((unsigned)params->filter_mode < FILTER_NUM_MODES) ? filter_names[params->filter_mode] : "??";

	format_frequency(cutoff, sizeof(cutoff), params->cutoff);
	snprintf(text, sizeof(text), "%s %s %u%%", mode, cutoff,
	         (unsigned)(params->resonance * 100.0f + 0.5f));

	const uint8_t width = (uint8_t)(strlen(text) * Font_6x8.width);
	ssd1306_SetCursor(SSD1306_WIDTH - width, FILTER_Y);
	ssd1306_WriteString(text, Font_6x8, White);
}

static void draw_envelope(const SynthParams *params)
{
	const float height = (float)(GRAPH_BOTTOM - GRAPH_TOP);
	const uint8_t sustain_y = GRAPH_BOTTOM - (uint8_t)(params->sustain * height + 0.5f);

	SSD1306_VERTEX points[5];
	points[0].x = 0;
	points[0].y = GRAPH_BOTTOM;
	points[1].x = points[0].x + time_to_width(params->attack);		// attack peak
	points[1].y = GRAPH_TOP;
	points[2].x = points[1].x + time_to_width(params->decay);		// decay end
	points[2].y = sustain_y;
	points[3].x = points[2].x + SUSTAIN_WIDTH;						// sustain end
	points[3].y = sustain_y;
	points[4].x = points[3].x + time_to_width(params->release);		// release end
	points[4].y = GRAPH_BOTTOM;

	ssd1306_Polyline(points, 5, White);
}

static void draw_values(const SynthParams *params)
{
	static const char *const labels[4] = { "A", "D", "S", "R" };
	char values[4][12];		// 5 chars shown, extra room keeps -Wformat-truncation quiet

	format_time(values[0], sizeof(values[0]), params->attack);
	format_time(values[1], sizeof(values[1]), params->decay);
	snprintf(values[2], sizeof(values[2]), "%u%%", (unsigned)(params->sustain * 100.0f + 0.5f));
	format_time(values[3], sizeof(values[3]), params->release);

	for (uint8_t i = 0; i < 4u; i++)
	{
		ssd1306_SetCursor(i * COLUMN_WIDTH, LABEL_Y);
		ssd1306_WriteString((char *)labels[i], Font_6x8, White);
		ssd1306_SetCursor(i * COLUMN_WIDTH, VALUE_Y);
		ssd1306_WriteString(values[i], Font_6x8, White);
	}
}

/*** PUBLIC API ***/

void Ui_Init(Ui *ui)
{
	ui->valid = false;
	ssd1306_Init();		// reset pulse + init sequence, clears the screen
}

void Ui_Update(Ui *ui, const SynthParams *params)
{
	if (ui->valid && params_equal(&ui->shown, params))
		return;

	ssd1306_Fill(Black);
	draw_waveform(params->osc_type);
	draw_filter(params);
	ssd1306_Line(0, SEPARATOR_Y, SSD1306_WIDTH - 1u, SEPARATOR_Y, White);
	draw_envelope(params);
	draw_values(params);
	ssd1306_UpdateScreen();		// ~1 KB over SPI, blocking (~2 ms at 5 Mbit/s)

	ui->shown = *params;
	ui->valid = true;
}
