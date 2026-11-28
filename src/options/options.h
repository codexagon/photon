#ifndef OPTIONS_H
#define OPTIONS_H

#include "util/str/str.h"

typedef struct option_item {
	Slice key;
	Slice value;
	struct option_item *next;
} OptionItem;

typedef struct {
	OptionItem *head;
	OptionItem *tail;
} Options;

Options *readConfigFile(Arena *arena, char *path);
void optionsPrint(Options *o);

#endif
