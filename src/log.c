#include <stdio.h>
#include <stdarg.h>
#include <unistd.h>
#include <syslog.h>

#include <linux/input.h> // common.h が __u16 を使う

#include "common.h"
#include "log.h"

static int use_tty = TRUE;
static int verbose = FALSE;

void log_init(int is_verbose, int force_terminal) {
	verbose = is_verbose;
	use_tty = force_terminal || isatty(STDOUT_FILENO);
	if (!use_tty) {
		openlog(PROGRAM_NAME, LOG_PID, LOG_USER);
	}
}

int log_is_verbose() {
	return verbose && use_tty;
}

static void vlog(int priority, FILE *out, const char *prefix, const char *fmt, va_list ap) {
	if (use_tty) {
		fputs(prefix, out);
		vfprintf(out, fmt, ap);
		fputc('\n', out);
	} else {
		vsyslog(priority, fmt, ap);
	}
}

void log_info(const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vlog(LOG_INFO, stdout, "", fmt, ap);
	va_end(ap);
}

void log_warn(const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vlog(LOG_WARNING, stderr, "warning: ", fmt, ap);
	va_end(ap);
}

void log_error(const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vlog(LOG_ERR, stderr, "error: ", fmt, ap);
	va_end(ap);
}

void log_debug(const char *fmt, ...) {
	if (!log_is_verbose()) {
		return;
	}
	va_list ap;
	va_start(ap, fmt);
	fputs("debug: ", stdout);
	vfprintf(stdout, fmt, ap);
	fputc('\n', stdout);
	va_end(ap);
}
