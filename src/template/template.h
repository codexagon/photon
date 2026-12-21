#ifndef TEMPLATE_H
#define TEMPLATE_H

#include "config/config.h"
#include "sitegen/sitegen.h"
#include "util/memory/arena.h"

size_t handlePlaceholder(Slice placeholder, Arena *arena, Page *page, Config *config,
                         String *out);

String *fillTemplate(Slice srcDirName, Arena *arena, Page *page, Config *config);

#endif
