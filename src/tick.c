#include "tick.h"
#include <stdio.h>
#include <SDL3/SDL.h>

static int64_t timespecDiff(struct timespec* timeA_p, struct timespec* timeB_p)
{
	return ((timeA_p->tv_sec * 1000000000) + timeA_p->tv_nsec) - 
			((timeB_p->tv_sec * 1000000000) + timeB_p->tv_nsec);
}

void tick_init(tick_t* tick, uint64_t fps)
{
	tick->deltaTime = 1000000 / fps;
	tick->logicResource = 0;
	clock_gettime(CLOCK_MONOTONIC, &tick->lastTime);
}

void tick_update(tick_t* tick, tick_callback_t callback, void* userData)
{
	struct timespec time;

	clock_gettime(CLOCK_MONOTONIC, &time);
	tick->logicResource += timespecDiff(&time, &tick->lastTime) / 1000;
	tick->lastTime = time;

	if (tick->logicResource < tick->deltaTime)
	{
		SDL_DelayNS((tick->deltaTime - tick->logicResource) * 1000);
		tick->logicResource = tick->deltaTime;
		clock_gettime(CLOCK_MONOTONIC, &tick->lastTime);
	}

	while (tick->logicResource >= tick->deltaTime)
	{
		if (callback != NULL)
			(*callback)(userData,tick->deltaTime);
		tick->logicResource -= tick->deltaTime;
	}
}