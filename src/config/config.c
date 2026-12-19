#include <ctype.h>

#include "config.h"
#include "util/str/str.h"
#include "util/util.h"

void configPrint(Config *c) {
	if (!c->head) {
		return;
	}
	for (ConfigItem *item = c->head; item != NULL; item = item->next) {
		slicePrint(item->key);
		printf(": ");
		slicePrint(item->value);
		printf("\n");
	}
}

Slice configGetValue(Config *c, Slice key) {
	ConfigItem *curItem = c->head;

	while (!(curItem == NULL || sliceEqual(curItem->key, key))) {
		curItem = curItem->next;
	}

	if (!curItem) {
		return SLICE_NULL;
	}

	return curItem->value;
}

static ConfigItem *optionItemCreate(Arena *arena, Slice key, Slice value) {
	ConfigItem *newItem = arenaAlloc(arena, sizeof(ConfigItem));
	if (!newItem) {
		return NULL;
	}

	newItem->key = key;
	newItem->value = value;
	newItem->next = NULL;

	return newItem;
}

static bool optionItemAdd(Arena *arena, Config *c, Slice key, Slice val) {
	if (!c || sliceNull(key) || sliceNull(val)) {
		return false;
	}

	ConfigItem *item = optionItemCreate(arena, key, val);
	if (!item) {
		return false;
	}

	if (!c->head) {
		c->head = item;
	} else {
		c->tail->next = item;
	}
	c->tail = item;

	return true;
}

static bool readConfigFileLine(Arena *arena, Config *c, String *f) {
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

	return optionItemAdd(arena, c, sliceMake(keyStart, keyLen),
	                     sliceMake(valueStart, valueLen));
}

Config *readConfigFile(Arena *arena, char *path) {
	String *f = readFile(arena, path);
	if (!f) {
		return NULL;
	}

	Config *config = arenaAlloc(arena, sizeof(Config));
	if (!config) {
		return NULL;
	}

	config->head = NULL;
	config->tail = NULL;

	while (!isalpha(f->buf[f->idx])) {
		f->idx++;
	}

	while (f->buf[f->idx] != '\0') {
		if (!readConfigFileLine(arena, config, f)) {
			emitError("config", "couldn't read config file");
			return NULL;
		}
	}

	return config;
}
