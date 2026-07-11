#include "core.h"
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <time.h>

#define FONT_SIZE 5

// binary representation of needed letters
static const int Font_S[FONT_SIZE] = { 0b11111, 0b10000, 0b11111, 0b00001, 0b11111 };
static const int Font_I[FONT_SIZE] = { 0b01110, 0b00100, 0b00100, 0b00100, 0b01110 };
static const int Font_N[FONT_SIZE] = { 0b10001, 0b11001, 0b10101, 0b10011, 0b10001 };
static const int Font_E[FONT_SIZE] = { 0b11111, 0b10000, 0b11111, 0b10000, 0b11111 };
static const int Font_Q[FONT_SIZE] = { 0b01110, 0b10001, 0b10001, 0b10110, 0b01101 };
static const int Font_R[FONT_SIZE] = { 0b11110, 0b10001, 0b11110, 0b10100, 0b10001 };
static const int Font_A[FONT_SIZE] = { 0b01110, 0b10001, 0b11111, 0b10001, 0b10001 };
static const int Font_W[FONT_SIZE] = { 0b10001, 0b10001, 0b10101, 0b10101, 0b01010 };
static const int Font_F[FONT_SIZE] = { 0b11111, 0b10000, 0b11110, 0b10000, 0b10000 };
static const int Font_L[FONT_SIZE] = { 0b10000, 0b10000, 0b10000, 0b10000, 0b11111 };
static const int Font_T[FONT_SIZE] = { 0b11111, 0b00100, 0b00100, 0b00100, 0b00100 };
static const int Font_P[FONT_SIZE] = { 0b11110, 0b10001, 0b11110, 0b10000, 0b10000 };
static const int Font_K[FONT_SIZE] = { 0b10001, 0b10010, 0b11100, 0b10010, 0b10001 };
static const int Font_H[FONT_SIZE] = { 0b10001, 0b10001, 0b11111, 0b10001, 0b10001 };
static const int Font_D[FONT_SIZE] = { 0b11110, 0b10001, 0b10001, 0b10001, 0b11110 };
static const int Font_Y[FONT_SIZE] = { 0b10001, 0b10001, 0b01110, 0b00100, 0b00100 };
static const int Font_O[FONT_SIZE] = { 0b01110, 0b10001, 0b10001, 0b10001, 0b01110 };


static int IntAbs(int value) {
	return (value < 0) ? -value : value;
}

static void DrawPixel(OffscreenBuffer *buffer, int x, int y, uint32_t color)
{
	if (x >= 0 && x < buffer->width && y >= 0 && y < buffer->height) {
		buffer->memory[y * buffer->width + x] = color;
	}
}

static void DrawChar(OffscreenBuffer *buffer, int start_x, int start_y, const int bitmap[5], uint32_t color, int scale)
{
	for (int row = 0; row < FONT_SIZE; ++row) {
		int row_data = bitmap[row];
		for (int col = 0; col < FONT_SIZE; ++col) {
			int bit_shift = FONT_SIZE - 1 - col;
			if ((row_data >> bit_shift) & 1) {
				for (int sy = 0; sy < scale; ++sy) {
					for (int sx = 0; sx < scale; ++sx) {
						int draw_x = start_x + (col * scale) + sx;
						int draw_y = start_y + (row * scale) + sy;
						DrawPixel(buffer, draw_x, draw_y, color);
					}
				}
			}
		}
	}
}

static void GenerateSinePreset(AppState *state)
{
	for (int n = 0; n < WAVE_SAMPLE_COUNT; ++n) {
		float t = (float)n / (float)WAVE_SAMPLE_COUNT;
		state->wave_samples[n] = sinf(t * 2.0f * 3.14159265f);
	}
}

static void GenerateSquarePreset(AppState *state)
{
	for (int n = 0; n < WAVE_SAMPLE_COUNT; ++n) {
		state->wave_samples[n] = (n < WAVE_SAMPLE_COUNT / 2) ? 1.0f : -1.0f;
	}
}

static void GenerateSawtoothPreset(AppState *state)
{
	for (int n = 0; n < WAVE_SAMPLE_COUNT; ++n) {
		float t = (float)n / (float)WAVE_SAMPLE_COUNT;
		state->wave_samples[n] = -1.0f + (2.0f * t);
	}
}

static void GenerateFlatPreset(AppState *state)
{
	for (int n = 0; n < WAVE_SAMPLE_COUNT; ++n) {
		state->wave_samples[n] = 0.0f;
	}
}

