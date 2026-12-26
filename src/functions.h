/*
 * funtion.h
 */
#include <sys/types.h>

void output_char(unsigned int code);
Boolean send_event(int type, int code, int value);
void put_loyakey(__u16 leftOyaKeyCode);
void put_royakey(__u16 rightOyaKeyCode);
Boolean is_imeon(char *home_dir);
Boolean exist_previous();
int find_running_pids(const char *name, pid_t *pids, int max);
void put_romaji(ROMAJI_INFO ri);
void put_ctrl_m();
int trim(char *s);
Boolean exist_file(char *path);
Boolean find_kbdevent_info(KBDDEVINFO *devs, int* devcnt, int maxdevs);
