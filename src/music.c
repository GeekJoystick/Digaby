#include "music.h"
#include <string.h>
#include <sys/stat.h>
#include "metadata.h"

void music_create(music_t* output, const char* path, MIX_Mixer* mixer)
{
	strncpy(output->path, path, MUSIC_PATH_MAX);
	output->duration = metadata_getMusicLength(path, mixer);
}