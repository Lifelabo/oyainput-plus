
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <linux/uinput.h>
#include <sys/stat.h>
#include <errno.h>
#include <ctype.h>
#include <dirent.h>

#include "common.h"
#include "oyainput.h"
#include "functions.h"
#include "log.h"

static char cmd_buffer[BUFSIZE] = {};

// /proc を調べて、プロセス名(comm)が name のプロセスを探す。自分自身は除く。
// 見つかった数を返し、pids には最大 max 個まで格納する。
int find_running_pids(const char *name, pid_t *pids, int max) {
	DIR *dir = opendir("/proc");
	if (dir == NULL) {
		return 0;
	}
	pid_t self = getpid();
	int count = 0;
	struct dirent *ent;
	while ((ent = readdir(dir)) != NULL) {
		if (!isdigit((unsigned char)ent->d_name[0])) {
			continue;
		}
		pid_t pid = (pid_t)atoi(ent->d_name);
		if (pid <= 0 || pid == self) {
			continue;
		}
		char path[64];
		snprintf(path, sizeof(path), "/proc/%d/comm", (int)pid);
		FILE *fp = fopen(path, "r");
		if (fp == NULL) {
			continue;
		}
		char comm[64] = {};
		if (fgets(comm, sizeof(comm), fp) != NULL) {
			comm[strcspn(comm, "\n")] = 0;
			if (strcmp(comm, name) == 0) {
				if (count < max) {
					pids[count] = pid;
				}
				count++;
			}
		}
		fclose(fp);
	}
	closedir(dir);
	return count;
}

// check duplicate process
Boolean exist_previous(){
	pid_t pid;
	return find_running_pids(PROGRAM_NAME, &pid, 1) > 0;
}

Boolean send_event(int type, int code, int value) {
	struct input_event ie;
	memset(&ie, 0, sizeof(ie));

	gettimeofday(&ie.time, NULL);
	ie.type = type;
	ie.code = code;
	ie.value = value;

	int fdo = get_kbdevie_output();
	if (write(fdo, &ie, sizeof(ie)) < 0) {
		return FALSE;
	}
	return TRUE;
}

void output_char(unsigned int code) {
	send_event(EV_KEY, code, 1);
	send_event(EV_KEY, code, 0);
	send_event(EV_SYN, SYN_REPORT, 0);
}

void put_romaji(ROMAJI_INFO ri) {
	if (ri.outCode1 == KEY_LEFTSHIFT) {
		send_event(EV_KEY, KEY_LEFTSHIFT, 1);

		if (ri.outCode2 != 0 ) {
			output_char(ri.outCode2);
		}
		if (ri.outCode3 != 0 ) {
			output_char(ri.outCode3);
		}
		send_event(EV_KEY, KEY_LEFTSHIFT, 0);
		send_event(EV_SYN, SYN_REPORT, 0);
	}
	else {
		if (ri.outCode1 != 0 ) {
			output_char(ri.outCode1);
		}

		if (ri.outCode2 == KEY_LEFTSHIFT) {
			send_event(EV_KEY, KEY_LEFTSHIFT, 1);
			if (ri.outCode3 != 0 ) {
				output_char(ri.outCode3);
			}
			send_event(EV_KEY, KEY_LEFTSHIFT, 0);
			send_event(EV_SYN, SYN_REPORT, 0);
		} else {
			if (ri.outCode2 != 0 ) {
				output_char(ri.outCode2);
			}
			if (ri.outCode3 != 0 ) {
				output_char(ri.outCode3);
			}
		}
	}

}

void put_ctrl_m() {
	send_event(EV_KEY, KEY_LEFTCTRL, 1);
	send_event(EV_SYN, SYN_REPORT, 0);
	output_char(KEY_M);
	send_event(EV_KEY, KEY_LEFTCTRL, 0);
	send_event(EV_SYN, SYN_REPORT, 0);
}

void put_loyakey(__u16 leftOyaKeyCode) {
	output_char(leftOyaKeyCode);
}

void put_royakey(__u16 rightOyaKeyCode) {
	output_char(rightOyaKeyCode);
}

// fcitx-remote / fcitx5-remote の出力 (0:停止, 1:非アクティブ, 2:アクティブ) でIMEの状態を判定する
static Boolean is_fcitx_remote_on(char *home_dir, const char *remote_cmd) {
	uid_t uid = getuid();
	uid_t euid = geteuid();

	char cmd[BUFSIZE];
	if (snprintf(cmd, BUFSIZE, "HOME=%s %s", home_dir, remote_cmd) >= BUFSIZE) {
		die("Home directory path is too long.");
	}

	seteuid(uid);
	FILE* pipe = popen(cmd, "r");
	if (pipe == NULL) {
		seteuid(euid);
		return FALSE;
	} 
	memset(cmd_buffer, 0, BUFSIZE);
	fgets(cmd_buffer, BUFSIZE, pipe);
	pclose(pipe);
	seteuid(euid);

	int n = atoi(cmd_buffer);
	// print 
	log_debug("%s output: %d", remote_cmd, n);
	switch(n){
		case 0 : return FALSE; break;
		case 1 : return FALSE; break;
		case 2 : return TRUE; break;
		default: return FALSE;
	}
	return FALSE;
}

