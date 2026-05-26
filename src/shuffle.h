#ifndef SHUFFLE_H
#define SHUFFLE_H
#include <inttypes.h>

typedef struct shuffle_t
{
	uint32_t roundCount;
	uint32_t halfIndexBits;
	uint32_t halfIndexBitsMask;
	uint32_t seed;
} shuffle_t;

void shuffle_setSeed(shuffle_t* shuffle, uint32_t seed);
void shuffle_setIndexBits(shuffle_t* shuffle, uint32_t bits);
void shuffle_setRoundCount(shuffle_t* shuffle, uint32_t count);
uint32_t shuffle_indexToShuffledIndex(shuffle_t* shuffle, uint32_t index);
uint32_t shuffle_shuffledIndexToIndex(shuffle_t* shuffle, uint32_t index);

#endif