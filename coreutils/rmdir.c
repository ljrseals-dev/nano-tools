/* rmdir - remove empty directories
 * Usage: rmdir DIRECTORY...
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
	int i;
	int status = 0;

	if (argc < 2) {
		fprintf(stderr, "usage: rmdir DIRECTORY...\n");
		return 1;
	}

	for (i = 1; i < argc; i++) {
		if (rmdir(argv[i]) < 0) {
			fprintf(stderr, "rmdir: %s: %s\n", argv[i], strerror(errno));
			status = 1;
		}
	}
	return status;
}