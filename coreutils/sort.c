#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* sort - sort lines of text files
 * Usage: sort [FILE]...
 * Simple lexicographic sort of all lines. Reads all into memory.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static char **lines;
static size_t nlines;
static size_t capacity;

static int cmp(const void *a, const void *b)
{
	return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static void add_line(const char *s)
{
	if (nlines >= capacity) {
		capacity = capacity ? capacity * 2 : 64;
		lines = realloc(lines, capacity * sizeof(char *));
		if (!lines) {
			perror("sort");
			exit(1);
		}
	}
	lines[nlines++] = strdup(s);
}

static void read_fp(FILE *fp)
{
	char buf[8192];
	while (fgets(buf, sizeof buf, fp))
		add_line(buf);
}

int main(int argc, char *argv[])
{
	int i;
	int status = 0;

	if (argc == 1) {
		read_fp(stdin);
	} else {
		for (i = 1; i < argc; i++) {
			FILE *fp = fopen(argv[i], "r");
			if (!fp) {
				fprintf(stderr, "sort: %s: %s\n", argv[i], strerror(errno));
				status = 1;
				continue;
			}
			read_fp(fp);
			fclose(fp);
		}
	}

	qsort(lines, nlines, sizeof(char *), cmp);

	for (i = 0; i < (int)nlines; i++) {
		fputs(lines[i], stdout);
		free(lines[i]);
	}
	free(lines);
	return status;
}