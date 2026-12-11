#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* mkdir - make directories
 * Usage: mkdir [-p] DIRECTORY...
 * Options:
 *   -p   no error if existing, make parent directories as needed
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>

static int mkdir_p(const char *path, mode_t mode)
{
	char tmp[4096];
	char *p;
	size_t len;

	len = strlen(path);
	if (len == 0 || len >= sizeof tmp)
		return -1;
	memcpy(tmp, path, len + 1);

	/* strip trailing slashes */
	while (len > 1 && tmp[len - 1] == '/')
		tmp[--len] = '\0';

	for (p = tmp + 1; *p; p++) {
		if (*p == '/') {
			*p = '\0';
			if (mkdir(tmp, mode) < 0 && errno != EEXIST)
				return -1;
			*p = '/';
		}
	}
	if (mkdir(tmp, mode) < 0 && errno != EEXIST)
		return -1;
	return 0;
}

int main(int argc, char *argv[])
{
	int pflag = 0;
	int i = 1;
	int status = 0;
	mode_t mode = 0777;

	if (argc > 1 && strcmp(argv[1], "-p") == 0) {
		pflag = 1;
		i = 2;
	}

	if (i >= argc) {
		fprintf(stderr, "usage: mkdir [-p] DIRECTORY...\n");
		return 1;
	}

	for (; i < argc; i++) {
		int r;
		if (pflag)
			r = mkdir_p(argv[i], mode);
		else
			r = mkdir(argv[i], mode);

		if (r < 0) {
			fprintf(stderr, "mkdir: %s: %s\n", argv[i], strerror(errno));
			status = 1;
		}
	}
	return status;
}