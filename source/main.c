#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <stdlib.h>
#include "game.h"
#define C2D_Color32(r,g,b,a) ((u32)((r) | ((g) << 8) | ((b) << 16) | ((u32)(a) << 24)))

static C2D_TextBuf tbuf;
static const u32 COL[NCOUNTRY] = {
    C2D_Color32(110,110,110,255), C2D_Color32(214,182,90,255), C2D_Color32(64,110,200,255),
    C2D_Color32(190,60,70,255),   C2D_Color32(80,150,90,255),  C2D_Color32(120,190,110,255),
    C2D_Color32(150,90,170,255),  C2D_Color32(230,140,60,255), C2D_Color32(60,160,160,255),
    C2D_Color32(160,120,80,255),  C2D_Color32(225,220,80,255), C2D_Color32(120,190,230,255),
    C2D_Color32(200,200,200,255),
};
#define WHITE C2D_Color32(255,255,255,255)
#define BLACK C2D_Color32(0,0,0,255)

static void text(float x, float y, float s, u32 col, const char *str) {
    C2D_Text t;
    C2D_TextParse(&t, tbuf, str);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor, x, y, 0.5f, s, s, col);
}

static u32 shade(u32 c, int pct) {
    return C2D_Color32((c & 255) * pct / 100, (c >> 8 & 255) * pct / 100, (c >> 16 & 255) * pct / 100, 255);
}

static u32 pixel(const unsigned char *g, int x, int y, int sel) {
    int v = g[y * 320 + x];
    if (v == 255) return 0;                      /* море: фон */
    u32 col = v == 254 ? C2D_Color32(150,150,145,255) : COL[prov[v].owner];
    if (v == sel) col = C2D_Color32(245,245,200,255);
    for (int k = 0; k < 2; k++) {                /* границы: сосед справа и снизу */
        int nx = x + !k, ny = y + k;
        if (nx >= 320 || ny >= 240) continue;
        int u = g[ny * 320 + nx];
        if (u != v && u != 255)
            return shade(col, u < 254 && v < 254 && prov[u].owner == prov[v].owner ? 75 : 35);
    }
    return col;
}

static void draw_map(int sel) {
    const unsigned char *g = map_grid();
    for (int y = 0; y < 240; y++)                /* строки одного цвета - одним прямоугольником */
        for (int x = 0; x < 320;) {
            u32 c = pixel(g, x, y, sel);
            int e = x + 1;
            while (e < 320 && pixel(g, e, y, sel) == c) e++;
            if (c) C2D_DrawRectSolid(x, y, 0, e - x, 1, c);
            x = e;
        }
    for (int p = 0; p < NPROV; p++) {
        int n = count_divs(p, -1);
        if (!n) continue;
        char s[8]; snprintf(s, sizeof s, "%d", n);
        C2D_DrawRectSolid(prov[p].x - 5, prov[p].y - 5, 0, n > 9 ? 13 : 9, 10, BLACK);
        text(prov[p].x - 3, prov[p].y - 6, 0.34f, WHITE, s);
    }
    for (int i = 0; i < MAXDIV; i++)             /* стрелки приказов */
        if (divs[i].used && divs[i].target >= 0) {
            Province *a = &prov[divs[i].prov], *b = &prov[divs[i].target];
            C2D_DrawLine(a->x, a->y, WHITE, (a->x + b->x) / 2, (a->y + b->y) / 2, WHITE, 2, 0);
        }
}

