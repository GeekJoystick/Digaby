#include "slotAlloc.h"
#include <assert.h>
#include <malloc.h>
#include <string.h>

static inline uint32_t* sa_getElementVersionPointer(slotAlloc_t* sa, uint32_t id)
{
	assert(id < sa->capacity);
	return (uint32_t*)(((uint8_t*)sa->buffer) + id * sa->elementSize);
}

void sa_init(slotAlloc_t* sa, uint32_t initialCapacity, uint32_t elementSize)
{
	sa->buffer = calloc(initialCapacity, elementSize);
	assert(sa->buffer != NULL);
	sa->capacity = initialCapacity;
	sa->elementSize = elementSize;
}

void sa_cleanup(slotAlloc_t* sa)
{
	free(sa->buffer);
}

slotId_t sa_alloc(slotAlloc_t* sa)
{
	uint32_t id = 0;
	uint32_t* version;

	for (; id < sa->capacity; ++id)
	{
		version = sa_getElementVersionPointer(sa, id);
		if (((*version) & 0x80000000) == 0)
			break;
	}

	if (id >= sa->capacity)
	{
		void* realloced = realloc(sa->buffer, sa->capacity * sa->elementSize * 2);
		assert(realloced != NULL);
		
		memset(((uint8_t*)realloced) + sa->capacity * sa->elementSize, 0, sa->capacity * sa->elementSize);
		sa->buffer = realloced;

		id = sa->capacity;
		sa->capacity *= 2;
		version = sa_getElementVersionPointer(sa, id);
	}

	*version += 0x80000001;
	return (slotId_t){.id = id, .version = *version};
}

slotId_t sa_create(slotAlloc_t* sa, void* value)
{
	slotId_t id = sa_alloc(sa);
	void* pointer = sa_get(sa, id);
	memcpy(((uint32_t*)pointer) + 1, ((uint32_t*)value) + 1, sa->elementSize - sizeof(uint32_t));
	return id;
}

void* sa_get(slotAlloc_t* sa, slotId_t id)
{
	assert(id.id < sa->capacity);

	uint32_t* version = sa_getElementVersionPointer(sa, id.id);

	if (id.version == 0 || *version == 0)
		return NULL;

	if (id.version != *version)
		return NULL;
	
	return (void*)version;
}

void sa_free(slotAlloc_t* sa, slotId_t id)
{
	assert(id.id < sa->capacity);

	uint32_t* version = sa_getElementVersionPointer(sa, id.id);
	if (id.version != *version)
		return;
	
	*version &= 0x7FFFFFFF;
}