static void ApplySpikesToSelection(AppState *state, float intensity)
{
	if (state->selection_start_idx < 0 || state->selection_end_idx < 0) {
		return;
	}
	int start = state->selection_start_idx;
	int end = state->selection_end_idx;

	int left = (start < end) ? start : end;
	int right = (start > end) ? start : end;

	for (int n = left; n <= right; ++n) {
		float target_val = 0.0f;
		if (n % 8 == 0) {
			target_val = 1.0f;
		} else if (n % 8 == 4) {
			target_val = -1.0f;
		} else {
			target_val = 0.0f;
		}
		state->wave_samples[n] += (target_val - state->wave_samples[n]) * intensity;
	}
}

static void ApplySquareToSelection(AppState *state, float intensity)
{
	int start = state->selection_start_idx;
	int end = state->selection_end_idx;
	if (start < 0 || end < 0 || start >= WAVE_SAMPLE_COUNT || end >= WAVE_SAMPLE_COUNT) {
		return;
	}

	int left = (start < end) ? start : end;
	int right = (start > end) ? start : end;

	for (int n = left; n <= right; ++n) {
		float target_val = (state->wave_samples[n] >= 0.0f) ? 1.0f : -1.0f;

		state->wave_samples[n] += (target_val - state->wave_samples[n]) * intensity;
	}
}

static void ExportWaveformToDisk(AppState *state)
{
	time_t timestamp = time(NULL);
	struct tm utc_time;
	gmtime_r(&timestamp, &utc_time);
	char time_buffer[32];
	strftime(time_buffer, sizeof(time_buffer), "%Y_%m_%dT%H_%M_%SZ.wav", &utc_time);

	char filename[128];
	snprintf(filename, sizeof(filename), "synth_output_%s", time_buffer);
	FILE *file = fopen(filename, "wb");
	if (!file) {
		perror("fopen");
		return;
	}

	int sample_rate = 44100;
	int duration_seconds = 1;
	int total_audio_samples = sample_rate * duration_seconds;
	int bytes_per_sample = sizeof(float);

	int sub_chunk1_size = 16;
	int audio_format = 3;
	int num_channels = 1;

	int byte_rate = sample_rate * num_channels * bytes_per_sample;
	int block_align = num_channels * bytes_per_sample;
	int bits_per_sample = bytes_per_sample * 8;

	int data_chunk_size = total_audio_samples * num_channels * bytes_per_sample;
	int riff_chunk_size = 4 + (8 + sub_chunk1_size) + (8 + data_chunk_size);

	fwrite("RIFF", 1, 4, file);
	fwrite(&riff_chunk_size, 4, 1, file);
	fwrite("WAVE", 1, 4, file);

	fwrite("fmt ", 1, 4, file);
	fwrite(&sub_chunk1_size, 4, 1, file);
	fwrite(&audio_format, 2, 1, file);
	fwrite(&num_channels, 2, 1, file);
	fwrite(&sample_rate, 4, 1, file);
	fwrite(&byte_rate, 4, 1, file);
	fwrite(&block_align, 2, 1, file);
	fwrite(&bits_per_sample, 2, 1, file);

	fwrite("data", 1, 4, file);
	fwrite(&data_chunk_size, 4, 1, file);

	float playback_index = 0.0f;
	float tone_frequency = state->frequency;

	for (int n = 0; n < total_audio_samples; ++n) {
		int index_left = (int)playback_index;
		int index_right = (index_left + 1) % WAVE_SAMPLE_COUNT;
		float fraction = playback_index - (float)index_left;

		float sample_a = state->wave_samples[index_left];
		float sample_b = state->wave_samples[index_right];

		float final_sample = sample_a + (sample_b - sample_a) * fraction;

		final_sample *= 0.3f;

		fwrite(&final_sample, sizeof(float), 1, file);

		float index_step = ((float)WAVE_SAMPLE_COUNT * tone_frequency) / (float)sample_rate;
		playback_index += index_step;
		if (playback_index >= (float)WAVE_SAMPLE_COUNT) {
			playback_index -= (float)WAVE_SAMPLE_COUNT;
		}
	}

	fclose(file);
	printf("Successfully exported wave file to disk: '%s'\n", filename);
}

