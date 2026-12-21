#include "template.h"
#include "render/render.h"
#include "util/str/str.h"
#include "util/util.h"

static Slice getValue(Config *config, Page *page, Slice key) {
	Slice metadataValue = metadataGetValue(page->metadata, key);
	return sliceNull(metadataValue) ? configGetValue(config, key) : metadataValue;
}

size_t handlePlaceholder(Slice placeholder, Arena *arena, Page *page, Config *config,
                         String *out) {
	size_t placeholderLen = -1;

	if (sliceEqual(placeholder, sliceMake("content", 7))) {
		String *renderedHTML = mdToHTML(arena, page->content);
		if (!renderedHTML) {
			emitError("template", "couldn't render content for page '%.*s'",
			          (int)page->name.len, page->name.start);
			return placeholderLen;
		}
		stringAppend(arena, out, "%.*s", (int)renderedHTML->len, renderedHTML->buf);
		placeholderLen = renderedHTML->len;
	} else {
		Slice value = getValue(config, page, placeholder);
		if (sliceNull(value)) {
			emitError("template", "couldn't find value for placeholder '%.*s'",
			          (int)placeholder.len, placeholder.start);
			return placeholderLen;
		} else {
			stringAppendSlice(arena, out, value);
			placeholderLen = value.len;
		}
	}

	return placeholderLen;
}

String *fillTemplate(Slice srcDirName, Arena *arena, Page *page, Config *config) {
	Slice template = metadataGetValue(page->metadata, sliceMake("template", 8));
	if (sliceNull(template)) {
		return NULL;
	}

	int n = srcDirName.len + strlen("/.templates/.html") + template.len + 1;
	char templatePath[n];
	memset(templatePath, 0, n);

	snprintf(templatePath, n, "%.*s/.templates/%.*s.html", (int)srcDirName.len,
	         srcDirName.start, (int)template.len, template.start);

	String *templateFile = readFile(arena, templatePath);
	if (!templateFile) {
		emitError("template", "couldn't load template file '%s'", templatePath);
		return NULL;
	}

	String *filledTemplate = stringMake(arena, NULL, 1024);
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

			int written = handlePlaceholder(placeholder, arena, page, config, filledTemplate);
			if (written == -1) {
				emitError("template", "couldn't fill in placeholder '%.*s'", (int)placeholder.len,
				          placeholder.start);
				return NULL;
			}

			templateFile->idx += 2;
		} else {
			filledTemplate->buf[filledTemplate->len++] = templateFile->buf[templateFile->idx++];
		}
	}

	return filledTemplate;
}
