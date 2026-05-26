#include "metadata.h"
#include <stdio.h>
#include <sys/stat.h>
#include <string.h>
#include <SDL3/SDL_mixer.h>
#define CNRBTREE_IMPLEMENTATION
#include <cnrbtree.h>

typedef struct metadata_t
{
	int64_t timestamp;
	int64_t length;
} metadata_t;

typedef char* str;

CNRBTREETEMPLATE(str, metadata_t, RBstrcmp, RBstrcpy, RBstrdel)
cnrbtree_strmetadata_t* metamap;

void metadata_init()
{
	metamap = cnrbtree_strmetadata_t_create();
}

void metadata_cleanup()
{
	RBDESTROY(metamap);
}

void metadata_load()
{
	char path[400];
	char* pathPtr;
	int64_t timestamp;
	int64_t length;

	FILE* file = fopen("./meta.bin", "rb");
	if (!file)
		return;

	do 
	{
		pathPtr = path - 1;

		do {
			fread(++pathPtr, 1, 1, file);
		} while(pathPtr[0] != 0);

		fread(&timestamp, sizeof(int64_t), 1, file);
		fread(&length, sizeof(int64_t), 1, file);

		RBA(metamap, path) = (metadata_t){timestamp, length};
	} while(!feof(file));
}

void metadata_save()
{
	FILE* file = fopen("./meta.bin", "wb");

	if (!file)
		return;

	RBFOREACH(strmetadata_t, metamap, i)
	{
		char test = 0;
		fwrite(i->key, sizeof(char), strlen(i->key), file);
		fwrite(&test, sizeof(char), 1, file);
		fwrite(&i->data.timestamp, sizeof(int64_t), 1, file);
		fwrite(&i->data.length, sizeof(int64_t), 1, file);
	}

	fclose(file);
}

int64_t metadata_getMusicLength(const char* path, MIX_Mixer* mixer)
{
	struct stat fileStat;
	stat(path, &fileStat);

	metadata_t meta = RBA(metamap, path);

	if (fileStat.st_mtime <= meta.timestamp)
	{
		return meta.length;
	}

	SDL_IOStream* io = SDL_IOFromFile(path, "rb");

	if (io == NULL)
	{
		SDL_Log("%s", SDL_GetError());
		return 0;
	}

	MIX_Audio* audio = MIX_LoadAudio_IO(mixer, io, false, true);
	int64_t duration = MIX_AudioFramesToMS(audio, MIX_GetAudioDuration(audio));

	meta.timestamp = fileStat.st_mtime;
	meta.length = duration;

	RBA(metamap, path) = meta;
	MIX_DestroyAudio(audio);
	return duration;
}