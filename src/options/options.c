#include <ctype.h>

#include "options.h"
#include "util/str/str.h"
#include "util/util.h"

void optionsPrint(Options *o) {
	if (!o->head) {
		return;
	}
	for (OptionItem *item = o->head; item != NULL; item = item->next) {
		slicePrint(item->key);
		printf(": ");
		slicePrint(item->value);
		printf("\n");
	}
}

static OptionItem *optionItemCreate(Arena *arena, Slice key, Slice value) {
	OptionItem *newItem = arenaAlloc(arena, sizeof(OptionItem));
	if (!newItem) {
		return NULL;
	}

	newItem->key = key;
	newItem->value = value;
	newItem->next = NULL;

	return newItem;
}

static bool optionItemAdd(Arena *arena, Options *o, Slice key, Slice val) {
	if (!o || sliceNull(key) || sliceNull(val)) {
		return false;
	}

	OptionItem *item = optionItemCreate(arena, key, val);
	if (!item) {
		return false;
	}

	if (!o->head) {
		o->head = item;
	} else {
		o->tail->next = item;
	}
	o->tail = item;

	return true;
}

static bool readConfigFileLine(Arena *arena, Options *o, String *f) {
	int keyLen = 0;
	char *keyStart = f->buf + f->idx;
	while (f->buf[f->idx] != ':' && f->buf[f->idx] != '\n') {
		keyLen++;
		f->idx++;
	}
	if (f->buf[f->idx] == '\n') {
		emitWarning("config", "couldn't find entry delimiter, skipping");
		return false;
	}

	while (!isalnum(f->buf[f->idx])) {
		f->idx++;
	}

	int valueLen = 0;
	char *valueStart = f->buf + f->idx;
	while (f->buf[f->idx] != '\n' && f->buf[f->idx] != '\0') {
		valueLen++;
		f->idx++;
	}
	if (f->buf[f->idx] != '\0') {
		f->idx++;
	}

	return optionItemAdd(arena, o, sliceMake(keyStart, keyLen),
	                     sliceMake(valueStart, valueLen));
}

Options *readConfigFile(Arena *arena, char *path) {
	String *f = readFile(arena, path);
	if (!f) {
		return NULL;
	}

	Options *options = arenaAlloc(arena, sizeof(Options));
	if (!options) {
		return NULL;
	}

	options->head = NULL;
	options->tail = NULL;

	while (!isalpha(f->buf[f->idx])) {
		f->idx++;
	}

	while (f->buf[f->idx] != '\0') {
		if (!readConfigFileLine(arena, options, f)) {
			emitError("config", "couldn't read config file");
			return NULL;
		}
	}

	return options;
}
