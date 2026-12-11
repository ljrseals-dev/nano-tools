#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* dirname - strip last component from file name
 * Usage: dirname NAME
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[])
{
	char *name;
	char *p;

	if (argc != 2) {
		fprintf(stderr, "usage: dirname NAME\n");
		return 1;
	}

	name = strdup(argv[1]);
	if (!name)
		return 1;

	/* strip trailing slashes */
	p = name + strlen(name);
	while (p > name + 1 && p[-1] == '/')
		*--p = '\0';

	p = strrchr(name, '/');
	if (!p) {
		puts(".");
	} else if (p == name) {
		puts("/");
	} else {
		*p = '\0';
		/* strip trailing slashes again */
		while (p > name + 1 && p[-1] == '/')
			*--p = '\0';
		puts(name);
	}
	free(name);
	return 0;
}