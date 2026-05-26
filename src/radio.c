#include "radio.h"
#include <inttypes.h>
#include <malloc.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include "station.h"
#include "music.h"

#define TURNTABLE_MAX_DISTANCE (45.f)
#define TURNTABLE_FOCUS_DISTANCE (15.f)
#define TURNTABLE_MOVE_SPEED (.1f)

bool radio_linkComparison(link_t* a, link_t* b);
bool radio_linkFind(link_t* link, const void* userData);
void radio_trackStopped(void* userData, MIX_Track* track);

void radio_init(radio_t* radio, MIX_Mixer* mixer)
{
	radio->ca = (chainAlloc_t){ 0 };
	ca_init(&radio->ca, 8, sizeof(station_t));
	ca_setComparisonCb(&radio->ca, radio_linkComparison);
	ca_setFindCb(&radio->ca, radio_linkFind);

	radio->staticTrack = MIX_CreateTrack(mixer);

	SDL_AudioSpec spec = {
		.channels = 1,
		.format = SDL_AUDIO_U8,
		.freq = 22050
	};

	uint8_t staticData[44100];
	for (uint32_t i = 0; i < 44100; i++)
	{
		staticData[i] = SDL_rand_bits() & 0x1F;
	}

	MIX_Audio* staticAudio = MIX_LoadRawAudio(mixer, staticData, sizeof(staticData), &spec);
	MIX_SetTrackAudio(radio->staticTrack, staticAudio);
	MIX_SetTrackGain(radio->staticTrack, 0);

	SDL_PropertiesID props = SDL_CreateProperties();
	SDL_SetNumberProperty(props, MIX_PROP_PLAY_LOOPS_NUMBER, -1);
	MIX_PlayTrack(radio->staticTrack, props);
	SDL_DestroyProperties(props);

	for (uint32_t i = 0; i < TURNTABLE_COUNT; i++)
	{
		radio->turntables[i] = (turntable_t){ NULL, MIX_CreateTrack(mixer), SDL_CreateMutex() };
		MIX_SetTrackStoppedCallback(radio->turntables[i].track, radio_trackStopped, &radio->turntables[i]);
	}

	radio->frequency = 0;
	radio->volume = 1;
}

void radio_update(radio_t* radio)
{
	float closestFrequencies[TURNTABLE_COUNT];
	float turntableVolume[TURNTABLE_COUNT];
	station_t* closestStations[TURNTABLE_COUNT];
	bool existingStations[TURNTABLE_COUNT];

	for (uint32_t i = 0; i < TURNTABLE_COUNT; i++)
	{
		closestFrequencies[i] = TURNTABLE_MAX_DISTANCE;
		turntableVolume[i] = 1.0f;
		closestStations[i] = NULL;
		existingStations[i] = false;
	}

	station_t* station = radio_getStation(radio, radio->ca.root);

	while (station != NULL)
	{
		float distance = fabsf(radio->frequency - station->frequency);

		for (uint32_t i = 0; i < TURNTABLE_COUNT; i++)
		{
			if (distance < closestFrequencies[i])
			{
				for (uint32_t j = TURNTABLE_COUNT - 1; j > i; j--)
				{
					closestFrequencies[j] = closestFrequencies[j - 1];
					closestStations[j] = closestStations[j - 1];
				}

				closestFrequencies[i] = distance;
				closestStations[i] = station;
				break;
			}
		}

		station = radio_getStation(radio, station->link.next);
	}
	
	//Remove far away stations
	for (uint32_t i = 0; i < TURNTABLE_COUNT; i++)
	{
		if (radio->turntables[i].station == NULL)
			continue;
		
		int32_t foundIndex = -1;

		for (int32_t j = 0; j < TURNTABLE_COUNT; j++)
		{
			if (radio->turntables[i].station == closestStations[j])
			{
				foundIndex = j;
				break;
			}
		}

		if (foundIndex != -1)
		{
			existingStations[foundIndex] = true;
			continue;
		}

		//SDL_LockMutex(radio->turntables[i].mutex);
		{
			radio->turntables[i].station = NULL;
			MIX_StopTrack(radio->turntables[i].track, 1);
		}
		//SDL_UnlockMutex(radio->turntables[i].mutex);
	}

	uint32_t candidateIndex = 0;

	for (uint32_t i = 0; i < TURNTABLE_COUNT; i++)
	{
		if (radio->turntables[i].station != NULL)
			continue;

		while (existingStations[candidateIndex] && candidateIndex < TURNTABLE_COUNT)
		{
			candidateIndex++;
		}

		if (closestStations[candidateIndex] == NULL)
		{
			existingStations[candidateIndex] = true;
			continue;
		}

		//SDL_LockMutex(radio->turntables[i].mutex);
		{
			radio->turntables[i].station = closestStations[candidateIndex];
			radio_trackStopped(&radio->turntables[i], radio->turntables[i].track);
			existingStations[candidateIndex] = true;
		}
		//SDL_UnlockMutex(radio->turntables[i].mutex);
	}

	float focusedDistance = TURNTABLE_FOCUS_DISTANCE;
	int32_t focusedTurntable = -1;

	for (int32_t i = 0; i < TURNTABLE_COUNT; i++)
	{
		if (radio->turntables[i].station == NULL)
			continue;

		float distance = fabsf(radio->frequency - radio->turntables[i].station->frequency);

		if (distance < focusedDistance)
		{
			focusedDistance = distance;
			focusedTurntable = i;
		}

		turntableVolume[i] *= 1.f - distance / TURNTABLE_MAX_DISTANCE;
	}

	for (int32_t i = 0; i < TURNTABLE_COUNT; i++)
	{
		if (radio->turntables[i].station == NULL)
			continue;

		if (focusedTurntable != -1)
		{
			float distance = fabsf(radio->frequency - radio->turntables[focusedTurntable].station->frequency);
			if (focusedTurntable != i)
			{
				turntableVolume[i] *= distance / TURNTABLE_FOCUS_DISTANCE;
			}
		}

		//SDL_LockMutex(radio->turntables[i].mutex);
		{
			MIX_SetTrackGain(radio->turntables[i].track, radio->volume * turntableVolume[i]);
		}
		//SDL_UnlockMutex(radio->turntables[i].mutex);
	}

	if (focusedTurntable != -1)
	{
		float distance = radio->turntables[focusedTurntable].station->frequency - radio->frequency;
		if (fabsf(distance) > TURNTABLE_MOVE_SPEED)
		{
			float step = distance / fabsf(distance);

			if (fabsf(distance) < fabsf(step) * TURNTABLE_MOVE_SPEED)
			{
				step = distance * 30.f;
			}

			radio->frequency += step * TURNTABLE_MOVE_SPEED;
		}else
		{
			radio->frequency = radio->turntables[focusedTurntable].station->frequency;
		}
	}
	
	MIX_SetTrackGain(radio->staticTrack, radio->volume * closestFrequencies[0] / TURNTABLE_MAX_DISTANCE);
}

