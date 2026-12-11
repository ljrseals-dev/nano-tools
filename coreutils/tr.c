/* tr - translate or delete characters
 * Usage: tr SET1 SET2
 *        tr -d SET1
 * Options:
 *   -d   delete characters in SET1, do not translate
 * Sets are simple strings; no ranges or character classes in this minimal version.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int dflag = 0;
static unsigned char map[256];
static int delete[256];

int main(int argc, char *argv[])
{
	int i;
	const char *set1, *set2 = NULL;
	size_t len1, len2;

	i = 1;
	if (i < argc && strcmp(argv[i], "-d") == 0) {
		dflag = 1;
		i++;
	}

	if (dflag) {
		if (argc - i != 1) {
			fprintf(stderr, "usage: tr -d SET1\n");
			return 1;
		}
		set1 = argv[i];
		memset(delete, 0, sizeof delete);
		for (; *set1; set1++)
			delete[(unsigned char)*set1] = 1;
	} else {
		if (argc - i != 2) {
			fprintf(stderr, "usage: tr SET1 SET2\n");
			return 1;
		}
		set1 = argv[i];
		set2 = argv[i + 1];
		len1 = strlen(set1);
		len2 = strlen(set2);
		for (i = 0; i < 256; i++)
			map[i] = (unsigned char)i;
		for (i = 0; i < (int)len1; i++) {
			unsigned char c = (unsigned char)set1[i];
			map[c] = (i < (int)len2) ? (unsigned char)set2[i] : (unsigned char)set2[len2 - 1];
		}
	}

	{
		int c;
		while ((c = getchar()) != EOF) {
			if (dflag) {
				if (!delete[c])
					putchar(c);
			} else {
				putchar(map[c]);
			}
		}
	}
	return 0;
}