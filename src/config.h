#ifndef CONFIG_H
#define CONFIG_H
#include <inttypes.h>

#define CONFIG_ID_VOLUME (0)
#define CONFIG_ID_FREQUENCY (1)
#define CONFIG_ID_PINNED (1)

void config_init();
void config_cleanup();
void config_load();
void config_save();
float config_getFloat(uint16_t id);
void config_setFloat(uint16_t id, float value);
bool config_getBool(uint16_t id);
void config_setBool(uint16_t id, bool value);

#endif