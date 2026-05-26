#ifndef RADIO_H
#define RADIO_H
#include <stdio.h>
#include <SDL3/SDL_mixer.h>
#include <src/alloc/chainAlloc.h>

#define TURNTABLE_COUNT (2)

typedef slotId_t stationId_t;
struct station_t;

typedef struct turntable_t
{
	struct station_t* station;
	MIX_Track* track;
	SDL_Mutex* mutex;
} turntable_t;

typedef struct radio_t
{
	chainAlloc_t ca;
	struct turntable_t turntables[TURNTABLE_COUNT];
	MIX_Track* staticTrack;
	float volume;
	float frequency;
} radio_t;

void radio_init(radio_t* radio, MIX_Mixer* mixer);
void radio_update(radio_t* radio);
void radio_cleanup(radio_t* radio);

void radio_setVolume(radio_t* radio, float volume);
void radio_setFrequency(radio_t* radio, float frequency);

stationId_t radio_addStation(radio_t* radio, struct station_t* station);
stationId_t radio_findStation(radio_t* radio, const char* name);
struct station_t* radio_getStation(radio_t* radio, stationId_t id);
void radio_removeStation(radio_t* radio, stationId_t id);

int64_t radio_getTimeMilliseconds();

#endif