#ifndef TICK_H
#define TICK_H
#include <stdbool.h>
#include <inttypes.h>
#include <time.h>

typedef void(*tick_callback_t)(void*,uint64_t);

typedef struct
{
	uint64_t deltaTime;
	uint64_t logicResource;
	struct timespec lastTime;
} tick_t;

void tick_init(tick_t* tick, uint64_t fps);
void tick_update(tick_t* tick, tick_callback_t callback, void* userData);

#endif //TICK_H