#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* mv - move (rename) files
 * Usage: mv SOURCE DEST
 *        mv SOURCE... DIRECTORY
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>
#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

int main(int argc, char *argv[])
{
	int i = 1;
	struct stat st;
	const char *dst;
	int ndst_is_dir = 0;
	int status = 0;

	if (argc < 3) {
		fprintf(stderr, "usage: mv SOURCE DEST\n"
		                "       mv SOURCE... DIRECTORY\n");
		return 1;
	}

	dst = argv[argc - 1];
	if (stat(dst, &st) == 0 && S_ISDIR(st.st_mode))
		ndst_is_dir = 1;

	if (argc == 3 && !ndst_is_dir) {
		if (rename(argv[1], dst) < 0) {
			fprintf(stderr, "mv: %s -> %s: %s\n", argv[1], dst, strerror(errno));
			return 1;
		}
		return 0;
	}

	if (!ndst_is_dir) {
		fprintf(stderr, "mv: target '%s' is not a directory\n", dst);
		return 1;
	}

	for (i = 1; i < argc - 1; i++) {
		char dbuf[PATH_MAX];
		const char *base = strrchr(argv[i], '/');
		base = base ? base + 1 : argv[i];
		if (snprintf(dbuf, sizeof dbuf, "%s/%s", dst, base) >= (int)sizeof dbuf) {
			fprintf(stderr, "mv: path too long\n");
			status = 1;
			continue;
		}
		if (rename(argv[i], dbuf) < 0) {
			fprintf(stderr, "mv: %s -> %s: %s\n", argv[i], dbuf, strerror(errno));
			status = 1;
		}
	}
	return status;
}