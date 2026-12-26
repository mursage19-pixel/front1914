#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "game.h"

#define RGB(r,g,b) ((u32)((r) | ((g) << 8) | ((b) << 16) | 0xFF000000u))
#define WHITE RGB(255,255,255)
#define GREYT RGB(170,175,185)
#define GOLD  RGB(245,210,110)

static const u8 PAL[NCOUNTRY][3] = {
    {105,105,110},{214,178,90},{64,105,200},{190,60,70},{75,145,85},{120,190,110},{150,90,170},{230,140,60},{60,160,160},
    {160,120,80},{225,215,80},{110,185,230},{200,200,140},{200,30,30},{140,70,60},{170,120,140},{230,120,40},{220,160,160},
    {110,130,170},{130,160,210},{200,170,60},{210,210,210},{235,130,160},{90,190,200},{170,200,90},{225,235,245},
    {80,110,140},{150,60,90},{190,170,60},{240,200,40},{150,150,190}};
static u32 ccol(int c) { return RGB(PAL[c][0], PAL[c][1], PAL[c][2]); }

static C2D_TextBuf tbuf;
static void text(float x, float y, float s, u32 col, const char *fmt, ...) {
    char str[200];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(str, sizeof str, fmt, ap);
    va_end(ap);
    C2D_Text t;
    C2D_TextParse(&t, tbuf, str);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor, x, y, 0.5f, s, s, col);
}
static void box(float x, float y, float w, float h, u32 c) { C2D_DrawRectSolid(x, y, 0.4f, w, h, c); }

/* ---------- карта в текстуре ---------- */
static C3D_Tex tex;
static const Tex3DS_SubTexture SUB = {MAP_W, MAP_H, 0.0f, 1.0f, 1.0f, 0.25f};
static u8 grid[MAP_W * MAP_H];
static int sel = 7, who = GER, mode = 0;

static void load_grid(void) {
    const unsigned short (*r)[2] = map_rle();
    int k = 0;
    for (int i = 0; k < MAP_W * MAP_H; i++)
        for (int n = 0; n < r[i][0] && k < MAP_W * MAP_H; n++) grid[k++] = r[i][1];
}

static void paint_map(void) {
    static const u8 TER[4][3] = {{150,180,100},{150,125,100},{70,120,75},{100,140,140}};
    static const u8 SIDE[3][3] = {{160,160,150},{80,130,210},{205,90,70}};
    u16 *out = tex.data;
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++) {
            int v = grid[y * MAP_W + x], r = 35, g = 55, b = 80;
            if (v == 254) { r = g = 140; b = 135; }
            else if (v < NPROV) {
                const u8 *c = mode == 0 ? PAL[prov[v].owner] : mode == 1 ? TER[prov[v].terrain] : SIDE[countries[prov[v].owner].side + 1];
                r = c[0]; g = c[1]; b = c[2];
                int pct = 100;
                for (int k = 0; k < 2; k++) {
                    int nx = x + !k, ny = y + k;
                    if (nx >= MAP_W || ny >= MAP_H) continue;
                    int u = grid[ny * MAP_W + nx];
                    if (u != v && u != 255) {
                        int p = u < NPROV && prov[u].owner == prov[v].owner ? 75 : 30;
                        if (p < pct) pct = p;
                    }
                }
                r = r * pct / 100; g = g * pct / 100; b = b * pct / 100;
                if (v == sel) { r = (r + 255) / 2; g = (g + 255) / 2; b = (b + 200) / 2; }
            }
            int m = 0;
            for (int i = 0; i < 3; i++) m |= ((x >> i & 1) << (2 * i)) | ((y >> i & 1) << (2 * i + 1));
            out[((y >> 3) * 64 + (x >> 3)) * 64 + m] = (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3);
        }
    C3D_TexFlush(&tex);
}

/* ---------- нижний экран ---------- */
static const float ZOOM[3] = {0.625f, 1.25f, 2.0f};
static int zoom = 0;
static float ox, oy;

static void clamp_view(void) {
    float mx = MAP_W - 320 / ZOOM[zoom], my = MAP_H - 240 / ZOOM[zoom];
    if (ox > mx) ox = mx;
    if (oy > my) oy = my;
    if (ox < 0) ox = 0;
    if (oy < 0) oy = 0;
}

