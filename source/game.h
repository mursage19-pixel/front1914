#pragma once
#include <stdbool.h>

enum { GER, AUH, FRA, ENG, RUS, ITA, SER, BEL, TUR, BUL, ROM, GRE, NEU, NCOUNTRY };
enum { PEACE = -1, ENTENTE = 0, CENTRAL = 1 };
#define NPROV 46
#define MAXDIV 200

typedef struct { const char *name; int side; bool alive; int men, supply, capital; } Country;
typedef struct { const char *name; short x, y; unsigned char owner, industry; } Province;
typedef struct { bool used; unsigned char country, prov; short str; signed char target; unsigned char days; } Division;

extern Country countries[NCOUNTRY];
extern Province prov[NPROV];
extern Division divs[MAXDIV];
extern int day, player, winner;

void game_init(int player_country);
void game_tick(void);                 /* один день */
bool adjacent(int a, int b, int country);
int  order_move(int from, int to);    /* приказ дивизиям игрока */
bool recruit(int country, int p);
int  count_divs(int p, int country);
void date_str(char *out, int n);
int  edge_count(void);
void edge_get(int i, int *a, int *b, bool *sea);
const unsigned char *map_grid(void); /* 320x240: номер провинции, 254 нейтралы, 255 море */
