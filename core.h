#ifndef CORE_H
#define CORE_H

#include <stdint.h>
#include <stdbool.h>

#define WAVE_SAMPLE_COUNT 700

typedef struct {
	uint32_t *memory;
	int width;
	int height;
	int pitch;
} OffscreenBuffer;

typedef struct {
	bool is_down;
	bool transitioned_this_frame;
} ButtonState;

typedef struct {
	int x;
	int y;
	ButtonState left_button;
	ButtonState right_button;
} MouseInput;

typedef struct {
	bool is_down;
	bool transitioned_this_frame;
} KeyButtonState;

typedef struct {
	MouseInput mouse;
	KeyButtonState s_key;
	KeyButtonState up_key;
	KeyButtonState down_key;
} AppInput;

typedef struct {
	float wave_samples[WAVE_SAMPLE_COUNT];
	bool is_dragging_wave;
	int dragged_sample_index;

	bool is_playing;
	float playback_index;
	float frequency;

	bool is_selecting;
	int selection_start_idx;
	int selection_end_idx;
} AppState;

void AppUpdateAndRender(OffscreenBuffer *buffer, AppInput *input, AppState *state);

#endif