static void draw_info(int sel, int speed, const char *msg) {
    char s[160], date[32];
    Country *k = &countries[player];
    date_str(date, sizeof date);
    snprintf(s, sizeof s, "%s   %s", date, speed ? (speed == 1 ? ">" : ">>>") : "ПАУЗА");
    text(8, 6, 0.6f, WHITE, s);
    if (player == NEU) snprintf(s, sizeof s, "Наблюдатель: все страны ведёт ИИ");
    else snprintf(s, sizeof s, "%s   люди %d   снаряжение %d", k->name, k->men, k->supply);
    text(8, 30, 0.5f, COL[player], s);
    if (sel >= 0) {
        snprintf(s, sizeof s, "%s (%s), промышл. %d", prov[sel].name, countries[prov[sel].owner].name, prov[sel].industry);
        text(8, 60, 0.55f, WHITE, s);
        float y = 82;
        for (int c = 0; c < NCOUNTRY; c++) {
            int n = 0, str = 0;
            for (int i = 0; i < MAXDIV; i++)
                if (divs[i].used && divs[i].prov == sel && divs[i].country == c) { n++; str += divs[i].str; }
            if (!n) continue;
            snprintf(s, sizeof s, "%s: %d див., сила %d%%", countries[c].name, n, str / n);
            text(16, y, 0.5f, COL[c], s); y += 16;
        }
    }
    text(8, 170, 0.5f, WHITE, msg);
    text(8, 196, 0.42f, WHITE, "Стилус: выбрать провинцию, затем соседнюю - приказ");
    text(8, 210, 0.42f, WHITE, "A: время/пауза  R: скорость  Y: дивизия  B: отмена");
    text(8, 224, 0.42f, WHITE, "START: выход");
    if (winner >= 0) text(60, 130, 0.9f, WHITE, winner == ENTENTE ? "Победа Антанты!" : "Победа Центральных держав!");
}

int main(void) {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(16384);
    C2D_Prepare();
    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    tbuf = C2D_TextBufNew(8192);
    srand(osGetTime());

    int choice = GER, started = 0, sel = -1, speed = 0, fast = 1, frame = 0;
    const char *msg = "";
    game_init(choice);

    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        if (down & KEY_START) break;

        if (!started) {
            if (down & KEY_DRIGHT) choice = choice == NEU ? GER : choice == ITA ? NEU : choice + 1;
            if (down & KEY_DLEFT) choice = choice == GER ? NEU : choice == NEU ? ITA : choice - 1;
            player = choice;
            if (down & KEY_A) { game_init(choice); started = 1; msg = "Война началась. A - пустить время."; }
        } else {
            if (down & KEY_A) speed = speed ? 0 : fast;
            if (down & KEY_R) { fast = fast == 1 ? 3 : 1; if (speed) speed = fast; }
            if (down & KEY_B) sel = -1;
            if ((down & KEY_Y) && sel >= 0)
                msg = recruit(player, sel) ? "Дивизия набрана" : "Нельзя: чужая земля или мало ресурсов";
            if (down & KEY_TOUCH) {
                touchPosition tp;
                hidTouchRead(&tp);
                int hit = tp.px < 320 && tp.py < 240 ? map_grid()[tp.py * 320 + tp.px] : 255;
                if (hit >= NPROV) hit = -1;
                if (hit >= 0 && sel >= 0 && order_move(sel, hit)) { msg = "Приказ отдан"; sel = -1; }
                else sel = hit;
            }
            /* день раз в полсекунды или втрое быстрее */
            if (speed && ++frame >= 30 / speed) { frame = 0; game_tick(); }
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TextBufClear(tbuf);
        C2D_TargetClear(top, C2D_Color32(25,30,40,255));
        C2D_SceneBegin(top);
        if (started) draw_info(sel, speed, msg);
        else {
            text(110, 40, 1.0f, WHITE, "ФРОНТ 1914");
            text(80, 110, 0.7f, COL[choice], choice == NEU ? "Наблюдатель (симуляция)" : countries[choice].name);
            text(80, 150, 0.5f, WHITE, "Влево/вправо: страна, A: начать");
        }
        C2D_TargetClear(bot, C2D_Color32(35,55,80,255));
        C2D_SceneBegin(bot);
        draw_map(sel);
        C3D_FrameEnd(0);
    }

    C2D_TextBufDelete(tbuf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