Boolean is_fcitx_on(char *home_dir) {
	return is_fcitx_remote_on(home_dir, "fcitx-remote");
}

Boolean is_fcitx5_on(char *home_dir) {
	return is_fcitx_remote_on(home_dir, "fcitx5-remote");
}

Boolean is_ibus_on(char *home_dir) {
	uid_t uid = getuid();
	uid_t euid = geteuid();

	char cmd[BUFSIZE];
	if (snprintf(cmd, BUFSIZE, "HOME=%s ibus engine", home_dir) >= BUFSIZE) {
		die("Home directory path is too long.");
	}

	seteuid(uid);
	FILE* pipe = popen(cmd, "r");
	if (pipe == NULL) {
		seteuid(euid);
		return FALSE;
	}
	memset(cmd_buffer, 0, BUFSIZE);
	fgets(cmd_buffer, BUFSIZE, pipe);
	pclose(pipe);
	seteuid(euid);

	if (strncmp(cmd_buffer, "xkb:", 4) == 0) {
		return FALSE;
	}
	if (strlen(cmd_buffer) > 0) {
		return TRUE;
	}
	return FALSE;
}

Boolean is_imeon(char *home_dir){
	int imtype = get_imtype();
	log_debug("is_imeon home_dir: %s, IM type: %d", home_dir, imtype);
	switch (imtype) {
		case IMTYPE_FCITX5: return is_fcitx5_on(home_dir);
		case IMTYPE_FCITX: return is_fcitx_on(home_dir);
		case IMTYPE_IBUS: return is_ibus_on(home_dir);
	}
	return TRUE;
}

int trim(char *s) {
	int i;
	int count = 0;
	if ( s == NULL ) {
		return -1;
	}
	i = strlen(s);

	while ( --i >= 0 && s[i] == ' ' ) count++;
	s[i+1] = '\0';

	i = 0;
	while ( s[i] != '\0' && s[i] == ' ' ) i++;
	strcpy(s, &s[i]);
	return i + count;
}

Boolean exist_file(char *path) {
	struct stat st;
	if(stat(path, &st) != 0){
		return FALSE;
	}
	mode_t m = st.st_mode;
	if(S_ISDIR(m)){
		return FALSE;
	}
	return TRUE;
}

// /proc/bus/input/devices のイベントビット(EV=)がキーボードを表すか
static Boolean is_keyboard_ev(unsigned long ev) {
	// EV_SYN|EV_KEY|EV_MSC(|EV_LED|EV_REP) を持つデバイス
	return ev == 0x120013 || ev == 0x12001f || ev == 0x100013 || ev == 0x10001f;
}

// /proc/bus/input/devices からキーボードを探す
Boolean find_kbdevent_info(KBDDEVINFO *devs, int* devcnt, int maxdevs) {
	char line[BUFSIZE+1];
	char name[BUFSIZE] = {};
	char devno[8] = {};

	memset(devs, 0, sizeof(KBDDEVINFO) * maxdevs);
	*devcnt = 0;

	FILE *fp = fopen("/proc/bus/input/devices", "r");
	if (fp == NULL) {
		return FALSE;
	}
	while (fgets(line, sizeof(line), fp) != NULL) {
		if (line[0] == '\n') {
			// デバイスの区切り
			name[0] = 0;
			devno[0] = 0;
		} else if (strncmp(line, "N: Name=\"", 9) == 0) {
			strncpy(name, line + 9, sizeof(name) - 1);
			name[strcspn(name, "\"\n")] = 0;
		} else if (strncmp(line, "H: Handlers=", 12) == 0) {
			char *sp = strstr(line, "event");
			devno[0] = 0;
			if (sp != NULL) {
				sp += 5;
				int i = 0;
				while (isdigit((unsigned char)sp[i]) && i < (int)sizeof(devno) - 1) {
					devno[i] = sp[i];
					i++;
				}
				devno[i] = 0;
			}
		} else if (strncmp(line, "B: EV=", 6) == 0) {
			unsigned long ev = strtoul(line + 6, NULL, 16);
			if (is_keyboard_ev(ev) && name[0] != 0 && devno[0] != 0 && *devcnt < maxdevs) {
				KBDDEVINFO *devp = &devs[*devcnt];
				strncpy(devp->name, name, sizeof(devp->name) - 1);
				strncpy(devp->devno, devno, sizeof(devp->devno) - 1);
				*devcnt = (*devcnt) + 1;
			}
		}
	}
	fclose(fp);
	return TRUE;
}
