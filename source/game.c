#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "mapdata.h"

#define RECRUIT_MEN 10
#define RECRUIT_SUP 30
#define MOVE_DAYS 12

Country countries[NCOUNTRY];
Province prov[NPROV];
Division divs[MAXDIV];
int day, player, winner;

/* схематичная карта под нижний экран 320x240; industry 0..3 */
static const Province MAP[NPROV] = {
 {"Лондон",62,78,ENG,3},{"Манчестер",44,52,ENG,3},
 {"Брест",42,126,FRA,1},{"Кале",82,100,FRA,1},{"Париж",80,122,FRA,3},{"Бордо",56,162,FRA,1},
 {"Лион",90,154,FRA,2},{"Марсель",94,180,FRA,1},{"Лотарингия",103,124,FRA,2},
 {"Брюссель",96,100,BEL,2},
 {"Рур",116,94,GER,3},{"Гамбург",132,72,GER,2},{"Берлин",156,82,GER,3},{"Мюнхен",134,124,GER,2},
 {"Эльзас",116,122,GER,1},{"Силезия",174,100,GER,3},{"Пруссия",192,70,GER,1},
 {"Прага",158,108,AUH,2},{"Вена",170,126,AUH,3},{"Будапешт",192,134,AUH,2},{"Галиция",210,112,AUH,1},
 {"Триест",150,146,AUH,1},{"Босния",176,164,AUH,0},
 {"Милан",122,148,ITA,2},{"Венеция",138,146,ITA,1},{"Рим",140,180,ITA,2},{"Неаполь",160,198,ITA,1},
 {"Белград",196,160,SER,1},
 {"Бухарест",234,154,ROM,1},{"София",222,176,BUL,1},{"Афины",212,220,GRE,1},
 {"Стамбул",248,192,TUR,2},{"Анкара",284,196,TUR,1},{"Эрзурум",312,186,TUR,0},
 {"Варшава",200,88,RUS,2},{"Рига",214,48,RUS,1},{"Петербург",244,26,RUS,3},{"Минск",234,74,RUS,1},
 {"Киев",250,104,RUS,2},{"Одесса",258,134,RUS,1},{"Москва",286,54,RUS,3},{"Харьков",284,108,RUS,2},
 {"Царицын",308,124,RUS,1},{"Кавказ",312,160,RUS,1},
 {"Берн",112,142,NEU,0},{"Мадрид",26,190,NEU,0},
};

/* соседи по карте; третье число 1 = морской путь (только для Антанты) */
static const unsigned char EDGE[][3] = {
 {0,3,1},{0,2,1},
 {0,1,0}, {2,4,0}, {2,5,0}, {3,4,0}, {3,8,0}, {3,9,0}, {4,5,0}, {4,6,0},
 {4,8,0}, {5,6,0}, {5,7,0}, {5,45,0}, {6,7,0}, {6,8,0}, {6,23,0}, {6,44,0},
 {7,23,0}, {7,45,0}, {8,9,0}, {8,14,0}, {8,44,0}, {9,10,0}, {9,14,0}, {10,11,0},
 {10,12,0}, {10,13,0}, {10,14,0}, {11,12,0}, {12,13,0}, {12,15,0}, {12,16,0}, {12,17,0},
 {13,14,0}, {13,17,0}, {13,21,0}, {14,44,0}, {15,16,0}, {15,17,0}, {15,18,0}, {15,34,0},
 {16,34,0}, {17,18,0}, {18,19,0}, {18,20,0}, {18,21,0}, {19,20,0}, {19,21,0}, {19,22,0},
 {19,28,0}, {20,28,0}, {20,34,0}, {20,38,0}, {20,39,0}, {21,22,0}, {21,23,0}, {21,24,0},
 {21,44,0}, {22,27,0}, {22,28,0}, {23,24,0}, {23,25,0}, {23,44,0}, {24,25,0}, {25,26,0},
 {27,28,0}, {27,29,0}, {27,30,0}, {28,29,0}, {28,39,0}, {29,30,0}, {29,31,0}, {30,32,0},
 {31,32,0}, {32,33,0}, {33,43,0}, {34,35,0}, {34,37,0}, {34,38,0}, {35,36,0}, {35,37,0},
 {36,37,0}, {36,40,0}, {37,38,0}, {37,40,0}, {38,39,0}, {38,40,0}, {38,41,0}, {39,41,0},
 {39,43,0}, {40,41,0}, {40,42,0}, {41,42,0}, {41,43,0}, {42,43,0},
};
#define NEDGE ((int)(sizeof EDGE / sizeof EDGE[0]))

