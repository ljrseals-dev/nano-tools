#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* chmod - change file mode bits; octal modes only. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <sys/stat.h>
#include <stdint.h>

int main(int argc, char **argv)
{
	char *end;
	const char *p;
	unsigned long value;
	int i, status = 0;
	if (argc < 3) {
		fprintf(stderr, "usage: chmod OCTAL-MODE FILE...\n");
		return 1;
	}
	if (!argv[1][0]) {
		fprintf(stderr, "chmod: invalid mode: %s\n", argv[1]);
		return 1;
	}
	for (p = argv[1]; *p; p++) {
		if (*p < '0' || *p > '7') {
			fprintf(stderr, "chmod: invalid mode: %s\n", argv[1]);
			return 1;
		}
	}
	errno = 0;
	value = strtoul(argv[1], &end, 8);
	if (errno == ERANGE || end == argv[1] || *end || value > 07777UL) {
		fprintf(stderr, "chmod: invalid mode: %s\n", argv[1]);
		return 1;
	}
	for (i = 2; i < argc; i++) {
		if (chmod(argv[i], (mode_t)value) < 0) {
			fprintf(stderr, "chmod: %s: %s\n", argv[i], strerror(errno));
			status = 1;
		}
	}
	return status;
}
