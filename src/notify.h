/*
 * notify.h
 *
 * デスクトップ通知 (notify-send)。notify-send がなければ何もしない。
 */
#ifndef OYAINPUT_NOTIFY_H
#define OYAINPUT_NOTIFY_H

#include <sys/types.h>

// 通知を送るユーザー。root で動いているときは、このユーザーに切り替えてから notify-send を実行する。
void notify_set_user(uid_t uid, gid_t gid);
// 通常の通知を送るか (設定 NOTIFY)。エラーの通知は常に送る。
void notify_set_enabled(int enabled);
// 通知を送る。urgent が真ならエラーとして送る。
void notify_send(int urgent, const char *message);

#endif
