#include "shuffle.h"

uint32_t encrypt(struct shuffle_t* shuffle, uint32_t index);
uint32_t decrypt(struct shuffle_t* shuffle, uint32_t index);
uint32_t roundFunction(struct shuffle_t* shuffle, uint32_t x);
uint32_t pcg_hash(uint32_t input);

void shuffle_setSeed(struct shuffle_t* shuffle, uint32_t seed)
{
	shuffle->seed = seed;
}

void shuffle_setIndexBits(struct shuffle_t* shuffle, uint32_t bits)
{
	shuffle->halfIndexBits = bits / 2;
	shuffle->halfIndexBitsMask = (1 << shuffle->halfIndexBits) - 1;
}

void shuffle_setRoundCount(struct shuffle_t* shuffle, uint32_t count)
{
	shuffle->roundCount = count;
}

uint32_t shuffle_indexToShuffledIndex(struct shuffle_t* shuffle, uint32_t index)
{
	return encrypt(shuffle, index);
}

uint32_t shuffle_shuffledIndexToIndex(struct shuffle_t* shuffle, uint32_t index)
{
	return decrypt(shuffle, index);
}

uint32_t encrypt(struct shuffle_t* shuffle, uint32_t index)
{
	uint32_t left = (index >> shuffle->halfIndexBits);
	uint32_t right = index & shuffle->halfIndexBitsMask;

	for (uint32_t i = 0; i < shuffle->roundCount; ++i)
	{
		uint32_t newLeft = right;
		uint32_t newRight = left ^ roundFunction(shuffle, right);
		left = newLeft;
		right = newRight;
	}

	return (left << shuffle->halfIndexBits) | right;
}

uint32_t decrypt(struct shuffle_t* shuffle, uint32_t index)
{
	uint32_t left = (index >> shuffle->halfIndexBits);
	uint32_t right = index & shuffle->halfIndexBitsMask;

	for (uint32_t i = 0; i < shuffle->roundCount; ++i)
	{
		uint32_t newRight = left;
		uint32_t newLeft = right ^ roundFunction(shuffle, left);
		left = newLeft;
		right = newRight;
	}

	return (left << shuffle->halfIndexBits) | right;
}

uint32_t roundFunction(struct shuffle_t* shuffle, uint32_t x)
{
	return (pcg_hash(x ^ shuffle->seed)) & shuffle->halfIndexBitsMask;
}

uint32_t pcg_hash(uint32_t input)
{
	uint32_t state = input * 747796405u + 2891336453u;
	uint32_t word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
	return (word >> 22u) ^ word;
}