int edge_count(void) { return NEDGE; }
const unsigned char *map_grid(void) { return MAPGRID; }
void edge_get(int i, int *a, int *b, bool *sea) { *a = EDGE[i][0]; *b = EDGE[i][1]; *sea = EDGE[i][2]; }

bool adjacent(int a, int b, int c) {
    for (int i = 0; i < NEDGE; i++)
        if ((EDGE[i][0] == a && EDGE[i][1] == b) || (EDGE[i][0] == b && EDGE[i][1] == a))
            return !EDGE[i][2] || countries[c].side == ENTENTE;
    return false;
}

int count_divs(int p, int c) {
    int n = 0;
    for (int i = 0; i < MAXDIV; i++)
        if (divs[i].used && divs[i].prov == p && (c < 0 || divs[i].country == c)) n++;
    return n;
}

static bool spawn(int c, int p) {
    for (int i = 0; i < MAXDIV; i++)
        if (!divs[i].used) { divs[i] = (Division){true, c, p, 100, -1, 0}; return true; }
    return false;
}

bool recruit(int c, int p) {
    Country *k = &countries[c];
    if (!k->alive || prov[p].owner != c || k->men < RECRUIT_MEN || k->supply < RECRUIT_SUP) return false;
    if (!spawn(c, p)) return false;
    k->men -= RECRUIT_MEN; k->supply -= RECRUIT_SUP;
    return true;
}

static void deploy(int c, int p, int n) { while (n--) spawn(c, p); }

void game_init(int pc) {
    static const struct { const char *n; int side, men, cap; } C[NCOUNTRY] = {
        {"Германия", CENTRAL, 300, 12}, {"Австро-Венгрия", CENTRAL, 220, 18},
        {"Франция", ENTENTE, 220, 4}, {"Британия", ENTENTE, 160, 0}, {"Россия", ENTENTE, 250, 36},
        {"Италия", PEACE, 160, 25}, {"Сербия", ENTENTE, 40, 27}, {"Бельгия", ENTENTE, 30, 9},
        {"Турция", PEACE, 140, 31}, {"Болгария", PEACE, 50, 29}, {"Румыния", PEACE, 70, 28},
        {"Греция", PEACE, 40, 30}, {"Нейтралы", PEACE, 0, 44},
    };
    for (int i = 0; i < NCOUNTRY; i++)
        countries[i] = (Country){C[i].n, C[i].side, true, C[i].men, 100, C[i].cap};
    memcpy(prov, MAP, sizeof MAP);
    for (int p = 0; p < NPROV; p++) { prov[p].x = SITE[p][0]; prov[p].y = SITE[p][1]; }
    memset(divs, 0, sizeof divs);
    day = 0; player = pc; winner = -1;
    deploy(GER,14,6); deploy(GER,10,6); deploy(GER,16,4); deploy(GER,15,3); deploy(GER,12,3);
    deploy(AUH,20,5); deploy(AUH,19,3); deploy(AUH,22,3); deploy(AUH,18,2);
    deploy(FRA,8,6); deploy(FRA,4,4); deploy(FRA,3,2); deploy(FRA,6,1);
    deploy(ENG,3,3); deploy(ENG,0,2);
    deploy(RUS,34,3); deploy(RUS,38,2); deploy(RUS,37,2); deploy(RUS,35,1); deploy(RUS,43,1);
    deploy(SER,27,3); deploy(BEL,9,2);
    deploy(ITA,24,3); deploy(ITA,23,2); deploy(ITA,25,1);
    deploy(TUR,31,3); deploy(TUR,33,2); deploy(BUL,29,3); deploy(ROM,28,3); deploy(GRE,30,2);
}

