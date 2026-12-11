/* head - output the first part of files
 * Usage: head [-n N] [FILE]...
 * Options:
 *   -n N   print the first N lines instead of the first 10
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static long nlines = 10;

static int head_fp(FILE *fp, const char *name, int show_header)
{
	char buf[8192];
	long count = 0;

	if (show_header && name)
		printf("==> %s <==\n", name);

	while (count < nlines && fgets(buf, sizeof buf, fp)) {
		fputs(buf, stdout);
		count++;
	}
	if (ferror(fp)) {
		fprintf(stderr, "head: read error\n");
		return 1;
	}
	return 0;
}

int main(int argc, char *argv[])
{
	int i = 1;
	int status = 0;
	int nfiles;

	if (i < argc && strcmp(argv[i], "-n") == 0) {
		if (i + 1 >= argc) {
			fprintf(stderr, "head: option requires an argument -- n\n");
			return 1;
		}
		nlines = strtol(argv[i + 1], NULL, 10);
		if (nlines < 0)
			nlines = 0;
		i += 2;
	}

	nfiles = argc - i;
	if (nfiles == 0) {
		return head_fp(stdin, NULL, 0);
	}

	for (; i < argc; i++) {
		FILE *fp = fopen(argv[i], "r");
		if (!fp) {
			fprintf(stderr, "head: %s: %s\n", argv[i], strerror(errno));
			status = 1;
			continue;
		}
		if (head_fp(fp, argv[i], nfiles > 1) != 0)
			status = 1;
		fclose(fp);
		if (i + 1 < argc)
			putchar('\n');
	}
	return status;
}