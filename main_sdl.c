#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "core.h"

const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const int SAMPLING_RATE = 44100;

void MyAudioCallback(void *userdata, uint8_t *stream, int len)
{
	AppState *state = (AppState*)userdata;
	float *output_buffer = (float *)stream;
	int sample_count = len / sizeof(float);

	for (int n = 0; n < sample_count; ++n) {
		if (!state->is_playing) {
			output_buffer[n] = 0.0f;
			continue;
		}

		int index_left = (int)state->playback_index;
		int index_right = (index_left + 1) % WAVE_SAMPLE_COUNT;
		float fraction = state->playback_index - (float)index_left;

		float sample_a = state->wave_samples[index_left];
		float sample_b = state->wave_samples[index_right];

		float final_sample = sample_a + (sample_b - sample_a) * fraction;

		output_buffer[n] = final_sample * 0.3f;

		float index_step = ((float)WAVE_SAMPLE_COUNT * state->frequency) / (float)SAMPLING_RATE;
		state->playback_index += index_step;

		if (state->playback_index >= (float)WAVE_SAMPLE_COUNT) {
			state->playback_index -= (float)WAVE_SAMPLE_COUNT;
		}
	}
}

void RecordMouseTransition(ButtonState *state, bool is_down)
{
	if (state->is_down != is_down) {
		state->is_down = is_down;
		state->transitioned_this_frame = true;
	}
}

int main(int argc, char *argv[])
{
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
		fprintf(stderr, "SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
		return 1;
	}

	SDL_Window *window = SDL_CreateWindow(
		"Wave Synth",
		SDL_WINDOWPOS_UNDEFINED,
		SDL_WINDOWPOS_UNDEFINED,
		WINDOW_WIDTH,
		WINDOW_HEIGHT,
		SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
	);

	if (!window) {
		fprintf(stderr, "Window could not be created! SDL_Error: %s\n", SDL_GetError());
		SDL_Quit();
		return 1;
	}

	SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
	if (!renderer) {
		fprintf(stderr, "Renderer could not be created! SDL_Error: %s\n", SDL_GetError());
		SDL_DestroyWindow(window);
		SDL_Quit();
		return 1;
	}

	OffscreenBuffer buffer = {0};
	buffer.width = WINDOW_WIDTH;
	buffer.height = WINDOW_HEIGHT;
	buffer.pitch = WINDOW_WIDTH * sizeof(uint32_t);
	buffer.memory = malloc(buffer.width * buffer.height * sizeof(uint32_t));

	if (!buffer.memory) {
		fprintf(stderr, "Failed to allocate offscreen backbuffer.\n");
		SDL_DestroyRenderer(renderer);
		SDL_DestroyWindow(window);
		SDL_Quit();
		return 1;
	}

	SDL_Texture *screen_texture = SDL_CreateTexture(
		renderer,
		SDL_PIXELFORMAT_ARGB8888,
		SDL_TEXTUREACCESS_STREAMING,
		buffer.width,
		buffer.height
	);

	AppInput app_input = {0};

	AppState app_state = {0};
	app_state.frequency = 220.0f;
	app_state.is_playing = false;
	app_state.playback_index = 0.0f;
	app_state.selection_start_idx = -1;
	app_state.selection_end_idx = -1;

	SDL_AudioSpec desired_spec = {0};
	desired_spec.freq = SAMPLING_RATE;
	desired_spec.format = AUDIO_F32SYS;
	desired_spec.channels = 1;
	desired_spec.samples = 512;
	desired_spec.callback = MyAudioCallback;
	desired_spec.userdata = &app_state;

	SDL_AudioSpec obtained_spec;
	SDL_AudioDeviceID audio_device = SDL_OpenAudioDevice(NULL, 0, &desired_spec, &obtained_spec, 0);

	if (!audio_device) {
		fprintf(stderr, "Failed to open audio device: %s\n", SDL_GetError());
	} else {
		SDL_PauseAudioDevice(audio_device, 0);
	}

	bool is_running = true;
	SDL_Event event;

	while (is_running) {
		app_input.mouse.left_button.transitioned_this_frame = false;
		app_input.mouse.right_button.transitioned_this_frame = false;
		app_input.s_key.transitioned_this_frame = false;

		while (SDL_PollEvent(&event) != 0) {
			switch (event.type) {
				case SDL_QUIT: {
					is_running = false;
				} break;

				case SDL_MOUSEMOTION: {
					app_input.mouse.x = event.motion.x;
					app_input.mouse.y = event.motion.y;
				} break;

				case SDL_MOUSEBUTTONDOWN: {

					if (event.button.button == SDL_BUTTON_LEFT) {
						RecordMouseTransition(&app_input.mouse.left_button, true);
					}
					if (event.button.button == SDL_BUTTON_RIGHT) {
						RecordMouseTransition(&app_input.mouse.right_button, true);
					}
				} break;

				case SDL_MOUSEBUTTONUP: {

					if (event.button.button == SDL_BUTTON_LEFT) {
						RecordMouseTransition(&app_input.mouse.left_button, false);
					}
					if (event.button.button == SDL_BUTTON_RIGHT) {
						RecordMouseTransition(&app_input.mouse.right_button, false);
					}
				} break;

				case SDL_KEYDOWN: {
					if (event.key.keysym.sym == SDLK_s && !event.key.repeat) {
						app_input.s_key.is_down = true;
						app_input.s_key.transitioned_this_frame = true;
					}
					if (event.key.keysym.sym == SDLK_UP) {
						app_input.up_key.is_down = true;
					}
					if (event.key.keysym.sym == SDLK_DOWN) {
						app_input.down_key.is_down = true;
					}
				} break;

				case SDL_KEYUP: {
					if (event.key.keysym.sym == SDLK_s) {
						app_input.s_key.is_down = false;
						app_input.s_key.transitioned_this_frame = true;
					}
					if (event.key.keysym.sym == SDLK_UP) {
						app_input.up_key.is_down = false;
					}
					if (event.key.keysym.sym == SDLK_DOWN) {
						app_input.down_key.is_down = false;
					}
				} break;
			}
		}

		SDL_LockAudioDevice(audio_device);
		AppUpdateAndRender(&buffer, &app_input, &app_state);
		SDL_UnlockAudioDevice(audio_device);

		SDL_UpdateTexture(screen_texture, NULL, buffer.memory, buffer.pitch);

		SDL_RenderClear(renderer);
		SDL_RenderCopy(renderer, screen_texture, NULL, NULL);
		SDL_RenderPresent(renderer);
	}

	if (audio_device) {
		SDL_CloseAudioDevice(audio_device);
	}
	free(buffer.memory);
	SDL_DestroyTexture(screen_texture);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();

	return 0;
}