static void draw_map(void) {
    float z = ZOOM[zoom];
    C2D_Image img = {&tex, &SUB};
    C2D_DrawImageAt(img, -ox * z, -oy * z, 0.1f, NULL, z, z);
    static short n[NPROV];
    static u8 own[NPROV];
    memset(n, 0, sizeof n);
    for (int i = 0; i < MAXDIV; i++) {
        Division *d = &divs[i];
        if (!d->used) continue;
        if (d->target < 0) { n[d->prov]++; own[d->prov] = d->country; continue; }
        /* дивизия в пути: едет по карте от провинции к провинции */
        float k = d->total ? 1.0f - (float)d->days / d->total : 0;
        float ax = (prov[d->prov].x - ox) * z, ay = (prov[d->prov].y - oy) * z;
        float bx = (prov[d->target].x - ox) * z, by = (prov[d->target].y - oy) * z;
        float x = ax + (bx - ax) * k, y = ay + (by - ay) * k;
        if (x < -8 || y < -8 || x > 328 || y > 248) continue;
        float w = zoom ? 10 : 4, h = zoom ? 7 : 3;
        C2D_DrawLine(x, y, ccol(d->country), bx, by, ccol(d->country), 1, 0.25f);
        box(x - w / 2 - 1, y - h / 2 - 1, w + 2, h + 2, WHITE);
        box(x - w / 2, y - h / 2, w, h, ccol(d->country));
        if (zoom) box(x - w / 2, y + h / 2 - 2, w * d->str / 100, 2, RGB(90,230,90));
    }
    for (int p = 0; p < NPROV; p++) {
        float x = (prov[p].x - ox) * z, y = (prov[p].y - oy) * z;
        if (!n[p] || x < -8 || y < -8 || x > 328 || y > 248) continue;
        if (zoom == 0) { float s = n[p] > 4 ? 5 : 3; box(x - s / 2 - 1, y - s / 2 - 1, s + 2, s + 2, RGB(0,0,0)); box(x - s / 2, y - s / 2, s, s, ccol(own[p])); }
        else {
            box(x - 7, y - 6, 14, 12, RGB(0,0,0));
            box(x - 7, y + 4, 14, 2, ccol(own[p]));
            text(x - (n[p] > 9 ? 6 : 3), y - 7, 0.38f, WHITE, "%d", n[p]);
        }
    }
    /* самолёты: звенья летают от столиц к фронту и обратно */
    static unsigned tick;
    tick++;
    for (int c = 0, shown = 0; c < NCOUNTRY && shown < 24; c++) {
        const Country *k = &countries[c];
        int planes = k->planes[AIR_FIGHTER] + k->planes[AIR_BOMBER];
        if (!k->alive || k->side == PEACE || !planes) continue;
        int wings = 1 + planes / 60;
        for (int i = 0, seen = 0; i < MAXDIV && seen < wings && seen < 4; i += 7) {
            if (!divs[i].used || divs[i].country != c || divs[i].target < 0) continue;
            seen++; shown++;
            float t = ((tick * 2 + i * 13) % 200) / 100.0f;
            if (t > 1) t = 2 - t;
            const Province *a = &prov[k->capital], *b = &prov[divs[i].target];
            float x = (a->x + (b->x - a->x) * t - ox) * z, y = (a->y + (b->y - a->y) * t - oy) * z;
            float s = zoom ? 5 : 3;
            C2D_DrawLine(x - s, y, WHITE, x + s, y, WHITE, 1.5f, 0.45f);
            C2D_DrawLine(x, y - s * 0.7f, ccol(c), x, y + s * 0.7f, ccol(c), 1.5f, 0.45f);
        }
    }
    if (phase == 2) {                         /* кнопки после войны */
        box(20, 196, 136, 34, RGB(120,50,50));  text(56, 204, 0.6f, WHITE, "Заново");
        box(164, 196, 136, 34, RGB(50,110,70)); text(184, 204, 0.6f, WHITE, "Продолжить");
    }
}

