/*
 * ui.c
 *
 *  Created on: Nov 22, 2026
 *      Author: sjablons
 *
 *  Screen layout, OLED 128x64:
 *    [wave icon] WAVE    LP 1.2k 45%    <- filter: mode, cutoff (Hz), resonance
 *    -------------------------------
 *    ADSR     | [LFO] icon TREM         <- tag filled = LFO active, outlined = off
 *    envelope | ~shape~    5.00Hz       <- LFO shape and rate
 *    shape    | [####    ]    50%       <- LFO depth
 *    A     D     S     R
 *    10ms  200ms 70%   300ms
 */

#include "ui.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include "profiler.h"
#include <stdio.h>	// snprintf
#include <string.h>	// strlen
#include <math.h>	// sqrtf

/* Screen layout (pixels) */
#define WAVE_NAME_X			27u		// icon is 0...23; name max 4 chars * 7 px -> ends at x = 54
#define FILTER_Y			1u		// Font_6x8 in the 10 px header, roughly on the name's baseline
#define SEPARATOR_Y			11u
#define DIVIDER_X			63u		// vertical line: envelope on the left, LFO on the right
#define GRAPH_TOP			14u
#define GRAPH_BOTTOM		41u
#define LABEL_Y				46u
#define VALUE_Y				55u
#define COLUMN_WIDTH		32u		// 4 columns: A D S R

/* ADSR graph widths: A, D, R up to SEGMENT_MAX_WIDTH each, sustain fixed */
#define SEGMENT_MAX_WIDTH	16u
#define SUSTAIN_WIDTH		13u		// 3 * 16 + 13 = 61 -> ends left of DIVIDER_X

/* LFO panel, right of DIVIDER_X (x = 66...127) */
#define LFO_X				66u
#define LFO_TITLE_Y			13u		// "LFO" tag, target icon and name
#define LFO_WAVE_Y			24u		// shape icon and rate
#define LFO_DEPTH_Y			36u		// depth bar and percent
#define LFO_TAG_WIDTH		20u		// "LFO" = 3 * 6 px + 1 px margin on each side
#define LFO_TARGET_ICON_X	88u		// right of the tag, left of the target name (x >= 104)
#define LFO_BAR_WIDTH		36u		// x = 66...101, percent "100%" at x >= 104

#define ICON_MAX_POINTS		9u
#define ARRAY_SIZE(a)		(sizeof(a) / sizeof((a)[0]))

/* Name + polyline icon (coordinates relative to the icon box) */
typedef struct {
	const char *name;
	SSD1306_VERTEX icon[ICON_MAX_POINTS];
	uint8_t icon_points;
} IconInfo;

/* Indexed by OscType. Icons in a 24x10 px box.
 * Names max 4 chars - the right part of the header is the filter */
static const IconInfo waveforms[] = {
	[OSC_SINE]     = { "SINE", {{0,5}, {3,1}, {6,0}, {9,1}, {12,5}, {15,8}, {18,9}, {21,8}, {23,5}}, 9 },
	[OSC_SAW]      = { "SAW",  {{0,9}, {11,0}, {11,9}, {22,0}, {22,9}}, 5 },
	[OSC_SQUARE]   = { "SQR",  {{0,9}, {0,0}, {11,0}, {11,9}, {22,9}, {22,0}}, 6 },
	[OSC_TRIANGLE] = { "TRI",  {{0,9}, {11,0}, {22,9}}, 3 },
};

/* Indexed by LfoShape: the LFO reuses the oscillator icons */
static const OscType lfo_shape_icons[] = {
	[LFO_SINE]     = OSC_SINE,
	[LFO_SAW]      = OSC_SAW,
	[LFO_SQUARE]   = OSC_SQUARE,
	[LFO_TRIANGLE] = OSC_TRIANGLE,
};

/* Indexed by LfoTarget. Icons in an 11x8 px box, names max 4 chars */
static const IconInfo lfo_targets[] = {
	[LFO_OFF]     = { "OFF",  {{0,0}}, 0 },
	[LFO_TREMOLO] = { "TREM", {{0,7}, {10,1}, {10,7}, {0,7}}, 4 },						// volume wedge
	[LFO_VIBRATO] = { "VIB",  {{0,6}, {2,2}, {4,6}, {6,2}, {8,6}, {10,2}}, 6 },		// wavy line = vibrato mark in sheet music
	[LFO_FILTER]  = { "FILT", {{0,2}, {5,2}, {7,3}, {9,5}, {10,7}}, 5 },				// low-pass response curve
};

