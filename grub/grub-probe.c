/* grub-probe - probe device information for GRUB (minimal)
 * Usage: grub-probe [OPTION] PATH
 * Options:
 *   -t, --target=TARGET   print the given target (fs, drive, device, ...)
 *   -d, --device          equivalent to -t device
 *   -v, --verbose
 *
 * This minimal version only supports a few targets and uses simple
 * heuristics / system calls. It does not understand GRUB device map.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/statfs.h>
#include <unistd.h>
#include <limits.h>

static int verbose = 0;

static void usage(void)
{
	fprintf(stderr,
		"Usage: grub-probe [OPTION] PATH\n"
		"  -t, --target=TARGET   fs | device | drive | abstraction\n"
		"  -d, --device          short for -t device\n"
		"  -v, --verbose\n"
		"  -h, --help\n");
	exit(1);
}

static const char *guess_fs(const char *path)
{
	struct statfs sfs;
	if (statfs(path, &sfs) < 0)
		return "unknown";
	/* magic numbers vary by platform; common ones */
	switch ((unsigned long)sfs.f_type) {
	case 0xEF53: return "ext2";	/* also ext3/ext4 */
	case 0x6969: return "nfs";
	case 0x4d44: return "vfat";
	case 0x5346544e: return "ntfs";
	case 0x9123683e: return "btrfs";
	case 0x58465342: return "xfs";
	default: return "unknown";
	}
}

int main(int argc, char *argv[])
{
	const char *target = "fs";
	const char *path = NULL;
	int i;

	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0)
			usage();
		else if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0)
			verbose = 1;
		else if (strcmp(argv[i], "-d") == 0 || strcmp(argv[i], "--device") == 0)
			target = "device";
		else if (strcmp(argv[i], "-t") == 0 || strcmp(argv[i], "--target") == 0) {
			if (++i >= argc) usage();
			target = argv[i];
		} else if (strncmp(argv[i], "--target=", 9) == 0)
			target = argv[i] + 9;
		else if (argv[i][0] == '-')
			usage();
		else
			path = argv[i];
	}

	if (!path) {
		fprintf(stderr, "grub-probe: no path given\n");
		return 1;
	}

	if (verbose)
		fprintf(stderr, "grub-probe: path=%s target=%s\n", path, target);

	if (strcmp(target, "fs") == 0) {
		puts(guess_fs(path));
	} else if (strcmp(target, "device") == 0 || strcmp(target, "drive") == 0) {
		/* very rough: just print the path itself or /dev guess */
		struct stat st;
		if (stat(path, &st) < 0) {
			fprintf(stderr, "grub-probe: %s: %s\n", path, strerror(errno));
			return 1;
		}
		/* minimal: we cannot resolve to a GRUB drive name without device.map */
		printf("(%s)\n", path);
	} else if (strcmp(target, "abstraction") == 0) {
		puts("");	/* none */
	} else {
		fprintf(stderr, "grub-probe: unsupported target '%s'\n", target);
		return 1;
	}
	return 0;
}