#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* chown - change file owner and group
 * Usage: chown OWNER[:GROUP] FILE...
 * OWNER and GROUP are numeric uid/gid in this minimal version.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>

int main(int argc, char *argv[])
{
	uid_t uid = (uid_t)-1;
	gid_t gid = (gid_t)-1;
	char *colon, *end;
	int i;
	int status = 0;

	if (argc < 3) {
		fprintf(stderr, "usage: chown OWNER[:GROUP] FILE...\n");
		return 1;
	}

	colon = strchr(argv[1], ':');
	if (colon) {
		*colon = '\0';
		if (argv[1][0] != '\0') {
			uid = (uid_t)strtol(argv[1], &end, 10);
			if (*end != '\0') {
				fprintf(stderr, "chown: invalid user: %s\n", argv[1]);
				return 1;
			}
		}
		if (colon[1] != '\0') {
			gid = (gid_t)strtol(colon + 1, &end, 10);
			if (*end != '\0') {
				fprintf(stderr, "chown: invalid group: %s\n", colon + 1);
				return 1;
			}
		}
	} else {
		uid = (uid_t)strtol(argv[1], &end, 10);
		if (*end != '\0') {
			fprintf(stderr, "chown: invalid user: %s\n", argv[1]);
			return 1;
		}
	}

	for (i = 2; i < argc; i++) {
		if (chown(argv[i], uid, gid) < 0) {
			fprintf(stderr, "chown: %s: %s\n", argv[i], strerror(errno));
			status = 1;
		}
	}
	return status;
}