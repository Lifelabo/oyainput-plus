#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <time.h>
#include <pwd.h>
#include <linux/uinput.h>

#include "common.h"
#include "functions.h"
#include "config.h"
#include "control.h"
#include "log.h"
#include "notify.h"
#include <stdarg.h>

// ランチャーから実行されたとき (端末がないとき) は、結果を通知で知らせる
static Boolean from_launcher = FALSE;

// 結果を表示する。urgent ならエラーとして stderr に出す。notify なら端末がないとき通知も送る。
static void report(Boolean urgent, Boolean notify, const char *fmt, ...)
	__attribute__((format(printf, 3, 4)));
static void report(Boolean urgent, Boolean notify, const char *fmt, ...) {
	char msg[BUFSIZE];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(msg, sizeof(msg), fmt, ap);
	va_end(ap);
	if (urgent) {
		fprintf(stderr, "error: %s\n", msg);
	} else {
		printf("%s\n", msg);
	}
	if (from_launcher && (urgent || notify)) {
		notify_send(urgent, msg);
	}
}

struct passwd *resolve_target_user(const char *arg_user_name) {
	uid_t ruid = getuid();
	struct passwd *pw = NULL;

	if (ruid != 0) {
		// 一般ユーザーが起動した場合は、本人以外を指定できない。
		// (setuid root のため、他人や root を指定できると権限昇格になる)
		pw = getpwuid(ruid);
		if (pw == NULL) {
			die("Cannot get user information (uid %d).", (int)ruid);
		}
		if (arg_user_name != NULL && strcmp(arg_user_name, pw->pw_name) != 0) {
			die("Only root can specify another user: %s", arg_user_name);
		}
		return pw;
	}

	// root の場合: 引数 > SUDO_USER > USER の順に決める
	const char *name = arg_user_name;
	if (name == NULL) name = getenv("SUDO_USER");
	if (name == NULL) name = getenv("USER");
	if (name == NULL) name = "root";
	pw = getpwnam(name);
	if (pw == NULL) {
		die("Invalid user name: %s", name);
	}
	return pw;
}

static void drop_privileges() {
	if (setgid(getgid()) != 0 || setuid(getuid()) != 0) {
		die("Failed to drop privileges: %s", strerror(errno));
	}
}

static void sleep_ms(long ms) {
	struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
	nanosleep(&ts, NULL);
}

static void print_state(pid_t pid, Boolean notify) {
	report(FALSE, notify, "%s is running (pid %d): %s", PROGRAM_NAME, (int)pid,
		exist_file(PAUSE_FILE) ? "paused" : "active");
}

static int send_signal(pid_t pid, int sig) {
	if (kill(pid, sig) != 0) {
		if (errno == EPERM) {
			report(TRUE, TRUE, "Permission denied. %s (pid %d) is run by another user.",
				PROGRAM_NAME, (int)pid);
		} else {
			report(TRUE, TRUE, "Cannot send signal to pid %d: %s", (int)pid, strerror(errno));
		}
		return EXIT_FAILURE;
	}
	return EXIT_SUCCESS;
}

static int list_keyboards() {
	KBDDEVINFO devs[5];
	int devcnt = 0;
	if (!find_kbdevent_info(devs, &devcnt, 5)) {
		fprintf(stderr, "error: Cannot read /proc/bus/input/devices\n");
		return EXIT_FAILURE;
	}
	if (devcnt == 0) {
		printf("No keyboard found.\n");
		return EXIT_FAILURE;
	}
	for (int i = 0; i < devcnt; i++) {
		printf("%d: %s (%sevent%s)\n", i, devs[i].name, INPUT_EVENT_PATH, devs[i].devno);
	}
	printf("\nTo choose one, set KEYBOARDNAME=<name> in ~/.oyainputconf\n");
	return EXIT_SUCCESS;
}

