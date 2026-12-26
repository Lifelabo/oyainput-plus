/*
 * control.h
 *
 * 動作中の oyainput-plus を操作するコマンド (--status, --stop など) と、
 * 対象ユーザーの決定、設定ファイルの初期作成。
 */
#ifndef OYAINPUT_CONTROL_H
#define OYAINPUT_CONTROL_H

struct passwd;

typedef enum {
	CMD_RUN = 0,        // 通常起動
	CMD_STATUS,
	CMD_STOP,
	CMD_PAUSE,
	CMD_RESUME,
	CMD_TOGGLE,
	CMD_LIST_KEYBOARDS,
	CMD_INIT_CONFIG,
} COMMAND;

// 設定ファイルを読み、権限を渡す対象のユーザーを決める。
struct passwd *resolve_target_user(const char *arg_user_name);

// 権限を実ユーザーに戻してから、動作中のプロセスを操作する。終了コードを返す。
int run_control_command(COMMAND cmd);

// 設定ファイルがなければ作る。終了コードを返す。
int init_config(const char *arg_user_name);

#endif
