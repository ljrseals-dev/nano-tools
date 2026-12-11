#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* ln - make links between files
 * Usage: ln [-s] TARGET LINK_NAME
 * Options:
 *   -s   make symbolic links instead of hard links
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
	int sflag = 0;
	int i = 1;

	if (i < argc && strcmp(argv[i], "-s") == 0) {
		sflag = 1;
		i++;
	}

	if (argc - i != 2) {
		fprintf(stderr, "usage: ln [-s] TARGET LINK_NAME\n");
		return 1;
	}

	if (sflag) {
		if (symlink(argv[i], argv[i + 1]) < 0) {
			fprintf(stderr, "ln: %s: %s\n", argv[i + 1], strerror(errno));
			return 1;
		}
	} else {
		if (link(argv[i], argv[i + 1]) < 0) {
			fprintf(stderr, "ln: %s: %s\n", argv[i + 1], strerror(errno));
			return 1;
		}
	}
	return 0;
}