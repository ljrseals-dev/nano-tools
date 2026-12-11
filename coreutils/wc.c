/* wc - print newline, word, and byte counts for each file
 * Usage: wc [-lwc] [FILE]...
 * Options:
 *   -l   print the newline counts
 *   -w   print the word counts
 *   -c   print the byte counts
 * Default: -lwc
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

static int lflag = 0, wflag = 0, cflag = 0;

static void count_fp(FILE *fp, const char *name,
                     unsigned long *lines, unsigned long *words, unsigned long *bytes)
{
	int c, inword = 0;
	*lines = *words = *bytes = 0;

	while ((c = getc(fp)) != EOF) {
		(*bytes)++;
		if (c == '\n')
			(*lines)++;
		if (isspace(c))
			inword = 0;
		else if (!inword) {
			inword = 1;
			(*words)++;
		}
	}
	if (ferror(fp)) {
		fprintf(stderr, "wc: %s: read error\n", name ? name : "stdin");
	}
}

static void print_counts(unsigned long lines, unsigned long words, unsigned long bytes,
                         const char *name)
{
	if (lflag) printf("%8lu", lines);
	if (wflag) printf("%8lu", words);
	if (cflag) printf("%8lu", bytes);
	if (name)  printf(" %s", name);
	putchar('\n');
}

int main(int argc, char *argv[])
{
	int i = 1;
	unsigned long tlines = 0, twords = 0, tbytes = 0;
	int status = 0;
	int nfiles = 0;

	while (i < argc && argv[i][0] == '-' && argv[i][1] != '\0') {
		char *p = argv[i] + 1;
		while (*p) {
			switch (*p) {
			case 'l': lflag = 1; break;
			case 'w': wflag = 1; break;
			case 'c': cflag = 1; break;
			default:
				fprintf(stderr, "wc: invalid option -- '%c'\n", *p);
				return 1;
			}
			p++;
		}
		i++;
	}
	if (!lflag && !wflag && !cflag)
		lflag = wflag = cflag = 1;

	if (i >= argc) {
		unsigned long lines, words, bytes;
		count_fp(stdin, NULL, &lines, &words, &bytes);
		print_counts(lines, words, bytes, NULL);
		return 0;
	}

	for (; i < argc; i++) {
		FILE *fp;
		unsigned long lines, words, bytes;
		nfiles++;
		fp = fopen(argv[i], "r");
		if (!fp) {
			fprintf(stderr, "wc: %s: %s\n", argv[i], strerror(errno));
			status = 1;
			continue;
		}
		count_fp(fp, argv[i], &lines, &words, &bytes);
		fclose(fp);
		print_counts(lines, words, bytes, argv[i]);
		tlines += lines;
		twords += words;
		tbytes += bytes;
	}

	if (nfiles > 1)
		print_counts(tlines, twords, tbytes, "total");

	return status;
}