#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#define MAPDATA_TABLES
#include "game.h"

Country countries[NCOUNTRY];
Province prov[NPROV];
Division divs[MAXDIV];
int day, winner;
int war_no = 1;
static int peace_until, leader[2], war_start;
int phase, ntreaty, treaty_day;
const char *treaty[NTREATY], *outcome = "";
unsigned map_version;
int history[2][HIST], hist_n;

const char *BAT_NAME[NBAT] = {"Пехота", "Пулемёты", "Артиллерия", "Конница", "Сапёры", "Танки"};
const char *TPL_NAME[NTPL] = {"Пехотная", "Штурмовая", "Подвижная"};
const char *TECH_NAME[NTECH] = {"Стрелковое оружие", "Артиллерия", "Промышленность", "Штабы и связь", "Танки", "Авиация"};
const int TECH_MAX[NTECH] = {4, 4, 4, 3, 3, 3};
static const int TECH_YEAR[NTECH] = {1914, 1914, 1914, 1914, 1916, 1915};
const char *TERRAIN_NAME[4] = {"равнина", "горы", "лес", "болота"};

/* атака, защита, организация, люди, снаряжение, ширина */
static const int BAT[NBAT][6] = {
    {4, 6, 10, 1, 4, 2}, {3, 10, 6, 1, 6, 1}, {10, 4, 1, 1, 10, 3},
    {4, 3, 8, 1, 6, 2},  {2, 6, 7, 1, 5, 1},  {14, 8, 3, 1, 20, 2},
};

/* программы развития: {название, эффект, величина} */
enum { F_IND, F_MEN, F_SUP, F_ATK, F_DEF, F_MORALE, F_RES };
typedef struct { const char *name; int kind, val; } Focus;
static const Focus GENERIC[10] = {
    {"Железные дороги", F_IND, 10}, {"Офицерские школы", F_ATK, 8}, {"Народное ополчение тыла", F_MEN, 90}, {"Полевые госпитали", F_MORALE, 8}, {"Научный комитет", F_RES, 15},
    {"Военные займы", F_SUP, 500}, {"Всеобщая мобилизация", F_MEN, 120}, {"Военная экономика", F_IND, 15},
    {"Полевые укрепления", F_DEF, 10}, {"Пропаганда", F_MORALE, 12},
};
#define NOWN 22
static const Focus OWNF[NOWN][10] = {
 {{"Подводная война",F_SUP,400},{"Программа Гинденбурга",F_IND,20},{"Тактика просачивания",F_ATK,15},{"Линия Зигфрида",F_DEF,15},{"Синтез селитры",F_RES,20},{"Красный барон",F_ATK,8},{"Гражданский мир",F_MORALE,12},{"Вспомогательная служба",F_MEN,150},{"Трофеи востока",F_SUP,500},{"Последний резерв",F_MEN,120}},
 {{"Присяга императору",F_MORALE,12},{"Горные гаубицы",F_ATK,10},{"Оборона Изонцо",F_DEF,15},{"Сделка с Венгрией",F_MEN,100},{"Австрийские стрелки",F_ATK,8},{"Дунайская флотилия",F_SUP,300},{"Манифест о народах",F_MORALE,15},{"Военные займы Вены",F_SUP,450},{"Моторы Порше",F_RES,15},{"Альпийская крепость",F_DEF,10}},
 {{"Тигр Клемансо",F_MORALE,15},{"Священная дорога",F_SUP,400},{"Танки Рено",F_ATK,12},{"Эскадрилья аистов",F_ATK,8},{"Крепости Вердена",F_DEF,15},{"Женщины у станков",F_IND,15},{"Сенегальские стрелки",F_MEN,110},{"Школа Фоша",F_ATK,10},{"Военный крест",F_MORALE,8},{"Заводы Ситроена",F_IND,12}},
 {{"Гранд-флит",F_SUP,400},{"Конвои",F_SUP,350},{"Закон о призыве",F_MEN,220},{"Королевский воздушный флот",F_ATK,10},{"Танк Марк I",F_RES,20},{"Кабинет Ллойд Джорджа",F_IND,15},{"Окопная наука",F_DEF,10},{"Лоуренс Аравийский",F_MORALE,8},{"Индийские дивизии",F_MEN,130},{"Вагоны снарядов",F_ATK,8}},
 {{"Ставка в Могилёве",F_DEF,10},{"Самолёты Сикорского",F_RES,15},{"Трёхлинейка",F_ATK,10},{"Сибирские стрелки",F_MEN,150},{"Крепости запада",F_DEF,12},{"Заём свободы",F_SUP,450},{"Ударные батальоны",F_ATK,12},{"Путиловский завод",F_IND,15},{"Транссиб",F_SUP,300},{"За веру и отечество",F_MORALE,12}},
 {{"Ардити",F_ATK,15},{"Бомбардировщики Капрони",F_RES,15},{"Горные дороги",F_DEF,10},{"Верность союзу",F_MORALE,10},{"Моторы Фиата",F_IND,12},{"Торпедные катера",F_SUP,300},{"Призыв с юга",F_MEN,140},{"Уроки Капоретто",F_DEF,15},{"Битва за Триест",F_ATK,10},{"Военный заём Рима",F_SUP,350}},
 {{"Отход через горы",F_MORALE,20},{"Комитаджи",F_DEF,10},{"Крагуевацкий арсенал",F_IND,15},{"Салоникский фронт",F_SUP,300},{"Югославянская идея",F_MEN,60}},
 {{"Гвардия Льежа",F_DEF,12},{"Бельгийские броневики",F_ATK,10},{"Изерская позиция",F_DEF,10},{"Добровольцы",F_MEN,40},{"Нейтралитет поруган",F_MORALE,15}},
 {{"Оборона Галлиполи",F_DEF,20},{"Младотурки",F_MORALE,10},{"Арсенал Стамбула",F_IND,12},{"Кавказская армия",F_MEN,70},{"Моторы из Берлина",F_RES,10}},
 {{"Добруджанская конница",F_ATK,12},{"Македонская мечта",F_MORALE,15},{"Дойранские позиции",F_DEF,15},{"Резервисты",F_MEN,60},{"Заводы Пловдива",F_IND,10}},
 {{"Оборона Мэрэшешти",F_DEF,18},{"Бухарестские мастерские",F_IND,10},{"Горные стрелки",F_ATK,10},{"Земельная реформа",F_MORALE,15},{"Дунайские мониторы",F_SUP,250}},
 {{"Эвзоны",F_ATK,12},{"Великая идея",F_MORALE,15},{"Верфи Пирея",F_IND,10},{"Островные добровольцы",F_MEN,50},{"Британские поставки",F_SUP,300}},
 {{"Фландрский корпус",F_MEN,40},{"Лиссабонский арсенал",F_IND,10},{"Атлантические конвои",F_SUP,250},{"Колониальные роты",F_MEN,30},{"Долг союзника",F_MORALE,10}},
 {{"Декрет о мире",F_MORALE,15},{"Комбеды",F_SUP,300},{"Военспецы",F_ATK,10},{"Бронепоезда",F_DEF,12},{"Окна РОСТА",F_MORALE,10},{"Пролетарий на коня",F_MEN,150},{"Тульские оружейники",F_IND,18},{"Красные курсанты",F_ATK,12},{"Трудовые армии",F_IND,10},{"Всевобуч",F_MEN,130}},
 {{"Польские легионы",F_ATK,12},{"Чудо на Висле",F_DEF,20},{"Центральный промышленный округ",F_IND,20},{"Уланские полки",F_ATK,8},{"Единая республика",F_MORALE,15}},
 {{"Заводы Шкода и ЧКД",F_IND,20},{"Пограничные укрепления",F_DEF,20},{"Легионеры",F_ATK,10},{"Соколы",F_MORALE,12},{"Чехословацкий танк",F_RES,15}},
 {{"Гонведы",F_ATK,12},{"Реванш за Трианон",F_MORALE,18},{"Чепельские заводы",F_IND,15},{"Пограничная стража",F_DEF,10},{"Гусары",F_ATK,8}},
 {{"Шюцкор",F_MEN,50},{"Лыжные батальоны",F_DEF,20},{"Лесная война",F_ATK,12},{"Сису",F_MORALE,18},{"Лесная промышленность",F_IND,10}},
 {{"Бронепоезда Таллина",F_DEF,15},{"Школьники-добровольцы",F_MORALE,18},{"Кайтселийт",F_MEN,40},{"Сланцы",F_IND,10},{"Нарвский рубеж",F_DEF,10}},
 {{"Латышские стрелки",F_ATK,15},{"Рижские доки",F_IND,12},{"Айзсарги",F_MEN,40},{"Памятник свободы",F_MORALE,15},{"Даугавская линия",F_DEF,12}},
 {{"Шаулисы",F_MEN,40},{"Временная столица",F_MORALE,12},{"Каунасские мастерские",F_IND,10},{"Клайпедский порт",F_SUP,250},{"Неманский рубеж",F_DEF,12}},
 {{"Сичевые стрельцы",F_ATK,12},{"Донецкий уголь",F_IND,18},{"Хлеб чернозёма",F_SUP,400},{"Вольное казачество",F_MEN,100},{"Днепровский рубеж",F_DEF,12}},
};
static const char *EFFECT_FMT[7] = {"промышленность +%d%%", "людские резервы +%d", "снаряжение +%d", "атака +%d%%", "защита +%d%%", "боевой дух +%d", "исследования +%d%%"};

