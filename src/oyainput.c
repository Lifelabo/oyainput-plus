#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <signal.h>
#include <pwd.h>
#include <grp.h>
#include <errno.h>

#include "common.h"
#include "oyainput.h"
#include "functions.h"
#include "config.h"
#include "oyastate.h"
#include "log.h"
#include "control.h"
#include "notify.h"




// シグナルハンドラから立てるフラグ。実際の処理はメインループで行う。
static volatile sig_atomic_t do_terminate = 0;
static volatile sig_atomic_t pause_request = 0; // 0:なし, 1:停止, 2:再開, 3:切替
static char devpath[BUFSIZE+1] = {};
static int fdo = 0;
static int paused = 0;
static int imtype = IMTYPE_NONE; // (0: none, 1:fcitx5, 2:ibus, 3:uim, 4:fcitx)
static __u16 on_keycode = 0;
static __u16 off_keycode = 0;
static __u16 emergency_keycode = KEY_ESC; // Ctrl+Alt+Shift+このキーで緊急停止 (0で無効)

// 緊急停止のときの終了コード (loop.sh などが再起動しないように、異常終了の 1 と区別する)
#define EXIT_EMERGENCY 2
static char keyboardname[BUFSIZE+1] = {};

void create_pause_file() {
	int fd = open(PAUSE_FILE, O_CREAT | O_WRONLY | O_NOFOLLOW, 0644);
	if (fd >= 0) close(fd);
}

void remove_pause_file() {
	unlink(PAUSE_FILE);
}

int get_kbdevie_output() {
	return fdo;
}

void set_keyboardname(char* name) {
	strncpy(keyboardname, name, BUFSIZE);
}

const char* get_keyboardname() {
	return keyboardname;
}

int get_imtype() {
	return imtype;
}

void set_imtype(char* imname) {
	if(strcasecmp(imname, "fcitx5")==0){
		imtype = IMTYPE_FCITX5;
	} else if(strcasecmp(imname, "fcitx")==0){
		imtype = IMTYPE_FCITX;
	} else if(strcasecmp(imname, "ibus")==0){
		imtype = IMTYPE_IBUS;
	} else if(strcasecmp(imname, "uim")==0){
		imtype = IMTYPE_UIM;
	} else if (strcasecmp(imname, "auto")==0){
		//nothing to do.
	} else {
		imtype = IMTYPE_NONE;
	}
	log_debug("set_imtype imtype: %d", imtype);

}

void set_imtype_default() {
	char GTK_IM_MODULE[BUFSIZE] = {};
	char QT_IM_MODULE[BUFSIZE] = {};
	char XMODIFIERS[BUFSIZE] = {};
	if (getenv("GTK_IM_MODULE")) {
		strncpy(GTK_IM_MODULE, getenv("GTK_IM_MODULE"), BUFSIZE);
	}
	if (getenv("QT_IM_MODULE")) {
		strncpy(QT_IM_MODULE, getenv("QT_IM_MODULE"), BUFSIZE);
	}
	if (getenv("XMODIFIERS")) {
		strncpy(XMODIFIERS, getenv("XMODIFIERS"), BUFSIZE);
	}
	if (strncasecmp(GTK_IM_MODULE, "fcitx5", BUFSIZE) == 0 ||
		strncasecmp(QT_IM_MODULE, "fcitx5", BUFSIZE) == 0 ||
		strncasecmp(XMODIFIERS, "@im=fcitx5", BUFSIZE) == 0
	) {
		log_info("IM auto-detect: fcitx5");
		imtype = IMTYPE_FCITX5;
	} else if (strncasecmp(GTK_IM_MODULE, "fcitx", BUFSIZE) == 0 ||
		strncasecmp(QT_IM_MODULE, "fcitx", BUFSIZE) == 0 ||
		strncasecmp(XMODIFIERS, "@im=fcitx", BUFSIZE) == 0
	) {
		// fcitx5もGTK_IM_MODULE=fcitx等を設定するため、インストールされているコマンドで判別する
		if (0 == system("type fcitx5-remote > /dev/null 2>&1")) {
			log_info("IM auto-detect: fcitx5");
			imtype = IMTYPE_FCITX5;
		} else {
			log_info("IM auto-detect: fcitx");
			imtype = IMTYPE_FCITX;
		}
	} else if(strncasecmp(GTK_IM_MODULE, "ibus",BUFSIZE) == 0 ||
		strncasecmp(QT_IM_MODULE, "ibus",BUFSIZE) == 0 ||
		strncasecmp(XMODIFIERS, "@im=ibus",BUFSIZE) == 0) {
		log_info("IM auto-detect: ibus");
		imtype = IMTYPE_IBUS;
	} else if(strncasecmp(GTK_IM_MODULE, "uim",BUFSIZE) == 0 ||
		strncasecmp(QT_IM_MODULE, "uim",BUFSIZE) == 0 ||
		strncasecmp(XMODIFIERS, "@im=uim",BUFSIZE) == 0) {
		log_info("IM auto-detect: uim");
		imtype = IMTYPE_UIM;
	}
	log_debug("set_imtype_default IM auto-detect: %d", imtype);

}