static bool enemies(int a, int b) {
    int x = countries[a].side, y = countries[b].side;
    return x != PEACE && y != PEACE && x != y;
}

static bool can_enter(int c, int p) {
    int o = prov[p].owner;
    return o == c || enemies(c, o) || (countries[c].side != PEACE && countries[c].side == countries[o].side);
}

int order_move(int from, int to) {
    if (from == to || !adjacent(from, to, player) || !can_enter(player, to)) return 0;
    int n = 0;
    for (int i = 0; i < MAXDIV; i++)
        if (divs[i].used && divs[i].country == player && divs[i].prov == from) {
            divs[i].target = to; divs[i].days = MOVE_DAYS; n++;
        }
    return n;
}

static bool hostile_in(int p, int c) {
    for (int i = 0; i < MAXDIV; i++)
        if (divs[i].used && divs[i].prov == p && enemies(c, divs[i].country)) return true;
    return false;
}

static void capitulate(int loser, int by) {
    countries[loser].alive = false;
    for (int i = 0; i < MAXDIV; i++)
        if (divs[i].used && divs[i].country == loser) divs[i].used = false;
    for (int p = 0; p < NPROV; p++)
        if (prov[p].owner == loser) prov[p].owner = by;
}

static void capture(int p, int c) {
    int old = prov[p].owner;
    if (!enemies(c, old)) return;
    prov[p].owner = c;
    /* капитуляция: столица пала и потеряно больше половины земель */
    if (!countries[old].alive) return;
    int all = 0, held = 0;
    for (int q = 0; q < NPROV; q++)
        if (MAP[q].owner == old) { all++; held += prov[q].owner == old; }
    if (prov[countries[old].capital].owner != old && held * 2 <= all) capitulate(old, c);
}

/* бой: все атакующие на провинцию против всех защитников */
static void battles(void) {
    for (int p = 0; p < NPROV; p++) {
        int def[MAXDIV], att[MAXDIV], nd = 0, na = 0;
        for (int i = 0; i < MAXDIV; i++) {
            Division *d = &divs[i];
            if (!d->used || d->target != p || !enemies(d->country, prov[p].owner)) continue;
            if (hostile_in(p, d->country)) att[na++] = i;
        }
        if (!na) continue;
        for (int i = 0; i < MAXDIV; i++)
            if (divs[i].used && divs[i].prov == p && enemies(divs[att[0]].country, divs[i].country)) def[nd++] = i;
        if (!nd) continue;
        /* не больше 8 дивизий на участке с каждой стороны; защита выгоднее */
        for (int k = 0; k < na && k < 8; k++) divs[def[rand() % nd]].str -= 1 + rand() % 3;
        for (int k = 0; k < nd && k < 8; k++) divs[att[rand() % na]].str -= 2 + rand() % 5;
        for (int k = 0; k < na; k++)   /* выдохшиеся отменяют атаку */
            if (divs[att[k]].str < 30) divs[att[k]].target = -1;
        for (int k = 0; k < nd; k++) {
            Division *d = &divs[def[k]];
            if (d->str >= 25) continue;
            int back = -1;               /* отступаем; некуда - окружение */
            for (int q = 0; q < NPROV && back < 0; q++)
                if (adjacent(p, q, d->country) && prov[q].owner == d->country && !hostile_in(q, d->country)) back = q;
            if (back < 0) d->used = false;
            else { d->prov = back; d->target = -1; }
        }
    }
}

static void movement(void) {
    for (int i = 0; i < MAXDIV; i++) {
        Division *d = &divs[i];
        if (!d->used || d->target < 0) continue;
        int t = d->target;
        if (!can_enter(d->country, t)) { d->target = -1; continue; }
        if (d->days) d->days--;
        if (d->days || hostile_in(t, d->country)) continue;
        d->prov = t; d->target = -1;
        capture(t, d->country);
    }
}

static void economy(void) {
    for (int p = 0; p < NPROV; p++) {
        Country *k = &countries[prov[p].owner];
        k->supply += prov[p].industry * 2;
    }
    for (int c = 0; c < NCOUNTRY; c++) {
        if (countries[c].supply > 999) countries[c].supply = 999;
        if (countries[c].alive && c != NEU) countries[c].men += 2;
    }
}

