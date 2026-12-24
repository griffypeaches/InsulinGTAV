#include "menu/menu.h"
#include "platform/stdafx.h"
#include "menu/base/renderer.h"
#include "global/ui_vars.h"
#include "game/player_valid.h"
#include <stdio.h>
#include <string.h>

namespace gruff {

extern "C" {
  int scePadGetHandle(int userId, int type, int index);
  int scePadReadState(int handle, void* data);
}

static unsigned int pad_mask() {
    static int h = -2;
    if (h == -2) h = scePadGetHandle(0, 0, 0);
    if (h < 0) return 0;
    unsigned char buf[64];
    memset(buf, 0, sizeof buf);
    if (scePadReadState(h, buf) != 0) return 0;
    unsigned int buttons = 0;
    memcpy(&buttons, buf, 4);
    return buttons;
}

static inline float NX(float x) { return x / 1920.f; }
static inline float NY(float y) { return y / 1080.f; }

static const color_rgba C_BG   = color_rgba(  6,  10,  18, 235);
static const color_rgba C_CYAN = color_rgba(  0, 240, 255, 255);
static const color_rgba C_CYND = color_rgba(  0, 240, 255, 120);
static const color_rgba C_MAG  = color_rgba(255,  43, 214, 255);
static const color_rgba C_YEL  = color_rgba(255, 233,   0, 255);
static const color_rgba C_OK   = color_rgba( 80, 255, 170, 255);
static const color_rgba C_DIM  = color_rgba(110, 138, 166, 255);
static const color_rgba C_TXT  = color_rgba(208, 226, 242, 255);
static const color_rgba C_SEL  = color_rgba(  0, 240, 255, 110);
static const color_rgba C_SCN  = color_rgba(255, 255, 255,  18);
static const int FONT = 0;

static inline void rect(float x, float y, float w, float h, color_rgba c) {
    menu::renderer::draw_rect({ NX(x), NY(y) }, { NX(w), NY(h) }, c);
}
static inline void text(float x, float y, float sc, color_rgba c, const char* s) {
    menu::renderer::draw_text(stl::string(s), { NX(x), NY(y) }, sc, FONT, c, JUSTIFY_LEFT);
}
static inline void hl(float x1, float x2, float y, color_rgba c) { rect(x1, y, x2 - x1, 1.f, c); }
static inline void vl(float x, float y1, float y2, color_rgba c) { rect(x, y1, 1.f, y2 - y1, c); }

static void panel(float x, float y, float w, float h) {
    const float C = 18.f;
    rect(x + C, y, w - 2 * C, h, C_BG);
    rect(x, y + C, C, h - 2 * C, C_BG);
    rect(x + w - C, y + C, C, h - 2 * C, C_BG);
    hl(x + C, x + w - C, y, C_CYND);
    hl(x + C, x + w - C, y + h, C_CYND);
    vl(x, y + C, y + h - C, C_CYND);
    vl(x + w, y + C, y + h - C, C_CYND);
    hl(x, x + C, y + C, C_CYND);          vl(x + C, y, y + C, C_CYND);
    hl(x + w - C, x + w, y + C, C_CYND);  vl(x + w - C, y, y + C, C_CYND);
    hl(x, x + C, y + h - C, C_CYND);      vl(x + C, y + h - C, y + h, C_CYND);
    hl(x + w - C, x + w, y + h - C, C_CYND); vl(x + w - C, y + h - C, y + h, C_CYND);
}

static void scan(float x, float y, float w, float h) {
    for (float ly = y + 2; ly < y + h; ly += 4.f) rect(x, ly, w, 1.f, C_SCN);
}

static const unsigned char G_S[10] ={0x7E,0xFE,0xE0,0xE0,0x7E,0x7E,0x07,0x07,0xFE,0x7E};
static const unsigned char G_C[10] ={0x7E,0xFF,0xE3,0xE0,0xE0,0xE0,0xE0,0xE3,0xFF,0x7E};
static const unsigned char G_R[10] ={0xFE,0xFF,0xE3,0xE3,0xFF,0xFE,0xE7,0xE3,0xE3,0xE3};
static const unsigned char G_U[10] ={0xE3,0xE3,0xE3,0xE3,0xE3,0xE3,0xE3,0xE3,0xFF,0x7E};
static const unsigned char G_F[10] ={0xFF,0xFF,0xE0,0xE0,0xFE,0xFE,0xE0,0xE0,0xE0,0xE0};
static const unsigned char G_M[10] ={0xC3,0xE7,0xFF,0xFF,0xE7,0xC3,0xC3,0xC3,0xC3,0xC3};
static const unsigned char G_G[10] ={0x7E,0xFF,0xE3,0xE0,0xE7,0xE7,0xE3,0xE3,0xFF,0x7E};
static const unsigned char G_SP[10]={0,0,0,0,0,0,0,0,0,0};

static const unsigned char* gl(char c) {
    switch (c) {
        case 'S': return G_S; case 'C': return G_C; case 'R': return G_R;
        case 'U': return G_U; case 'F': return G_F; case 'M': return G_M;
        case 'G': return G_G; default: return G_SP;
    }
}
static void grind(float x, float y, const unsigned char* rw, float px, color_rgba c) {
    for (int r = 0; r < 10; ++r) {
        unsigned char b = rw[r];
        int i = 0;
        while (i < 8) {
            if (b & (0x80 >> i)) {
                int s = i;
                while (i < 8 && (b & (0x80 >> i))) i++;
                rect(x + s * px, y + r * px, (i - s) * px, px, c);
            } else i++;
        }
    }
}
static void title(float x, float y, float px) {
    const char* s = "SCRUFF MCGRUFF";
    for (int p = 0; p < 3; ++p) {
        color_rgba c = (p == 0) ? C_MAG : (p == 1) ? C_CYAN : color_rgba(255, 255, 255, 255);
        float cx = x + ((p == 0) ? 2.f : (p == 1) ? -2.f : 0.f);
        for (const char* q = s; *q; ++q) {
            grind(cx, y, gl(*q), px, c);
            cx += 8.f * px + px * 0.30f;
        }
    }
}

static void pill(float x, float y, bool on) {
    color_rgba c = on ? C_CYAN : C_MAG;
    rect(x, y, 46, 16, on ? color_rgba(0, 48, 72, 200) : color_rgba(42, 12, 34, 200));
    rect(on ? x + 24 : x + 2, y + 2, 20, 12, c);
    hl(x, x + 46, y, c);
    hl(x, x + 46, y + 16, c);
}
static void sld(float x, float y, float w, unsigned char v, color_rgba c) {
    rect(x, y + 6, w, 6, color_rgba(26, 36, 51, 150));
    rect(x, y + 6, w * (v / 255.f), 6, c);
    rect(x + w * (v / 255.f) - 1, y + 2, 2, 14, color_rgba(255, 255, 255, 255));
}

static void row(int i, int sel, const char* label, const char* val) {
    float y = 200 + i * 32;
    if (i == sel) { rect(70, y - 5, 600, 28, C_SEL); hl(70, 670, y + 23, C_CYAN); }
    text(84, y, 0.42f, (i == sel) ? C_YEL : C_DIM, label);
    if (val && val[0]) text(540, y, 0.42f, C_OK, val);
}
static void rp(int i, int sel, const char* label, bool on) {
    float y = 200 + i * 32;
    if (i == sel) { rect(70, y - 5, 600, 28, C_SEL); hl(70, 670, y + 23, C_CYAN); }
    text(84, y, 0.42f, (i == sel) ? C_YEL : C_DIM, label);
    pill(624, y + 2, on);
}
static void rs(int i, int sel, const char* label, unsigned char v, color_rgba c) {
    float y = 200 + i * 32;
    if (i == sel) { rect(70, y - 5, 600, 28, C_SEL); hl(70, 670, y + 23, C_CYAN); }
    text(84, y, 0.42f, (i == sel) ? C_YEL : C_DIM, label);
    sld(520, y, 120, v, c);
    char b[8];
    snprintf(b, sizeof b, "%u", v);
    text(652, y, 0.42f, C_TXT, b);
}

struct Veh { const char* n; unsigned int h; };
static const Veh kV[] = {
    { "ADDER",     0xB779A091u }, { "AKUMA",      0x63ABADE7u },
    { "BATI 801",  0x06D1F8BDu }, { "INSURGENT",  0x9114E9E6u },
    { "KURUMA",    0x1B2E9C95u }, { "SULTAN",     0x39DA2754u },
    { "SULTAN RS", 0x2BEC3CBEu }, { "T20",        0x3EAB24F5u },
    { "ZENTORNO",  0xAC5DF515u },
};
static const int kVN = (int)(sizeof(kV) / sizeof(kV[0]));

static const char* kWeather[13] = {
    "EXTRASUNNY", "CLEAR", "CLOUDS", "SMOG", "FOGGY", "OVERCAST",
    "RAIN", "THUNDER", "CLEARING", "NEUTRAL", "SNOW", "BLIZZARD", "XMAS"
};

struct State {
    bool open = true;
    int  page = 0;
    int  sel[8] = { 0,0,0,0,0,0,0,0 };
    int  spIdx = 0, tpIdx = 0, outIdx = 0;
    bool god = false, nw = false, run = false, jump = false, stam = false;
    bool noclip = false, autoheal = false;
    bool ammo = false, exp = false, norel = false;
    int  wea = 0;
    bool fw = false, hud = false, autoTp = false;
    unsigned char pr = 255, pg = 0, pb = 0;
    unsigned char eng = 4, brk = 3, gbx = 3, spn = 4, arm = 4;
    unsigned char tint = 5, live = 0, plate = 0;
    bool rgbp = true, rgbsec = false, turbo = true;
};
static State S;

static const char* kPg[8] = {
    "PLAYER", "SPAWN", "CUSTOMIZE", "WEAPONS",
    "WORLD", "TELEPORT", "OUTFIT", "RECOVERY"
};
static const int kIt[8] = { 7, 1, 15, 5, 5, 8, 8, 9 };

#define B_UP 0x0010
#define B_RT 0x0020
#define B_DN 0x0040
#define B_LT 0x0080
#define B_L1 0x0100
#define B_CI 0x2000
#define B_X  0x4000

static unsigned int gPrev = 0;
static inline bool hit(unsigned int b) { return (pad_mask() & ~gPrev) & b; }
static inline bool hold(unsigned int b) { return (pad_mask() & b) != 0; }

static void input() {
    if (hit(B_L1) && hold(B_CI)) { S.open = !S.open; return; }
    if (!S.open) return;

    int n = kIt[S.page];
    int s = S.sel[S.page];

    if (hit(B_DN)) { s = (s + 1) % n; S.sel[S.page] = s; }
    if (hit(B_UP)) { s = (s + n - 1) % n; S.sel[S.page] = s; }
    if (hit(B_RT)) S.page = (S.page + 1) % 8;
    if (hit(B_LT)) S.page = (S.page + 7) % 8;

    bool ok = hit(B_X);

    if (S.page == 1) {
        if (hit(B_DN)) S.spIdx = (S.spIdx + 1) % kVN;
        if (hit(B_UP)) S.spIdx = (S.spIdx + kVN - 1) % kVN;
        return;
    }
    if (!ok) return;

    switch (S.page) {
        case 0:
            if (s == 0) S.god ^= 1;
            if (s == 1) S.nw ^= 1;
            if (s == 2) S.run ^= 1;
            if (s == 3) S.jump ^= 1;
            if (s == 4) S.stam ^= 1;
            if (s == 5) S.noclip ^= 1;
            if (s == 6) S.autoheal ^= 1;
            break;
        case 2:
            if (s == 1) S.pr = (unsigned char)((S.pr + 1) % 256);
            if (s == 2) S.pg = (unsigned char)((S.pg + 1) % 256);
            if (s == 3) S.pb = (unsigned char)((S.pb + 1) % 256);
            if (s == 4) S.rgbp ^= 1;
            if (s == 5) S.rgbsec ^= 1;
            if (s == 6) S.eng = (unsigned char)((S.eng + 1) % 5);
            if (s == 7) S.brk = (unsigned char)((S.brk + 1) % 4);
            if (s == 8) S.gbx = (unsigned char)((S.gbx + 1) % 4);
            if (s == 9) S.spn = (unsigned char)((S.spn + 1) % 5);
            if (s == 10) S.arm = (unsigned char)((S.arm + 1) % 5);
            if (s == 11) S.turbo ^= 1;
            if (s == 12) S.tint = (unsigned char)((S.tint + 1) % 7);
            if (s == 13) S.live = (unsigned char)((S.live + 1) % 20);
            if (s == 14) S.plate = (unsigned char)((S.plate + 1) % 5);
            break;
        case 3:
            if (s == 0) S.ammo ^= 1;
            if (s == 1) S.exp ^= 1;
            if (s == 2) S.norel ^= 1;
            break;
        case 4:
            if (s == 0) S.wea = (S.wea + 1) % 13;
            if (s == 1) S.fw ^= 1;
            if (s == 3) S.hud ^= 1;
            break;
        case 5:
            if (s == 7) S.autoTp ^= 1;
            else S.tpIdx = s;
            break;
        case 6:
            S.outIdx = s;
            break;
        default: break;
    }
}

static void draw() {
    if (!S.open) return;

    const float X = 60, Y = 90, W = 640, H = 470;

    panel(X, Y, W, H);
    scan(X + 4, Y + 4, W - 8, H - 8);

    title(X + 20, Y + 14, 3.2f);
    text(X + 20, Y + 56, 0.30f, C_DIM, "GTA V // 1.57 // GRUFFMODZ");

    float tx = X + 16;
    for (int i = 0; i < 8; ++i) {
        bool a = (i == S.page);
        text(tx, Y + 80, 0.30f, a ? C_CYAN : C_DIM, kPg[i]);
        float w = 8.f * (float)strlen(kPg[i]) * 0.55f;
        if (a) rect(tx, Y + 100, w, 2, C_CYAN);
        tx += w + 12;
    }

    char b[64];
    int s = S.sel[S.page];

    switch (S.page) {
        case 0:
            rp(0, s, "GODMODE", S.god);
            rp(1, s, "NEVER WANTED", S.nw);
            rp(2, s, "FAST RUN", S.run);
            rp(3, s, "SUPER JUMP", S.jump);
            rp(4, s, "INFINITE STAMINA", S.stam);
            rp(5, s, "NO CLIP", S.noclip);
            rp(6, s, "AUTO HEAL", S.autoheal);
            break;
        case 1:
            for (int i = -3; i <= 3; ++i) {
                int idx = (S.spIdx + kVN + i) % kVN;
                float y = 200 + (i + 3) * 32;
                if (i == 0) rect(70, y - 5, 600, 28, C_SEL);
                text(84, y, 0.42f, (i == 0) ? C_YEL : C_DIM, kV[idx].n);
            }
            snprintf(b, sizeof b, "%04d / %04d", S.spIdx, kVN);
            text(520, 168, 0.30f, C_MAG, b);
            text(84, 430, 0.34f, C_CYAN, "CROSS  SPAWN");
            break;
        case 2:
            row(0, s, "PRIMARY COLOUR", "");
            rs(1, s, "  R", S.pr, C_MAG);
            rs(2, s, "  G", S.pg, C_OK);
            rs(3, s, "  B", S.pb, C_CYAN);
            rp(4, s, "  RGB PRIMARY", S.rgbp);
            rp(5, s, "  RGB SECONDARY", S.rgbsec);
            snprintf(b, sizeof b, "LV %u", (unsigned)S.eng); row(6, s, "ENGINE", b);
            snprintf(b, sizeof b, "LV %u", (unsigned)S.brk); row(7, s, "BRAKES", b);
            snprintf(b, sizeof b, "LV %u", (unsigned)S.gbx); row(8, s, "GEARBOX", b);
            snprintf(b, sizeof b, "LV %u", (unsigned)S.spn); row(9, s, "SUSPENSION", b);
            snprintf(b, sizeof b, "LV %u", (unsigned)S.arm); row(10, s, "ARMOUR", b);
            rp(11, s, "TURBO", S.turbo);
            snprintf(b, sizeof b, "%u", (unsigned)S.tint); row(12, s, "WINDOW TINT", b);
            snprintf(b, sizeof b, "%u", (unsigned)S.live); row(13, s, "LIVERY", b);
            snprintf(b, sizeof b, "%u", (unsigned)S.plate); row(14, s, "PLATE STYLE", b);
            break;
        case 3:
            row(0, s, "GIVE ALL WEAPONS", "");
            rp(1, s, "INFINITE AMMO", S.ammo);
            rp(2, s, "EXPLOSIVE AMMO", S.exp);
            rp(3, s, "NO RELOAD", S.norel);
            row(4, s, "GIVE RPG", "");
            break;
        case 4:
            row(0, s, "WEATHER", kWeather[S.wea]);
            rp(1, s, "FREEZE WEATHER", S.fw);
            row(2, s, "TIME FORWARD", "");
            rp(3, s, "HIDE HUD", S.hud);
            row(4, s, "FPS OVERLAY", "ON");
            break;
        case 5:
            row(0, s, "WAYPOINT", "");
            row(1, s, "AIRPORT", "");
            row(2, s, "MAZE BANK", "");
            row(3, s, "MOUNT CHILIAD", "");
            row(4, s, "NORTH YANKTON", "");
            row(5, s, "VINEWOOD", "");
            row(6, s, "BEACH", "");
            rp(7, s, "AUTO TELEPORT", S.autoTp);
            break;
        case 6:
            row(0, s, "CHANGE MODEL", "");
            row(1, s, "SUIT", "");
            row(2, s, "JOGGERS", "");
            row(3, s, "NO SHIRT", "");
            row(4, s, "RANDOM OUTFIT", "");
            row(5, s, "SAVE OUTFIT", "");
            row(6, s, "LOAD OUTFIT", "");
            row(7, s, "RESET SKIN", "");
            break;
        case 7:
            row(0, s, "UNLOCK ALL", "");
            row(1, s, "UNLOCK WEAPONS", "");
            row(2, s, "UNLOCK TATTOOS", "");
            row(3, s, "UNLOCK CLOTHING", "");
            row(4, s, "UNLOCK VEHICLE MODS", "");
            row(5, s, "COMPLETE HEISTS", "");
            row(6, s, "MAX SKILLS", "");
            row(7, s, "SET RANK", "8000");
            row(8, s, "MAX CASH", "2,000,000,000");
            break;
        default: break;
    }

    hl(X + 16, X + W - 16, Y + H - 34, C_MAG);
    snprintf(b, sizeof b, "<%02d/08>", S.page + 1);
    text(X + 22, Y + H - 28, 0.30f, C_CYAN, b);
    text(X + 130, Y + H - 28, 0.30f, C_DIM, "L1+CIRCLE  CLOSE");
}

void init() { S.open = true; S.page = 0; }

void tick() {
    unsigned int p = pad_mask();
    input();
    gPrev = p;
    if (game::player_valid()) draw();
}

} // namespace gruff

namespace menu {
    void build() { gruff::init(); }
    void tick()  { gruff::tick(); }
}