/* ---------- верхний экран ---------- */
enum { PG_LOG, PG_COUNTRY, PG_TABLE, PG_PROV, PG_DESIGN, PG_RESEARCH, PG_FLEET, PG_GRAPH, PG_PEACE, NPAGE };
static const char *PAGE[NPAGE] = {"Хроника", "Страна", "Все страны", "Провинция", "Конструктор дивизий", "Наука и фокусы", "Флот и авиация", "Графики", "Конференция"};
static int tpl = 0, bat = 0;

static void pg_log(void) {
    float y = 36;
    for (int i = 0; i < 13; i++) {
        int when; char d[32];
        const char *s = log_line(i, &when);
        if (!s) break;
        date_str(when, d, sizeof d);
        text(6, y, 0.4f, i ? GREYT : WHITE, "%s  %s", d, s);
        y += 14;
    }
}

static void pg_country(void) {
    Country *k = &countries[who];
    int dv = 0, str = 0, cut = 0, attacking = 0, owned = 0;
    for (int i = 0; i < MAXDIV; i++)
        if (divs[i].used && divs[i].country == who) { dv++; str += divs[i].str; cut += !divs[i].supplied; attacking += divs[i].target >= 0; }
    for (int p = 0; p < NPROV; p++) owned += prov[p].owner == who;
    text(8, 36, 0.55f, ccol(who), "%s: %s", k->name, !k->alive ? "капитулировала" : k->side == PEACE ? "в мире" : k->side == ENTENTE ? "Антанта" : "Центральные державы");
    text(8, 58, 0.45f, WHITE, "Боевой дух: %d     провинций: %d", k->morale, owned);
    text(8, 73, 0.45f, WHITE, "Людской резерв: %d     снаряжение: %d", k->men, k->supply);
    text(8, 88, 0.45f, WHITE, "Промышленность: %d     доход в неделю: %d", country_industry(who), k->income);
    text(8, 103, 0.45f, WHITE, "Дивизий: %d     средняя сила: %d%%", dv, dv ? str / dv : 0);
    text(8, 118, 0.45f, WHITE, "Наступают: %d     в окружении: %d", attacking, cut);
    text(8, 133, 0.45f, WHITE, "Сформировано: %d     потеряно дивизий: %d", k->raised, k->destroyed);
    text(8, 148, 0.45f, WHITE, "Уничтожено вражеских: %d", k->taken);
    text(8, 163, 0.45f, WHITE, "Потери людьми: %d тыс.     сдано провинций: %d", k->losses / 1000, k->lost_prov);
    text(8, 184, 0.45f, GOLD, "Столица: %s     командующий: %s", prov[k->capital].name, general_name(who));
}

static void pg_table(void) {
    text(8, 34, 0.4f, GOLD, "Страна");
    static const char *H[5] = {"дивиз.", "дух", "пром.", "самол.", "альянс"};
    for (int i = 0; i < 5; i++) text(150 + i * 50, 34, 0.4f, GOLD, "%s", H[i]);
    int row = 0, first = who > 6 ? who - 6 : 0, seen = 0;
    for (int c = 0; c < NCOUNTRY && row < 13; c++) {
        Country *k = &countries[c];
        if (!country_industry(c) || seen++ < first) continue;
        float y = 48 + row++ * 13;
        int v[4] = {country_divs(c), k->morale, country_industry(c), k->planes[0] + k->planes[1]};
        if (c == who) box(4, y, 392, 13, RGB(60,70,100));
        text(8, y, 0.4f, ccol(c), "%s", k->name);
        for (int i = 0; i < 4; i++) text(150 + i * 44, y, 0.4f, WHITE, "%d", v[i]);
        text(326, y, 0.34f, GOLD, "%s", alliance_name(c));
    }
}

