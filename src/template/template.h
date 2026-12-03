#ifndef TEMPLATE_H
#define TEMPLATE_H

#include "options/options.h"
#include "sitegen/sitegen.h"
#include "util/memory/arena.h"

size_t handlePlaceholder(Slice placeholder, Arena *arena, Page *page, Options *options,
                         String *out);

String *fillTemplate(Arena *arena, Page *page, Options *options);

#endif
