#include "chainAlloc.h"
#include <assert.h>
#include <string.h>

#define INVALID_ID (0)
#define INVALID_VERSION (0)

void ca_init(chainAlloc_t* ca, uint32_t initialCapacity, uint32_t elementSize)
{
	sa_init(&ca->sa, initialCapacity, elementSize);
	ca->root.raw = INVALID_ID;
	ca->comparison = NULL;
	ca->find = NULL;
}

void ca_setComparisonCb(chainAlloc_t* ca, chainComparison_t comparison)
{
	ca->comparison = comparison;
}

void ca_setFindCb(chainAlloc_t* ca, chainFind_t find)
{
	ca->find = find;
}

void ca_cleanup(chainAlloc_t* ca)
{
	sa_cleanup(&ca->sa);
}

slotId_t ca_alloc(chainAlloc_t* ca)
{
	return sa_alloc(&ca->sa);
}

slotId_t ca_create(chainAlloc_t* ca, const void* initial)
{
	slotId_t id = ca_alloc(ca);
	link_t* link = ca_get(ca, id);
	link->id = id;
	memcpy(link + 1, ((const link_t*)initial) + 1, ca->sa.elementSize - sizeof(link_t));
	return id;
}

void ca_free(chainAlloc_t* ca, slotId_t id)
{
	sa_free(&ca->sa, id);
}

void ca_insert(chainAlloc_t* ca, slotId_t id)
{
	link_t* link = ca_get(ca, id);
	
	if (ca->root.version == INVALID_VERSION)
	{
		ca->root = id;
		return;
	}

	link_t* root = ca_get(ca, ca->root);
	
	if (ca->comparison != NULL && ca->comparison(link, root))
	{
		root->prev = id;

		link->next = ca->root;
		link->prev.version = INVALID_VERSION;

		ca->root = id;
		return;
	}

	slotId_t currentId = ca->root;
	slotId_t nextId = {INVALID_ID};

	link_t* current = root;
	link_t* next = NULL;

	while (true)
	{
		nextId = current->next;
		next = ca_get(ca, nextId);

		if (nextId.version == INVALID_VERSION)
		{
			link->prev = currentId;
			link->next.version = INVALID_VERSION;
			current->next = id;
			return;
		}

		if (ca->comparison != NULL && ca->comparison(link, next))
		{
			current->next = id;
			link->prev = currentId;
			link->next = nextId;
			next->prev = id;
			return;
		}

		currentId = nextId;
		current = next;
	}
}

void ca_reposition(chainAlloc_t* ca, slotId_t id)
{
	ca_remove(ca, id);
	ca_insert(ca, id);
}

void ca_move(chainAlloc_t* ca, slotId_t id, slotId_t target)
{
	ca_remove(ca, id);

	link_t* link = ca_get(ca, id);
	link_t* targetLink = ca_get(ca, target);

	link->prev = target;
	link->next = targetLink->next;

	if (targetLink->next.version != INVALID_VERSION)
	{
		link_t* nextLink = ca_get(ca, targetLink->next);
		nextLink->prev = id;
	}

	targetLink->next = id;
}

void ca_remove(chainAlloc_t* ca, slotId_t id)
{
	link_t* link = ca_get(ca, id);

	if (id.raw == ca->root.raw)
		ca->root = link->next;

	if (link->prev.version != INVALID_VERSION)
		((link_t*)ca_get(ca, link->prev))->next = link->next;
	
	if (link->next.version != INVALID_VERSION)
		((link_t*)ca_get(ca, link->next))->prev = link->prev;
}

slotId_t ca_createInsert(chainAlloc_t* ca, const void* initial)
{
	slotId_t id = ca_create(ca, initial);
	ca_insert(ca, id);
	return id;
}

void ca_removeFree(chainAlloc_t* ca, slotId_t id)
{
	ca_remove(ca, id);
	ca_free(ca, id);
}

slotId_t ca_find(chainAlloc_t* ca, const void* userData)
{
	assert(ca->find != NULL);

	link_t* current = ca_get(ca, ca->root);
	while (current != NULL)
	{
		bool result = ca->find(current, userData);
		if (result)
			return current->id;
		
		current = ca_get(ca, current->next);
	}

	return (slotId_t){.raw = 0xFFFFFFFFFFFFFFFF};
}

void* ca_get(chainAlloc_t* ca, slotId_t id)
{
	return sa_get(&ca->sa, id);
}