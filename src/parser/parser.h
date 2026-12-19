#ifndef PARSER_H
#define PARSER_H

#include "block/block.h"
#include "token/token.h"
#include "util/memory/arena.h"
#include "util/str/str.h"

// metadata parsing
typedef struct metadata_item {
	Slice key;
	Slice value;
	struct metadata_item *next;
} MetadataItem;

typedef struct metadata {
	MetadataItem *itemHead;
	MetadataItem *itemTail;
} Metadata;

Slice metadataGetValue(Metadata *m, Slice key);
void metadataPrint(Metadata *m);

Metadata *parseMetadata(Arena *arena, String *f);
bool jumpOverMetadata(String *f);

// file "blockization" or whatever it's called
BlockList *makeBlocks(Arena *arena, String *f);

Block *makeHeadingBlock(Arena *arena, String *f);
Block *makeCodeBlock(Arena *arena, String *f);
Block *makeParagraphBlock(Arena *arena, String *f);
Block *makeBlockquoteBlock(Arena *arena, String *f);
Block *makeUnorderedListBlock(Arena *arena, String *f);
Block *makeOrderedListBlock(Arena *arena, String *f);

// inline parsing (tokenization)
bool makeTokens(Arena *arena, Block *block);

Token *makeBoldToken(Arena *arena, Slice *s, size_t *i, bool *isError);
Token *makeItalicToken(Arena *arena, Slice *s, size_t *i, bool *isError);
Token *makeCodespanToken(Arena *arena, Slice *s, size_t *i, bool *isError);
Token *makeHyperlinkToken(Arena *arena, Slice *s, size_t *i, bool *isError);
Token *makeImageToken(Arena *arena, Slice *s, size_t *i, bool *isError);

// overall parsing
bool parseMarkdown(Arena *arena, String *f, Metadata **metadata, BlockList **blist);

#endif
