#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* chmod - change file mode bits
 * Usage: chmod OCTAL-MODE FILE...
 * Only octal mode is supported in this minimal version.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>

int main(int argc, char *argv[])
{
	mode_t mode;
	char *end;
	int i;
	int status = 0;

	if (argc < 3) {
		fprintf(stderr, "usage: chmod OCTAL-MODE FILE...\n");
		return 1;
	}

	mode = (mode_t)strtol(argv[1], &end, 8);
	if (*end != '\0') {
		fprintf(stderr, "chmod: invalid mode: %s\n", argv[1]);
		return 1;
	}

	for (i = 2; i < argc; i++) {
		if (chmod(argv[i], mode) < 0) {
			fprintf(stderr, "chmod: %s: %s\n", argv[i], strerror(errno));
			status = 1;
		}
	}
	return status;
}