void set_onkey(__u16 kc) {
	on_keycode = kc;
}

void set_offkey(__u16 kc){
	off_keycode = kc;
}

void set_emergency_key(__u16 kc) {
	emergency_keycode = kc;
}

void set_inputdevice_path(char* new_devpath) {
	log_info("keyboard device: %s", new_devpath);
	strncpy(devpath, new_devpath, BUFSIZE-1);
}

void on_sigterm(int signal) {
	UNUSED_VARIABLE(signal);
	do_terminate = 1;
}

void on_sigstop(int signal) {
	UNUSED_VARIABLE(signal);
	pause_request = 1;
}

void on_sigrestart(int signal) {
	UNUSED_VARIABLE(signal);
	pause_request = 2;
}

void on_sigtoggle(int signal) {
	UNUSED_VARIABLE(signal);
	pause_request = 3;
}

// notify が真なら、端末がないときデスクトップ通知も送る
// (ONKEY/OFFKEY は頻繁に押すので通知しない)
void set_paused(int new_paused, Boolean notify) {
	if (paused == new_paused) {
		return;
	}
	paused = new_paused;
	if (paused) {
		create_pause_file();
	} else {
		remove_pause_file();
	}
	const char *msg = paused ? "paused." : "restarted.";
	if (notify) {
		log_notify("%s", msg);
	} else {
		log_info("%s", msg);
	}
}

// シグナルで受け取った一時停止/再開の要求を処理する
void handle_pause_request() {
	int req = pause_request;
	if (req == 0) {
		return;
	}
	pause_request = 0;
	switch (req) {
	case 1: set_paused(1, TRUE); break;
	case 2: set_paused(0, TRUE); break;
	case 3: set_paused(!paused, TRUE); break;
	}
}

void set_signal_handler() {
	sigset_t mask;
	sigemptyset(&mask);
	signal(SIGTERM, on_sigterm);
	signal(SIGINT, on_sigterm);
	signal(SIGRTMIN, on_sigstop);
	signal(SIGRTMIN+1, on_sigrestart);
	signal(SIGRTMIN+2, on_sigtoggle);
	sigaddset(&mask, SIGTERM);
	sigaddset(&mask, SIGINT);
	sigprocmask(SIG_UNBLOCK, &mask, NULL);
}

// コロンキー(KEY_APOSTROPHE)とBackspaceキーを入れ替える
__u16 swap_colon_bs(__u16 code) {
	if (code == KEY_APOSTROPHE) return KEY_BACKSPACE;
	if (code == KEY_BACKSPACE) return KEY_APOSTROPHE;
	return code;
}

