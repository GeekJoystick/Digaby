#ifndef STATION_H
#define STATION_H
#include <stdio.h>
#include <SDL3/SDL_mixer.h>
#include <src/alloc/chainAlloc.h>
#include "shuffle.h"

#define SF_SHUFFLED (1 << 0)
#define SF_INITIALIZED (1ULL << 63ULL)

#define STATION_NAME_LENGTH (32)

typedef struct station_t
{
	link_t link;
	slotAlloc_t sa;
	shuffle_t shuffle;
	int64_t duration;
	int64_t flags;
	float frequency;
	char name[STATION_NAME_LENGTH];
} station_t;

typedef struct play_info_t
{
	int64_t position;
	int32_t index;
} play_info_t;

struct music_t;

void station_create(station_t* station, const char* name, float frequency, int64_t flags);
void station_destroy(station_t* station);
void station_add(station_t* station, const char* filename, MIX_Mixer* mixer);
void station_adds(station_t* station, const char** filenames, int32_t count, MIX_Mixer* mixer);
struct music_t* station_getMusic(station_t* station, int32_t index);
play_info_t station_getPlayPosition(station_t* station, int64_t millisecondTime);

#endif