/* Indexed by FilterMode */
static const char *const filter_names[] = {
	[FILTER_LOWPASS]  = "LP",
	[FILTER_BANDPASS] = "BP",
	[FILTER_HIGHPASS] = "HP",
};

/* Timing measurements - global (not static), so Live Expressions can show them.
 * uiTask has low priority: audio/MIDI preemption is included in these times. */
Profiler prof_ui_draw;		// drawing the frame into the RAM buffer
Profiler prof_ui_send;		// ssd1306_UpdateScreen(): 1 KB over SPI (blocking)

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
	       a->filter_mode == b->filter_mode &&
	       a->lfo_shape   == b->lfo_shape   &&
	       a->lfo_target  == b->lfo_target  &&
	       a->lfo_rate    == b->lfo_rate    &&
	       a->lfo_depth   == b->lfo_depth;
}

/* Icon polyline drawn with its box corner at (x, y) */
static void draw_icon(const IconInfo *info, uint8_t x, uint8_t y)
{
	SSD1306_VERTEX shifted[ICON_MAX_POINTS];

	for (uint8_t i = 0; i < info->icon_points; i++)
	{
		shifted[i].x = info->icon[i].x + x;
		shifted[i].y = info->icon[i].y + y;
	}
	ssd1306_Polyline(shifted, info->icon_points, White);
}

/* Font_6x8 text ending at the right edge of the screen */
static void draw_text_right(const char *text, uint8_t y)
{
	const uint8_t width = (uint8_t)(strlen(text) * Font_6x8.width);

	ssd1306_SetCursor(SSD1306_WIDTH - width, y);
	ssd1306_WriteString((char *)text, Font_6x8, White);	// the driver takes char *, it does not modify the text
}

