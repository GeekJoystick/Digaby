#ifndef PARSER_H
#define PARSER_H
#include <stdio.h>

struct radio_t;
struct MIX_Mixer;

void parse(FILE* file, struct radio_t* radio, struct MIX_Mixer* mixer);

#endif