static int own_row(int c) { return c < NMAIN ? c : c >= POL && c <= UKR ? NMAIN + c - POL : -1; }
/* у каждой страны свои фокусы (номера 0..9), пять последних общие */
static const Focus *focus_get(int c, int f) {
    int r = own_row(c);
    if (r >= 0 && f < 10 && OWNF[r][f].name) return &OWNF[r][f];
    return &GENERIC[(f + c) % 10];
}
const char *focus_name(int c, int f) { return focus_get(c, f)->name; }
const char *focus_effect(int c, int f) {
    static char s[64];
    snprintf(s, sizeof s, EFFECT_FMT[focus_get(c, f)->kind], focus_get(c, f)->val);
    return s;
}

static unsigned rs;
static signed char bloc[NCOUNTRY], plan[NCOUNTRY];
static bool russia_fell;
static int lucky;                     /* чья сторона в этой партии крепче духом */
static int rnd(int n) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs % n; }

/* ---------- хроника ---------- */
static char logs[NLOG][128];
static int log_day[NLOG], log_count;
static void say(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(logs[log_count % NLOG], sizeof logs[0], fmt, ap);
    va_end(ap);
    log_day[log_count++ % NLOG] = day;
}
const char *log_line(int back, int *when) {
    if (back >= log_count || back >= NLOG) return NULL;
    int i = (log_count - 1 - back) % NLOG;
    *when = log_day[i];
    return logs[i];
}

