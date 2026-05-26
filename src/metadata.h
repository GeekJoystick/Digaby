#ifndef METADATA_H
#define METADATA_H
#include <inttypes.h>

struct MIX_Mixer;

void metadata_init();
void metadata_cleanup();
void metadata_load();
void metadata_save();
int64_t metadata_getMusicLength(const char* path, struct MIX_Mixer* mixer);

#endif