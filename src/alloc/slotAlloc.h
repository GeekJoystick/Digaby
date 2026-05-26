#ifndef SLOT_ALLOC_H
#define SLOT_ALLOC_H
#include <inttypes.h>

typedef struct slotAlloc_t
{
	void* buffer;
	uint32_t elementSize;
	uint32_t capacity;
} slotAlloc_t;

typedef union slotId_t
{
	struct {
		uint32_t version;
		uint32_t id;
	};
	uint64_t raw;
} slotId_t;

void sa_init(slotAlloc_t* sa, uint32_t initialCapacity, uint32_t elementSize);
void sa_cleanup(slotAlloc_t* sa);
slotId_t sa_alloc(slotAlloc_t* sa);
slotId_t sa_create(slotAlloc_t* sa, void* value);
void* sa_get(slotAlloc_t* sa, slotId_t id);
void sa_free(slotAlloc_t* sa, slotId_t id);

#endif