// コロンキーとBackspaceキーを入れ替えて出力する
void write_swapped(struct input_event *ie) {
	struct input_event e = *ie;
	e.code = swap_colon_bs(e.code);
	write(fdo, &e, sizeof(e));
}

void close_app(int fdi, int fdo) {
	ioctl(fdi, EVIOCGRAB, 0); // release hook of /dev/input/event0-9
	close(fdi);
	close(fdo);
	close_oya_state();
	remove_pause_file();
}

// 緊急停止の判定用に、左右の Ctrl/Alt/Shift の押下状態を記録する
#define MOD_CTRL  0x03
#define MOD_ALT   0x0c
#define MOD_SHIFT 0x30
static int modifier_state = 0;

static void update_modifier_state(__u16 code, int value) {
	int bit = 0;
	switch (code) {
	case KEY_LEFTCTRL:   bit = 0x01; break;
	case KEY_RIGHTCTRL:  bit = 0x02; break;
	case KEY_LEFTALT:    bit = 0x04; break;
	case KEY_RIGHTALT:   bit = 0x08; break;
	case KEY_LEFTSHIFT:  bit = 0x10; break;
	case KEY_RIGHTSHIFT: bit = 0x20; break;
	default: return;
	}
	if (value == 1) {
		modifier_state |= bit;
	} else if (value == 0) {
		modifier_state &= ~bit;
	}
}

static Boolean is_emergency_key(struct input_event *ie) {
	return emergency_keycode != 0 && ie->type == EV_KEY && ie->value == 1 &&
		ie->code == emergency_keycode &&
		(modifier_state & MOD_CTRL) && (modifier_state & MOD_ALT) && (modifier_state & MOD_SHIFT);
}

// 緊急停止: 押されている修飾キーを離した状態にしてから、キーボードを解放して終了する
static void emergency_stop(int fdi, int fdo) {
	static const __u16 mods[] = {KEY_LEFTCTRL, KEY_RIGHTCTRL, KEY_LEFTALT,
		KEY_RIGHTALT, KEY_LEFTSHIFT, KEY_RIGHTSHIFT};
	for (size_t i = 0; i < sizeof(mods) / sizeof(mods[0]); i++) {
		send_event(EV_KEY, mods[i], 0);
	}
	send_event(EV_SYN, SYN_REPORT, 0);
	close_app(fdi, fdo);
	const char *msg = "Emergency stop key was pressed. " PROGRAM_NAME " stopped.";
	log_warn("%s", msg);
	if (!log_has_terminal()) {
		notify_send(TRUE, msg);
	}
	exit(EXIT_EMERGENCY);
}

void create_user_input() {
	// global value: fdo
	fdo = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
	if (fdo == -1) {
		die("Failed to open uinput device /dev/uinput: %s (try: sudo modprobe uinput)", strerror(errno));
	}
	if(ioctl(fdo, UI_SET_EVBIT, EV_SYN) < 0) die("ioctl: %s", strerror(errno));
	if(ioctl(fdo, UI_SET_EVBIT, EV_KEY) < 0) die("ioctl: %s", strerror(errno));
	if(ioctl(fdo, UI_SET_EVBIT, EV_MSC) < 0) die("ioctl: %s", strerror(errno));
	log_debug("KEY_MAX: %d", KEY_MAX);
	//for(int i = 0; i < KEY_MAX-1; ++i)
	for(int i = 0; i < 0x240; ++i)
		if(ioctl(fdo, UI_SET_KEYBIT, i) < 0) die("ioctl: %s", strerror(errno));

	struct uinput_user_dev uidev;
	memset(&uidev, 0, sizeof(uidev));
	snprintf(uidev.name, UINPUT_MAX_NAME_SIZE, PROGRAM_NAME);
	uidev.id.bustype = BUS_USB;
	uidev.id.vendor  = 0x1;
	uidev.id.product = 0x1;
	uidev.id.version = 1;

	if(write(fdo, &uidev, sizeof(uidev)) < 0) die("write: %s", strerror(errno));
	if(ioctl(fdo, UI_DEV_CREATE) < 0) die("ioctl: %s", strerror(errno));

}