static int threat(int p, int c) {   /* вражеские дивизии по соседству */
    int n = 0;
    for (int i = 0; i < MAXDIV; i++)
        if (divs[i].used && enemies(c, divs[i].country) && adjacent(p, divs[i].prov, divs[i].country)) n++;
    return n;
}

/* расстояние до фронта: шаг к ближайшей вражеской провинции */
static int step_to_front(int from, int c) {
    int q[NPROV], first[NPROV], h = 0, t = 0;
    for (int i = 0; i < NPROV; i++) first[i] = -1;
    q[t++] = from; first[from] = from;
    while (h < t) {
        int a = q[h++];
        for (int b = 0; b < NPROV; b++) {
            if (first[b] >= 0 || !adjacent(a, b, c) || !can_enter(c, b)) continue;
            first[b] = a == from ? b : first[a];
            if (enemies(c, prov[b].owner)) return first[b];
            q[t++] = b;
        }
    }
    return -1;
}

static void ai(void) {
    for (int c = 0; c < NEU; c++) {
        Country *k = &countries[c];
        if (c == player || !k->alive || k->side == PEACE) continue;
        int best = -1, bs = -1000;           /* набор у самой угрожаемой провинции */
        for (int p = 0; p < NPROV; p++)
            if (prov[p].owner == c) {
                int s = threat(p, c) - count_divs(p, c) + (p == k->capital);
                if (s > bs) { bs = s; best = p; }
            }
        if (best >= 0) recruit(c, best);
    }
    for (int i = 0; i < MAXDIV; i++) {
        Division *d = &divs[i];
        int c = d->country, p = d->prov;
        if (!d->used || c == player || countries[c].side == PEACE || d->target >= 0 || d->str < 70) continue;
        int goal = -1, weakest = 9999, front = 0;
        for (int q = 0; q < NPROV; q++) {
            if (!adjacent(p, q, c) || !enemies(c, prov[q].owner)) continue;
            front = 1;
            int e = count_divs(q, -1);
            if (e < weakest) { weakest = e; goal = q; }
        }
        if (front) {
            if (count_divs(p, c) > weakest + 1 || (weakest == 0 && count_divs(p, c) > 1)) { d->target = goal; d->days = MOVE_DAYS; }
        } else {
            goal = step_to_front(p, c);
            if (goal >= 0 && !enemies(c, prov[goal].owner) && rand() % 3 == 0) { d->target = goal; d->days = MOVE_DAYS; }
        }
    }
}

static void join(int c, int side) { if (countries[c].alive) countries[c].side = side; }

void game_tick(void) {
    if (winner >= 0) return;
    day++;
    /* старт 1 августа 1914 */
    if (day == 95)  join(TUR, CENTRAL);
    if (day == 297) join(ITA, ENTENTE);
    if (day == 440) join(BUL, CENTRAL);
    if (day == 757) join(ROM, ENTENTE);
    if (day == 1064) join(GRE, ENTENTE);
    ai();
    battles();
    movement();
    for (int i = 0; i < MAXDIV; i++)
        if (divs[i].used && divs[i].str < 100 && divs[i].target < 0 && countries[divs[i].country].supply > 0) {
            divs[i].str += 2; if (divs[i].str > 100) divs[i].str = 100;
            if (day % 5 == 0) countries[divs[i].country].supply--;
        }
    if (day % 7 == 0) economy();
    if (!countries[GER].alive && !countries[AUH].alive) winner = ENTENTE;
    if (!countries[FRA].alive && !countries[RUS].alive) winner = CENTRAL;
}

void date_str(char *out, int n) {
    static const int len[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    static const char *mn[12] = {"янв","фев","мар","апр","мая","июн","июл","авг","сен","окт","ноя","дек"};
    int y = 1914, m = 7, d = day;
    for (;;) {
        int l = len[m] + (m == 1 && y % 4 == 0);
        if (d < l) break;
        d -= l; if (++m == 12) { m = 0; y++; }
    }
    snprintf(out, n, "%d %s %d", d + 1, mn[m], y);
}