void DrawLine(OffscreenBuffer *buffer, int x0, int y0, int x1, int y1, uint32_t color)
{
	// distances
	int dx = IntAbs(x1 - x0);
	int dy = IntAbs(y1 - y0);

	// step directions; 1 = step right; -1 = step left
	int sx = (x0 < x1) ? 1 : -1;
	int sy = (y0 < y1) ? 1 : -1;

	// error accumulator
	int err = dx - dy;

	while (true) {
		DrawPixel(buffer, x0, y0, color);

		if (x0 == x1 && y0 == y1) {
			break;
		}

		int e2 = 2 * err;
		if (e2 > -dy) {
			err -= dy;
			x0 += sx; // take a horizontal step
		}
		if (e2 < dx) {
			err += dx;
			y0 += sy; // take a vertical step
		}
	}
}


void ClearScreen(OffscreenBuffer *buffer, uint32_t color) {
	int total_pixels = buffer->width * buffer->height;

	for (int n = 0; n < total_pixels; ++n) {
		buffer->memory[n] = color;
	}
}

void DrawRectangle(OffscreenBuffer *buffer, int min_x, int min_y, int max_x, int max_y, uint32_t color)
{
	if (min_x < 0) {
		min_x = 0;
	}

	if (min_y < 0) {
		min_y = 0;
	}

	if (max_x > buffer->width) {
		max_x = buffer->width;
	}

	if (max_y > buffer->height) {
		max_y = buffer->height;
	}

	for (int y = min_y; y < max_y; ++y) {
		for (int x = min_x; x < max_x; ++x) {
			buffer->memory[y * buffer->width + x] = color;
		}
	}
}

static bool IsMouseOver(MouseInput *mouse, int min_x, int min_y, int max_x, int max_y)
{
	return (mouse->x >= min_x && mouse->x < max_x &&
		mouse->y >= min_y && mouse->y < max_y);
}

static void InitializeDefaultWave(AppState *state)
{
	for (int n = 0; n < WAVE_SAMPLE_COUNT; ++n) {
		float t = (float)n / (float)WAVE_SAMPLE_COUNT;
		state->wave_samples[n] = sinf(t * 2.0f * 3.14159265f);
	}
}

