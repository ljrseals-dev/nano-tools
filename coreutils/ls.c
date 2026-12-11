/* ls - list directory contents
 * Usage: ls [-la1] [FILE]...
 * Options:
 *   -l   long listing format
 *   -a   include entries whose names begin with .
 *   -1   list one file per line
 */
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <limits.h>
#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

static int aflag = 0;
static int lflag = 0;
static int oneflag = 0;

static void print_mode(mode_t mode)
{
	char s[11];
	s[0] = S_ISDIR(mode) ? 'd' :
	       S_ISLNK(mode) ? 'l' :
	       S_ISCHR(mode) ? 'c' :
	       S_ISBLK(mode) ? 'b' :
	       S_ISFIFO(mode) ? 'p' :
	       S_ISSOCK(mode) ? 's' : '-';
	s[1] = (mode & S_IRUSR) ? 'r' : '-';
	s[2] = (mode & S_IWUSR) ? 'w' : '-';
	s[3] = (mode & S_IXUSR) ? 'x' : '-';
	s[4] = (mode & S_IRGRP) ? 'r' : '-';
	s[5] = (mode & S_IWGRP) ? 'w' : '-';
	s[6] = (mode & S_IXGRP) ? 'x' : '-';
	s[7] = (mode & S_IROTH) ? 'r' : '-';
	s[8] = (mode & S_IWOTH) ? 'w' : '-';
	s[9] = (mode & S_IXOTH) ? 'x' : '-';
	s[10] = '\0';
	fputs(s, stdout);
}

static void print_long(const char *path, const char *name)
{
	struct stat st;
	char full[PATH_MAX];
	struct passwd *pw;
	struct group *gr;
	char timebuf[64];
	struct tm *tm;

	if (snprintf(full, sizeof full, "%s/%s", path, name) >= (int)sizeof full)
		return;
	if (lstat(full, &st) < 0) {
		perror(full);
		return;
	}

	print_mode(st.st_mode);
	printf(" %2lu", (unsigned long)st.st_nlink);

	pw = getpwuid(st.st_uid);
	gr = getgrgid(st.st_gid);
	printf(" %-8s %-8s",
	       pw ? pw->pw_name : "?",
	       gr ? gr->gr_name : "?");

	printf(" %8lld", (long long)st.st_size);

	tm = localtime(&st.st_mtime);
	if (tm)
		strftime(timebuf, sizeof timebuf, "%b %e %H:%M", tm);
	else
		strcpy(timebuf, "??? ?? ??:??");
	printf(" %s %s\n", timebuf, name);
}

static int list_dir(const char *path)
{
	DIR *d;
	struct dirent *de;
	int first = 1;

	d = opendir(path);
	if (!d) {
		fprintf(stderr, "ls: %s: %s\n", path, strerror(errno));
		return 1;
	}

	while ((de = readdir(d)) != NULL) {
		if (!aflag && de->d_name[0] == '.')
			continue;
		if (lflag) {
			print_long(path, de->d_name);
		} else {
			if (!first && !oneflag)
				putchar(' ');
			fputs(de->d_name, stdout);
			if (oneflag)
				putchar('\n');
			first = 0;
		}
	}
	if (!lflag && !oneflag && !first)
		putchar('\n');

	closedir(d);
	return 0;
}

static int list_file(const char *path)
{
	struct stat st;
	if (lstat(path, &st) < 0) {
		fprintf(stderr, "ls: %s: %s\n", path, strerror(errno));
		return 1;
	}
	if (S_ISDIR(st.st_mode))
		return list_dir(path);

	if (lflag) {
		print_long(".", path);
	} else {
		puts(path);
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
			case 'l': lflag = 1; break;
			case 'a': aflag = 1; break;
			case '1': oneflag = 1; break;
			default:
				fprintf(stderr, "ls: invalid option -- '%c'\n", *p);
				return 1;
			}
			p++;
		}
		i++;
	}

	if (i >= argc) {
		return list_dir(".");
	}

	for (; i < argc; i++) {
		if (list_file(argv[i]) != 0)
			status = 1;
	}
	return status;
}
