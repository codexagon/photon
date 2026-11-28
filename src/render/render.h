#ifndef RENDER_H
#define RENDER_H

#include "parser/block/block.h"
#include "util/memory/arena.h"

char *getEscapedChar(char c, int *l);

int renderBlockContents(Arena *arena, Slice *text, TokenList *tlist, String *output);
int renderBlock(Arena *arena, Block *block, String *output);

String *mdToHTML(Arena *arena, BlockList *blist);

#endif
