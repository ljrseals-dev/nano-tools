#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* cut - remove sections from each line of files
 * Usage: cut -d DELIM -f LIST [FILE]...
 * Options:
 *   -d DELIM   use DELIM instead of TAB for field delimiter
 *   -f LIST    select only these fields (comma-separated, 1-based)
 * Minimal: only -d and -f supported. LIST is a single number or comma list.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define MAX_FIELDS 64

static char delim = '\t';
static int fields[MAX_FIELDS];
static int nfields = 0;

static void parse_list(const char *list)
{
	char *copy = strdup(list);
	char *tok = strtok(copy, ",");
	while (tok && nfields < MAX_FIELDS) {
		fields[nfields++] = atoi(tok);
		tok = strtok(NULL, ",");
	}
	free(copy);
}

static void process_line(char *line)
{
	char *tok;
	int fnum = 1;
	int first_out = 1;
	char *save = NULL;

	/* strip newline */
	size_t len = strlen(line);
	if (len && line[len - 1] == '\n')
		line[len - 1] = '\0';

	tok = strtok_r(line, &delim, &save);
	while (tok) {
		int j;
		for (j = 0; j < nfields; j++) {
			if (fields[j] == fnum) {
				if (!first_out)
					putchar(delim);
				fputs(tok, stdout);
				first_out = 0;
				break;
			}
		}
		fnum++;
		tok = strtok_r(NULL, &delim, &save);
	}
	putchar('\n');
}

int main(int argc, char *argv[])
{
	int i = 1;
	int status = 0;

	while (i < argc && argv[i][0] == '-') {
		if (strcmp(argv[i], "-d") == 0) {
			if (i + 1 >= argc) {
				fprintf(stderr, "cut: option requires an argument -- d\n");
				return 1;
			}
			delim = argv[i + 1][0];
			i += 2;
		} else if (strcmp(argv[i], "-f") == 0) {
			if (i + 1 >= argc) {
				fprintf(stderr, "cut: option requires an argument -- f\n");
				return 1;
			}
			parse_list(argv[i + 1]);
			i += 2;
		} else {
			fprintf(stderr, "cut: invalid option -- %s\n", argv[i]);
			return 1;
		}
	}

	if (nfields == 0) {
		fprintf(stderr, "usage: cut -d DELIM -f LIST [FILE]...\n");
		return 1;
	}

	if (i >= argc) {
		char buf[8192];
		while (fgets(buf, sizeof buf, stdin))
			process_line(buf);
		return 0;
	}

	for (; i < argc; i++) {
		FILE *fp = fopen(argv[i], "r");
		char buf[8192];
		if (!fp) {
			fprintf(stderr, "cut: %s: %s\n", argv[i], strerror(errno));
			status = 1;
			continue;
		}
		while (fgets(buf, sizeof buf, fp))
			process_line(buf);
		fclose(fp);
	}
	return status;
}