#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* rm - remove files or directories
 * Usage: rm [-rf] [--] FILE...
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>
#include <limits.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

static int rflag;
static int fflag;

static int dangerous_recursive_target(const char *path)
{
	char resolved[PATH_MAX], cwd[PATH_MAX];
	size_t n;

	if (!realpath(path, resolved) || !getcwd(cwd, sizeof cwd))
		return 0; /* The later operation reports the actual path error. */

	if (strcmp(resolved, "/") == 0 || strcmp(resolved, cwd) == 0)
		return 1;

	/* Refuse deleting any ancestor of the process working directory. */
	n = strlen(resolved);
	return strncmp(cwd, resolved, n) == 0 &&
	       resolved[n - 1] == '/' ? 1 :
	       (strncmp(cwd, resolved, n) == 0 && cwd[n] == '/');
}

static int remove_path(const char *path);

static int remove_dir(const char *path)
{
	DIR *d = opendir(path);
	struct dirent *de;
	int status = 0;

	if (!d) {
		if (!fflag) fprintf(stderr, "rm: %s: %s\n", path, strerror(errno));
		return 1;
	}
	while ((de = readdir(d)) != NULL) {
		char buf[PATH_MAX];
		int n;
		if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, "..")) continue;
		n = snprintf(buf, sizeof buf, "%s/%s", path, de->d_name);
		if (n < 0 || (size_t)n >= sizeof buf) {
			fprintf(stderr, "rm: %s: path too long\n", path);
			status = 1;
			continue;
		}
		if (remove_path(buf)) status = 1;
	}
	if (closedir(d) < 0) {
		if (!fflag) fprintf(stderr, "rm: %s: %s\n", path, strerror(errno));
		status = 1;
	}
	if (rmdir(path) < 0) {
		if (!fflag) fprintf(stderr, "rm: %s: %s\n", path, strerror(errno));
		status = 1;
	}
	return status;
}

static int remove_path(const char *path)
{
	struct stat st;
	if (!strcmp(path, ".") || !strcmp(path, "..") || !strcmp(path, "/")) {
		fprintf(stderr, "rm: refusing to remove '%s'\n", path);
		return 1;
	}
	if (lstat(path, &st) < 0) {
		if (!fflag) fprintf(stderr, "rm: %s: %s\n", path, strerror(errno));
		return fflag ? 0 : 1;
	}
	if (S_ISDIR(st.st_mode)) {
		if (!rflag) {
			fprintf(stderr, "rm: %s: is a directory\n", path);
			return 1;
		}
		if (dangerous_recursive_target(path)) {
			fprintf(stderr, "rm: refusing to recursively remove '%s' (root, current directory, or its ancestor)\n", path);
			return 1;
		}
		return remove_dir(path);
	}
	if (unlink(path) < 0) {
		if (!fflag) fprintf(stderr, "rm: %s: %s\n", path, strerror(errno));
		return 1;
	}
	return 0;
}

int main(int argc, char **argv)
{
	int i = 1, status = 0;
	while (i < argc && argv[i][0] == '-' && argv[i][1] != '\0') {
		const char *p;
		if (!strcmp(argv[i], "--")) { i++; break; }
		if (!strcmp(argv[i], "-")) break;
		for (p = argv[i] + 1; *p; p++) {
			if (*p == 'r' || *p == 'R') rflag = 1;
			else if (*p == 'f') fflag = 1;
			else {
				fprintf(stderr, "rm: invalid option -- '%c'\n", *p);
				return 1;
			}
		}
		i++;
	}
	if (i >= argc) {
		if (!fflag) fprintf(stderr, "usage: rm [-rf] [--] FILE...\n");
		return fflag ? 0 : 1;
	}
	for (; i < argc; i++) if (remove_path(argv[i])) status = 1;
	return status;
}