void radio_trackStopped(void* userData, MIX_Track* track)
{
	turntable_t* turntable = userData;
	
	if (turntable->station == NULL)
		return;
	

	//SDL_LockMutex(turntable->mutex);
	{
		station_t* station = turntable->station;
		struct play_info_t info = station_getPlayPosition(station, radio_getTimeMilliseconds());
		music_t* music = station_getMusic(station, info.index);
		//SDL_Log("Now playing %s", music->path);

		MIX_SetTrackIOStream(track, SDL_IOFromFile(music->path, "rb"), true);

		SDL_PropertiesID props = SDL_CreateProperties();
		SDL_SetNumberProperty(props, MIX_PROP_PLAY_START_MILLISECOND_NUMBER, info.position);
		MIX_PlayTrack(track, props);
		SDL_DestroyProperties(props);
	}
	//SDL_UnlockMutex(turntable->mutex);
}

void radio_cleanup(radio_t* radio)
{
	for (uint32_t i = 0; i < TURNTABLE_COUNT; i++)
	{
		SDL_LockMutex(radio->turntables[i].mutex);
		{
			MIX_StopTrack(radio->turntables[i].track, 0);
			MIX_DestroyTrack(radio->turntables[i].track);
		}
		SDL_UnlockMutex(radio->turntables[i].mutex);
		SDL_DestroyMutex(radio->turntables[i].mutex);
	}

	ca_cleanup(&radio->ca);
}

void radio_setVolume(radio_t* radio, float volume)
{
	radio->volume = volume;
}

void radio_setFrequency(radio_t* radio, float frequency)
{
	radio->frequency = frequency;
}

stationId_t radio_addStation(radio_t* radio, station_t* station)
{
	return ca_createInsert(&radio->ca, station);
}

stationId_t radio_findStation(radio_t* radio, const char* name)
{
	return ca_find(&radio->ca, name);
}

station_t* radio_getStation(radio_t* radio, stationId_t id)
{
	return ca_get(&radio->ca, id);
}

void radio_removeStation(radio_t* radio, stationId_t id)
{
	ca_removeFree(&radio->ca, id);
}

bool radio_linkComparison(link_t* a, link_t* b)
{
	return ((station_t*)a)->frequency < ((station_t*)b)->frequency;
}

bool radio_linkFind(link_t* link, const void* userData)
{
	return strncmp(((station_t*)link)->name, userData, STATION_NAME_LENGTH) == 0;
}

int64_t radio_getTimeMilliseconds()
{
	struct timespec tv;
	clock_gettime(CLOCK_REALTIME, &tv);
	return (tv.tv_sec + 1) * 1000LL + tv.tv_nsec / 1000000LL;
}