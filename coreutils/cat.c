/* cat - concatenate files and print on the standard output
 * Usage: cat [FILE]...
 * If no FILE or FILE is -, read standard input.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int cat_file(FILE *fp)
{
	char buf[8192];
	size_t n;

	while ((n = fread(buf, 1, sizeof buf, fp)) > 0) {
		if (fwrite(buf, 1, n, stdout) != n) {
			perror("cat: write error");
			return 1;
		}
	}
	if (ferror(fp)) {
		perror("cat: read error");
		return 1;
	}
	return 0;
}

int main(int argc, char *argv[])
{
	int status = 0;
	int i;

	if (argc == 1) {
		return cat_file(stdin);
	}

	for (i = 1; i < argc; i++) {
		FILE *fp;
		if (strcmp(argv[i], "-") == 0) {
			fp = stdin;
		} else {
			fp = fopen(argv[i], "r");
			if (!fp) {
				fprintf(stderr, "cat: %s: %s\n", argv[i], strerror(errno));
				status = 1;
				continue;
			}
		}
		if (cat_file(fp) != 0)
			status = 1;
		if (fp != stdin)
			fclose(fp);
	}
	return status;
}