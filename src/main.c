#include <stdarg.h>

#include "common.h"
#include "sitegen/sitegen.h"
#include "util/memory/arena.h"

void emitError(const char *type, const char *fmt, ...) {
	va_list args;
	va_start(args, fmt);
	fprintf(stderr, "\033[38;5;160;1m[ERROR] ");
	if (type != NULL) {
		fprintf(stderr, "%s: ", type);
	}
	vfprintf(stderr, fmt, args);
	fprintf(stderr, "\033[0m\n");
	va_end(args);
}

void emitWarning(const char *type, const char *fmt, ...) {
	va_list args;
	va_start(args, fmt);
	fprintf(stderr, "\033[38;5;214;1m[WARN] ");
	if (type != NULL) {
		fprintf(stderr, "%s: ", type);
	}
	vfprintf(stderr, fmt, args);
	fprintf(stderr, "\033[0m\n");
	va_end(args);
}

void emitInfo(const char *type, const char *fmt, ...) {
	va_list args;
	va_start(args, fmt);
	fprintf(stderr, "\033[38;5;245m[INFO] ");
	if (type != NULL) {
		fprintf(stderr, "%s: ", type);
	}
	vfprintf(stderr, fmt, args);
	fprintf(stderr, "\033[0m\n");
	va_end(args);
}

int main(int argc, char *argv[]) {
	if (argc > 3) {
		emitError("usage", "%s [src-dir [dest-dir]]", argv[0]);
		return -1;
	}

	char *srcDirName = argc >= 2 ? argv[1] : "content";
	char *destDirName = argc >= 3 ? argv[2] : "dest";

	Arena *arena = arenaCreate((long)1024 * 1024 * 1024); // 1 GB
	if (!arena) {
		emitError(NULL, "couldn't create site arena");
		return 1;
	}
	emitInfo(NULL, "created site arena");

	String *configFilePath = stringMake(arena, NULL, 0);
	stringWrite(arena, configFilePath, "%s/.siteconfig", srcDirName);
	Config *config = readConfigFile(arena, configFilePath->buf);
	if (!config) {
		return 4;
	}
	emitInfo(NULL, "read & parsed config file");

	Section *root = generateSiteIR(arena, srcDirName, destDirName);
	if (!root) {
		return 2;
	}
	emitInfo(NULL, "generated site IR & created directory structure");

	Arena *arenaScratch = arenaCreate((long)1024 * 1024 * 1024);
	if (!arenaScratch) {
		emitError(NULL, "couldn't create scratch arena");
		return 1;
	}
	emitInfo(NULL, "created scratch arena");

	if (!parseSite(arena, root)) {
		emitError("parser", "couldn't parse site");
		return 3;
	}
	emitInfo(NULL, "finished parsing site");

	generateFinalSite(arenaScratch, root, config, destDirName);
	emitInfo(NULL, "generated final site");

	arenaRelease(arenaScratch);
	arenaRelease(arena);
	return 0;
}
