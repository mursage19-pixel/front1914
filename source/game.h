#pragma once
#include <stdbool.h>
#include "mapdata.h"

enum { GER, AUH, FRA, ENG, RUS, ITA, SER, BEL, TUR, BUL, ROM, GRE, POR, RED, MNE, ALB, NET, DEN, NOR, SWE, SPA, SWI, POL, CZE, HUN, FIN, EST, LAT, LIT, UKR, DAN, NCOUNTRY };
#define NMAIN 14                       /* страны, которые могут воевать */
enum { PEACE = -1, ENTENTE = 0, CENTRAL = 1 };
#define MAXDIV 600
#define NBAT 6                         /* типы батальонов */
#define NTPL 3                         /* шаблоны дивизий */
#define NTECH 6
#define NSLOT 2                        /* одновременные исследования */
#define NFOCUS 15
#define HIST 240
#define NLOG 40
#define NSEA 4
enum { SHIP_BB, SHIP_CR, SHIP_SUB, NSHIP };
enum { AIR_FIGHTER, AIR_BOMBER, NAIR };

typedef struct { int attack, defense, org, men, cost, move_days, width; } Stats;
typedef struct { unsigned char bat[NBAT]; } Template;
typedef struct {
    const char *name; int side; bool alive; int capital;
    int men, supply, morale, factories_bonus, men_bonus, atk, def, speed_res;
    int tech[NTECH], res_tech[NSLOT], res_left[NSLOT];
    int focus, focus_left; unsigned focus_done;
    int losses, taken, lost_prov, raised, destroyed, income;
    Template tpl[NTPL];
    int ships[NSHIP], ships_lost, planes[NAIR], planes_lost;
} Country;
typedef struct { const char *name; short x, y; unsigned char owner, core, industry, terrain; } Province;
typedef struct { bool used, supplied; unsigned char country, tpl; short prov, target, days, str, org, dug, total; } Division;

extern Country countries[NCOUNTRY];
extern Province prov[NPROV];
extern Division divs[MAXDIV];
extern int day, winner;
extern int phase;                      /* 0 великая война, 1 гражданская война, 2 конец */
#define NTREATY 14
extern const char *treaty[NTREATY];
extern int ntreaty, treaty_day;
extern const char *outcome;
extern unsigned map_version;           /* растёт, когда меняется владелец */
extern int history[2][HIST], hist_n;   /* сила армий сторон по неделям */

extern const char *BAT_NAME[NBAT], *TPL_NAME[NTPL], *TECH_NAME[NTECH], *TERRAIN_NAME[4];
extern const int TECH_MAX[NTECH];

void game_init(unsigned seed);
void game_tick(void);
void game_continue(void);
extern int war_no;
Stats tpl_stats(int country, int tpl);
bool bat_unlocked(int country, int bat);
void tpl_change(int country, int tpl, int bat, int delta);
const char *focus_name(int country, int f);
const char *focus_effect(int country, int f);
void date_str(int d, char *out, int n);
const char *log_line(int back, int *when);   /* 0 = самая свежая запись */
int  country_divs(int c);
int  country_industry(int c);
void edge_get(int i, int *a, int *b, bool *sea);
const unsigned short (*map_rle(void))[2];
extern const char *SEA_NAME[NSEA], *SHIP_NAME[NSHIP], *AIR_NAME[NAIR];
int  sea_of(int country);
int  sea_power(int sea, int side);
int  sea_control(int side);            /* 0..100, доля надводных сил */
int  air_control(int side);            /* 0..100, доля истребителей */
int  sub_pressure(void);               /* %, потери конвоев Антанты */
int fort_level(int p);
const char *general_name(int c);
const char *alliance_name(int country);
