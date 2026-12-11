#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
/* test / [ - evaluate conditional expressions. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>

static char **av;
static int ac, pos;

static int syntax_error(void)
{
	fprintf(stderr, "test: invalid expression\n");
	return 2;
}

static int integer_value(const char *s, long *v)
{
	char *end;
	if (!s || !*s) return 0;
	errno = 0;
	*v = strtol(s, &end, 10);
	return errno != ERANGE && end != s && *end == '\0';
}

static int unary_operator(const char *op)
{
	return !strcmp(op, "-e") || !strcmp(op, "-f") || !strcmp(op, "-d") ||
	       !strcmp(op, "-r") || !strcmp(op, "-w") || !strcmp(op, "-x") ||
	       !strcmp(op, "-s") || !strcmp(op, "-n") || !strcmp(op, "-z");
}

static int unary_test(const char *op, const char *arg)
{
	struct stat st;
	if (!strcmp(op, "-n")) return arg[0] != '\0';
	if (!strcmp(op, "-z")) return arg[0] == '\0';
	if (!strcmp(op, "-e") || !strcmp(op, "-f") || !strcmp(op, "-d") ||
	    !strcmp(op, "-r") || !strcmp(op, "-w") || !strcmp(op, "-x") ||
	    !strcmp(op, "-s")) {
		if (stat(arg, &st) < 0) return 0;
		if (!strcmp(op, "-e")) return 1;
		if (!strcmp(op, "-f")) return S_ISREG(st.st_mode);
		if (!strcmp(op, "-d")) return S_ISDIR(st.st_mode);
		if (!strcmp(op, "-r")) return access(arg, R_OK) == 0;
		if (!strcmp(op, "-w")) return access(arg, W_OK) == 0;
		if (!strcmp(op, "-x")) return access(arg, X_OK) == 0;
		return st.st_size > 0;
	}
	return -1;
}

static int parse_or(void);

static int parse_primary(void)
{
	const char *a, *op;
	int r;
	if (pos >= ac) return -1;
	if (!strcmp(av[pos], "!")) {
		pos++;
		r = parse_primary();
		return r < 0 ? -1 : !r;
	}
	if (!strcmp(av[pos], "(")) {
		pos++;
		r = parse_or();
		if (r < 0 || pos >= ac || strcmp(av[pos], ")")) return -1;
		pos++;
		return r;
	}
	/* POSIX unary tests place the operator before its operand: -n STRING. */
	if (unary_operator(av[pos])) {
		op = av[pos++];
		if (pos >= ac) return -1;
		return unary_test(op, av[pos++]);
	}
	a = av[pos++];
	if (pos + 1 < ac) {
		long x, y;
		op = av[pos];
		if (!strcmp(op, "=") || !strcmp(op, "==") || !strcmp(op, "!=")) {
			r = strcmp(a, av[pos + 1]) == 0;
			pos += 2;
			return !strcmp(op, "!=") ? !r : r;
		}
		if (!strcmp(op, "-eq") || !strcmp(op, "-ne") || !strcmp(op, "-lt") ||
		    !strcmp(op, "-le") || !strcmp(op, "-gt") || !strcmp(op, "-ge")) {
			if (!integer_value(a, &x) || !integer_value(av[pos + 1], &y)) return -2;
			pos += 2;
			if (!strcmp(op, "-eq")) return x == y;
			if (!strcmp(op, "-ne")) return x != y;
			if (!strcmp(op, "-lt")) return x < y;
			if (!strcmp(op, "-le")) return x <= y;
			if (!strcmp(op, "-gt")) return x > y;
			return x >= y;
		}
	}
	return a[0] != '\0';
}

static int parse_and(void)
{
	int lhs = parse_primary();
	if (lhs < 0) return lhs;
	while (pos < ac && !strcmp(av[pos], "-a")) {
		int rhs;
		pos++;
		rhs = parse_primary();
		if (rhs < 0) return rhs;
		lhs = lhs && rhs;
	}
	return lhs;
}

static int parse_or(void)
{
	int lhs = parse_and();
	if (lhs < 0) return lhs;
	while (pos < ac && !strcmp(av[pos], "-o")) {
		int rhs;
		pos++;
		rhs = parse_and();
		if (rhs < 0) return rhs;
		lhs = lhs || rhs;
	}
	return lhs;
}

int main(int argc, char **argv)
{
	const char *base = strrchr(argv[0], '/');
	int bracket, result;
	base = base ? base + 1 : argv[0];
	bracket = !strcmp(base, "[");
	if (bracket) {
		if (argc < 2 || strcmp(argv[argc - 1], "]")) return syntax_error();
		argc--;
	}
	av = argv + 1;
	ac = argc - 1;
	pos = 0;
	if (ac == 0) return 1;
	result = parse_or();
	if (result == -2) {
		fprintf(stderr, "test: integer expression expected\n");
		return 2;
	}
	if (result < 0 || pos != ac) return syntax_error();
	return result ? 0 : 1;
}
