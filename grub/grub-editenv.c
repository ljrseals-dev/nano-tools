#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* grub-editenv - edit the GRUB environment block (minimal)
 * Usage:
 *   grub-editenv FILE create
 *   grub-editenv FILE list
 *   grub-editenv FILE set NAME=VALUE ...
 *   grub-editenv FILE unset NAME ...
 *
 * The environment block is a simple text file of NAME=VALUE lines
 * (not the binary 1024-byte block format of real GRUB).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define MAX_VARS 256
#define MAX_LINE 512

struct var {
	char *name;
	char *value;
};

static struct var vars[MAX_VARS];
static int nvars = 0;

static void load(const char *file)
{
	FILE *fp = fopen(file, "r");
	char buf[MAX_LINE];
	if (!fp)
		return;	/* empty is fine for create / first set */

	while (fgets(buf, sizeof buf, fp) && nvars < MAX_VARS) {
		char *eq, *nl;
		nl = strchr(buf, '\n');
		if (nl) *nl = '\0';
		if (buf[0] == '#' || buf[0] == '\0')
			continue;
		eq = strchr(buf, '=');
		if (!eq) continue;
		*eq = '\0';
		vars[nvars].name = strdup(buf);
		vars[nvars].value = strdup(eq + 1);
		nvars++;
	}
	fclose(fp);
}

static void save(const char *file)
{
	FILE *fp = fopen(file, "w");
	int i;
	if (!fp) {
		fprintf(stderr, "grub-editenv: cannot write %s: %s\n", file, strerror(errno));
		exit(1);
	}
	fprintf(fp, "# GRUB Environment Block (mini-unix-tools text format)\n");
	for (i = 0; i < nvars; i++)
		fprintf(fp, "%s=%s\n", vars[i].name, vars[i].value);
	fclose(fp);
}

static int find(const char *name)
{
	int i;
	for (i = 0; i < nvars; i++)
		if (strcmp(vars[i].name, name) == 0)
			return i;
	return -1;
}

static void set_var(const char *name, const char *value)
{
	int i = find(name);
	if (i >= 0) {
		free(vars[i].value);
		vars[i].value = strdup(value);
	} else if (nvars < MAX_VARS) {
		vars[nvars].name = strdup(name);
		vars[nvars].value = strdup(value);
		nvars++;
	}
}

static void unset_var(const char *name)
{
	int i = find(name);
	if (i < 0) return;
	free(vars[i].name);
	free(vars[i].value);
	vars[i] = vars[nvars - 1];
	nvars--;
}

int main(int argc, char *argv[])
{
	const char *file;
	const char *cmd;
	int i;

	if (argc < 3) {
		fprintf(stderr, "Usage: grub-editenv FILE create|list|set|unset ...\n");
		return 1;
	}

	file = argv[1];
	cmd = argv[2];

	if (strcmp(cmd, "create") == 0) {
		FILE *fp = fopen(file, "w");
		if (!fp) {
			perror(file);
			return 1;
		}
		fprintf(fp, "# GRUB Environment Block (mini-unix-tools)\n");
		fclose(fp);
		return 0;
	}

	load(file);

	if (strcmp(cmd, "list") == 0) {
		for (i = 0; i < nvars; i++)
			printf("%s=%s\n", vars[i].name, vars[i].value);
		return 0;
	}

	if (strcmp(cmd, "set") == 0) {
		for (i = 3; i < argc; i++) {
			char *eq = strchr(argv[i], '=');
			if (!eq) {
				fprintf(stderr, "grub-editenv: invalid assignment: %s\n", argv[i]);
				return 1;
			}
			*eq = '\0';
			set_var(argv[i], eq + 1);
		}
		save(file);
		return 0;
	}

	if (strcmp(cmd, "unset") == 0) {
		for (i = 3; i < argc; i++)
			unset_var(argv[i]);
		save(file);
		return 0;
	}

	fprintf(stderr, "grub-editenv: unknown command '%s'\n", cmd);
	return 1;
}