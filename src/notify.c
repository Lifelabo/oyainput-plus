#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <grp.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <linux/input.h> // common.h が __u16 を使う

#include "common.h"
#include "notify.h"

#define ICON_NAME "com.github.lifelabo.oyainput-plus"

static int enabled = TRUE;
static int user_set = FALSE;
static uid_t notify_uid = 0;
static gid_t notify_gid = 0;

void notify_set_user(uid_t uid, gid_t gid) {
	notify_uid = uid;
	notify_gid = gid;
	user_set = TRUE;
}

void notify_set_enabled(int is_enabled) {
	enabled = is_enabled;
}

void notify_send(int urgent, const char *message) {
	if (!urgent && !enabled) {
		return;
	}
	if (geteuid() == 0 && !user_set) {
		return; // root のまま notify-send を実行しない
	}

	// 二重に fork して、ゾンビプロセスを残さずに notify-send を実行する
	pid_t pid = fork();
	if (pid < 0) {
		return;
	}
	if (pid > 0) {
		waitpid(pid, NULL, 0);
		return;
	}
	if (fork() != 0) {
		_exit(0);
	}
	if (geteuid() == 0) {
		if (setgroups(1, &notify_gid) != 0 || setgid(notify_gid) != 0 || setuid(notify_uid) != 0) {
			_exit(1);
		}
	}
	int fd = open("/dev/null", O_RDWR);
	if (fd >= 0) {
		dup2(fd, STDIN_FILENO);
		dup2(fd, STDOUT_FILENO);
		dup2(fd, STDERR_FILENO);
		if (fd > STDERR_FILENO) close(fd);
	}
	execlp("notify-send", "notify-send",
		"-i", ICON_NAME,
		"-u", urgent ? "critical" : "normal",
		"-t", urgent ? "0" : "3000",
		PROGRAM_NAME, message, (char *)NULL);
	_exit(127);
}
