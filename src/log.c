#include <stdio.h>
#include <stdarg.h>
#include <unistd.h>
#include <syslog.h>

#include <linux/input.h> // common.h が __u16 を使う

#include "common.h"
#include "log.h"
#include "notify.h"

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

int log_has_terminal() {
	return use_tty;
}

// notify: 0=通知しない, 1=通常の通知, 2=エラーの通知 (端末がないときだけ送る)
static void vlog(int priority, FILE *out, const char *prefix, int notify,
	const char *fmt, va_list ap) {
	char msg[BUFSIZE];
	vsnprintf(msg, sizeof(msg), fmt, ap);
	if (use_tty) {
		fprintf(out, "%s%s\n", prefix, msg);
	} else {
		syslog(priority, "%s", msg);
		if (notify) {
			notify_send(notify == 2, msg);
		}
	}
}

void log_info(const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vlog(LOG_INFO, stdout, "", 0, fmt, ap);
	va_end(ap);
}

void log_notify(const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vlog(LOG_NOTICE, stdout, "", 1, fmt, ap);
	va_end(ap);
}

void log_warn(const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vlog(LOG_WARNING, stderr, "warning: ", 0, fmt, ap);
	va_end(ap);
}

void log_error(const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vlog(LOG_ERR, stderr, "error: ", 2, fmt, ap);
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
