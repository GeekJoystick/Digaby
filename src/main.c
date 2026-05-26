#include "radio.h"
#include "station.h"
#include <assert.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_mixer.h>
#include <math.h>
#include <time.h>
#include "parser.h"
#include "tick.h"
#include "config.h"
#include "metadata.h"
#include "font.h"
#include "music.h"

#define WIDTH (640)
#define HEIGHT (88)

radio_t radio;
SDL_Window* window;
SDL_Renderer* renderer;
bool clicked;
bool justClicked;
bool editingVolume;
static float frequency;
static float volume;
static bool pinned;
int mouseX, mouseY, mouseRelX, mouseRelY;

void update(void* userData, uint64_t delta)
{
	if (clicked && !editingVolume)
		radio_setFrequency(&radio, frequency);
	else
		frequency = radio.frequency;

	if (clicked && editingVolume)
		radio_setVolume(&radio, volume);
	else
		volume = radio.volume;

	config_setFloat(CONFIG_ID_VOLUME, volume);
	config_setFloat(CONFIG_ID_FREQUENCY, frequency);

	radio_update(&radio);

	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
	SDL_RenderClear(renderer);

	SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
	SDL_FRect pinRect = {
		.x = WIDTH - 40,
		.y = 8,
		.w = 32,
		.h = 32
	};

	if (pinned)
	{
		SDL_RenderFillRect(renderer, &pinRect);
	}
	else
	{
		SDL_RenderRect(renderer, &pinRect);
	}

	font_drawf(renderer, 40, 8, "Frequency: %.1f", frequency);

	const char* closestName = "None";
	const char* closestMusic = "None";
	float closestDistance = 1e10;

	for (int i = 0; i < TURNTABLE_COUNT; i++)
	{
		if (!radio.turntables[i].station)
			continue;
		
		float distance = frequency - radio.turntables[i].station->frequency;

		if (fabsf(distance) < closestDistance)
		{
			closestDistance = distance;
			closestName = radio.turntables[i].station->name;
			struct play_info_t info = station_getPlayPosition(radio.turntables[i].station, radio_getTimeMilliseconds());
			music_t* music = station_getMusic(radio.turntables[i].station, info.index);
			closestMusic = music->path;
		}
	}

	const char* tentative = strrchr(closestMusic, '/');
	if (tentative)
		closestMusic = tentative + 1;
	
	tentative = strrchr(closestMusic, '\\');
	if (tentative)
		closestMusic = tentative + 1;

	font_drawf(renderer, 40, 24, "Station: %s", closestName);
	font_drawf(renderer, 40, 48, "Music: %s", closestMusic);

	SDL_FRect volumeRect = 
	{
		12, (1.f - volume) * HEIGHT,
		16, (volume) * HEIGHT
	};

	SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
	SDL_RenderFillRect(renderer, &volumeRect);
	
	SDL_RenderPresent(renderer);
}

int main(int argc, char** argv)
{
	SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS);

	MIX_Init();
	MIX_Mixer* mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);

	config_init();
	config_load();
	metadata_init();
	metadata_load();

	radio = (radio_t){ 0 };
	radio_init(&radio, mixer);

	parse(fopen("radio.txt", "r"), &radio, mixer);

	SDL_CreateWindowAndRenderer("Digaby", WIDTH, HEIGHT, 0, &window, &renderer);
	bool running = true;
	SDL_Event e;

	font_init(renderer);

	frequency = config_getFloat(CONFIG_ID_FREQUENCY);
	volume = config_getFloat(CONFIG_ID_VOLUME);
	pinned = config_getBool(CONFIG_ID_PINNED);
	SDL_SetWindowAlwaysOnTop(window, pinned);
	radio_setFrequency(&radio, frequency);
	radio_setVolume(&radio, volume);

	tick_t tick;
	tick_init(&tick, 30);

	while (running)
	{
		while (SDL_PollEvent(&e))
		{
			if (e.type == SDL_EVENT_QUIT)
			{
				running = false;
			}

			if (e.type == SDL_EVENT_MOUSE_MOTION)
			{
				mouseX = e.motion.x;
				mouseY = e.motion.y;
				mouseRelX = e.motion.xrel;
				mouseRelY = e.motion.yrel;
			}

			if (e.button.button == 1 && (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_BUTTON_UP))
			{
				clicked = e.button.down;
				justClicked = e.button.down;

				if (clicked && mouseX >= WIDTH - 40 && mouseX < WIDTH - 8 && mouseY >= 8 && mouseY <= 40)
				{
					clicked = false;
					justClicked = false;
					pinned ^= true;
					config_setBool(CONFIG_ID_PINNED, pinned);
					SDL_SetWindowAlwaysOnTop(window, pinned);
				}
			}
		}

		if (justClicked)
		{
			editingVolume = mouseX < 40;
			justClicked = false;
		}

		if (clicked)
		{
			if (editingVolume)
			{
				volume = 1.f - (mouseY / 88.f);
			}
			else
			{
				frequency += mouseRelX * .1f;
			}
		}

		tick_update(&tick, update, NULL);
	}

	font_cleanup();
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);

	radio_cleanup(&radio);

	config_save();
	config_cleanup();
	metadata_save();
	metadata_cleanup();
	
	MIX_DestroyMixer(mixer);
	MIX_Quit();
	SDL_Quit();
	return 0;
}