void print_usage() {
	printf("Usage: " PROGRAM_NAME " [options] [username]\n");
	printf("\n");
	printf("Run (default: foreground):\n");
	printf("  -d, --daemon          run in background\n");
	printf("  -v, --verbose         print debug messages (terminal only)\n");
	printf("  --autostart           used by the autostart entry: do nothing if\n");
	printf("                        ~/.oyainputconf does not exist\n");
	printf("\n");
	printf("Control a running " PROGRAM_NAME ":\n");
	printf("  --status              show whether it is running and paused/active\n");
	printf("  --stop                stop it\n");
	printf("  --pause               pause thumb-shift input\n");
	printf("  --resume              resume thumb-shift input\n");
	printf("  --toggle              toggle pause/resume\n");
	printf("\n");
	printf("Setup:\n");
	printf("  --init-config [user]  create ~/.oyainputconf if it does not exist\n");
	printf("  --list-keyboards      list detected keyboards\n");
	printf("  -h, --help            show this help\n");
}

// 端末から切り離してバックグラウンドで動く
static void daemonize(Boolean verbose) {
	pid_t pid = fork();
	if (pid < 0) {
		die("fork: %s", strerror(errno));
	}
	if (pid > 0) {
		// 親プロセス: 子プロセスにファイルディスクリプタを任せて終了する
		printf(PROGRAM_NAME " started in background (pid %d).\n", (int)pid);
		_exit(EXIT_SUCCESS);
	}
	if (setsid() < 0) {
		die("setsid: %s", strerror(errno));
	}
	if (chdir("/") != 0) {
		die("chdir: %s", strerror(errno));
	}
	int fd = open("/dev/null", O_RDWR);
	if (fd >= 0) {
		dup2(fd, STDIN_FILENO);
		dup2(fd, STDOUT_FILENO);
		dup2(fd, STDERR_FILENO);
		if (fd > STDERR_FILENO) close(fd);
	}
	log_init(verbose, FALSE); // 端末がなくなったので syslog に切り替わる
}

static struct { const char *opt; COMMAND cmd; } command_options[] = {
	{"--status", CMD_STATUS},
	{"--stop", CMD_STOP},
	{"--pause", CMD_PAUSE},
	{"--resume", CMD_RESUME},
	{"--toggle", CMD_TOGGLE},
	{"--list-keyboards", CMD_LIST_KEYBOARDS},
	{"--init-config", CMD_INIT_CONFIG},
};

