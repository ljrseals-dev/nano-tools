/* tee - read from standard input and write to standard output and files
 * Usage: tee [-a] [FILE]...
 * Options:
 *   -a   append to the given FILEs, do not overwrite
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define MAX_FILES 32

int main(int argc, char *argv[])
{
	int aflag = 0;
	int i = 1;
	FILE *fps[MAX_FILES];
	int nfps = 0;
	char buf[8192];
	size_t n;
	int status = 0;

	if (i < argc && strcmp(argv[i], "-a") == 0) {
		aflag = 1;
		i++;
	}

	for (; i < argc && nfps < MAX_FILES; i++) {
		fps[nfps] = fopen(argv[i], aflag ? "a" : "w");
		if (!fps[nfps]) {
			fprintf(stderr, "tee: %s: %s\n", argv[i], strerror(errno));
			status = 1;
		} else {
			nfps++;
		}
	}

	while ((n = fread(buf, 1, sizeof buf, stdin)) > 0) {
		if (fwrite(buf, 1, n, stdout) != n)
			status = 1;
		for (i = 0; i < nfps; i++) {
			if (fwrite(buf, 1, n, fps[i]) != n)
				status = 1;
		}
	}

	for (i = 0; i < nfps; i++)
		fclose(fps[i]);

	return status;
}