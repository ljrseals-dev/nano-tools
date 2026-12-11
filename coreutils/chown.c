#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* chown - change file owner and group; numeric IDs only. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>
#include <inttypes.h>
#include <unistd.h>
#include <sys/types.h>

static int parse_id(const char *s, uintmax_t *value)
{
	char *end;
	const unsigned char *p;
	if (!s || !*s) return 0;
	for (p = (const unsigned char *)s; *p; p++) {
		if (*p < '0' || *p > '9') return 0;
	}
	errno = 0;
	*value = strtoumax(s, &end, 10);
	return errno != ERANGE && end != s && *end == '\0';
}

int main(int argc, char **argv)
{
	uid_t uid = (uid_t)-1;
	gid_t gid = (gid_t)-1;
	char *colon;
	uintmax_t n;
	int i, status = 0, have_uid = 0, have_gid = 0;
	if (argc < 3) {
		fprintf(stderr, "usage: chown OWNER[:GROUP] FILE...\n");
		return 1;
	}
	colon = strchr(argv[1], ':');
	if (colon) {
		*colon = '\0';
		if (argv[1][0]) {
			if (!parse_id(argv[1], &n) || (uintmax_t)(uid_t)n != n) {
				fprintf(stderr, "chown: invalid user: %s\n", argv[1]);
				return 1;
			}
			uid = (uid_t)n; have_uid = 1;
		}
		if (colon[1]) {
			if (!parse_id(colon + 1, &n) || (uintmax_t)(gid_t)n != n) {
				fprintf(stderr, "chown: invalid group: %s\n", colon + 1);
				return 1;
			}
			gid = (gid_t)n; have_gid = 1;
		}
		if (!have_uid && !have_gid) {
			fprintf(stderr, "chown: invalid owner/group: :\n");
			return 1;
		}
	} else {
		if (!parse_id(argv[1], &n) || (uintmax_t)(uid_t)n != n) {
			fprintf(stderr, "chown: invalid user: %s\n", argv[1]);
			return 1;
		}
		uid = (uid_t)n; have_uid = 1;
	}
	for (i = 2; i < argc; i++) {
		if (chown(argv[i], uid, gid) < 0) {
			fprintf(stderr, "chown: %s: %s\n", argv[i], strerror(errno));
			status = 1;
		}
	}
	return status;
}
