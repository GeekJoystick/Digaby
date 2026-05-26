#include "station.h"
#include <string.h>
#include <malloc.h>
#include <math.h>
#include "music.h"
#include "shuffle.h"

int32_t roundCapacityToPower(int32_t capacity)
{
	uint32_t bits = SDL_ceilf(log2f((float)capacity));

	if (!bits)
		bits = 1;

	return 1 << bits;
}

uint32_t getCapacityBitCount(int32_t capacity)
{
	uint32_t bits = SDL_ceilf(log2f((float)capacity));

	if (bits & 1)
		bits++;

	if (!bits)
		bits = 2;
	
	return bits;
}

void station_create(station_t* station, const char* name, float frequency, int64_t flags)
{
	station->sa = (slotAlloc_t){0};
	sa_init(&station->sa, 8, sizeof(music_t));

	strncpy(station->name, name, STATION_NAME_LENGTH - 1);
	station->frequency = frequency;
	station->duration = 0;
	station->shuffle = (shuffle_t) { 0 };

	station->flags = SF_INITIALIZED | flags;

	shuffle_setIndexBits(&station->shuffle, getCapacityBitCount(station->sa.capacity));
	shuffle_setRoundCount(&station->shuffle, 4);
}

void station_destroy(station_t* station)
{
	sa_cleanup(&station->sa);

	station->duration = 0;
	station->flags = 0;
}

void station_add(station_t* station, const char* filename, MIX_Mixer* mixer)
{
	music_t music;
	music_create(&music, filename, mixer);
	station->duration += music.duration;

	sa_create(&station->sa, &music);

	shuffle_setIndexBits(&station->shuffle, getCapacityBitCount(station->sa.capacity));
}

void station_adds(station_t* station, const char** filenames, int32_t count, MIX_Mixer* mixer)
{
	music_t music;
	for (int32_t i = 0; i < count; i++)
	{
		music_create(&music, filenames[i], mixer);
		station->duration += music.duration;
		sa_create(&station->sa, &music);
	}

	shuffle_setIndexBits(&station->shuffle, getCapacityBitCount(station->sa.capacity));
}

struct music_t* station_getMusic(station_t* station, int32_t index)
{
	return &((music_t*)station->sa.buffer)[index];
}

play_info_t station_getPlayPosition(station_t* station, int64_t millisecondTime)
{
	play_info_t info = {0};

	if (station->duration <= 0)
		return info;

	int64_t position = millisecondTime % station->duration;
	int64_t head = 0;
	int64_t tail = 0;

	shuffle_setSeed(&station->shuffle, millisecondTime / station->duration);

	if (station->flags & SF_SHUFFLED)
	{
		int32_t j = 0;
		
		for (int32_t i = 0; i < (1 << station->shuffle.halfIndexBits * 2); i++)
		{
			uint32_t index = shuffle_indexToShuffledIndex(&station->shuffle, i);

			if (index >= station->sa.capacity)
				continue;

			music_t* music = &((music_t*)station->sa.buffer)[index];

			if ((music->link.id.version & 0x80000000) == 0)
				continue;

			j++;
			head += music->duration;

			if (position < head)
			{
				info.index = index;
				info.position = position - tail;
				break;
			}

			tail = head;
		}
	}
	else
	{
		for (uint32_t i = 0; i < station->sa.capacity; i++)
		{
			music_t* music = &((music_t*)station->sa.buffer)[i];

			if ((music->link.id.version & 0x80000000) == 0)
				continue;
			
			head += music->duration;

			if (position < head)
			{
				info.index = i;
				info.position = position - tail;
				break;
			}

			tail = head;
		}
	}

	return info;
}