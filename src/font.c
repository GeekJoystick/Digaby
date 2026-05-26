#include "font.h"
#include <stdarg.h>
#include <stdio.h>
#include <src/data/font.h>
#include <SDL3/SDL_render.h>

SDL_Texture* fontTexture;

void font_init(SDL_Renderer* renderer)
{
	fontTexture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, 8, sizeof(fontData));

	uint32_t* pixels;
	int pitch;
	SDL_LockTexture(fontTexture, NULL, (void**)&pixels, &pitch);
	pitch /= sizeof(uint32_t);

	for (size_t y = 0; y < sizeof(fontData); y++)
	{
		uint32_t data = fontData[y];

		for (int x = 0; x < 8; x++)
		{
			pixels[y * pitch + x] = (data & (1 << (7 - x))) ? 0xFFFFFFFF : 0;
		}
	}

	SDL_UnlockTexture(fontTexture);
	SDL_SetTextureScaleMode(fontTexture, SDL_SCALEMODE_NEAREST);
}

void font_cleanup()
{
	SDL_DestroyTexture(fontTexture);
}

void font_drawf(SDL_Renderer* renderer, int x, int y, const char* format, ...)
{
	int dx = x;
	int dy = y;

	static char buffer[1024];
	va_list args;
	va_start(args, format);
	SDL_vsnprintf(buffer, sizeof(buffer), format, args);
	va_end(args);

	char* pointer = buffer;
	while (*pointer != 0 && pointer < buffer + sizeof(buffer))
	{
		uint8_t c = *(pointer++);
		if (c == '\n')
		{
			dx = x;
			dy += 16;
			continue;
		}

		if (c == ' ')
		{
			dx += 16;
			continue;
		}

		if (c < 0x20)
		{
			continue;
		}

		if (c == 0xC3)
		{
			c = *(pointer++) | 0x40;
		}

		SDL_FRect source = {
			0,
			c * 8.0f,
			8,
			8
		};

		SDL_FRect dest = {
			dx,
			dy,
			16,
			16
		};

		SDL_RenderTextureTiled(renderer, fontTexture, &source, 2, &dest);
		dx += 16;

		int width, height;
		SDL_GetCurrentRenderOutputSize(renderer, &width, &height);
		
		if (dx >= width - 16)
		{
			dx = x;
			dy += 16;
		}
	}

}