static void pg_prov(void) {
    Province *p = &prov[sel];
    text(8, 36, 0.6f, GOLD, "%s", p->name);
    text(8, 60, 0.45f, ccol(p->owner), "Контроль: %s", countries[p->owner].name);
    if (p->core != p->owner) text(200, 60, 0.45f, ccol(p->core), "по праву: %s", countries[p->core].name);
    text(8, 75, 0.45f, WHITE, "Местность: %s     промышленность: %d", TERRAIN_NAME[p->terrain], p->industry);
    if (fort_level(sel)) text(8, 87, 0.4f, GOLD, "Крепость, уровень %d", fort_level(sel));
    float y = 100;
    int shown = 0, more = 0;
    for (int i = 0; i < MAXDIV; i++) {
        Division *d = &divs[i];
        if (!d->used || d->prov != sel) continue;
        if (shown == 8) { more++; continue; }
        text(8, y, 0.4f, ccol(d->country), "%s %s", countries[d->country].name, TPL_NAME[d->tpl]);
        text(200, y, 0.4f, d->supplied ? WHITE : RGB(255,120,100), "сила %d  орг %d%s", d->str, d->org,
             !d->supplied ? "  без снабж." : d->target >= 0 ? "  идёт" : "");
        y += 13; shown++;
    }
    if (more) text(8, y, 0.4f, GREYT, "и ещё %d", more);
    if (!shown) text(8, y, 0.45f, GREYT, "Войск нет");
}

static void pg_design(void) {
    Country *k = &countries[who];
    Stats s = tpl_stats(who, tpl);
    text(8, 34, 0.5f, ccol(who), "%s: дивизия «%s»", k->name, TPL_NAME[tpl]);
    for (int b = 0; b < NBAT; b++) {
        float y = 56 + b * 16;
        if (b == bat) box(4, y, 190, 15, RGB(60,70,100));
        text(8, y, 0.45f, bat_unlocked(who, b) ? WHITE : GREYT, "%s", BAT_NAME[b]);
        text(150, y, 0.45f, WHITE, "< %d >", k->tpl[tpl].bat[b]);
    }
    text(215, 56, 0.45f, GOLD, "Атака: %d", s.attack);
    text(215, 72, 0.45f, GOLD, "Защита: %d", s.defense);
    text(215, 88, 0.45f, GOLD, "Организация: %d", s.org);
    text(215, 104, 0.45f, GOLD, "Людей: %d", s.men);
    text(215, 120, 0.45f, GOLD, "Снаряжение: %d", s.cost);
    text(215, 136, 0.45f, GOLD, "Ширина: %d", s.width);
    text(215, 152, 0.45f, GOLD, "Марш: %d дн.", s.move_days);
    int used = 0;
    for (int i = 0; i < MAXDIV; i++) used += divs[i].used && divs[i].country == who && divs[i].tpl == tpl;
    text(8, 162, 0.45f, WHITE, "Таких дивизий в строю: %d", used);
    text(8, 184, 0.4f, GREYT, "крестовина вверх/вниз: батальон, влево/вправо: число");
    text(8, 197, 0.4f, GREYT, "B: другой шаблон. Изменения сразу действуют в войне.");
}

static void pg_research(void) {
    Country *k = &countries[who];
    text(8, 34, 0.5f, ccol(who), "%s", k->name);
    for (int t = 0; t < NTECH; t++) {
        float y = 52 + t * 14;
        text(8, y, 0.42f, WHITE, "%s", TECH_NAME[t]);
        for (int l = 0; l < TECH_MAX[t]; l++) box(150 + l * 14, y + 3, 11, 9, l < k->tech[t] ? RGB(110,200,110) : RGB(75,80,95));
        for (int s = 0; s < NSLOT; s++) if (k->res_tech[s] == t) text(215, y, 0.42f, GOLD, "изучается: %d дн.", k->res_left[s]);
    }
    if (k->focus >= 0) {
        text(8, 140, 0.45f, GOLD, "Фокус: %s (%d дн.)", focus_name(who, k->focus), k->focus_left);
        text(16, 154, 0.42f, WHITE, "%s", focus_effect(who, k->focus));
    } else text(8, 140, 0.45f, GREYT, "Фокус не выбран");
    int y = 172, shown = 0;
    for (int f = 0; f < NFOCUS; f++)
        if (k->focus_done >> f & 1) { text(6 + (shown % 3) * 131, y + shown / 3 * 11, 0.3f, GREYT, "+ %s", focus_name(who, f)); shown++; }
}

