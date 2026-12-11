/* echo - write arguments to standard output
 * Usage: echo [STRING]...
 *        echo -n [STRING]...
 * Options:
 *   -n   do not output the trailing newline
 */
#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
	int i = 1;
	int nflag = 0;

	if (argc > 1 && strcmp(argv[1], "-n") == 0) {
		nflag = 1;
		i = 2;
	}

	for (; i < argc; i++) {
		fputs(argv[i], stdout);
		if (i + 1 < argc)
			putchar(' ');
	}
	if (!nflag)
		putchar('\n');

	return 0;
}