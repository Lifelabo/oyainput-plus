/*
 * log.h
 *
 * ログ出力。
 *   - 標準出力が端末のとき: 端末へ出力する。
 *   - 端末がないとき(自動起動など): syslog へ出力する。
 *   - log_error と log_notify は、端末がないときデスクトップ通知も送る。
 *   - log_debug は --verbose 指定時かつ端末があるときだけ出力する。
 *     キー入力の内容を含むため、syslog には決して書かない。
 */
#ifndef OYAINPUT_LOG_H
#define OYAINPUT_LOG_H

// common.h にはインクルードガードがないため、ここでは include しない (Boolean は int)
// force_terminal: 端末がなくても標準出力/標準エラーに出す (--status などのコマンド用)
void log_init(int verbose, int force_terminal);
int log_is_verbose();
void log_info(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
// 端末があるか (log_init で決めた出力先が端末か)
int log_has_terminal();
// log_info と同じ。端末がないときはデスクトップ通知も送る。
void log_notify(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void log_warn(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void log_error(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void log_debug(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

#endif
