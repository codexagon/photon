#include "template.h"
#include "render/render.h"
#include "util/str/str.h"
#include "util/util.h"

static Slice getOptionValue(Options *options, Slice key) {
	OptionItem *curItem = options->head;

	while (!(curItem == NULL || sliceEqual(curItem->key, key))) {
		curItem = curItem->next;
	}

	if (!curItem) {
		emitError("template", "couldn't find option in config");
		return SLICE_NULL;
	}

	return curItem->value;
}

static Slice getMetadataValue(Page *page, Slice key) {
	MetadataItem *curItem = page->metadata->itemHead;

	while (!(curItem == NULL || sliceEqual(curItem->key, key))) {
		curItem = curItem->next;
	}

	if (!curItem) {
		emitError("template", "couldn't find metadata field");
		return SLICE_NULL;
	}

	return curItem->value;
}

size_t handlePlaceholder(Slice placeholder, Arena *arena, Page *page, Options *options,
                         String *out) {
	size_t placeholderLen = -1;

	if (sliceEqual(placeholder, sliceMake("content", 7))) {
		String *renderedHTML = mdToHTML(arena, page->content);
		if (!renderedHTML) {
			emitError("template", "couldn't write body");
			return placeholderLen;
		}
		stringAppend(arena, out, "%.*s", (int)renderedHTML->len, renderedHTML->buf);
		placeholderLen = renderedHTML->len;
	} else {
		// for title, date, tags (stuff in metadata)
		Slice value = getMetadataValue(page, placeholder);
		if (sliceNull(value)) {
			// config file stuff
			value = getOptionValue(options, placeholder);
			if (sliceNull(value)) {
				return placeholderLen;
			}
			stringAppendSlice(arena, out, value);
			placeholderLen = value.len;
		} else {
			stringAppendSlice(arena, out, value);
			placeholderLen = value.len;
		}
	}

	return placeholderLen;
}

String *fillTemplate(Arena *arena, Page *page, Options *options) {
	Slice template = getMetadataValue(page, sliceMake("template", 8));
	if (sliceNull(template)) {
		return NULL;
	}

	int n = strlen("templates/.txt") + template.len + 1;
	char templatePath[n];
	memset(templatePath, 0, n);

	snprintf(templatePath, n, "templates/%.*s.txt", (int)template.len, template.start);

	String *templateFile = readFile(arena, templatePath);
	if (!templateFile) {
		emitError("template", "couldn't load template file");
		return NULL;
	}

	// since i don't know what the final size is gonna be
	String *filledTemplate = stringMake(arena, NULL, 3 * templateFile->len);
	if (!filledTemplate) {
		emitError("template", "couldn't allocate output buffer");
		return NULL;
	}

	templateFile->idx = 0;
	while (templateFile->idx < templateFile->len) {
		if (strncmp(templateFile->buf + templateFile->idx, "{{", 2) == 0) {
			templateFile->idx += 2;

			char *placeholderStart = templateFile->buf + templateFile->idx;
			size_t placeholderLen = 0;
			while (strncmp(templateFile->buf + templateFile->idx, "}}", 2) != 0) {
				templateFile->idx++;
				placeholderLen++;
			}

			Slice placeholder = sliceMake(placeholderStart, placeholderLen);

			int written = handlePlaceholder(placeholder, arena, page, options, filledTemplate);
			if (written == -1) {
				emitError("template", "couldn't fill in placeholder");
				return NULL;
			}

			templateFile->idx += 2;
		} else {
			filledTemplate->buf[filledTemplate->len++] = templateFile->buf[templateFile->idx++];
		}
	}

	return filledTemplate;
}
