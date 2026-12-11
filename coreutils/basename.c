#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* basename - strip directory and suffix from filenames
 * Usage: basename NAME [SUFFIX]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[])
{
	const char *name;
	const char *base;
	const char *suffix = NULL;
	size_t len, suflen;

	if (argc < 2 || argc > 3) {
		fprintf(stderr, "usage: basename NAME [SUFFIX]\n");
		return 1;
	}

	name = argv[1];
	if (argc == 3)
		suffix = argv[2];

	base = strrchr(name, '/');
	base = base ? base + 1 : name;

	if (suffix) {
		len = strlen(base);
		suflen = strlen(suffix);
		if (len > suflen && strcmp(base + len - suflen, suffix) == 0) {
			/* print without suffix */
			fwrite(base, 1, len - suflen, stdout);
			putchar('\n');
			return 0;
		}
	}
	puts(base);
	return 0;
}