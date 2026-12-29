#ifndef WD_RELEASE_H
#define WD_RELEASE_H
#define MAX_RELEASE_SIZE (32u*1024u*1024u)
#define MAX_MANIFEST 512
#define APP_NAME "Wardogs_Kit_Roulette.exe"
#define REPO_PATH "/HashiraLynx/Wardogs-Kit-Roulette"
#define MANIFEST_PATH REPO_PATH "/releases/latest/download/Wardogs_Release.txt"
typedef struct {char version[24],hash[65]; unsigned size;} Release;
int parse_release(const char *text, unsigned len, Release *out);
int compare_versions(const char *a,const char *b);
int release_path(const Release*r,char out[256]);
#endif
