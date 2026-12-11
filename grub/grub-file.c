/* grub-file - check file type / architecture for GRUB (minimal)
 * Usage: grub-file --is-ARCH FILE
 *        grub-file --is-x86-multiboot FILE
 *        grub-file --is-x86-multiboot2 FILE
 *        grub-file --is-arm-linux FILE
 *        ...
 *
 * Returns 0 if the file matches the requested type heuristic, 1 otherwise.
 * This is a very rough signature-based check, not a full GRUB probe.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>

static int is_elf(const unsigned char *buf, size_t n)
{
	return n >= 4 && buf[0] == 0x7f && buf[1] == 'E' && buf[2] == 'L' && buf[3] == 'F';
}

static int is_multiboot(const unsigned char *buf, size_t n)
{
	/* look for Multiboot magic 0x1BADB002 somewhere near the start */
	size_t i;
	for (i = 0; i + 4 <= n && i < 8192; i++) {
		if (buf[i] == 0x02 && buf[i+1] == 0xB0 &&
		    buf[i+2] == 0xAD && buf[i+3] == 0x1B)
			return 1;
	}
	return 0;
}

static int is_multiboot2(const unsigned char *buf, size_t n)
{
	size_t i;
	for (i = 0; i + 4 <= n && i < 8192; i++) {
		if (buf[i] == 0xD6 && buf[i+1] == 0x50 &&
		    buf[i+2] == 0x52 && buf[i+3] == 0xE8)
			return 1;
	}
	return 0;
}

int main(int argc, char *argv[])
{
	const char *opt;
	const char *file;
	unsigned char buf[8192];
	ssize_t n;
	int fd;
	int match = 0;

	if (argc != 3) {
		fprintf(stderr, "Usage: grub-file --is-ARCH FILE\n");
		return 1;
	}

	opt = argv[1];
	file = argv[2];

	fd = open(file, O_RDONLY);
	if (fd < 0) {
		fprintf(stderr, "grub-file: %s: %s\n", file, strerror(errno));
		return 1;
	}
	n = read(fd, buf, sizeof buf);
	close(fd);
	if (n < 0) {
		perror("read");
		return 1;
	}

	if (strcmp(opt, "--is-x86-multiboot") == 0)
		match = is_multiboot(buf, (size_t)n);
	else if (strcmp(opt, "--is-x86-multiboot2") == 0)
		match = is_multiboot2(buf, (size_t)n);
	else if (strcmp(opt, "--is-i386-linux") == 0 ||
	         strcmp(opt, "--is-x86_64-linux") == 0 ||
	         strcmp(opt, "--is-arm-linux") == 0 ||
	         strcmp(opt, "--is-arm64-linux") == 0)
		match = is_elf(buf, (size_t)n);	/* rough */
	else if (strcmp(opt, "--is-x86-bios-bootsector") == 0)
		match = (n >= 512 && buf[510] == 0x55 && buf[511] == 0xAA);
	else {
		fprintf(stderr, "grub-file: unsupported test '%s'\n", opt);
		return 1;
	}

	return match ? 0 : 1;
}