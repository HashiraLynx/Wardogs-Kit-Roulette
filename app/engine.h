#ifndef ENGINE_H
#define ENGINE_H
#define MAX_ITEMS 256
#define MAX_LINES 32
#define MAX_DISPLAY_ROWS 64
enum { TEAM_RED, TEAM_GREEN, TEAM_BLUE, TEAM_COUNT };
enum { ATT_NONE, ATT_MIXED, ATT_FULL, ATT_COUNT };
#define MAX_BUDGET 50000
#define DEFAULT_BUDGET 10000
#define CATALOG_TEXT_SIZE 350000
typedef struct { char category[24],name[100],group[32],fits[300]; int price,units,enabled; } Item;
typedef struct { Item items[MAX_ITEMS]; int count; unsigned char excluded[MAX_ITEMS][MAX_ITEMS/8]; } Catalog;
typedef struct { const Item *item; int qty, owner; char note[60]; } Line;
typedef struct { Line lines[MAX_LINES]; int n,total,budget,team,attachments; char role[20],challenge[110]; } Kit;
typedef struct {const char *label; const Line *line; const char *value;} KitRow;
extern const char *roles[];
extern const char *attachment_names[];
extern const char *team_names[];
extern const char *team_styles[];
extern const int budgets[];
extern const int roleCount, budgetCount;
extern unsigned rng;
int parse_catalog(Catalog *c,const char *text,char *error);
int format_catalog(const Catalog *c,char *text,int capacity);
int is_weapon(const Item *it);
int is_part(const Item *it);
int part_fits(const Catalog *c,int weapon,int part);
int part_excluded(const Catalog *c,int weapon,int part);
int set_part_excluded(Catalog *c,int weapon,int part,int excluded);
int format_rules(const Catalog *c,char *text,int capacity);
int parse_rules(Catalog *c,const char *text);
int roll(Catalog *c,int role,int budget,int sidearms,Kit *out);
int roll_for_team(Catalog *c,int role,int budget,int sidearms,int team,Kit *out);
int roll_with_attachments(Catalog *c,int role,int budget,int sidearms,int team,int attachments,Kit *out);
int kit_display_rows(const Kit *k,KitRow *rows);
void render(const Kit *k,char *out);
int check(const Kit *k);
#endif