void date_str(int d, char *out, int n) {
    static const int len[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    static const char *mn[12] = {"янв","фев","мар","апр","мая","июн","июл","авг","сен","окт","ноя","дек"};
    int y = 1914, m = 7;
    for (;;) {
        int l = len[m] + (m == 1 && y % 4 == 0);
        if (d < l) break;
        d -= l; if (++m == 12) { m = 0; y++; }
    }
    snprintf(out, n, "%d %s %d", d + 1, mn[m], y);
}
static int year(void) { return 1914 + (day + 212) / 365; }
static bool winter(void) { int d = (day + 212) % 365; return d < 70 || d > 320; }

/* ---------- крепости и полководцы ---------- */
int fort_level(int p) {
    static const struct { const char *n; int lv; } F[] = {
        {"Арденны",2},{"Лотарингия",3},{"Эльзас",2},{"Кёнигсберг",2},{"Краков",2},{"Галиция",2},{"Стамбул",3},{"Триест",1},
        {"Брест",2},{"Белград",1},{"Фландрия",1},{"Париж",2},{"Тироль",2}};
    for (unsigned i = 0; i < sizeof F / sizeof F[0]; i++) if (!strcmp(prov[p].name, F[i].n)) return F[i].lv;
    return 0;
}
const char *general_name(int c) {
    static const char *G[NMAIN][3] = {
        {"Мольтке","Фалькенхайн","Людендорф"}, {"Конрад","Конрад","Арц"}, {"Жоффр","Нивель","Фош"}, {"Френч","Хейг","Хейг"},
        {"Николай Николаевич","Алексеев","Брусилов"}, {"Кадорна","Кадорна","Диас"}, {"Путник","Путник","Мишич"},
        {"Леман","Альберт I","Альберт I"}, {"Энвер","Лиман фон Сандерс","Кемаль"}, {"Фичев","Жеков","Жеков"},
        {"Презан","Презан","Авереску"}, {"Данглис","Параскевопулос","Параскевопулос"}, {"Тамагнини","Тамагнини","Гомеш"},
        {"Троцкий","Вацетис","Каменев"}};
    int y = 1914 + (day + 212) / 365;
    if (c >= NMAIN) return "Генеральный штаб";
    return G[c][y <= 1914 ? 0 : y <= 1916 ? 1 : 2];
}

/* ---------- карта ---------- */
static short adj[NPROV][16];
static unsigned char adj_sea[NPROV][16], nadj[NPROV];
const unsigned short (*map_rle(void))[2] { return MAPRLE; }
void edge_get(int i, int *a, int *b, bool *sea) { *a = EDGEDEF[i][0]; *b = EDGEDEF[i][1]; *sea = EDGEDEF[i][2]; }
static bool allied(int a, int b) { return a == b || (countries[a].side != PEACE && countries[a].side == countries[b].side); }
static bool enemies(int a, int b) {
    int x = countries[a].side, y = countries[b].side;
    return x != PEACE && y != PEACE && x != y;
}
static bool can_enter(int c, int p) { int o = prov[p].owner; return allied(c, o) || enemies(c, o); }
/* морем ходит только Антанта и только в свои земли */
static bool passable(int a, int k, int c) { return !adj_sea[a][k] || (countries[c].side == ENTENTE && allied(c, prov[adj[a][k]].owner)); }

/* ---------- дивизии ---------- */
bool bat_unlocked(int c, int b) { return b != 5 || countries[c].tech[4] > 0; }

Stats tpl_stats(int c, int t) {
    const Country *k = &countries[c];
    const unsigned char *n = k->tpl[t].bat;
    Stats s = {0, 0, 0, 0, 0, 0, 0};
    int total = 0, org = 0;
    for (int b = 0; b < NBAT; b++) {
        int a = n[b] * BAT[b][0], d = n[b] * BAT[b][1];
        if (b < 2 || b == 3) { a = a * (100 + k->tech[0] * 10) / 100; d = d * (100 + k->tech[0] * 12) / 100; }
        if (b == 2) a = a * (100 + k->tech[1] * 18) / 100;
        if (b == 5) a = a * (100 + k->tech[4] * 20) / 100;
        s.attack += a; s.defense += d; org += n[b] * BAT[b][2]; total += n[b];
        s.men += n[b] * BAT[b][3]; s.cost += n[b] * BAT[b][4]; s.width += n[b] * BAT[b][5];
    }
    s.org = total ? 20 + org * 8 / total + k->tech[3] * 8 : 0;
    s.attack = s.attack * (100 + k->atk + k->tech[5] * 5) / 100;
    s.defense = s.defense * (100 + k->def + n[4] * 5) / 100;
    s.move_days = total && n[3] * 2 >= total ? 6 : n[2] + n[5] > 3 ? 12 : 10;
    return s;
}

void tpl_change(int c, int t, int b, int delta) {
    unsigned char *n = countries[c].tpl[t].bat;
    int total = 0;
    for (int i = 0; i < NBAT; i++) total += n[i];
    if (delta > 0 && (total >= 12 || !bat_unlocked(c, b))) return;
    if (delta < 0 && (!n[b] || total <= 1)) return;
    n[b] += delta;
}

int country_divs(int c) { int n = 0; for (int i = 0; i < MAXDIV; i++) n += divs[i].used && divs[i].country == c; return n; }
int country_industry(int c) {
    int s = 0;
    for (int p = 0; p < NPROV; p++) if (prov[p].owner == c) s += prov[p].core == c ? prov[p].industry : prov[p].industry / 2;
    return s;
}

static bool spawn(int c, int p, int t) {
    for (int i = 0; i < MAXDIV; i++)
        if (!divs[i].used) {
            divs[i] = (Division){true, true, c, t, p, -1, 0, 100, 100, 0, 0};
            countries[c].raised++;
            return true;
        }
    return false;
}

/* ---------- флот и авиация ---------- */
const char *SEA_NAME[NSEA] = {"Северное море", "Средиземное море", "Балтика", "Чёрное море"};
const char *SHIP_NAME[NSHIP] = {"Линкоры", "Крейсеры", "Подлодки"};
const char *AIR_NAME[NAIR] = {"Истребители", "Бомбардировщики"};

int sea_of(int c) {
    if (c == ENG || c == GER || c == BEL || c == POR) return 0;
    if (c == FRA || c == ITA || c == AUH || c == GRE) return 1;
    if (c == RUS) return 2;
    return 3;                                  /* Турция, Болгария, Румыния, Сербия */
}
static int ship_power(const Country *k) { return k->ships[SHIP_BB] * 10 + k->ships[SHIP_CR] * 3; }
int sea_power(int sea, int side) {
    int v = 0;
    for (int c = 0; c < NCOUNTRY; c++)
        if (countries[c].alive && countries[c].side == side && sea_of(c) == sea) v += ship_power(&countries[c]);
    return v;
}
static int share(int e, int c, int side) { int all = e + c; return all ? (side == ENTENTE ? e : c) * 100 / all : 50; }
int sea_control(int side) {
    int v[2] = {0, 0};
    for (int s = 0; s < NSEA; s++) { v[0] += sea_power(s, 0); v[1] += sea_power(s, 1); }
    return share(v[0], v[1], side);
}
int air_control(int side) {
    int v[2] = {0, 0};
    for (int c = 0; c < NCOUNTRY; c++)
        if (countries[c].alive && countries[c].side >= 0) v[countries[c].side] += countries[c].planes[AIR_FIGHTER];
    return share(v[0], v[1], side);
}
int sub_pressure(void) {
    int subs = 0, escort = 0;
    for (int c = 0; c < NCOUNTRY; c++) {
        const Country *k = &countries[c];
        if (!k->alive) continue;
        if (k->side == CENTRAL) subs += k->ships[SHIP_SUB];
        if (k->side == ENTENTE) escort += k->ships[SHIP_CR];
    }
    int v = subs * 100 / (escort + 40);
    return v > 50 ? 50 : v;
}

static void sink(int sea, int side, int hits) {
    for (int tries = 0; tries < 200 && hits > 0; tries++) {
        int c = rnd(NCOUNTRY), t = rnd(3) ? SHIP_CR : SHIP_BB;
        Country *k = &countries[c];
        if (!k->alive || k->side != side || sea_of(c) != sea || !k->ships[t]) continue;
        k->ships[t]--; k->ships_lost++; hits--;
    }
}

static void naval(void) {                      /* раз в неделю */
    for (int sea = 0; sea < NSEA; sea++) {
        int e = sea_power(sea, ENTENTE), c = sea_power(sea, CENTRAL);
        if (!e || !c || rnd(45)) continue;
        int le = 1 + c * 3 / (e + c) + rnd(2), lc = 1 + e * 3 / (e + c) + rnd(2);
        sink(sea, ENTENTE, le); sink(sea, CENTRAL, lc);
        say("Морской бой: %s. Потоплено: Антанта %d, Центр %d.", SEA_NAME[sea], le, lc);
    }
    for (int c = 0; c < NCOUNTRY; c++) {
        Country *k = &countries[c];
        if (!k->alive || k->side == PEACE) continue;
        int yard = c == ENG ? 3 : c == GER ? 2 : c == FRA || c == ITA ? 1 : 0;
        if (yard && k->supply > 300 && rnd(10) < yard) {
            int t = c == GER && year() >= 1915 && rnd(3) ? SHIP_SUB : rnd(4) ? SHIP_CR : SHIP_BB;
            k->ships[t]++; k->supply -= t == SHIP_BB ? 80 : 30;
        }
        if (k->ships[SHIP_SUB] && rnd(20) == 0) k->ships[SHIP_SUB]--;     /* охота на лодки */
    }
}

static void air_war(void) {                    /* раз в неделю */
    for (int c = 0; c < NCOUNTRY; c++) {
        Country *k = &countries[c];
        if (!k->alive || k->side == PEACE) continue;
        int rate = country_industry(c) * (1 + k->tech[5]) / 8;
        for (int n = 0; n < rate && k->supply > 150; n++) {
            int t = k->tech[5] && rnd(3) == 0 ? AIR_BOMBER : AIR_FIGHTER;
            if (k->planes[t] >= 60 + country_industry(c) * 4) break;
            k->planes[t]++; k->supply -= t == AIR_BOMBER ? 6 : 3;
        }
        for (int t = 0; t < NAIR; t++) {       /* потери в боях и авариях */
            int lost = k->planes[t] * (3 + air_control(!k->side) / 12 + rnd(4)) / 100;
            k->planes[t] -= lost; k->planes_lost += lost;
        }
        int b = k->planes[AIR_BOMBER];
        if (b > 10 && rnd(200) < b) {          /* налёт на тыл противника */
            int v = rnd(NCOUNTRY);
            Country *t = &countries[v];
            if (t->alive && t->side == !k->side) {
                t->supply -= 40; if (t->supply < 0) t->supply = 0;
                t->morale--;
                if (rnd(6) == 0) say("Авиация (%s) бомбит: %s.", k->name, prov[t->capital].name);
            }
        }
    }
}

/* ---------- старт ---------- */
void game_init(unsigned seed) {
    static const struct { const char *n; int side, men, sup, div; const char *cap; } C[NCOUNTRY] = {
        {"Германия",CENTRAL,1500,1500,70,"Берлин"}, {"Австро-Венгрия",CENTRAL,900,900,40,"Вена"},
        {"Франция",ENTENTE,520,700,19,"Париж"}, {"Британия",ENTENTE,450,800,8,"Лондон"},
        {"Россия",ENTENTE,700,300,18,"Петербург"}, {"Италия",PEACE,480,500,16,"Рим"},
        {"Сербия",ENTENTE,100,150,7,"Белград"}, {"Бельгия",ENTENTE,60,150,4,"Брюссель"},
        {"Турция",PEACE,360,300,14,"Стамбул"}, {"Болгария",PEACE,140,200,7,"София"},
        {"Румыния",PEACE,200,200,10,"Бухарест"}, {"Греция",PEACE,100,150,5,"Афины"},
        {"Португалия",PEACE,60,100,3,"Лиссабон"}, {"Красные",PEACE,0,0,0,"Москва"}, {"Черногория",PEACE,0,0,0,"Черногория"},
        {"Албания",PEACE,0,0,0,"Албания"}, {"Нидерланды",PEACE,0,0,0,"Амстердам"}, {"Дания",PEACE,0,0,0,"Дания"},
        {"Норвегия",PEACE,0,0,0,"Осло"}, {"Швеция",PEACE,0,0,0,"Стокгольм"}, {"Испания",PEACE,0,0,0,"Мадрид"},
        {"Швейцария",PEACE,0,0,0,"Берн"},
        {"Польша",PEACE,0,0,0,"Варшава"}, {"Чехословакия",PEACE,0,0,0,"Богемия"}, {"Венгрия",PEACE,0,0,0,"Будапешт"},
        {"Финляндия",PEACE,0,0,0,"Финляндия"}, {"Эстония",PEACE,0,0,0,"Эстония"}, {"Латвия",PEACE,0,0,0,"Рига"},
        {"Литва",PEACE,0,0,0,"Литва"}, {"Украина",PEACE,0,0,0,"Киев"}, {"Вольный город Данциг",PEACE,0,0,0,"Данциг"},
    };
    rs = seed ? seed : 1;
    russia_fell = false;
    day = 0; winner = -1; war_no = 1; phase = 0; ntreaty = 0; outcome = ""; log_count = 0; hist_n = 0; map_version++;
    memset(divs, 0, sizeof divs);
    memset(countries, 0, sizeof countries);
    for (int p = 0; p < NPROV; p++)
        prov[p] = (Province){PROVDEF[p].name, PROVDEF[p].x, PROVDEF[p].y, PROVDEF[p].owner, PROVDEF[p].owner, PROVDEF[p].industry, PROVDEF[p].terrain};
    memset(nadj, 0, sizeof nadj);
    for (int i = 0; i < NEDGE; i++)
        for (int k = 0; k < 2; k++) {
            int a = EDGEDEF[i][k], b = EDGEDEF[i][!k];
            if (nadj[a] < 16) { adj[a][nadj[a]] = b; adj_sea[a][nadj[a]++] = EDGEDEF[i][2]; }
        }
    for (int c = 0; c < NCOUNTRY; c++) {
        Country *k = &countries[c];
        k->name = C[c].n; k->side = C[c].side; k->alive = true; k->men = C[c].men; k->supply = C[c].sup;
        k->morale = 100; k->focus = -1;
        for (int p = 0; p < NPROV; p++) if (!strcmp(prov[p].name, C[c].cap)) k->capital = p;
        k->tpl[0] = (Template){{6, 1, 1, 0, 0, 0}};
        k->tpl[1] = (Template){{5, 1, 3, 0, 1, 0}};
        k->tpl[2] = (Template){{1, 1, 1, 4, 0, 0}};
        for (int s = 0; s < NSLOT; s++) k->res_tech[s] = -1;
    }
    static const short FLEET[NMAIN][5] = {   /* линкоры, крейсеры, подлодки, истребители, бомбардировщики */
        {17,40,20,40,0}, {4,10,6,12,0}, {4,20,10,30,0}, {29,80,15,30,0}, {5,12,8,25,4},
        {4,15,8,15,2}, {0,0,0,2,0}, {0,0,0,4,0}, {1,4,0,4,0}, {0,1,0,2,0}, {0,2,0,3,0}, {2,6,1,3,0}, {0,3,1,2,0},
    };
    for (int c = 0; c < NMAIN; c++) {
        for (int t = 0; t < NSHIP; t++) countries[c].ships[t] = FLEET[c][t];
        countries[c].planes[0] = FLEET[c][3]; countries[c].planes[1] = FLEET[c][4];
    }
    countries[GER].atk=90; countries[GER].def=45; countries[AUH].atk=45; countries[AUH].def=45; countries[TUR].def=45; countries[GER].tech[1] = 1; countries[GER].tech[0] = 1; countries[FRA].tech[0] = 1; countries[ENG].tech[2] = 1;
    /* войска: три из четырёх у границы с будущим противником */
    for (int c = 0; c < NCOUNTRY; c++) {
        int border[NPROV], nb = 0, own[NPROV], no = 0;
        for (int p = 0; p < NPROV; p++) {
            if (prov[p].owner != c) continue;
            own[no++] = p;
            for (int k = 0; k < nadj[p]; k++) {
                int o = prov[adj[p][k]].owner;
                if (o != c && o < NMAIN && (countries[c].side == PEACE || countries[o].side != countries[c].side)) { border[nb++] = p; break; }
            }
        }
        for (int i = 0; i < C[c].div; i++) {
            int p = nb && i % 4 != 3 ? border[i % nb] : own[rnd(no)];
            spawn(c, p, i % 8 == 7 ? 2 : 0);
        }
    }
    /* у каждой партии свои полководцы: стороны получают случайный перевес */
    for (int c = 0; c < NCOUNTRY; c++) { countries[c].atk += rnd(21) - 5; countries[c].def += rnd(11); }
    lucky = rnd(2);
    for (int c = 0; c < NCOUNTRY; c++) if (countries[c].side == lucky) { countries[c].atk += 10; countries[c].def += 5; }
    if (lucky == CENTRAL) { countries[GER].atk += 300; countries[GER].def += 30; countries[AUH].atk += 150; countries[AUH].def += 30; countries[FRA].atk -= 90; countries[FRA].def -= 90; countries[RUS].def -= 90; countries[ENG].atk -= 90; }
    say("Европа вступает в войну.");
}

/* ---------- политика ---------- */
static void join(int c, int side) {
    if (!countries[c].alive || countries[c].side != PEACE) return;
    countries[c].side = side;
    say("%s вступает в войну на стороне %s.", countries[c].name, side == ENTENTE ? "Антанты" : "Центральных держав");
}

static void remove_country_divs(int c) { for (int i = 0; i < MAXDIV; i++) if (divs[i].used && divs[i].country == c) divs[i].used = false; }

static void capitulate(int c) {
    Country *k = &countries[c];
    int enemy = k->side == ENTENTE ? CENTRAL : ENTENTE, heir = -1;
    static const int lead[2][2] = {{FRA, ENG}, {GER, AUH}};
    for (int i = 0; i < 2 && heir < 0; i++) if (countries[lead[enemy][i]].alive) heir = lead[enemy][i];
    k->alive = false;
    if (phase == 1) heir = c == RED ? RUS : RED;
    say("%s: капитуляция!", k->name);
    remove_country_divs(c);
    for (int p = 0; p < NPROV && heir >= 0; p++) if (prov[p].owner == c) prov[p].owner = heir;
    map_version++;
}

static void revolution(void) {       /* Россия выходит из войны, оставаясь на карте */
    say("Революция в России! Заключён сепаратный мир.");
    for (int p = 0; p < NPROV; p++)
        if (prov[p].owner != RUS && prov[p].core == RUS && countries[prov[p].owner].side == CENTRAL) prov[p].core = prov[p].owner;
        else if (prov[p].core != RUS && prov[p].owner == RUS) prov[p].owner = prov[p].core;
    countries[RUS].side = PEACE;
    russia_fell = true;
    remove_country_divs(RUS);
    for (int i = 0; i < MAXDIV; i++)
        if (divs[i].used && prov[divs[i].prov].owner == RUS) divs[i].prov = countries[divs[i].country].capital;
    map_version++;
}

static void events(void) {
    static const struct { int day, c, morale, supply; const char *text; } EV[] = {
        {5, BEL, 15, 0, "Бельгия отвергает ультиматум и защищает Льеж."},
        {40, FRA, 10, 0, "Чудо на Марне: Париж мобилизует такси."},
        {146, -1, 3, 0, "Рождественское перемирие на Западном фронте."},
        {264, GER, 0, 200, "Под Ипром впервые применён газ."},
        {281, ENG, 5, 0, "Торпедирована «Лузитания»."},
        {569, FRA, 8, 0, "Верден: «Они не пройдут!»"},
        {700, AUH, -8, 0, "Умер император Франц Иосиф."},
        {900, GER, -5, -200, "Брюквенная зима: Германия голодает."},
        {1010, FRA, -8, 0, "Мятежи во французских полках."},
        {1550, -1, -3, 0, "Эпидемия испанки косит армии."},
    };
    for (unsigned i = 0; i < sizeof EV / sizeof EV[0]; i++) {
        if (day != EV[i].day) continue;
        say("%s", EV[i].text);
        for (int c = 0; c < NCOUNTRY; c++)
            if (EV[i].c < 0 || EV[i].c == c) { countries[c].morale += EV[i].morale; countries[c].supply += EV[i].supply; if (countries[c].supply < 0) countries[c].supply = 0; }
    }
}

/* выдохшаяся страна (не лидер блока) может выйти из войны отдельным миром */
static void separate_peace(void) {
    for (int c = 0; c < NCOUNTRY; c++) {
        Country *k = &countries[c];
        if (!k->alive || k->side == PEACE || k->morale > 14 || c == GER || c == FRA || c == ENG || c == RUS) continue;
        if (!k->lost_prov || rnd(60)) continue;
        say("%s подписывает сепаратный мир.", k->name);
        k->side = PEACE; remove_country_divs(c);
        for (int p = 0; p < NPROV; p++)
            if (prov[p].core == c && prov[p].owner != c) prov[p].owner = c;
            else if (prov[p].owner == c && prov[p].core != c) prov[p].owner = prov[p].core;
        for (int i = 0; i < MAXDIV; i++)     /* чужие войска уходят домой */
            if (divs[i].used && prov[divs[i].prov].owner == c) divs[i].prov = countries[divs[i].country].capital;
        map_version++;
    }
}

const char *alliance_name(int c) {
    if (phase == 3) return bloc[c] == ENTENTE ? "Лига Запада" : bloc[c] == CENTRAL ? "Континентальный пакт" : "-";
    int s = countries[c].side;
    if (s < 0) return "-";
    if (phase == 1) return s == ENTENTE ? "белые" : "красные";
    return war_no == 1 ? (s == ENTENTE ? "Антанта" : "Центр. державы") : (s == ENTENTE ? "Лига Запада" : "Конт. пакт");
}

/* в мирные годы страны по одной вступают в альянсы */
static void diplomacy(void) {
    if (day % 40) return;
    int c = rnd(NCOUNTRY);
    for (int tries = 0; tries < NCOUNTRY; tries++, c = (c + 1) % NCOUNTRY) {
        int p = 0; while (p < NPROV && prov[p].owner != c) p++;
        if (p == NPROV || bloc[c] >= 0 || plan[c] < 0) continue;
        bloc[c] = plan[c];
        say("%s вступает в альянс «%s».", countries[c].name, bloc[c] == ENTENTE ? "Лига Запада" : "Континентальный пакт");
        return;
    }
}

static void politics(void) {
    events();
    static const struct { int day, c, side; } J[] = {
        {95, TUR, CENTRAL}, {297, ITA, ENTENTE}, {440, BUL, CENTRAL}, {590, POR, ENTENTE}, {757, ROM, ENTENTE}, {1064, GRE, ENTENTE}};
    for (unsigned i = 0; i < sizeof J / sizeof J[0]; i++) if (day == J[i].day) join(J[i].c, J[i].side);
    if (day == 980) say("США объявляют войну Германии: пошли поставки и добровольцы.");
    if (day > 980 && day % 30 == 0) {
        if (countries[FRA].alive) { countries[FRA].supply += 90; countries[FRA].men += 25; }
        if (countries[ENG].alive) { countries[ENG].supply += 90; countries[ENG].men += 25; }
    }
    if (day > 900 && countries[RUS].alive && countries[RUS].side == ENTENTE && countries[RUS].morale < 40) revolution();
}

/* ---------- мирная конференция ---------- */
static int find(const char *name) {
    for (int p = 0; p < NPROV; p++) if (!strcmp(prov[p].name, name)) return p;
    return -1;
}
static void give(int c, const char *list) {     /* "Имя,Имя,..." */
    char buf[400];
    snprintf(buf, sizeof buf, "%s", list);
    for (char *t = strtok(buf, ","); t; t = strtok(NULL, ",")) {
        int p = find(t);
        if (p >= 0) prov[p].owner = prov[p].core = c;
    }
}
static void note(const char *s) { if (ntreaty < NTREATY) treaty[ntreaty++] = s; say("%s", s); }

static void civil_war(void) {
    phase = 1;
    for (int c = 0; c < NCOUNTRY; c++) countries[c].side = PEACE;
    give(RED, "Петербург,Москва,Тверь,Новгород,Псков,Смоленск,Ярославль,Вологда,Нижний Новгород,Пенза,Орёл,Воронеж,Могилёв,Минск,Витебск,Гомель,Тула,Рязань,Тамбов,Курск,Саратов,Казань,Петрозаводск");
    static const int who[2] = {RUS, RED};
    for (int i = 0; i < 2; i++) {
        Country *k = &countries[who[i]];
        k->alive = true; k->side = i; k->morale = 100; k->men = 500; k->supply = 600;
        k->atk = rnd(21); k->def = rnd(11); k->focus = -1; k->focus_done = 0;
        k->capital = find(i ? "Москва" : "Кубань");
    }
    countries[RUS].name = "Белые";
    for (int i = 0; i < 2; i++) {
        int c = who[i], own[NPROV], no = 0, border[NPROV], nb = 0;
        for (int p = 0; p < NPROV; p++) {
            if (prov[p].owner != c) continue;
            own[no++] = p;
            for (int k = 0; k < nadj[p]; k++) if (prov[adj[p][k]].owner == who[!i]) { border[nb++] = p; break; }
        }
        for (int n = 0; n < 24 && no; n++) spawn(c, nb && n % 4 != 3 ? border[n % nb] : own[rnd(no)], n % 6 == 5 ? 2 : 0);
    }
    say("В России началась гражданская война.");
}

/* затяжная война: кто занял заметно больше, тот диктует мир.
   Без Бельгии и куска Франции Центр победить не может. */
static int judge(void) {
    int gain[2] = {0, 0}, bel = 0, fra = 0;
    for (int p = 0; p < NPROV; p++) {
        int core = prov[p].core, o = prov[p].owner;
        if (core == o || core >= NMAIN || countries[o].side == countries[core].side) continue;
        if (countries[o].side < 0) continue;
        gain[countries[o].side] += prov[p].industry + 1;
        if (countries[o].side == CENTRAL) { bel += core == BEL; fra += core == FRA; }
    }
    if (gain[CENTRAL] >= gain[ENTENTE] + 20 && bel >= 2 && fra >= 1) return CENTRAL;
    if (gain[ENTENTE] >= gain[CENTRAL] + 45) return ENTENTE;
    return -1;
}

/* result: ENTENTE, CENTRAL или -1 (никто) */
static void conference(int result) {
    winner = result; treaty_day = day; ntreaty = 0; hist_n = 0;
    bool red_russia = russia_fell || !countries[RUS].alive;
    memset(divs, 0, sizeof divs);
    for (int p = 0; p < NPROV; p++) prov[p].owner = prov[p].core = PROVDEF[p].owner;   /* от границ 1914 года */
    for (int c = 0; c < NCOUNTRY; c++) countries[c].alive = true;
    if (result == ENTENTE) {
        outcome = "Версальский мир";
        countries[AUH].name = "Австрия"; countries[SER].name = "Югославия";
        give(CZE, "Богемия,Моравия,Словакия,Кошице");  give(HUN, "Будапешт,Сегед");
        give(SER, "Хорватия,Далмация,Босния,Черногория,Сараево");  give(ROM, "Трансильвания,Банат,Бессарабия,Сибиу");
        give(ITA, "Триест,Тироль,Трентино");  give(FRA, "Эльзас,Адана");
        give(POL, "Краков,Галиция,Варшава,Лодзь,Люблин,Позен,Померания,Брест,Пшемысль,Станислав,Торунь,Гродно");
        give(DAN, "Данциг");
        note("Австро-Венгрия распалась.");
        note("Созданы Чехословакия, Венгрия и Югославия.");
        note("Польша восстановлена и получает выход к морю.");
        note("Германия теряет Данциг: теперь это вольный город.");
        note("Эльзас возвращён Франции.");
        note("Италия получает Триест и Тироль.");
        note("Румыния получает Трансильванию и Бессарабию.");
    } else if (result == CENTRAL) {
        outcome = "Берлинский мир";
        give(GER, "Лотарингия,Арденны");
        give(POL, "Варшава,Лодзь,Люблин");  give(LIT, "Литва,Вильно,Ковно,Гродно");  give(LAT, "Рига,Двинск");  give(EST, "Эстония");
        give(UKR, "Киев,Харьков,Екатеринослав,Одесса,Чернигов,Подолье,Ровно,Полесье,Крым,Житомир,Винница,Херсон,Полтава");
        give(AUH, "Белград,Черногория,Албания");  give(BUL, "Ниш,Македония,Добруджа");  give(TUR, "Тифлис");
        countries[SER].alive = false; countries[MNE].alive = false;
        note("Германия присоединяет Лотарингию и Арденны.");
        note("На востоке созданы зависимые Польша и Литва.");
        note("Латвия, Эстония и Украина под опекой Берлина.");
        note("Сербия поделена между Веной и Софией.");
        note("Турция получает Тифлис.");
        note("Франция платит контрибуцию, флот Антанты сокращён.");
    } else {
        outcome = "Мир без победителей";
        note("Силы иссякли: подписано перемирие.");
        note("Границы 1914 года восстановлены.");
        note("Никто не платит контрибуций.");
    }
    if (red_russia) {
        give(FIN, "Финляндия");
        if (result != CENTRAL) { give(EST, "Эстония"); give(LAT, "Рига"); give(LIT, "Литва,Ковно"); }
        note("Финляндия объявляет независимость.");
        note("Россия расколота: красные против белых.");
        civil_war();
    } else {
        note("Российская империя сохраняется.");
        phase = 2;
    }
    map_version++;
}

/* ---------- экономика, исследования, программы ---------- */
static void economy(void) {
    for (int c = 0; c < NCOUNTRY; c++) {
        Country *k = &countries[c];
        if (!k->alive) continue;
        k->income = country_industry(c) * (100 + k->factories_bonus + k->tech[2] * 12) / 100 * 3;
        if (c == ENG) k->income += 30;
        if ((phase == 0 || phase == 4) && k->side == CENTRAL) k->income = k->income * (100 - (sea_control(ENTENTE) - 40) / 2) / 100;   /* блокада */
        if (!phase && (c == ENG || c == FRA)) k->income = k->income * (100 - sub_pressure()) / 100;
        k->supply += k->income; if (k->supply > 4000) k->supply = 4000;
        k->men += 3 + k->men_bonus;
    }
}

static void research(int c) {
    Country *k = &countries[c];
    for (int s = 0; s < NSLOT; s++) {
        int t = k->res_tech[s];
        if (t >= 0) {
            if (--k->res_left[s] > 0) continue;
            k->tech[t]++; k->res_tech[s] = -1;
            if (t == 4 && k->tech[t] == 1) { say("%s: первые танки!", k->name); k->tpl[1].bat[5] = 2; }
            continue;
        }
        int best = -1, bs = 1000;
        for (int i = 0; i < NTECH; i++) {
            if (k->tech[i] >= TECH_MAX[i] || year() < TECH_YEAR[i] + k->tech[i] / 2) continue;
            if (k->res_tech[0] == i || k->res_tech[1] == i) continue;
            int score = k->tech[i] * 10 + rnd(15);
            if (score < bs) { bs = score; best = i; }
        }
        if (best < 0) continue;
        k->res_tech[s] = best;
        k->res_left[s] = (120 + k->tech[best] * 60) * 100 / (100 + k->speed_res + (c == GER ? 15 : c == RUS ? -15 : 0));
    }
}

static void focuses(int c) {
    Country *k = &countries[c];
    if (k->focus >= 0) {
        if (--k->focus_left > 0) return;
        const Focus *f = focus_get(c, k->focus);
        switch (f->kind) {
        case F_IND: k->factories_bonus += f->val; break;
        case F_MEN: k->men += f->val; break;
        case F_SUP: k->supply += f->val; break;
        case F_ATK: k->atk += f->val; break;
        case F_DEF: k->def += f->val; break;
        case F_MORALE: k->morale += f->val; break;
        case F_RES: k->speed_res += f->val; break;
        }
        if (c < 6) say("%s: программа «%s».", k->name, f->name);
        k->focus_done |= 1u << k->focus; k->focus = -1;
        return;
    }
    for (int tries = 0; tries < 20; tries++) {
        int f = rnd(NFOCUS);
        if (!(k->focus_done >> f & 1)) { k->focus = f; k->focus_left = 90; return; }
    }
}

/* ---------- снабжение ---------- */
static void supply_lines(void) {
    static unsigned char ok[2][NPROV];
    memset(ok, 0, sizeof ok);
    for (int side = 0; side < 2; side++) {
        int q[NPROV], h = 0, t = 0;
        for (int c = 0; c < NCOUNTRY; c++) {
            int p = countries[c].capital;
            if (countries[c].alive && countries[c].side == side && allied(c, prov[p].owner)) { ok[side][p] = 1; q[t++] = p; }
        }
        while (h < t) {
            int a = q[h++];
            for (int k = 0; k < nadj[a]; k++) {
                int b = adj[a][k];
                if (ok[side][b] || countries[prov[b].owner].side != side || (adj_sea[a][k] && side != ENTENTE)) continue;
                ok[side][b] = 1; q[t++] = b;
            }
        }
    }
    for (int i = 0; i < MAXDIV; i++)
        if (divs[i].used && countries[divs[i].country].side != PEACE)
            divs[i].supplied = ok[countries[divs[i].country].side][divs[i].prov];
}

/* ---------- бои ---------- */
static bool hostile_in(int p, int c) {
    for (int i = 0; i < MAXDIV; i++)
        if (divs[i].used && divs[i].prov == p && enemies(c, divs[i].country)) return true;
    return false;
}

static void lose_men(Division *d, int dmg) {
    Country *k = &countries[d->country];
    int men = tpl_stats(d->country, d->tpl).men;
    int before = d->str;
    d->str -= dmg; if (d->str < 0) d->str = 0;
    k->losses += (before - d->str) * men * 12;       /* человек */
    if ((before - d->str) && rnd(1000) < (before - d->str) * men) k->morale--;
}

static void destroy(Division *d, int by) {
    d->used = false;
    countries[d->country].destroyed++;
    if (by >= 0) countries[by].taken++;
}

static void retreat(Division *d, int by) {
    int p = d->prov;
    for (int k = 0; k < nadj[p]; k++) {
        int q = adj[p][k];
        if (!adj_sea[p][k] && allied(d->country, prov[q].owner) && !hostile_in(q, d->country)) { d->prov = q; d->target = -1; d->dug = 0; return; }
    }
    lose_men(d, 100);
    say("%s: дивизия окружена и уничтожена (%s).", countries[d->country].name, prov[p].name);
    destroy(d, by);
}

static void battles(void) {
    static short att[NPROV][40], def[NPROV][40];
    static unsigned char na[NPROV], nd[NPROV];
    memset(na, 0, sizeof na); memset(nd, 0, sizeof nd);
    for (int i = 0; i < MAXDIV; i++) {
        Division *d = &divs[i];
        if (!d->used) continue;
        if (d->target >= 0 && na[d->target] < 40 && enemies(d->country, prov[d->target].owner)) att[d->target][na[d->target]++] = i;
    }
    for (int i = 0; i < MAXDIV; i++) {
        Division *d = &divs[i];
        if (d->used && na[d->prov] && nd[d->prov] < 40 && enemies(d->country, divs[att[d->prov][0]].country)) def[d->prov][nd[d->prov]++] = i;
    }
    for (int p = 0; p < NPROV; p++) {
        if (!na[p] || !nd[p]) continue;
        int atk = 0, dfn = 0, width = 0, used_a = 0;
        for (int i = 0; i < na[p] && width < 80; i++, used_a++) {
            Division *d = &divs[att[p][i]];
            Stats s = tpl_stats(d->country, d->tpl);
            width += s.width;
            atk += s.attack * d->str / 100 * (d->supplied ? 100 : 50) / 100;
        }
        width = 0;
        for (int i = 0; i < nd[p] && width < 80; i++) {
            Division *d = &divs[def[p][i]];
            Stats s = tpl_stats(d->country, d->tpl);
            width += s.width;
            dfn += s.defense * d->str / 100 * (130 + d->dug * 3) / 100 * (d->supplied ? 100 : 60) / 100;
        }
        static const int TER[4] = {100, 60, 75, 65};
        atk = atk * TER[prov[p].terrain] / 100;
        atk = atk * 100 / (100 + fort_level(p) * 25);
        atk = atk * (75 + air_control(countries[divs[att[p][0]].country].side) / 2) / 100;   /* господство в воздухе */
        if (winter()) atk = atk * 75 / 100;
        /* первый удар по плану Шлиффена */
        if (!phase && day < 120 && divs[att[p][0]].country == GER && (prov[p].core == BEL || prov[p].core == FRA)) atk = atk * 2;
        /* урон по организации и по людям; в защите выгоднее */
        int to_def = atk / 14 + 1 + rnd(2), to_att = dfn / 14 + 1 + rnd(3);
        for (int k = 0; k < to_def; k++) {
            Division *d = &divs[def[p][rnd(nd[p])]];
            d->org -= 4; if (rnd(2)) lose_men(d, 2);
        }
        for (int k = 0; k < to_att; k++) {
            Division *d = &divs[att[p][rnd(used_a)]];
            d->org -= 4; if (rnd(2)) lose_men(d, 2);
        }
        for (int i = 0; i < na[p]; i++) {
            Division *d = &divs[att[p][i]];
            if (d->str <= 10) destroy(d, prov[p].owner);
            else if (d->org < 20) { d->target = -1; d->org = d->org < 0 ? 0 : d->org; }
        }
        for (int i = 0; i < nd[p]; i++) {
            Division *d = &divs[def[p][i]];
            int by = divs[att[p][0]].country;
            if (d->str <= 10) destroy(d, by);
            else if (d->org < 15) { d->org = 10; retreat(d, by); }
        }
    }
}

static void capture(int p, int c) {
    int old = prov[p].owner;
    if (!enemies(c, old)) return;
    /* освобождённая земля возвращается хозяину */
    int core = prov[p].core, to = countries[core].alive && allied(c, core) ? core : c;
    prov[p].owner = to;
    map_version++;
    countries[old].lost_prov++;
    countries[old].morale -= prov[p].industry / 2 + (p == countries[old].capital ? 20 : 0);
    if (prov[p].industry >= 3) say("%s берёт %s.", countries[c].name, p[prov].name);
}

static void check_fallen(void) {
    for (int c = 0; c < NCOUNTRY; c++) {
        Country *k = &countries[c];
        if (!k->alive || k->side == PEACE) continue;
        int all = 0, held = 0;
        for (int p = 0; p < NPROV; p++)
            if (prov[p].core == c) { all += prov[p].industry + 1; if (prov[p].owner == c) held += prov[p].industry + 1; }
        bool overrun = prov[k->capital].owner != c && held * 100 < all * (c == FRA ? 90 : 55);
        /* дух на нуле без потери земель не означает поражения */
        if (overrun || held * 100 < all * 30 || (k->morale <= 0 && held * 100 < all * 80)) capitulate(c);
        else if (k->morale < 0) k->morale = 0;
    }
}

static void movement(void) {
    for (int i = 0; i < MAXDIV; i++) {
        Division *d = &divs[i];
        if (!d->used || d->target < 0) continue;
        int t = d->target;
        if (!can_enter(d->country, t)) { d->target = -1; continue; }
        if (d->days > 0) d->days--;
        if (d->days || hostile_in(t, d->country)) continue;
        d->prov = t; d->target = -1; d->dug = 0;
        capture(t, d->country);
    }
}

/* ---------- искусственный интеллект ---------- */
static void order(Division *d, int q) {
    Stats s = tpl_stats(d->country, d->tpl);
    d->target = q; d->days = s.move_days * (prov[q].terrain ? 3 : 2) / 2 * (enemies(d->country, prov[q].owner) ? 2 : 1) * 3 / 4;
    d->total = d->days; d->dug = 0;
}

static void ai(int side) {
    static short mine[NPROV], foe[NPROV], dist[NPROV];
    memset(mine, 0, sizeof mine); memset(foe, 0, sizeof foe);
    for (int i = 0; i < MAXDIV; i++) {
        Division *d = &divs[i];
        if (!d->used) continue;
        int s = countries[d->country].side;
        if (s == side) mine[d->target >= 0 ? d->target : d->prov]++;
        else if (s == !side) foe[d->prov]++;
    }
    /* расстояние до фронта */
    int q[NPROV], h = 0, t = 0;
    for (int p = 0; p < NPROV; p++) {
        dist[p] = -1;
        if (countries[prov[p].owner].side != side) continue;
        for (int k = 0; k < nadj[p]; k++)
            if (!adj_sea[p][k] && countries[prov[adj[p][k]].owner].side == !side) { dist[p] = 0; q[t++] = p; break; }
    }
    while (h < t) {
        int a = q[h++];
        for (int k = 0; k < nadj[a]; k++) {
            int b = adj[a][k];
            if (dist[b] < 0 && countries[prov[b].owner].side == side) { dist[b] = dist[a] + 1; q[t++] = b; }
        }
    }
    /* общие наступления: все свободные дивизии вокруг цели бьют разом */
    for (int g = 0; g < NPROV; g++) {
        if (countries[prov[g].owner].side != !side || rnd((winter() ? 70 : 28) * (side == lucky ? 1 : 8))) continue;
        static short ready[64];
        int n = 0;
        for (int i = 0; i < MAXDIV && n < 64; i++) {
            Division *d = &divs[i];
            if (!d->used || countries[d->country].side != side || d->target >= 0 || d->org < 40) continue;
            for (int k = 0; k < nadj[d->prov]; k++)
                if (adj[d->prov][k] == g && !adj_sea[d->prov][k]) { ready[n++] = i; break; }
        }
        if (n < 3 || n * 4 < foe[g] * (side == lucky ? 3 : 7)) continue;
        for (int i = 0; i < n; i++) {
            Division *d = &divs[ready[i]];
            if (mine[d->prov] > 1) { mine[d->prov]--; mine[g]++; order(d, g); }
        }
    }
    for (int i = 0; i < MAXDIV; i++) {
        Division *d = &divs[i];
        if (!d->used || countries[d->country].side != side || d->target >= 0) continue;
        Stats s = tpl_stats(d->country, d->tpl);
        if (d->org < s.org * 7 / 10) continue;
        int p = d->prov;
        if (dist[p] == 0) {                       /* на фронте: атаковать слабое место */
            int goal = -1, weakest = 999;
            for (int k = 0; k < nadj[p]; k++) {
                int n = adj[p][k];
                if (adj_sea[p][k] || countries[prov[n].owner].side != !side) continue;
                if (foe[n] * 3 - mine[n] < weakest) { weakest = foe[n] * 3 - mine[n]; goal = n; }
            }
            /* сначала закрыть дыры в обороне */
            int gap = -1;
            for (int k = 0; k < nadj[p]; k++) {
                int n = adj[p][k];
                if (!adj_sea[p][k] && countries[prov[n].owner].side == side && dist[n] == 0 && !mine[n]) gap = n;
            }
            /* в первые месяцы Германия идёт во Францию через Бельгию */
            if (!phase && day < 100 && d->country == GER)
                for (int k = 0; k < nadj[p]; k++) {
                    int n = adj[p][k];
                    if (prov[n].core == BEL && prov[n].owner == BEL && mine[p] > 1 && rnd(4) == 0) { gap = n; break; }
                }
            if (gap >= 0 && mine[p] > 1) { order(d, gap); mine[gap]++; mine[p]--; continue; }
            if (goal >= 0 && mine[p] > 1 && mine[p] + mine[goal] > foe[goal] * 2 + 1 && rnd(foe[goal] ? (winter() ? 90 : 35) : 8) == 0) {
                order(d, goal); mine[goal]++; mine[p]--;
                continue;
            }
        }
        /* перейти туда, где войск не хватает */
        int best = -1, bs = dist[p] == 0 ? mine[p] - foe[p] : 999;
        for (int k = 0; k < nadj[p]; k++) {
            int n = adj[p][k];
            if (countries[prov[n].owner].side != side || dist[n] < 0 || !passable(p, k, d->country)) continue;
            int threat = 0;
            for (int j = 0; j < nadj[n]; j++) threat += foe[adj[n][j]];
            if (dist[p] == 0) {
                int need = mine[n] - threat / 2;
                if (dist[n] == 0 && mine[p] > 2 && need < bs - 2) { bs = need; best = n; }
            } else if (dist[p] > 0 && dist[n] < dist[p] && mine[n] - threat / 2 < bs) { bs = mine[n] - threat / 2; best = n; }
        }
        if (best >= 0 && rnd(3) == 0) { order(d, best); mine[best]++; mine[p]--; }
        else if (dist[p] < 0 && countries[d->country].side == ENTENTE && d->country == ENG && rnd(20) == 0)
            for (int k = 0; k < nadj[p]; k++) if (adj_sea[p][k] && allied(ENG, prov[adj[p][k]].owner)) { order(d, adj[p][k]); break; }
    }
}

static void recruit_all(void) {
    for (int c = 0; c < NCOUNTRY; c++) {
        Country *k = &countries[c];
        if (!k->alive || k->side == PEACE) continue;
        for (int n = 0; n < 2; n++) {
            int r = rnd(10), tp = r < 6 ? 0 : r < 9 ? 1 : 2;
            Stats s = tpl_stats(c, tp);
            if (k->men < s.men * 3 || k->supply < s.cost * 2 || country_divs(c) >= 16 + country_industry(c)) break;
            int best = -1, bs = -100000;
            for (int p = 0; p < NPROV; p++) {
                if (prov[p].owner != c || !prov[p].industry || hostile_in(p, c)) continue;
                int near = 0;
                for (int j = 0; j < nadj[p]; j++) near += countries[prov[adj[p][j]].owner].side == !k->side;
                int score = near * 20 + prov[p].industry + rnd(10);
                if (score > bs) { bs = score; best = p; }
            }
            if (best >= 0 && spawn(c, best, tp)) { k->men -= s.men; k->supply -= s.cost; }
        }
    }
}

/* ---------- после войны ---------- */
static int judge_new(void) {
    int gain[2] = {0, 0};
    for (int p = 0; p < NPROV; p++) {
        int core = prov[p].core, o = prov[p].owner;
        if (core != o && countries[o].side >= 0 && countries[core].side >= 0 && countries[o].side != countries[core].side)
            gain[countries[o].side] += prov[p].industry + 1;
    }
    return gain[0] > gain[1] + 10 ? ENTENTE : gain[1] > gain[0] + 10 ? CENTRAL : -1;
}

static void second_peace(int w) {
    static char line[3][96];
    int taken = 0;
    winner = w; ntreaty = 0; treaty_day = day;
    outcome = w == ENTENTE ? "Мир: победа западного блока" : w == CENTRAL ? "Мир: победа блока реванша" : "Ничья: перемирие";
    /* оккупация кончается: все возвращаются к довоенным границам */
    for (int p = 0; p < NPROV; p++) prov[p].owner = prov[p].core;
    static int before[NPROV];
    for (int p = 0; p < NPROV; p++) before[p] = prov[p].owner;
    if (w == ENTENTE) {                 /* по образцу 1945 года */
        give(POL, "Силезия,Бреслау,Померания,Данциг,Алленштейн,Позен,Торунь");
        give(countries[RED].alive ? RED : RUS, "Кёнигсберг,Станислав,Бессарабия");
        give(FRA, "Эльзас,Лотарингия");
        give(CZE, "Богемия,Моравия,Словакия");  give(AUH, "Вена,Линц,Зальцбург");
        give(SER, "Триест,Далмация");
        note("Германия отходит за Одер: Силезия и Померания у Польши.");
        note("Восточная Пруссия отходит России.");
        note("Австрия и Чехословакия восстановлены.");
    } else if (w == CENTRAL) {          /* своя альтернативная история */
        give(GER, "Эльзас,Лотарингия,Позен,Данциг,Торунь,Силезия,Бреслау,Вена,Линц,Зальцбург,Богемия");
        give(HUN, "Кошице,Сибиу,Сегед,Банат");
        give(BUL, "Македония,Добруджа");
        give(ITA, "Корсика");
        note("Германия объединяется с Австрией.");
        note("Венгрия и Болгария возвращают утраченные земли.");
        note("Франция теряет Эльзас и Лотарингию.");
    } else note("Границы остаются довоенными.");
    for (int p = 0; p < NPROV; p++) taken += before[p] != prov[p].owner;
    snprintf(line[0], sizeof line[0], "Война №%d окончена.", war_no);
    snprintf(line[1], sizeof line[1], "Провинций сменило хозяина: %d.", taken);
    note(line[0]); note(line[1]);
    memset(divs, 0, sizeof divs);
    for (int c = 0; c < NCOUNTRY; c++) countries[c].side = PEACE;
    phase = 2; map_version++;
}

/* кнопка «Продолжить»: мирные годы, затем новая война */
void game_continue(void) {
    if (phase != 2) return;
    phase = 3; ntreaty = 0; outcome = "";
    /* кто куда тяготеет; нейтралы остаются в стороне */
    int old = winner == CENTRAL ? CENTRAL : ENTENTE;
    memset(bloc, -1, sizeof bloc); memset(plan, -1, sizeof plan);
    plan[FRA] = plan[ENG] = plan[SER] = plan[BEL] = plan[CZE] = plan[GRE] = plan[POR] = ENTENTE;
    plan[GER] = plan[AUH] = plan[HUN] = plan[BUL] = CENTRAL;
    plan[TUR] = plan[ROM] = plan[ITA] = rnd(2);
    plan[RUS] = plan[RED] = rnd(2);
    plan[POL] = plan[FIN] = plan[EST] = plan[LAT] = plan[LIT] = plan[UKR] = old;
    peace_until = day + 365 + rnd(1100);
    say("Наступил мир. Надолго ли?");
}

static void new_war(void) {
    phase = 4; war_no++; winner = -1; war_start = day; treaty_day = day; hist_n = 0;
    memset(divs, 0, sizeof divs);
    /* воюют альянсы, сложившиеся в мирные годы; главные участники вступают в любом случае */
    for (int c = 0; c < NCOUNTRY; c++) countries[c].side = bloc[c];
    countries[FRA].side = countries[ENG].side = ENTENTE;
    countries[GER].side = CENTRAL;
    leader[ENTENTE] = FRA; leader[CENTRAL] = GER;
    lucky = rnd(2);
    int ind[2] = {0, 0};
    for (int c = 0; c < NCOUNTRY; c++) {
        Country *k = &countries[c];
        int own[NPROV], n = 0;
        for (int p = 0; p < NPROV; p++) if (prov[p].owner == c) own[n++] = p;
        k->alive = n > 0;
        if (!n) continue;
        if (prov[k->capital].owner != c) k->capital = own[0];
        if (k->side < 0) continue;
        int id = country_industry(c);
        ind[k->side] += id;
        k->morale = 100; k->men = 100 + id * 14; k->supply = 300 + id * 12;
        k->atk = rnd(15) + (k->side == lucky ? 25 : 0); k->def = rnd(10) + (k->side == lucky ? 20 : 0);
        k->focus = -1; k->focus_done = 0; k->lost_prov = 0;
        for (int i = 0; i < 2 + id / 3 && i < 45; i++) spawn(c, own[rnd(n)], i % 7 == 6 ? 2 : i % 4 == 3);
        k->planes[0] = id * 2; k->planes[1] = id / 2;
    }
    for (int s = 0; s < 2; s++) if (!countries[leader[s]].alive)
        for (int c = 0; c < NCOUNTRY; c++) if (countries[c].alive && countries[c].side == s) { leader[s] = c; break; }
    ntreaty = 0; map_version++;
    say("Начинается новая война №%d!", war_no);
}

/* ---------- ход дня ---------- */
void game_tick(void) {
    if (phase == 2) return;          /* ждём выбора игрока */
    day++;
    if (!phase) politics();
    for (int c = 0; c < NCOUNTRY; c++) if (countries[c].alive) { research(c); focuses(c); if (countries[c].morale > 100) countries[c].morale = 100; }
    if (day % 3 == 0) supply_lines();
    ai(day & 1);
    battles();
    movement();
    for (int i = 0; i < MAXDIV; i++) {
        Division *d = &divs[i];
        if (!d->used || d->target >= 0) continue;
        Country *k = &countries[d->country];
        Stats s = tpl_stats(d->country, d->tpl);
        if (d->dug < 25) d->dug++;
        if (!d->supplied) { d->org -= 3; if (d->org <= 0) { d->org = 0; lose_men(d, 4); if (d->str <= 10) destroy(d, -1); } continue; }
        if (d->org < s.org) { d->org += 4; if (d->org > s.org) d->org = s.org; }
        if (d->str < 100 && day % 7 == 0 && k->men > 2 && k->supply >= 5) { d->str += 6; if (d->str > 100) d->str = 100; k->men--; k->supply -= 3; }
    }
    if (day % 7 == 0) {
        economy();
        naval();
        air_war();
        recruit_all();
        if (hist_n == HIST) { memmove(history[0], history[0] + 1, (HIST - 1) * sizeof(int)); memmove(history[1], history[1] + 1, (HIST - 1) * sizeof(int)); hist_n--; }
        history[0][hist_n] = history[1][hist_n] = 0;
        for (int i = 0; i < MAXDIV; i++)
            if (divs[i].used && countries[divs[i].country].side >= 0) history[countries[divs[i].country].side][hist_n] += divs[i].str / 10;
        hist_n++;
    }
    /* усталость от долгой войны */
    if ((phase == 0 && day > 720 && day % 25 == 0) || (phase == 4 && day - treaty_day > 600 && day % 25 == 0))
        for (int c = 0; c < NCOUNTRY; c++) if (countries[c].side >= 0) countries[c].morale -= countries[c].side == lucky ? rnd(2) : 2 + (countries[c].supply < 100) + (countries[c].men < 20);
    check_fallen();
    if (phase == 0 || phase == 4) separate_peace();
    if (phase == 3) {
        diplomacy();
        if (day >= peace_until) new_war();
        else if (day % 180 == 0) say("Напряжение растёт: проигравшие готовят реванш.");
    } else if (phase == 4) {
        int w = -2;
        if (!countries[leader[CENTRAL]].alive) w = ENTENTE;
        else if (!countries[leader[ENTENTE]].alive) w = CENTRAL;
        else if (day - war_start > 1500) w = judge_new();
        if (w != -2) second_peace(w);
    } else if (!phase) {
        if (!countries[GER].alive) conference(ENTENTE);
        else if (!countries[FRA].alive) conference(CENTRAL);
        else if (countries[GER].morale <= 0 && countries[FRA].morale <= 0) conference(judge());
        /* затяжная война без решающего успеха */
        else if (day >= 1550 || (day > 900 && countries[GER].morale < 25 && countries[FRA].morale < 25)) conference(judge());
    } else if (phase == 1 && (!countries[RED].alive || !countries[RUS].alive || day - treaty_day > 1500)) {
        int red = 0;
        for (int p = 0; p < NPROV; p++) red += prov[p].owner == RED ? 1 : prov[p].owner == RUS ? -1 : 0;
        bool reds = !countries[RUS].alive || (countries[RED].alive && red > 0);
        say("Перемирия не будет: одна из сторон разгромлена.");
        for (int p = 0; p < NPROV; p++)
            if (prov[p].owner == (reds ? RUS : RED)) { prov[p].owner = prov[p].core = reds ? RED : RUS; }
        countries[RED].name = "Советская Россия"; countries[RUS].name = "Россия";
        memset(divs, 0, sizeof divs);
        note(reds ? "Гражданская война окончена: победили красные." : "Гражданская война окончена: победили белые.");
        phase = 2; map_version++;
    }
}
