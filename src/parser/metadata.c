#include <ctype.h>
#include <stdbool.h>

#include "common.h"
#include "parser.h"

void metadataPrint(Metadata *m) {
	for (MetadataItem *item = m->itemHead; item != NULL; item = item->next) {
		slicePrint(item->key);
		printf(": ");
		slicePrint(item->value);
		printf("\n");
	}
}

static MetadataItem *metadataItemCreate(Arena *arena, Slice key, Slice value) {
	MetadataItem *newItem = arenaAlloc(arena, sizeof(MetadataItem));
	if (!newItem) {
		return NULL;
	}

	newItem->key = key;
	newItem->value = value;
	newItem->next = NULL;

	return newItem;
}

static bool metadataItemAdd(Arena *arena, Metadata *m, Slice key, Slice val) {
	if (!m || sliceNull(key) || sliceNull(val)) {
		return false;
	}

	MetadataItem *item = metadataItemCreate(arena, key, val);
	if (!item) {
		return false;
	}

	if (!m->itemHead) {
		m->itemHead = item;
	} else {
		m->itemTail->next = item;
	}
	m->itemTail = item;

	return true;
}

Slice metadataGetValue(Metadata *m, Slice key) {
	MetadataItem *curItem = m->itemHead;

	while (!(curItem == NULL || sliceEqual(curItem->key, key))) {
		curItem = curItem->next;
	}

	if (!curItem) {
		return SLICE_NULL;
	}

	return curItem->value;
}

static bool parseMetadataLine(Arena *arena, Metadata *m, String *f) {
	int keyLen = 0;
	char *keyStart = f->buf + f->idx;
	while (f->buf[f->idx] != ':' && f->buf[f->idx] != '\n') {
		keyLen++;
		f->idx++;
	}
	if (f->buf[f->idx] == '\n') {
		emitWarning("parser(metadata)", "couldn't find entry delimiter, skipping");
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

	return metadataItemAdd(arena, m, sliceMake(keyStart, keyLen),
	                       sliceMake(valueStart, valueLen));
}

static bool isMetadataPresent(String *f) {
	return strncmp(f->buf, "---", 3) == 0;
}

Metadata *parseMetadata(Arena *arena, String *f) {
	Metadata *m = arenaAlloc(arena, sizeof(Metadata));
	if (!m) {
		emitError("parser(metadata)", "couldn't parse file metadata");
		return NULL;
	}

	m->itemHead = NULL;
	m->itemTail = NULL;

	if (!isMetadataPresent(f)) {
		emitError("parser(metadata)", "couldn't find metadata section in file");
		return NULL;
	}

	// skip to first metadata entry
	while (!isalpha(f->buf[f->idx])) {
		f->idx++;
	}

	char *metadataEnd = strstr(f->buf + f->idx, "---");
	if (!metadataEnd) {
		emitError("parser(metadata)", "couldn't find end of metadata section");
		return NULL;
	}

	while (f->buf + f->idx != metadataEnd && f->buf[f->idx] != '\0') {
		if (!parseMetadataLine(arena, m, f)) {
			emitError("parser(metadata)", "couldn't parse metadata line");
			return NULL;
		}

		// don't skip over the closing '---'
		while (!isalnum(f->buf[f->idx]) && f->buf + f->idx != metadataEnd) {
			f->idx++;
		}
	}

	return m;
}

bool jumpOverMetadata(String *f) {
	if (!isMetadataPresent(f)) {
		emitError("parser", "metadata not found");
		return false;
	}

	f->idx = 3;

	while (f->buf[f->idx] != '\0' && strncmp(f->buf + f->idx, "---", 3) != 0) {
		f->idx++;
	}

	if (f->buf[f->idx] == '\0') {
		emitError("parser", "couldn't find end of metadata section");
		return false;
	}

	f->idx += 3;
	return true;
}
