#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* cp - copy files and directories
 * Usage: cp [-r] SOURCE DEST | cp [-r] SOURCE... DIRECTORY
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

static int rflag;

static int write_all(int fd, const char *buf, size_t len)
{
	size_t off = 0;
	while (off < len) {
		ssize_t n = write(fd, buf + off, len - off);
		if (n < 0 && errno == EINTR) continue;
		if (n <= 0) return -1;
		off += (size_t)n;
	}
	return 0;
}

static int copy_file(const char *src, const char *dst)
{
	int in = -1, out = -1, status = 1;
	char buf[16384];
	ssize_t n;
	struct stat srcst, dstst;

	in = open(src, O_RDONLY);
	if (in < 0) {
		fprintf(stderr, "cp: %s: %s\n", src, strerror(errno));
		return 1;
	}
	if (fstat(in, &srcst) < 0) {
		fprintf(stderr, "cp: %s: %s\n", src, strerror(errno));
		goto done;
	}
	if (!S_ISREG(srcst.st_mode)) {
		fprintf(stderr, "cp: %s: not a regular file\n", src);
		goto done;
	}

	/* Check before opening with truncation: source and destination may alias. */
	if (stat(dst, &dstst) == 0 && srcst.st_dev == dstst.st_dev &&
	    srcst.st_ino == dstst.st_ino) {
		fprintf(stderr, "cp: '%s' and '%s' are the same file\n", src, dst);
		goto done;
	}
	if (errno != 0 && errno != ENOENT) {
		/* stat may fail for reasons other than a missing destination. */
		if (stat(dst, &dstst) < 0 && errno != ENOENT) {
			fprintf(stderr, "cp: %s: %s\n", dst, strerror(errno));
			goto done;
		}
	}
	out = open(dst, O_WRONLY | O_CREAT, srcst.st_mode & 0777);
	if (out < 0) {
		fprintf(stderr, "cp: %s: %s\n", dst, strerror(errno));
		goto done;
	}
	if (fstat(out, &dstst) < 0) {
		fprintf(stderr, "cp: %s: %s\n", dst, strerror(errno));
		goto done;
	}
	if (srcst.st_dev == dstst.st_dev && srcst.st_ino == dstst.st_ino) {
		fprintf(stderr, "cp: '%s' and '%s' are the same file\n", src, dst);
		goto done;
	}
	if (ftruncate(out, 0) < 0) {
		fprintf(stderr, "cp: %s: %s\n", dst, strerror(errno));
		goto done;
	}
	while ((n = read(in, buf, sizeof buf)) > 0) {
		if (write_all(out, buf, (size_t)n) < 0) {
			fprintf(stderr, "cp: %s: write error: %s\n", dst, strerror(errno));
			goto done;
		}
	}
	if (n < 0) {
		fprintf(stderr, "cp: %s: read error: %s\n", src, strerror(errno));
		goto done;
	}
	status = 0;
done:
	if (in >= 0 && close(in) < 0) {
		fprintf(stderr, "cp: %s: close error: %s\n", src, strerror(errno));
		status = 1;
	}
	if (out >= 0 && close(out) < 0) {
		fprintf(stderr, "cp: %s: close error: %s\n", dst, strerror(errno));
		status = 1;
	}
	return status;
}

static int copy_entry(const char *, const char *);
static int copy_dir(const char *src, const char *dst)
{
	DIR *d;
	struct dirent *de;
	struct stat ss, ds;
	int status = 0, dst_created = 0;

	if (stat(src, &ss) < 0) {
		fprintf(stderr, "cp: %s: %s\n", src, strerror(errno));
		return 1;
	}
	if (stat(dst, &ds) == 0 && ss.st_dev == ds.st_dev && ss.st_ino == ds.st_ino) {
		fprintf(stderr, "cp: '%s' and '%s' are the same directory\n", src, dst);
		return 1;
	}
	if (mkdir(dst, ss.st_mode & 0777) < 0) {
		if (errno != EEXIST) {
			fprintf(stderr, "cp: %s: %s\n", dst, strerror(errno));
			return 1;
		}
	} else {
		dst_created = 1;
	}

	/*
	 * Resolve both paths after creation. If the destination is inside the
	 * source, remove only the empty directory created by this invocation.
	 * Never remove a pre-existing destination.
	 */
	{
		char real_src[PATH_MAX], real_dst[PATH_MAX];
		size_t src_len;
		if (!realpath(src, real_src) || !realpath(dst, real_dst)) {
			fprintf(stderr, "cp: cannot resolve source or destination path\n");
			if (dst_created) (void)rmdir(dst);
			return 1;
		}
		src_len = strlen(real_src);
		if (!strcmp(real_src, real_dst) ||
		    (strncmp(real_dst, real_src, src_len) == 0 &&
		     real_dst[src_len] == '/')) {
			fprintf(stderr, "cp: refusing to copy a directory into itself\n");
			if (dst_created) (void)rmdir(dst);
			return 1;
		}
	}

	d = opendir(src);
	if (!d) {
		fprintf(stderr, "cp: %s: %s\n", src, strerror(errno));
		return 1;
	}
	while ((de = readdir(d)) != NULL) {
		char sbuf[PATH_MAX], dbuf[PATH_MAX];
		int a, b;
		if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, "..")) continue;
		a = snprintf(sbuf, sizeof sbuf, "%s/%s", src, de->d_name);
		b = snprintf(dbuf, sizeof dbuf, "%s/%s", dst, de->d_name);
		if (a < 0 || b < 0 || (size_t)a >= sizeof sbuf || (size_t)b >= sizeof dbuf) {
			fprintf(stderr, "cp: path too long\n");
			status = 1;
			continue;
		}
		if (copy_entry(sbuf, dbuf)) status = 1;
	}
	if (closedir(d) < 0) status = 1;
	return status;
}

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
	/* Deliberately follow source symlinks, matching this tool's documented simple behavior. */
	return copy_file(src, dst);
}

int main(int argc, char **argv)
{
	int i = 1, status = 0, dst_is_dir = 0;
	struct stat st;
	const char *dst;
	while (i < argc && argv[i][0] == '-' && argv[i][1] != '\0') {
		const char *p;
		if (!strcmp(argv[i], "--")) { i++; break; }
		for (p = argv[i] + 1; *p; p++) {
			if (*p == 'r' || *p == 'R') rflag = 1;
			else { fprintf(stderr, "cp: invalid option -- '%c'\n", *p); return 1; }
		}
		i++;
	}
	if (argc - i < 2) {
		fprintf(stderr, "usage: cp [-r] SOURCE DEST\n       cp [-r] SOURCE... DIRECTORY\n");
		return 1;
	}
	dst = argv[argc - 1];
	if (stat(dst, &st) == 0 && S_ISDIR(st.st_mode)) dst_is_dir = 1;
	if (argc - i == 2 && !dst_is_dir) return copy_entry(argv[i], dst);
	if (!dst_is_dir) {
		fprintf(stderr, "cp: target '%s' is not a directory\n", dst);
		return 1;
	}
	for (; i < argc - 1; i++) {
		char dbuf[PATH_MAX];
		const char *base = strrchr(argv[i], '/');
		int n;
		base = base ? base + 1 : argv[i];
		n = snprintf(dbuf, sizeof dbuf, "%s/%s", dst, base);
		if (n < 0 || (size_t)n >= sizeof dbuf) {
			fprintf(stderr, "cp: path too long\n");
			status = 1;
			continue;
		}
		if (copy_entry(argv[i], dbuf)) status = 1;
	}
	return status;
}
