/*
 * config.h
 */


Boolean load_config(char *path);
Boolean save_config(char *path, const char *keyboardname);
struct passwd;
Boolean create_config_as_user(char *path, struct passwd *pw, const char *keyboardname);
__u16 keyname_to_code(char* key_name);
int mojiname_to_code(char* moji_name);
