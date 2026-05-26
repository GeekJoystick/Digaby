#ifndef MUSIC_H
#define MUSIC_H
#include <SDL3/SDL_mixer.h>
#include <inttypes.h>
#include <stdio.h>
#include <src/alloc/chainAlloc.h>

#define MUSIC_PATH_MAX (261)

typedef struct music_t
{
	link_t link;
	int64_t duration;
	char path[MUSIC_PATH_MAX + 1];
} music_t;

void music_create(music_t* output, const char* path, MIX_Mixer* mixer);

#endif