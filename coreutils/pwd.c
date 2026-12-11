#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* pwd - print name of current/working directory
 * Usage: pwd
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <limits.h>
#ifndef PATH_MAX
#define PATH_MAX 4096
#endif
#include <errno.h>

int main(void)
{
	char buf[PATH_MAX];

	if (getcwd(buf, sizeof buf) == NULL) {
		perror("pwd");
		return 1;
	}
	puts(buf);
	return 0;
}