/* 0...1 -> 0...100 %, rounded */
static unsigned to_percent(float x)
{
	return (unsigned)(x * 100.0f + 0.5f);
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

/* "0.10Hz", "5.00Hz", "12.5Hz" - max 6 characters */
static void format_rate(char *text, size_t size, float hz)
{
	const unsigned long centi_hz = (unsigned long)(hz * 100.0f + 0.5f);
	const unsigned long deci_hz = (centi_hz + 5u) / 10u;

	if (centi_hz < 1000u)
		snprintf(text, size, "%lu.%02luHz", centi_hz / 100u, centi_hz % 100u);
	else
		snprintf(text, size, "%lu.%luHz", deci_hz / 10u, deci_hz % 10u);
}

static void draw_waveform(OscType type)
{
	if ((unsigned)type >= ARRAY_SIZE(waveforms))
		return;

	draw_icon(&waveforms[type], 0, 0);
	ssd1306_SetCursor(WAVE_NAME_X, 0);
	ssd1306_WriteString((char *)waveforms[type].name, Font_7x10, White);
}

/* Right-aligned in the header: "LP 1.2k 45%" - max 12 chars ("HP 1.2k 100%") * 6 px = 72 px
 * -> starts at x >= 56, right after the wave name (ends at x = 54). No "Hz" - no room for it. */
static void draw_filter(const SynthParams *params)
{
	char cutoff[12];	// 4 chars shown, extra room keeps -Wformat-truncation quiet
	char text[24];
	const char *mode = ((unsigned)params->filter_mode < ARRAY_SIZE(filter_names)) ? filter_names[params->filter_mode] : "??";

	format_frequency(cutoff, sizeof(cutoff), params->cutoff);
	snprintf(text, sizeof(text), "%s %s %u%%", mode, cutoff, to_percent(params->resonance));
	draw_text_right(text, FILTER_Y);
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

/* "LFO" tag (filled = active, outlined = off), target icon and name */
static void draw_lfo_title(LfoTarget target)
{
	const bool active = (target != LFO_OFF);

	if (active)
		ssd1306_FillRectangle(LFO_X, LFO_TITLE_Y, LFO_X + LFO_TAG_WIDTH - 1u, LFO_TITLE_Y + 9u, White);
	else
		ssd1306_DrawRectangle(LFO_X, LFO_TITLE_Y, LFO_X + LFO_TAG_WIDTH - 1u, LFO_TITLE_Y + 9u, White);
	ssd1306_SetCursor(LFO_X + 1u, LFO_TITLE_Y + 1u);
	ssd1306_WriteString("LFO", Font_6x8, active ? Black : White);

	if ((unsigned)target < ARRAY_SIZE(lfo_targets))
	{
		draw_icon(&lfo_targets[target], LFO_TARGET_ICON_X, LFO_TITLE_Y + 1u);
		draw_text_right(lfo_targets[target].name, LFO_TITLE_Y + 1u);
	}
}

/* Shape icon and rate */
static void draw_lfo_shape(LfoShape shape, float rate_hz)
{
	char rate[16];		// 6 chars shown, extra room keeps -Wformat-truncation quiet

	if ((unsigned)shape < ARRAY_SIZE(lfo_shape_icons))
		draw_icon(&waveforms[lfo_shape_icons[shape]], LFO_X, LFO_WAVE_Y);
	format_rate(rate, sizeof(rate), rate_hz);
	draw_text_right(rate, LFO_WAVE_Y + 1u);
}

/* Depth bar and percent */
static void draw_lfo_depth(float depth)
{
	char percent[12];	// 4 chars shown
	const uint8_t fill = (uint8_t)(depth * (float)(LFO_BAR_WIDTH - 1u) + 0.5f);

	ssd1306_DrawRectangle(LFO_X, LFO_DEPTH_Y, LFO_X + LFO_BAR_WIDTH - 1u, LFO_DEPTH_Y + 5u, White);
	ssd1306_FillRectangle(LFO_X, LFO_DEPTH_Y, LFO_X + fill, LFO_DEPTH_Y + 5u, White);
	snprintf(percent, sizeof(percent), "%u%%", to_percent(depth));
	draw_text_right(percent, LFO_DEPTH_Y - 1u);
}

static void draw_values(const SynthParams *params)
{
	static const char *const labels[4] = { "A", "D", "S", "R" };
	char values[4][12];		// 5 chars shown, extra room keeps -Wformat-truncation quiet

	format_time(values[0], sizeof(values[0]), params->attack);
	format_time(values[1], sizeof(values[1]), params->decay);
	snprintf(values[2], sizeof(values[2]), "%u%%", to_percent(params->sustain));
	format_time(values[3], sizeof(values[3]), params->release);

	for (uint8_t i = 0; i < 4u; i++)
	{
		ssd1306_SetCursor(i * COLUMN_WIDTH, LABEL_Y);
		ssd1306_WriteString((char *)labels[i], Font_6x8, White);
		ssd1306_SetCursor(i * COLUMN_WIDTH, VALUE_Y);
		ssd1306_WriteString(values[i], Font_6x8, White);
	}
}

/* Whole frame into the RAM buffer (sent to the display by ssd1306_UpdateScreen) */
static void draw_frame(const SynthParams *params)
{
	ssd1306_Fill(Black);

	/* Header */
	draw_waveform(params->osc_type);
	draw_filter(params);
	ssd1306_Line(0, SEPARATOR_Y, SSD1306_WIDTH - 1u, SEPARATOR_Y, White);

	/* Envelope | LFO */
	ssd1306_Line(DIVIDER_X, SEPARATOR_Y + 2u, DIVIDER_X, GRAPH_BOTTOM + 1u, White);
	draw_envelope(params);
	draw_lfo_title(params->lfo_target);
	draw_lfo_shape(params->lfo_shape, params->lfo_rate);
	draw_lfo_depth(params->lfo_depth);

	/* ADSR values */
	draw_values(params);
}

/*** PUBLIC API ***/

void Ui_Init(Ui *ui)
{
	ui->valid = false;
	Profiler_Init(&prof_ui_draw);
	Profiler_Init(&prof_ui_send);
	ssd1306_Init();		// reset pulse + init sequence, clears the screen
}

void Ui_Update(Ui *ui, const SynthParams *params)
{
	if (ui->valid && params_equal(&ui->shown, params))
		return;

	Profiler_Start(&prof_ui_draw);
	draw_frame(params);
	Profiler_Stop(&prof_ui_draw);

	Profiler_Start(&prof_ui_send);
	ssd1306_UpdateScreen();		// ~1 KB over SPI, blocking (~2 ms at 5 Mbit/s)
	Profiler_Stop(&prof_ui_send);

	ui->shown = *params;
	ui->valid = true;
}
