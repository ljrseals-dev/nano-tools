#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* cp - copy files and directories
 * Usage: cp [-r] SOURCE DEST
 *        cp [-r] SOURCE... DIRECTORY
 * Options:
 *   -r, -R   copy directories recursively
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <limits.h>
#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

static int rflag = 0;

static int copy_file(const char *src, const char *dst)
{
	int in, out;
	char buf[8192];
	ssize_t n;
	struct stat st;

	if (stat(src, &st) < 0) {
		fprintf(stderr, "cp: %s: %s\n", src, strerror(errno));
		return 1;
	}

	in = open(src, O_RDONLY);
	if (in < 0) {
		fprintf(stderr, "cp: %s: %s\n", src, strerror(errno));
		return 1;
	}

	out = open(dst, O_WRONLY | O_CREAT | O_TRUNC, st.st_mode & 0777);
	if (out < 0) {
		fprintf(stderr, "cp: %s: %s\n", dst, strerror(errno));
		close(in);
		return 1;
	}

	while ((n = read(in, buf, sizeof buf)) > 0) {
		if (write(out, buf, n) != n) {
			fprintf(stderr, "cp: write error: %s\n", strerror(errno));
			close(in);
			close(out);
			return 1;
		}
	}
	if (n < 0) {
		fprintf(stderr, "cp: read error: %s\n", strerror(errno));
		close(in);
		close(out);
		return 1;
	}

	close(in);
	close(out);
	return 0;
}

static int copy_dir(const char *src, const char *dst);

static int copy_entry(const char *src, const char *dst)
{
	struct stat st;
	if (lstat(src, &st) < 0) {
		fprintf(stderr, "cp: %s: %s\n", src, strerror(errno));
		return 1;
	}

	if (S_ISDIR(st.st_mode)) {
		if (!rflag) {
			fprintf(stderr, "cp: %s: is a directory (not copied)\n", src);
			return 1;
		}
		return copy_dir(src, dst);
	}
	if (S_ISLNK(st.st_mode)) {
		/* simple: copy the target content, not the link itself */
		return copy_file(src, dst);
	}
	return copy_file(src, dst);
}

static int copy_dir(const char *src, const char *dst)
{
	DIR *d;
	struct dirent *de;
	struct stat st;
	int status = 0;

	if (stat(src, &st) < 0) {
		fprintf(stderr, "cp: %s: %s\n", src, strerror(errno));
		return 1;
	}

	if (mkdir(dst, st.st_mode & 0777) < 0 && errno != EEXIST) {
		fprintf(stderr, "cp: %s: %s\n", dst, strerror(errno));
		return 1;
	}

	d = opendir(src);
	if (!d) {
		fprintf(stderr, "cp: %s: %s\n", src, strerror(errno));
		return 1;
	}

	while ((de = readdir(d)) != NULL) {
		char sbuf[PATH_MAX], dbuf[PATH_MAX];
		if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)
			continue;
		if (snprintf(sbuf, sizeof sbuf, "%s/%s", src, de->d_name) >= (int)sizeof sbuf ||
		    snprintf(dbuf, sizeof dbuf, "%s/%s", dst, de->d_name) >= (int)sizeof dbuf) {
			fprintf(stderr, "cp: path too long\n");
			status = 1;
			continue;
		}
		if (copy_entry(sbuf, dbuf) != 0)
			status = 1;
	}
	closedir(d);
	return status;
}

int main(int argc, char *argv[])
{
	int i = 1;
	int status = 0;
	struct stat st;
	const char *dst;
	int ndst_is_dir = 0;

	while (i < argc && argv[i][0] == '-' && argv[i][1] != '\0') {
		char *p = argv[i] + 1;
		while (*p) {
			if (*p == 'r' || *p == 'R')
				rflag = 1;
			else {
				fprintf(stderr, "cp: invalid option -- '%c'\n", *p);
				return 1;
			}
			p++;
		}
		i++;
	}

	if (argc - i < 2) {
		fprintf(stderr, "usage: cp [-r] SOURCE DEST\n"
		                "       cp [-r] SOURCE... DIRECTORY\n");
		return 1;
	}

	dst = argv[argc - 1];
	if (stat(dst, &st) == 0 && S_ISDIR(st.st_mode))
		ndst_is_dir = 1;

	if (argc - i == 2 && !ndst_is_dir) {
		/* single source -> dest file or new name */
		return copy_entry(argv[i], dst);
	}

	/* multiple sources or source into existing directory */
	if (!ndst_is_dir) {
		fprintf(stderr, "cp: target '%s' is not a directory\n", dst);
		return 1;
	}

	for (; i < argc - 1; i++) {
		char dbuf[PATH_MAX];
		const char *base = strrchr(argv[i], '/');
		base = base ? base + 1 : argv[i];
		if (snprintf(dbuf, sizeof dbuf, "%s/%s", dst, base) >= (int)sizeof dbuf) {
			fprintf(stderr, "cp: path too long\n");
			status = 1;
			continue;
		}
		if (copy_entry(argv[i], dbuf) != 0)
			status = 1;
	}
	return status;
}