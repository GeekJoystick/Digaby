#ifndef CHAIN_ALLOC_H
#define CHAIN_ALLOC_H
#include "slotAlloc.h"

typedef struct link_t
{
	slotId_t id;
	slotId_t prev, next;
} link_t;

typedef bool(*chainComparison_t)(link_t*, link_t*);
typedef bool(*chainFind_t)(link_t*, const void*);

typedef struct chainAlloc_t
{
	slotAlloc_t sa;
	slotId_t root;
	chainComparison_t comparison;
	chainFind_t find;
} chainAlloc_t;

void ca_init(chainAlloc_t* ca, uint32_t initialCapacity, uint32_t elementSize);
void ca_setComparisonCb(chainAlloc_t* ca, chainComparison_t comparison);
void ca_setFindCb(chainAlloc_t* ca, chainFind_t find);
void ca_cleanup(chainAlloc_t* ca);

slotId_t ca_alloc(chainAlloc_t* ca);
slotId_t ca_create(chainAlloc_t* ca, const void* initial);
void ca_free(chainAlloc_t* ca, slotId_t id);

void ca_insert(chainAlloc_t* ca, slotId_t id);
void ca_reposition(chainAlloc_t* ca, slotId_t id);
void ca_move(chainAlloc_t* ca, slotId_t id, slotId_t target);
void ca_remove(chainAlloc_t* ca, slotId_t id);

slotId_t ca_createInsert(chainAlloc_t* ca, const void* initial);
void ca_removeFree(chainAlloc_t* ca, slotId_t id);

slotId_t ca_find(chainAlloc_t* ca, const void* userData);
void* ca_get(chainAlloc_t* ca, slotId_t id);

#endif