int run_control_command(COMMAND cmd) {
	drop_privileges();
	from_launcher = !isatty(STDOUT_FILENO);

	if (cmd == CMD_LIST_KEYBOARDS) {
		return list_keyboards();
	}

	pid_t pid;
	if (find_running_pids(PROGRAM_NAME, &pid, 1) == 0) {
		report(FALSE, TRUE, "%s is not running.", PROGRAM_NAME);
		// --status は LSB の慣例に合わせて「停止中」を 3 で返す
		return (cmd == CMD_STATUS) ? 3 : EXIT_FAILURE;
	}

	switch (cmd) {
	case CMD_STATUS:
		print_state(pid, TRUE);
		return EXIT_SUCCESS;

	case CMD_STOP:
		if (send_signal(pid, SIGTERM) != EXIT_SUCCESS) {
			return EXIT_FAILURE;
		}
		// 終了するまで最大5秒待つ
		for (int i = 0; i < 50; i++) {
			sleep_ms(100);
			if (kill(pid, 0) != 0 && errno == ESRCH) {
				printf("%s stopped.\n", PROGRAM_NAME);
				return EXIT_SUCCESS;
			}
		}
		report(TRUE, TRUE, "%s (pid %d) did not stop.", PROGRAM_NAME, (int)pid);
		return EXIT_FAILURE;

	case CMD_PAUSE:
	case CMD_RESUME:
	case CMD_TOGGLE: {
		int sig = (cmd == CMD_PAUSE) ? SIGRTMIN : (cmd == CMD_RESUME) ? SIGRTMIN + 1 : SIGRTMIN + 2;
		if (send_signal(pid, sig) != EXIT_SUCCESS) {
			return EXIT_FAILURE;
		}
		sleep_ms(200); // 状態が反映されるのを待つ
		print_state(pid, FALSE); // 通知は動作中のプロセスが送る
		return EXIT_SUCCESS;
	}

	default:
		return EXIT_FAILURE;
	}
}

// キーボードが複数あり、端末から実行されているときは、使うキーボードを選んでもらう。
// 選ばれなかったときは name を空のままにする。
static void choose_keyboard(char *name, size_t size) {
	KBDDEVINFO devs[5];
	int devcnt = 0;
	if (!find_kbdevent_info(devs, &devcnt, 5) || devcnt < 2 || !isatty(STDIN_FILENO)) {
		return;
	}
	printf("Multiple keyboards are detected:\n");
	for (int i = 0; i < devcnt; i++) {
		printf("  %d: %s\n", i, devs[i].name);
	}
	printf("Enter the number of the keyboard to use with " PROGRAM_NAME
		" (Enter to skip): ");
	char line[64];
	if (fgets(line, sizeof(line), stdin) == NULL) {
		return;
	}
	char *end;
	long n = strtol(line, &end, 10);
	if (end == line || n < 0 || n >= devcnt) {
		printf("Skipped. You can set KEYBOARDNAME in the config file later.\n");
		return;
	}
	strncpy(name, devs[n].name, size - 1);
	name[size - 1] = 0;
}

int init_config(const char *arg_user_name) {
	struct passwd *pw = resolve_target_user(arg_user_name);

	char confpath[BUFSIZE+1] = {};
	if (snprintf(confpath, sizeof(confpath), "%s/.oyainputconf", pw->pw_dir) >= (int)sizeof(confpath)) {
		die("Home directory path is too long.");
	}
	if (exist_file(confpath)) {
		printf("Config file already exists (not changed): %s\n", confpath);
		return EXIT_SUCCESS;
	}
	char keyboardname[BUFSIZE] = {};
	choose_keyboard(keyboardname, sizeof(keyboardname));

	if (!create_config_as_user(confpath, pw, keyboardname)) {
		fprintf(stderr, "error: Cannot create config file: %s\n", confpath);
		return EXIT_FAILURE;
	}
	printf("Config file created: %s\n", confpath);
	return EXIT_SUCCESS;
}
