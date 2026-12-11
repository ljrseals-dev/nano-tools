/* uniq - report or omit repeated lines
 * Usage: uniq [FILE]
 * Adjacent duplicate lines are omitted. Reads from stdin if no FILE.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

int main(int argc, char *argv[])
{
	FILE *fp = stdin;
	char prev[8192] = "";
	char buf[8192];
	int first = 1;

	if (argc > 2) {
		fprintf(stderr, "usage: uniq [FILE]\n");
		return 1;
	}
	if (argc == 2) {
		fp = fopen(argv[1], "r");
		if (!fp) {
			fprintf(stderr, "uniq: %s: %s\n", argv[1], strerror(errno));
			return 1;
		}
	}

	while (fgets(buf, sizeof buf, fp)) {
		if (first || strcmp(buf, prev) != 0) {
			fputs(buf, stdout);
			strcpy(prev, buf);
			first = 0;
		}
	}

	if (fp != stdin)
		fclose(fp);
	return 0;
}