void AppUpdateAndRender(OffscreenBuffer *buffer, AppInput *input, AppState *state)
{
	static bool variables_initialized = false;
	if (!variables_initialized) {
		InitializeDefaultWave(state);
		variables_initialized = true;
	}

	int workspace_min_x = 50;
	int workspace_max_x = 750;
	int workspace_center_y = 250;
	int max_amplitude_pixels = 100;
	int top = workspace_center_y - max_amplitude_pixels;
	int bottom = workspace_center_y + max_amplitude_pixels;

	if (IsMouseOver(&input->mouse, workspace_min_x, top, workspace_max_x, bottom)) {
		if (input->mouse.left_button.is_down) {
			int center_sample_idx = input->mouse.x - workspace_min_x;

			float target_amplitude = (float)(workspace_center_y - input->mouse.y) / (float)max_amplitude_pixels;
			if (target_amplitude > 1.0f) {
				target_amplitude = 1.0f;
			}
			if (target_amplitude < -1.0f) {
				target_amplitude = -1.0f;
			}

			int drag_radius = 35;

			int start_idx = center_sample_idx - drag_radius;
			int end_idx = center_sample_idx + drag_radius;

			if (start_idx < 0) {
				start_idx = 0;
			}
			if (end_idx >= WAVE_SAMPLE_COUNT) {
				end_idx = WAVE_SAMPLE_COUNT - 1;
			}

			for (int n = start_idx; n <= end_idx; ++n) {
				int distance = IntAbs(n - center_sample_idx);
				float influence = 1.0f - ((float) distance / (float)drag_radius);
				state->wave_samples[n] += (target_amplitude - state->wave_samples[n]) * influence;
			}
		}

		if (input->mouse.right_button.transitioned_this_frame && input->mouse.right_button.is_down) {
			state->is_selecting = true;
			state->selection_start_idx = input->mouse.x - workspace_min_x;
			state->selection_end_idx = state->selection_start_idx;
		}

		if (state->is_selecting && input->mouse.right_button.is_down) {
			state->selection_end_idx = input->mouse.x - workspace_min_x;
			if (state->selection_end_idx < 0) {
				state->selection_end_idx = 0;
			}

			if (state->selection_end_idx >= WAVE_SAMPLE_COUNT) {
				state->selection_end_idx = WAVE_SAMPLE_COUNT - 1;
			}
		}
	}

	if (input->mouse.left_button.transitioned_this_frame && input->mouse.left_button.is_down) {
		if (IsMouseOver(&input->mouse, workspace_min_x, top, workspace_max_x, bottom)) {
			state->is_selecting = false;
			state->selection_start_idx = -1;
			state->selection_end_idx = -1;
		}
	}


	ClearScreen(buffer, 0xFF1A1A1A); // dark grey

	// workspace background
	DrawRectangle(buffer, workspace_min_x, top, workspace_max_x, bottom, 0xFF2A2A2A);

	int grid_y_center = workspace_center_y;
	int grid_y_top_qtr = workspace_center_y - (max_amplitude_pixels / 2);
	int grid_y_bot_qtr = workspace_center_y + (max_amplitude_pixels / 2);

	for (int x = workspace_min_x; x < workspace_max_x; ++x) {
		if (x % 6 < 4) {
			DrawPixel(buffer, x, grid_y_center, 0xFF3D3D3D);
		}

		if (x % 8 == 0) {
			DrawPixel(buffer, x, grid_y_top_qtr, 0xFF2A2A2A);
			DrawPixel(buffer, x, grid_y_bot_qtr, 0xFF2A2A2A);
		}
	}

	int divider_y = 425;
	for (int n = 0; n < buffer->width; ++n) {
		DrawPixel(buffer, n, divider_y, 0xFF3A3A3A);
	}

	if (state->selection_start_idx != -1 && state->selection_end_idx != -1) {
		int start = state->selection_start_idx;
		int end = state->selection_end_idx;

		int sel_left = (start < end) ? start : end;
	        int sel_right = (start > end) ? start : end;

		int highlight_x0 = workspace_min_x + sel_left;
		int highlight_x1 = workspace_min_x + sel_right;

		DrawRectangle(buffer, highlight_x0, top, highlight_x1, bottom, 0xFF223355);
	}

	// center reference line
	for (int x = workspace_min_x; x < workspace_max_x; x += 4) {
		DrawPixel(buffer, x, workspace_center_y, 0xFF333333);
	}

	int prev_x = workspace_min_x;
	int prev_y = workspace_center_y + (int)(state->wave_samples[0] * max_amplitude_pixels);

	for (int x = 1; x < WAVE_SAMPLE_COUNT; ++x) {
		int current_x = workspace_min_x + x;
		int current_y = workspace_center_y - (int)(state->wave_samples[x] * max_amplitude_pixels);
		DrawLine(buffer, prev_x, prev_y, current_x, current_y, 0xFF00FF00);

		prev_x = current_x;
		prev_y = current_y;
	}

	if (state->is_playing) {
		int cursor_offset_x = (int)state->playback_index;
		int cursor_x = workspace_min_x + cursor_offset_x;

		int cursor_y_top = top;
		int cursor_y_bottom = bottom;

		for (int y = cursor_y_top; y < cursor_y_bottom; ++y) {
			DrawPixel(buffer, cursor_x, y, 0xFFFFD700);
		}
	}

	int btn_y_min = 450;
	int btn_y_max = 500;
	int btn_width = 75;
	int spacing = 10;

	int b1_x0 = 50;
	int b1_x1 = b1_x0 + btn_width;

	int b2_x0 = b1_x1 + spacing;
	int b2_x1 = b2_x0 + btn_width;

	int b3_x0 = b2_x1 + spacing;
	int b3_x1 = b3_x0 + btn_width;

	int b4_x0 = b3_x1 + spacing;
	int b4_x1 = b4_x0 + btn_width;

	int b5_x0 = b4_x1 + spacing;
	int b5_x1 = b5_x0 + btn_width;

	int b6_x0 = b5_x1 + spacing;
	int b6_x1 = b6_x0 + btn_width;

	int play_x0 = 650;
	int play_x1 = 750;

	uint32_t btn1_color = 0xFF444444;

	if (IsMouseOver(&input->mouse, b1_x0, btn_y_min, b1_x1, btn_y_max)) {
		btn1_color = input->mouse.left_button.is_down ? 0xFF888888 : 0xFF666666;
		if (input->mouse.left_button.transitioned_this_frame && input->mouse.left_button.is_down) {
			GenerateSinePreset(state);
		}
	}

	uint32_t btn2_color = 0xFF444444;

	if (IsMouseOver(&input->mouse, b2_x0, btn_y_min, b2_x1, btn_y_max)) {
		btn2_color = input->mouse.left_button.is_down ? 0xFF888888 : 0xFF666666;
		if (input->mouse.left_button.transitioned_this_frame && input->mouse.left_button.is_down) {
			GenerateSquarePreset(state);
		}

	}

	uint32_t btn3_color = 0xFF444444;
	if (IsMouseOver(&input->mouse, b3_x0, btn_y_min, b3_x1, btn_y_max)) {
		btn3_color = input->mouse.left_button.is_down ? 0xFF888888 : 0xFF666666;
		if (input->mouse.left_button.transitioned_this_frame && input->mouse.left_button.is_down) {
			GenerateSawtoothPreset(state);
		}
	}

	uint32_t btn4_color = 0xFF444444;
	if (IsMouseOver(&input->mouse, b4_x0, btn_y_min, b4_x1, btn_y_max)) {
		btn4_color = input->mouse.left_button.is_down ? 0xFF888888 : 0xFF666666;
		if (input->mouse.left_button.transitioned_this_frame && input->mouse.left_button.is_down) {
			GenerateFlatPreset(state);
		}
	}

	uint32_t btn5_color = 0xFF553355;
	if (IsMouseOver(&input->mouse, b5_x0, btn_y_min, b5_x1, btn_y_max)) {
		btn5_color = input->mouse.left_button.is_down ? 0xFF995599 : 0xFF774477;
		if (input->mouse.left_button.transitioned_this_frame && input->mouse.left_button.is_down) {
			float intensity = (float)(btn_y_max - input->mouse.y) / (float)(btn_y_max - btn_y_min);
			ApplySpikesToSelection(state, intensity);
		}
	}

	uint32_t btn6_color = 0xFF553355;
	if (IsMouseOver(&input->mouse, b6_x0, btn_y_min, b6_x1, btn_y_max)) {
		btn6_color = input->mouse.left_button.is_down ? 0xFF995599 : 0xFF774477;
		if (input->mouse.left_button.transitioned_this_frame && input->mouse.left_button.is_down) {
			float intensity = (float)(btn_y_max - input->mouse.y) / (float)(btn_y_max - btn_y_min);
			ApplySquareToSelection(state, intensity);
		}
	}

	uint32_t play_btn_color = 0xFF00AA00;

	if (IsMouseOver(&input->mouse, play_x0, btn_y_min, play_x1, btn_y_max)) {
		if (state->is_playing) {
			play_btn_color = input->mouse.left_button.is_down ? 0xFFFF3333 : 0xFFFF0000;
		} else {
			play_btn_color = input->mouse.left_button.is_down ? 0xFF00FF00 : 0xFF00CC00;
		}

		if (input->mouse.left_button.transitioned_this_frame && input->mouse.left_button.is_down) {
			state->is_playing = !state->is_playing;
		}
	} else {
		play_btn_color = state->is_playing ? 0xFFCC0000 : 0xFF00AA00;
	}

	// button layout
	DrawRectangle(buffer, b1_x0, btn_y_min, b1_x1, btn_y_max, btn1_color);
	DrawRectangle(buffer, b2_x0, btn_y_min, b2_x1, btn_y_max, btn2_color);
	DrawRectangle(buffer, b3_x0, btn_y_min, b3_x1, btn_y_max, btn3_color);
	DrawRectangle(buffer, b4_x0, btn_y_min, b4_x1, btn_y_max, btn4_color);
	DrawRectangle(buffer, b5_x0, btn_y_min, b5_x1, btn_y_max, btn5_color);
	DrawRectangle(buffer, b6_x0, btn_y_min, b6_x1, btn_y_max, btn6_color);

	DrawRectangle(buffer, play_x0, btn_y_min, play_x1, btn_y_max, play_btn_color);

	uint32_t text_color = 0xFFFFFFFF;
	int text_y = btn_y_min + 18; // vertically center in 50px tall button
	int scale = 2; // scale up to 10x10
	int char_w = 5 * scale;
	int char_sp = 3;

	// S I N E
	int b1_text_x = b1_x0 + 10;
	DrawChar(buffer, b1_text_x + 0 * (char_w + char_sp), text_y, Font_S, text_color, scale);
	DrawChar(buffer, b1_text_x + 1 * (char_w + char_sp), text_y, Font_I, text_color, scale);
	DrawChar(buffer, b1_text_x + 2 * (char_w + char_sp), text_y, Font_N, text_color, scale);
	DrawChar(buffer, b1_text_x + 3 * (char_w + char_sp), text_y, Font_E, text_color, scale);

	// S Q R
	int b2_text_x = b2_x0 + 14;
	DrawChar(buffer, b2_text_x + 0 * (char_w + char_sp), text_y, Font_S, text_color, scale);
	DrawChar(buffer, b2_text_x + 1 * (char_w + char_sp), text_y, Font_Q, text_color, scale);
	DrawChar(buffer, b2_text_x + 2 * (char_w + char_sp), text_y, Font_R, text_color, scale);

	// S A W
	int b3_text_x = b3_x0 + 14;
	DrawChar(buffer, b3_text_x + 0 * (char_w + char_sp), text_y, Font_S, text_color, scale);
	DrawChar(buffer, b3_text_x + 1 * (char_w + char_sp), text_y, Font_A, text_color, scale);
	DrawChar(buffer, b3_text_x + 2 * (char_w + char_sp), text_y, Font_W, text_color, scale);

	// F L A T
	int b4_text_x = b4_x0 + 10;
	DrawChar(buffer, b4_text_x + 0 * (char_w + char_sp), text_y, Font_F, text_color, scale);
	DrawChar(buffer, b4_text_x + 1 * (char_w + char_sp), text_y, Font_L, text_color, scale);
	DrawChar(buffer, b4_text_x + 2 * (char_w + char_sp), text_y, Font_A, text_color, scale);
	DrawChar(buffer, b4_text_x + 3 * (char_w + char_sp), text_y, Font_T, text_color, scale);

	// S P I K
	int b5_text_x = b5_x0 + 10;
	DrawChar(buffer, b5_text_x + 0 * (char_w + char_sp), text_y, Font_S, text_color, scale);
	DrawChar(buffer, b5_text_x + 1 * (char_w + char_sp), text_y, Font_P, text_color, scale);
	DrawChar(buffer, b5_text_x + 2 * (char_w + char_sp), text_y, Font_I, text_color, scale);
	DrawChar(buffer, b5_text_x + 3 * (char_w + char_sp), text_y, Font_K, text_color, scale);

	// H A R D
	int b6_text_x = b6_x0 + 10;
	DrawChar(buffer, b6_text_x + 0 * (char_w + char_sp), text_y, Font_H, text_color, scale);
	DrawChar(buffer, b6_text_x + 1 * (char_w + char_sp), text_y, Font_A, text_color, scale);
	DrawChar(buffer, b6_text_x + 2 * (char_w + char_sp), text_y, Font_R, text_color, scale);
	DrawChar(buffer, b6_text_x + 3 * (char_w + char_sp), text_y, Font_D, text_color, scale);

	// P L A Y
	int play_text_x = play_x0 + 22;
	if (state->is_playing) {
		DrawChar(buffer, play_text_x + 0 * (char_w + char_sp), text_y, Font_S, text_color, scale);
		DrawChar(buffer, play_text_x + 1 * (char_w + char_sp), text_y, Font_T, text_color, scale);
		DrawChar(buffer, play_text_x + 2 * (char_w + char_sp), text_y, Font_O, text_color, scale);
		DrawChar(buffer, play_text_x + 3 * (char_w + char_sp), text_y, Font_P, text_color, scale);

	} else {
		DrawChar(buffer, play_text_x + 0 * (char_w + char_sp), text_y, Font_P, text_color, scale);
		DrawChar(buffer, play_text_x + 1 * (char_w + char_sp), text_y, Font_L, text_color, scale);
		DrawChar(buffer, play_text_x + 2 * (char_w + char_sp), text_y, Font_A, text_color, scale);
		DrawChar(buffer, play_text_x + 3 * (char_w + char_sp), text_y, Font_Y, text_color, scale);
	}
	// small white box for mouse location
	DrawRectangle(buffer, input->mouse.x - 2, input->mouse.y - 2, input->mouse.x + 2, input->mouse.y + 2, 0xFFFFFFFF);

	float pitch_speed = 2.0f;

	if (input->up_key.is_down) {
		state->frequency += pitch_speed;
	}

	if (input->down_key.is_down) {
		state->frequency -= pitch_speed;
	}

	if (state->frequency < 50.0f) {
		state->frequency = 50.0f;
	}

	if (state->frequency > 1200.0f) {
		state->frequency = 1200.0f;
	}

	if (input->s_key.transitioned_this_frame && input->s_key.is_down) {
		ExportWaveformToDisk(state);
	}
}
