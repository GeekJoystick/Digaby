#include "config.h"
#include <stdio.h>

static float volume;
static float frequency;
static bool pinned;

void config_init()
{
	volume = 1;
	frequency = 96.0f;
}

void config_cleanup()
{

}

void config_load()
{
	FILE* file = fopen("config.bin", "rb");
	if (file == NULL)
		return;

	fread(&volume, sizeof(float), 1, file);
	fread(&frequency, sizeof(float), 1, file);
	fread(&pinned, sizeof(bool), 1, file);

	fclose(file);
}

void config_save()
{
	FILE* file = fopen("config.bin", "wb");
	if (file == NULL)
		return;

	fwrite(&volume, sizeof(float), 1, file);
	fwrite(&frequency, sizeof(float), 1, file);
	fwrite(&pinned, sizeof(bool), 1, file);

	fclose(file);
}

float config_getFloat(uint16_t id)
{
	switch (id)
	{
		case CONFIG_ID_VOLUME:
			return volume;
		case CONFIG_ID_FREQUENCY:
			return frequency;
	}

	return 0.f;
}

void config_setFloat(uint16_t id, float value)
{
	switch (id)
	{
		case CONFIG_ID_VOLUME:
			volume = value;
			break;
		case CONFIG_ID_FREQUENCY:
			frequency = value;
			break;
	}
}

bool config_getBool(uint16_t id)
{
	switch (id)
	{
		case CONFIG_ID_PINNED:
			return pinned;
	}

	return false;
}

void config_setBool(uint16_t id, bool value)
{
	switch (id)
	{
		case CONFIG_ID_PINNED:
			pinned = value;
			break;
	}
}