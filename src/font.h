#ifndef FONT_H
#define FONT_H
#include <SDL3/SDL.h>

void font_init(SDL_Renderer* renderer);
void font_cleanup();
void font_drawf(SDL_Renderer* renderer, int x, int y, const char* format, ...);

#endif