static void pg_fleet(void) {
    text(8, 34, 0.45f, WHITE, "Господство на море: Антанта %d%%, Центр %d%%", sea_control(ENTENTE), sea_control(CENTRAL));
    text(8, 48, 0.45f, WHITE, "Господство в воздухе: Антанта %d%%, Центр %d%%", air_control(ENTENTE), air_control(CENTRAL));
    text(8, 62, 0.45f, WHITE, "Подлодки топят конвои: -%d%% дохода Франции и Британии", sub_pressure());
    Country *k = &countries[who];
    text(8, 82, 0.5f, ccol(who), "%s (%s)", k->name, SEA_NAME[sea_of(who)]);
    for (int i = 0; i < NSHIP; i++) text(8, 100 + i * 14, 0.45f, WHITE, "%s: %d", SHIP_NAME[i], k->ships[i]);
    for (int i = 0; i < NAIR; i++) text(200, 100 + i * 14, 0.45f, WHITE, "%s: %d", AIR_NAME[i], k->planes[i]);
    text(8, 144, 0.45f, GREYT, "Потоплено кораблей: %d     сбито самолётов: %d", k->ships_lost, k->planes_lost);
    for (int s = 0; s < NSEA; s++) {
        int e = sea_power(s, ENTENTE), c = sea_power(s, CENTRAL), y = 166 + s * 13;
        text(8, y, 0.4f, WHITE, "%s", SEA_NAME[s]);
        if (e + c) { int w = 200 * e / (e + c); box(140, y + 3, w, 8, RGB(80,130,210)); box(140 + w, y + 3, 200 - w, 8, RGB(205,90,70)); }
        else text(140, y, 0.4f, GREYT, "нет флотов");
    }
}

static void pg_graph(void) {
    int max = 1;
    for (int i = 0; i < hist_n; i++) for (int s = 0; s < 2; s++) if (history[s][i] > max) max = history[s][i];
    text(8, 34, 0.45f, RGB(80,150,230), "Армии Антанты");
    text(130, 34, 0.45f, RGB(230,100,80), "Центральных держав");
    text(300, 34, 0.4f, GREYT, "макс. %d", max);
    box(8, 212, 384, 1, GREYT);
    for (int s = 0; s < 2; s++)
        for (int i = 1; i < hist_n; i++) {
            u32 c = s ? RGB(230,100,80) : RGB(80,150,230);
            C2D_DrawLine(8 + (i - 1) * 1.6f, 210 - history[s][i - 1] * 155.0f / max, c, 8 + i * 1.6f, 210 - history[s][i] * 155.0f / max, c, 2, 0.5f);
        }
}

static void pg_peace(void) {
    if (!ntreaty) { text(8, 40, 0.5f, GREYT, "Война ещё идёт: мир не подписан."); return; }
    char d[32];
    date_str(treaty_day, d, sizeof d);
    text(8, 34, 0.55f, GOLD, "%s, %s", outcome, d);
    for (int i = 0; i < ntreaty; i++) text(8, 56 + i * 13, 0.42f, WHITE, "- %s", treaty[i]);
}

static void draw_top(int page, int speed) {
    char d[32];
    date_str(day, d, sizeof d);
    box(0, 0, 400, 30, RGB(45,52,70));
    text(6, 1, 0.5f, WHITE, "%s  %s", d, speed == 0 ? "ПАУЗА" : speed == 1 ? ">" : speed == 2 ? ">>" : ">>>");
    text(170, 1, 0.5f, GOLD, "%s", PAGE[page]);
    text(6, 16, 0.34f, GREYT, "A пуск  Y скорость  L/R вкладка  X зум  SELECT слой  START выход");
    static void (*const DRAW[NPAGE])(void) = {pg_log, pg_country, pg_table, pg_prov, pg_design, pg_research, pg_fleet, pg_graph, pg_peace};
    DRAW[page]();
    if (phase == 2) {
        box(30, 220, 340, 20, RGB(120,50,50));
        text(40, 222, 0.45f, WHITE, "Война окончена. Выбери кнопку внизу.");
    }
}