int main(int argc, char *argv[]) {

	// set console bufferring mode off.
	setvbuf(stdout, (char*)NULL, _IONBF, 0);

	Boolean verbose = FALSE;
	Boolean daemon_mode = FALSE;
	Boolean autostart = FALSE;
	COMMAND cmd = CMD_RUN;
	const char *arg_user_name = NULL;
	for (int i = 1; i < argc; i++) {
		Boolean matched = FALSE;
		for (size_t j = 0; j < sizeof(command_options) / sizeof(command_options[0]); j++) {
			if (strcmp(argv[i], command_options[j].opt) == 0) {
				if (cmd != CMD_RUN) {
					fprintf(stderr, "error: only one command option can be given.\n");
					return EXIT_FAILURE;
				}
				cmd = command_options[j].cmd;
				matched = TRUE;
			}
		}
		if (matched) {
			continue;
		}
		if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) {
			verbose = TRUE;
		} else if (strcmp(argv[i], "-d") == 0 || strcmp(argv[i], "--daemon") == 0) {
			daemon_mode = TRUE;
		} else if (strcmp(argv[i], "--autostart") == 0) {
			autostart = TRUE;
		} else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
			print_usage();
			return EXIT_SUCCESS;
		} else if (argv[i][0] == '-') {
			fprintf(stderr, "error: unknown option: %s\n", argv[i]);
			print_usage();
			return EXIT_FAILURE;
		} else if (arg_user_name == NULL) {
			arg_user_name = argv[i];
		} else {
			fprintf(stderr, "error: too many arguments: %s\n", argv[i]);
			return EXIT_FAILURE;
		}
	}
	log_init(verbose, cmd != CMD_RUN);

	if (cmd == CMD_INIT_CONFIG) {
		return init_config(arg_user_name);
	}
	if (cmd != CMD_RUN) {
		if (arg_user_name != NULL) {
			fprintf(stderr, "error: username cannot be used with this option.\n");
			return EXIT_FAILURE;
		}
		return run_control_command(cmd);
	}

	// 通知やエラーの対象ユーザーを先に決める
	struct passwd *pw = resolve_target_user(arg_user_name);
	notify_set_user(pw->pw_uid, pw->pw_gid);

	char confpath[BUFSIZE+1] = {};
	if (snprintf(confpath, sizeof(confpath), "%s/.oyainputconf", pw->pw_dir) >= (int)sizeof(confpath)) {
		die("Home directory path is too long.");
	}
	if (autostart && ! exist_file(confpath)) {
		// 全ユーザー向けの自動起動では、設定ファイルのないユーザーでは何もしない
		log_info("%s does not exist. not starting. (to enable: " PROGRAM_NAME " --init-config)",
			confpath);
		return EXIT_SUCCESS;
	}

	// check duplicate running
	if (exist_previous()) {
		die(PROGRAM_NAME " is already running! (stop it: " PROGRAM_NAME " --stop)");
	}
	pid_t original_pid;
	if (find_running_pids(ORIGINAL_PROGRAM_NAME, &original_pid, 1) > 0) {
		die("The original oyainput is running (pid %d). Stop it first: pkill -x oyainput",
			(int)original_pid);
	}

	uid_t euid = geteuid();
	if (euid != 0) {
		die("Only su(root) can run this program.");
	}

	// initialize oyayubi state by default values.
	oyayubi_state_init();
	remove_pause_file();


	set_imtype_default();


	// load config file.
	if (! exist_file(confpath)) {
		if (create_config_as_user(confpath, pw, NULL)) {
			log_info("Config file created: %s", confpath);
		} else {
			log_warn("Cannot create config file: %s", confpath);
		}
	}

	struct stat st;
	if (stat(confpath, &st) == 0 && (st.st_mode & S_IWOTH)) {
		log_warn("%s is writable by everyone. fix it: chmod 644 %s", confpath, confpath);
	}
	log_info("Load config: %s", confpath);
	if(! load_config(confpath)) {
		die("Cannot load config file! %s", confpath);
	}

	// try search keyboard input device event file form /dev/input/event0-9
	KBDDEVINFO devs[5];
	int devcnt;
	int usedevno = -1;
	find_kbdevent_info(devs, &devcnt, 5);
	if (devcnt == 0) {
		die("Cannot find keyboard device.");
	} else if (devcnt >= 2) {
		log_info("multiple keyboard is detected.");
		if (strlen(get_keyboardname()) > 0) {
			for (int i = 0;i < devcnt; i++) {
				if (strncmp(devs[i].name, get_keyboardname(), strlen(get_keyboardname())) == 0) {
					usedevno = i;
					log_info("use keyboard '%s'", devs[usedevno].name);
					break;
				}
			}
			if (usedevno < 0) {
			   die("keyboardname '%s' not found", get_keyboardname());
			}
		}
		if (usedevno < 0 && isatty(STDIN_FILENO)) {
			for (int i = 0;i < devcnt; i++) {
				printf("%d: %s\n", i, devs[i].name);
			}
			printf("Enter keyboard number:");
			if (scanf("%d", &usedevno) != 1) {
				usedevno = -1;
			}
		}
		if (usedevno < 0) {
			// 端末がない(自動起動など)ときは入力を待たずに先頭のキーボードを使う
			log_warn("KEYBOARDNAME is not set. use keyboard '%s'. "
				"set KEYBOARDNAME in ~/.oyainputconf to choose another one "
				"(see: " PROGRAM_NAME " --list-keyboards).", devs[0].name);
		}
		if (usedevno < 0 || usedevno > devcnt - 1) {
			usedevno = 0;
		}
	} else {
		usedevno = 0;
	}
	snprintf(devpath, sizeof(devpath), "%sevent%s", INPUT_EVENT_PATH, devs[usedevno].devno);

	if (get_imtype() == IMTYPE_FCITX5 &&
		0 != system("type fcitx5-remote > /dev/null")) {
		die("fcitx5 is not installed!");
	} else if (get_imtype() == IMTYPE_FCITX &&
		0 != system("type fcitx-remote > /dev/null")) {
		die("fcitx is not installed!");
	} else if (get_imtype() == IMTYPE_IBUS &&
		0 != system("type ibus > /dev/null")) {
		die("ibus is not installed!");
	}

	create_infotables();

	int fdi = open(devpath, O_RDONLY);
	if (fdi == -1) {
		die("Failed to open keyboard device event file! %s: %s", devpath, strerror(errno));
	}
	sleep(1); // DO NOT DELETE. need to intialize ioctl
	if (ioctl(fdi, EVIOCGRAB, 1) != 0) { // start hook keyboard device
		die("Cannot grab keyboard %s: %s (is another program using it?)", devpath, strerror(errno));
	}

	create_user_input();
	set_signal_handler();

	// set userid to current user(this program must be run by root privilege)
	// グループも対象ユーザーに切り替える (sudo で起動したとき root グループのままにしない)
	if (initgroups(pw->pw_name, pw->pw_gid) != 0 || setgid(pw->pw_gid) != 0 ||
		setuid(pw->pw_uid) != 0) {
		close_app(fdi, fdo);
		die("Failed to switch to user %s: %s", pw->pw_name, strerror(errno));
	}

	fd_set rfds;
	//struct timeval tv;
	struct timespec tv;
	int retval;
	Boolean ctrl_pressed  = FALSE;
	Boolean shift_pressed = FALSE;
	Boolean alt_pressed   = FALSE;
	struct input_event ie;
	OYAYUBI_EVENT oe;

	do_terminate = 0;
	if (daemon_mode) {
		daemonize(verbose);
	}
	if (log_has_terminal()) {
		log_info(PROGRAM_NAME " running...(CTRL+C to exit)");
	} else {
		log_notify(PROGRAM_NAME " started.");
	}

	sigset_t sigset;
	sigemptyset(&sigset);

	Boolean ime_on = is_imeon(pw->pw_dir);

	__u16 pressing_key = 0;

	while(!do_terminate){

		FD_ZERO(&rfds);
		FD_SET(fdi, &rfds);

		tv.tv_sec  = 0;
		tv.tv_nsec = 1000000;

		retval = pselect(fdi+1, &rfds, NULL, NULL, &tv, &sigset);
		handle_pause_request();
		if(retval == -1) {
			continue;
		}
		if (retval == 0) {
			update_event_timer();
			continue;
		}

		memset(&ie, 0, sizeof(ie));
		if(read(fdi, &ie, sizeof(ie)) != sizeof(ie)) {
			log_error("Failed to read keyboard device %s: %s", devpath, strerror(errno));
			close_app(fdi, fdo);
			exit( EXIT_FAILURE );
		}

		if (ie.type == EV_KEY) {
			update_modifier_state(ie.code, ie.value);
			if (is_emergency_key(&ie)) {
				emergency_stop(fdi, fdo); // 戻らない
			}
		}

		switch(ie.code) {
		case KEY_LEFTCTRL:
		case KEY_RIGHTCTRL:
		case KEY_CAPSLOCK:
			if (ie.value == 1) {
				ctrl_pressed = TRUE;
				on_otherkey_down(ie.code);
			} else if (ie.value == 0) {
				ctrl_pressed = FALSE;
				if (pressing_key != 0) {
					send_event(EV_KEY, pressing_key, 0);
					send_event(EV_SYN, SYN_REPORT, 0);
					pressing_key = 0;
				}
			}
			write(fdo, &ie, sizeof(ie));
			break;
		case KEY_LEFTSHIFT:
		case KEY_RIGHTSHIFT:
			if (ie.value == 1) {
				shift_pressed = TRUE;
				on_otherkey_down(ie.code);
			} else if (ie.value == 0) {
				shift_pressed = FALSE;
				if (pressing_key != 0) {
					send_event(EV_KEY, pressing_key, 0);
					send_event(EV_SYN, SYN_REPORT, 0);
					pressing_key = 0;
				}
			}
			write(fdo, &ie, sizeof(ie));
			break;
		case KEY_LEFTALT:
		//case KEY_RIGHTALT:
			if (ie.value == 1) {
				alt_pressed = TRUE;
				on_otherkey_down(ie.code);
			} else if (ie.value == 0) {
				alt_pressed = FALSE;
				if (pressing_key != 0) {
					send_event(EV_KEY, pressing_key, 0);
					send_event(EV_SYN, SYN_REPORT, 0);
					pressing_key = 0;
				}
			}
			write(fdo, &ie, sizeof(ie));
			break;
		case KEY_PAUSE:
			if (ie.value == 1) {
				on_otherkey_down(ie.code);
				set_paused(!paused, TRUE);
			}
			write(fdo, &ie, sizeof(ie));
			break;
		default:

			if ( ie.type != EV_KEY) {
				write(fdo, &ie, sizeof(ie));
				break;
			}

			if (ie.value == 1) {
				if (paused && on_keycode != 0 && ie.code == on_keycode) {
					set_paused(0, FALSE);
					write(fdo, &ie, sizeof(ie));
					break;
				}
				if (! paused && off_keycode != 0 && ie.code == off_keycode) {
					set_paused(1, FALSE);
					write(fdo, &ie, sizeof(ie));
					break;
				}
			}

			if (paused) {
				write(fdo, &ie, sizeof(ie));
				break;
			}

			if (shift_pressed || ctrl_pressed || alt_pressed) {
				// CTRL DOWN -> SPACE DOWN -> CTRL UP -> SPACE UP
				if (ie.value == 1) {
					pressing_key = swap_colon_bs(ie.code);
				} else if (ie.value == 0) {
					if (swap_colon_bs(ie.code) == pressing_key) {
						pressing_key = 0;
					}
				}
				write_swapped(&ie);
				break;
			}

			if (! is_acceptable(ie.code)) {
				if (ie.value == 1) {
					on_otherkey_down(ie.code);
				}
				// IME onのときもBackspaceキーはコロンとして出力する
				write_swapped(&ie);
				break;
			}

			if (ie.value == 1 && is_state_first()) {
				// check on key down only
				ime_on = is_imeon(pw->pw_dir);
				log_debug("check on key down only ime_on: %d", ime_on);
			}

			if (! ime_on) {
				log_debug("IME is off, keycode=%d", ie.code);
				write_swapped(&ie);
				break;
			}

			memset(&oe, 0, sizeof(oe));
			oe.eventType = ET_KEYDOWN;
			oe.isRepeat = 0;
			if (ie.value == 0) {
				oe.eventType = ET_KEYUP;
			} else if (ie.value == 1) {
			} else if (ie.value == 2) {
				oe.isRepeat = 1;
			}
			oe.keyCode = ie.code;
			log_debug("keycode=%d, value=%d", oe.keyCode, ie.value);
			handle_oyayubi_event(oe);
			break;
		}
	}

	close_app(fdi,fdo);
	log_notify(PROGRAM_NAME " stopped.");
	return EXIT_SUCCESS;
}
