#ifndef CONFIG_H
#define CONFIG_H

#include "util/str/str.h"

typedef struct option_item {
	Slice key;
	Slice value;
	struct option_item *next;
} ConfigItem;

typedef struct {
	ConfigItem *head;
	ConfigItem *tail;
} Config;

Config *readConfigFile(Arena *arena, char *path);

Slice configGetValue(Config *c, Slice key);
void configPrint(Config *c);

#endif