int main(void) {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    tbuf = C2D_TextBufNew(8192);
    C3D_TexInit(&tex, 512, 512, GPU_RGB565);
    C3D_TexSetFilter(&tex, GPU_NEAREST, GPU_NEAREST);
    memset(tex.data, 0, tex.size);
    game_init(osGetTime());
    load_grid();

    int page = PG_LOG, speed = 0, gear = 1, frame = 0, dirty = 1, drag = 0;
    unsigned seen = 0;
    touchPosition start = {0, 0}, last = {0, 0};

    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown(), held = hidKeysHeld(), up = hidKeysUp();
        if (down & KEY_START) break;
        if ((held & KEY_B) && (down & KEY_Y)) { game_init(osGetTime()); speed = 0; dirty = 1; down = 0; }
        if (down & KEY_A) speed = speed ? 0 : gear;
        if (down & KEY_Y) { gear = gear % 3 + 1; if (speed) speed = gear; }
        if (down & KEY_R) page = (page + 1) % NPAGE;
        if (down & KEY_L) page = (page + NPAGE - 1) % NPAGE;
        if (down & KEY_SELECT) { mode = (mode + 1) % 3; dirty = 1; }
        if (down & KEY_X) {
            float cx = ox + 160 / ZOOM[zoom], cy = oy + 120 / ZOOM[zoom];
            zoom = (zoom + 1) % 3;
            ox = cx - 160 / ZOOM[zoom]; oy = cy - 120 / ZOOM[zoom];
        }
        if (page == PG_DESIGN) {
            if (down & KEY_DUP) bat = (bat + NBAT - 1) % NBAT;
            if (down & KEY_DDOWN) bat = (bat + 1) % NBAT;
            if (down & KEY_DLEFT) tpl_change(who, tpl, bat, -1);
            if (down & KEY_DRIGHT) tpl_change(who, tpl, bat, 1);
            if (down & KEY_B) tpl = (tpl + 1) % NTPL;
        } else {
            if (down & (KEY_DRIGHT | KEY_DDOWN)) who = (who + 1) % NCOUNTRY;
            if (down & (KEY_DLEFT | KEY_DUP)) who = (who + NCOUNTRY - 1) % NCOUNTRY;
        }
        circlePosition cp;
        hidCircleRead(&cp);
        if (abs(cp.dx) > 30) ox += cp.dx / 25.0f / ZOOM[zoom];
        if (abs(cp.dy) > 30) oy -= cp.dy / 25.0f / ZOOM[zoom];
        /* стилус: тап выбирает провинцию, протяжка двигает карту */
        if (held & KEY_TOUCH) {
            touchPosition t;
            hidTouchRead(&t);
            if (down & KEY_TOUCH) { start = last = t; drag = 0; }
            if (abs(t.px - start.px) + abs(t.py - start.py) > 8) drag = 1;
            if (drag) { ox -= (t.px - last.px) / ZOOM[zoom]; oy -= (t.py - last.py) / ZOOM[zoom]; }
            last = t;
        }
        clamp_view();
        if ((up & KEY_TOUCH) && !drag && phase == 2 && last.py >= 196 && last.py < 230) {
            if (last.px >= 20 && last.px < 156) { game_init(osGetTime()); speed = 0; dirty = 1; page = PG_LOG; }
            else if (last.px >= 164 && last.px < 300) { game_continue(); speed = gear; page = PG_LOG; }
        } else if ((up & KEY_TOUCH) && !drag) {
            int x = ox + last.px / ZOOM[zoom], y = oy + last.py / ZOOM[zoom];
            int v = x >= 0 && y >= 0 && x < MAP_W && y < MAP_H ? grid[y * MAP_W + x] : 255;
            if (v < NPROV) {
                sel = v; dirty = 1;
                who = prov[v].owner;
                if (page == PG_LOG) page = PG_PROV;
            }
        }
        if (speed && ++frame >= (speed == 1 ? 20 : speed == 2 ? 6 : 1)) {
            int before = ntreaty, was = phase;
            frame = 0; game_tick();
            if ((!before && ntreaty) || (was != phase)) { page = PG_PEACE; speed = 0; dirty = 1; }   /* пауза на конференции */
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        if (dirty || (seen != map_version && (day % 5 == 0 || !speed || speed == 1))) { paint_map(); seen = map_version; dirty = 0; }
        C2D_TextBufClear(tbuf);
        C2D_TargetClear(top, RGB(25,30,40));
        C2D_SceneBegin(top);
        draw_top(page, speed);
        C2D_TargetClear(bot, RGB(35,55,80));
        C2D_SceneBegin(bot);
        draw_map();
        C3D_FrameEnd(0);
    }

    C3D_TexDelete(&tex);
    C2D_TextBufDelete(tbuf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
