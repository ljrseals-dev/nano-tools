#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* rm - remove files or directories
 * Usage: rm [-rf] FILE...
 * Options:
 *   -r, -R   remove directories and their contents recursively
 *   -f       ignore nonexistent files and arguments, never prompt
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

static int rflag = 0;
static int fflag = 0;

static int remove_path(const char *path);

static int remove_dir(const char *path)
{
	DIR *d;
	struct dirent *de;
	int status = 0;

	d = opendir(path);
	if (!d) {
		if (!fflag)
			fprintf(stderr, "rm: %s: %s\n", path, strerror(errno));
		return 1;
	}

	while ((de = readdir(d)) != NULL) {
		char buf[PATH_MAX];
		if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)
			continue;
		if (snprintf(buf, sizeof buf, "%s/%s", path, de->d_name) >= (int)sizeof buf) {
			fprintf(stderr, "rm: path too long\n");
			status = 1;
			continue;
		}
		if (remove_path(buf) != 0)
			status = 1;
	}
	closedir(d);

	if (rmdir(path) < 0) {
		if (!fflag)
			fprintf(stderr, "rm: %s: %s\n", path, strerror(errno));
		return 1;
	}
	return status;
}

static int remove_path(const char *path)
{
	struct stat st;

	if (lstat(path, &st) < 0) {
		if (!fflag)
			fprintf(stderr, "rm: %s: %s\n", path, strerror(errno));
		return fflag ? 0 : 1;
	}

	if (S_ISDIR(st.st_mode)) {
		if (!rflag) {
			fprintf(stderr, "rm: %s: is a directory\n", path);
			return 1;
		}
		return remove_dir(path);
	}

	if (unlink(path) < 0) {
		if (!fflag)
			fprintf(stderr, "rm: %s: %s\n", path, strerror(errno));
		return 1;
	}
	return 0;
}

int main(int argc, char *argv[])
{
	int i = 1;
	int status = 0;

	while (i < argc && argv[i][0] == '-' && argv[i][1] != '\0') {
		char *p = argv[i] + 1;
		while (*p) {
			switch (*p) {
			case 'r': case 'R': rflag = 1; break;
			case 'f': fflag = 1; break;
			default:
				fprintf(stderr, "rm: invalid option -- '%c'\n", *p);
				return 1;
			}
			p++;
		}
		i++;
	}

	if (i >= argc) {
		if (!fflag)
			fprintf(stderr, "usage: rm [-rf] FILE...\n");
		return fflag ? 0 : 1;
	}

	for (; i < argc; i++) {
		if (remove_path(argv[i]) != 0)
			status = 1;
	}
	return status;
}