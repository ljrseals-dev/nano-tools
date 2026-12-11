#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* tail - output the last part of files
 * Usage: tail [-n N] [FILE]...
 * Options:
 *   -n N   output the last N lines (default 10)
 *
 * Simple implementation: keeps the last N lines in a circular buffer.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static long nlines = 10;

struct linebuf {
	char **lines;
	size_t size;
	size_t start;
	size_t count;
};

static void lb_init(struct linebuf *lb, size_t n)
{
	lb->lines = calloc(n, sizeof(char *));
	lb->size = n;
	lb->start = 0;
	lb->count = 0;
}

static void lb_add(struct linebuf *lb, const char *s)
{
	size_t idx;
	if (lb->count == lb->size) {
		free(lb->lines[lb->start]);
		lb->lines[lb->start] = NULL;
		lb->start = (lb->start + 1) % lb->size;
		lb->count--;
	}
	idx = (lb->start + lb->count) % lb->size;
	lb->lines[idx] = strdup(s);
	lb->count++;
}

static void lb_print(struct linebuf *lb)
{
	size_t i;
	for (i = 0; i < lb->count; i++) {
		size_t idx = (lb->start + i) % lb->size;
		fputs(lb->lines[idx], stdout);
	}
}

static void lb_free(struct linebuf *lb)
{
	size_t i;
	for (i = 0; i < lb->size; i++)
		free(lb->lines[i]);
	free(lb->lines);
}

static int tail_fp(FILE *fp, const char *name, int show_header)
{
	char buf[8192];
	struct linebuf lb;

	if (nlines <= 0) {
		/* just consume */
		while (fgets(buf, sizeof buf, fp))
			;
		return 0;
	}

	lb_init(&lb, (size_t)nlines);

	while (fgets(buf, sizeof buf, fp))
		lb_add(&lb, buf);

	if (ferror(fp)) {
		fprintf(stderr, "tail: read error\n");
		lb_free(&lb);
		return 1;
	}

	if (show_header && name)
		printf("==> %s <==\n", name);
	lb_print(&lb);
	lb_free(&lb);
	return 0;
}

int main(int argc, char *argv[])
{
	int i = 1;
	int status = 0;
	int nfiles;

	if (i < argc && strcmp(argv[i], "-n") == 0) {
		if (i + 1 >= argc) {
			fprintf(stderr, "tail: option requires an argument -- n\n");
			return 1;
		}
		nlines = strtol(argv[i + 1], NULL, 10);
		i += 2;
	}

	nfiles = argc - i;
	if (nfiles == 0)
		return tail_fp(stdin, NULL, 0);

	for (; i < argc; i++) {
		FILE *fp = fopen(argv[i], "r");
		if (!fp) {
			fprintf(stderr, "tail: %s: %s\n", argv[i], strerror(errno));
			status = 1;
			continue;
		}
		if (tail_fp(fp, argv[i], nfiles > 1) != 0)
			status = 1;
		fclose(fp);
		if (i + 1 < argc)
			putchar('\n');
	}
	return status;
}