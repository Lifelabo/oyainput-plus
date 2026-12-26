/*
 * config.h
 */


Boolean load_config(char *path);
Boolean save_config(char *path);
struct passwd;
Boolean create_config_as_user(char *path, struct passwd *pw);
__u16 keyname_to_code(char* key_name);
int mojiname_to_code(char* moji_name);
