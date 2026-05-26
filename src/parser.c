#include "parser.h"
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <SDL3/SDL_mixer.h>
#include "radio.h"
#include "station.h"
#include "metadata.h"

static radio_t* radio;
MIX_Mixer* mixer;
station_t station;
bool stationOpened;
int lineCounter;

void handle_station(char* argument);
void handle_frequency(char* argument);
void handle_shuffle(char* argument);
void handle_music(char* argument);
void handle_endstation();

void parse(FILE* file, radio_t* r, MIX_Mixer* m)
{
	char buffer[300];
	stationOpened = false;
	lineCounter = 0; 
	radio = r;
	mixer = m;

	while (!feof(file))
	{
		lineCounter++;
		fgets(buffer, sizeof(buffer), file);
		
		char* firstSpace = strchr(buffer, ' ');
		char* argument = NULL;

		if (firstSpace != NULL)
		{
			firstSpace[0] = '\0';
			argument = firstSpace + 1;
			char* eol = strchr(argument, '\n');

			if (eol != NULL)
				eol[0] = '\0';

			eol = strchr(argument, '\r');

			if (eol != NULL)
				eol[0] = '\0';
		}

		if (strncmp(buffer, "station", 7) == 0)
		{
			handle_station(argument);
		}
		else if (strncmp(buffer, "frequency", 7) == 0)
		{
			handle_frequency(argument);
		}
		else if (strncmp(buffer, "shuffle", 7) == 0)
		{
			handle_shuffle(argument);
		}
		else if (strncmp(buffer, "music", 7) == 0)
		{
			handle_music(argument);
		}
		else if (strncmp(buffer, "endstation", 7) == 0)
		{
			handle_endstation();
		}
	}
}

void handle_station(char* argument)
{
	if (stationOpened)
	{
		printf("Error %i: station is already opened!\n", lineCounter);
		exit(1);
	}

	station = (station_t){ 0 };
	station_create(&station, argument, 0, 0);
	stationOpened = true;
}

void handle_frequency(char* argument)
{
	//printf("%s\n", argument);

	char* predictedEnd = argument + strlen(argument);
	char* endPointer;
	float frequency = strtof(argument, &endPointer);

	//printf("%p, %p, %p, %s\n", predictedEnd, endPointer, argument, argument);

	if (endPointer != predictedEnd)
	{
		printf("Error %i: invalid frequency number!\n", lineCounter);
		exit(1);
	}

	station.frequency = frequency;
}

void handle_shuffle(char* argument)
{
	bool shuffle;

	if (strncmp(argument, "true", 4) == 0)
	{
		shuffle = true;
	}
	else if (strncmp(argument, "false", 5) == 0)
	{
		shuffle = false;
	}
	else
	{
		printf("Error %i: invalid shuffle boolean!\n", lineCounter);
		exit(1);
	}

	station.flags |= shuffle ? SF_SHUFFLED : 0;
}

void handle_music(char* argument)
{
	station_add(&station, argument, mixer);
}

void handle_endstation()
{
	if (!stationOpened)
	{
		printf("Error %i: station is already closed!\n", lineCounter);
		exit(1);
	}

	stationOpened = false;
	radio_addStation(radio, &station);
}