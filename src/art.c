#include "art.h"
#include <string.h>
#include <stdlib.h>
#define C(x) (0xFF000000u | (x))
enum { PLAIN, TABBY, TUXEDO, VAN, CALICO, MASK, HUSKY, SPOTS, SOCKS, MALLARD, SIAMESE };
#define INK 0x2A2130

static const Coat cats[] = {
    {"Orange", 0xF2A047, 0xCF7528, 0xFFE3B8, 0xCF7528, 0x2F6B3A, 0x2F6B3A, TABBY},
    {"Gray", 0x9AA3B2, 0x6C7587, 0xDDE2EA, 0x6C7587, 0x3B7A3F, 0x3B7A3F, TABBY},
    {"Black", 0x4A4658, 0x343042, 0x5D586E, 0x343042, 0xF2D24B, 0xF2D24B, PLAIN},
    {"Tuxedo", 0x4A4658, 0x343042, 0xF6F3EE, 0x343042, 0xF2D24B, 0xF2D24B, TUXEDO},
    {"Van", 0xFBF7F0, 0xD9CFC4, 0xFFFFFF, 0xD98A45, 0x2F8FE0, 0xD99A1C, VAN},
    {"Calico", 0xFBF3E6, 0xD8C8B4, 0xFFFFFF, 0xE58A3A, 0x3B7A3F, 0x3B7A3F, CALICO},
    {"Siamese", 0xEBDCC3, 0xC9B293, 0xF7EEDD, 0x6B4E43, 0x2F8FE0, 0x2F8FE0, SIAMESE},
};
static const Coat dogs[] = {
    {"Kangal", 0xE2C08C, 0xB99260, 0xF4E2C2, 0x3F3438, 0x2A2130, 0x2A2130, MASK},
    {"Brown", 0xB5753F, 0x8A5329, 0xE9C79C, 0x6E3F1F, 0x2A2130, 0x2A2130, PLAIN},
    {"Husky", 0x8791A6, 0x616B82, 0xF7F8FB, 0x616B82, 0x2F8FE0, 0x2F8FE0, HUSKY},
    {"Spotted", 0xFAF6F0, 0xD5CBC2, 0xFFFFFF, 0x3B3642, 0x2A2130, 0x2A2130, SPOTS},
    {"Golden", 0xF0C064, 0xCB9238, 0xFCE6B4, 0xCB9238, 0x2A2130, 0x2A2130, PLAIN},
};
static const Coat foxes[] = {
    {"Red", 0xEE7A34, 0xC25420, 0xFFF4E6, 0x4A3036, 0x2A2130, 0x2A2130, SOCKS},
    {"Arctic", 0xF4F7FC, 0xC6D0E0, 0xFFFFFF, 0xAEBACD, 0x2A2130, 0x2A2130, SOCKS},
    {"Silver", 0x6E7486, 0x4E5364, 0xF1F1F4, 0x343042, 0xF2B53B, 0xF2B53B, SOCKS},
};
static const Coat rabbits[] = {
    {"White", 0xFBF8F5, 0xD8CFCB, 0xFFFFFF, 0xF5A9B8, 0xC23A55, 0xC23A55, PLAIN},
    {"Brown", 0xBC8A5F, 0x91653F, 0xF1DEC6, 0xF0A9A2, 0x2A2130, 0x2A2130, PLAIN},
    {"Gray", 0xA5A8B5, 0x7B7E8E, 0xECECF1, 0xF0A9B2, 0x2A2130, 0x2A2130, PLAIN},
};
static const Coat ducks[] = {
    {"White", 0xFCFAF4, 0xD5D0C6, 0xFFFFFF, 0xFCFAF4, 0x2A2130, 0x2A2130, PLAIN},
    {"Yellow", 0xFFD84A, 0xE0AA22, 0xFFEE9C, 0xFFD84A, 0x2A2130, 0x2A2130, PLAIN},
    {"Mallard", 0xB9A58E, 0x8B7660, 0xE8E2D8, 0x2F8A57, 0x2A2130, 0x2A2130, MALLARD},
};
static const Coat penguins[] = {
    {"Classic", 0x3E4560, 0x2C3147, 0xFAF8F4, 0xF5A02E, 0x2A2130, 0x2A2130, PLAIN},
    {"Blue", 0x5B8FD9, 0x3E6CB0, 0xF8FAFF, 0xF5A02E, 0x2A2130, 0x2A2130, PLAIN},
    {"Baby", 0xA9B1C0, 0x808A9C, 0xFFFFFF, 0x5A5568, 0x2A2130, 0x2A2130, PLAIN},
};
static const Coat capys[] = {
    {"Brown", 0xB57E4E, 0x8B5C35, 0xCF9D6E, 0x6B432A, 0x2A2130, 0x2A2130, PLAIN},
    {"Dark", 0x87603F, 0x64452C, 0xA67E5A, 0x4A3122, 0x2A2130, 0x2A2130, PLAIN},
};
#define S(n, a) {n, a, sizeof a / sizeof *a}
const Species SPEC[SPECIES] = {S("Cat", cats), S("Dog", dogs), S("Fox", foxes), S("Rabbit", rabbits), S("Duck", ducks), S("Penguin", penguins), S("Capybara", capys)};

int art_frames(int pose) { return pose == P_WALK || pose == P_RUN ? 4 : 2; }

// ---- a layer is painted on its own, then laid on the picture with an outline round it
static uint32_t L[CH][CW];
static void clr(void) { memset(L, 0, sizeof L); }
static void px(int x, int y, uint32_t c) { if (x >= 0 && y >= 0 && x < CW && y < CH) L[y][x] = C(c); }
static void on(int x, int y, uint32_t c) { if (x >= 0 && y >= 0 && x < CW && y < CH && L[y][x]) L[y][x] = C(c); } // only on what is there
static void box(int x, int y, int w, int h, uint32_t c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) px(x + i, y + j, c); }
static void blob(int x, int y, int w, int h, int r, uint32_t c) { // corners cut in steps
    for (int j = 0; j < h; j++) {
        int e = j < h - 1 - j ? j : h - 1 - j, in = e < r ? r - e : 0;
        if (r == 3 && e == 1) in = 1; if (r == 3 && e == 2) in = 1;
        for (int i = in; i < w - in; i++) px(x + i, y + j, c);
    }
}
static void lay(Art *a, uint32_t inner) {
    static const int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) {
        if (L[y][x]) continue;
        for (int k = 0; k < 4; k++) {
            int X = x + d[k][0], Y = y + d[k][1];
            if (X >= 0 && Y >= 0 && X < CW && Y < CH && L[Y][X]) {
                if (!a->px[y][x]) a->px[y][x] = C(INK);
                else if (inner && a->px[y][x] != C(INK)) a->px[y][x] = C(inner);
                break;
            }
        }
    }
    for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) if (L[y][x]) a->px[y][x] = L[y][x];
    clr();
}

// ---- four legs
typedef struct { int len, bh, leg, hw, hh, up, hx; } Shape; // body length and height, legs, head size, head above the back, head past the front
static const Shape shapes[SPECIES] = {[CAT] = {12, 6, 3, 10, 8, 5, 4}, [DOG] = {12, 7, 4, 10, 8, 4, 4}, [FOX] = {12, 6, 3, 10, 7, 4, 4}, [RABBIT] = {10, 7, 2, 8, 7, 3, 4}, [CAPYBARA] = {15, 9, 2, 10, 7, 2, 5}};

static void eye(int x, int y, uint32_t c, int shut) {
    if (shut) { px(x, y + 1, INK); px(x - 1, y + 1, INK); return; }
    px(x, y, c); px(x, y + 1, INK == c ? INK : c);
    if (c != INK) px(x, y + 1, INK);
}

static void ears(int sp, const Coat *c, int x, int y, int w, int flat) {
    if (sp == CAT || sp == FOX) {
        uint32_t tip = sp == FOX || c->pattern == SIAMESE ? c->extra : c->pattern == VAN ? c->extra : c->base;
        int h = flat ? 2 : 3;
        for (int e = 0; e < 2; e++) {
            int ex = e ? x + w - 4 : x + 1;
            for (int j = 0; j < h; j++) for (int i = 0; i <= j; i++) px(ex + (e ? 2 - i : i) , y - h + j, j < h - 1 ? tip : c->base);
            if (!flat) px(ex + 1, y - 1, 0xF3A6A8);
        }
    } else if (sp == RABBIT) {
        if (flat) { blob(x - 4, y + 1, 7, 3, 1, c->base); box(x - 3, y + 2, 4, 1, c->extra); }
        else for (int e = 0; e < 2; e++) { int ex = x + 1 + e * 4; blob(ex, y - 6, 3, 8, 1, c->base); box(ex + 1, y - 5, 1, 5, c->extra); }
    } else if (sp == CAPYBARA) { px(x + 1, y - 1, c->shade); px(x + 2, y - 1, c->shade); px(x + 5, y - 1, c->shade); }
}

static void head(Art *a, int sp, const Coat *c, int x, int y, int shut, int happy, int flat) {
    const Shape *s = &shapes[sp];
    int w = s->hw, h = s->hh;
    if (y + h > GROUND - 1) y = GROUND - 1 - h; // the chin stays on the ground
    ears(sp, c, x, y, w, flat);
    blob(x, y, w, h, sp == CAPYBARA ? 1 : 2, c->base);
    for (int i = 2; i < w - 2; i++) on(x + i, y + h - 1, c->shade);
    int my = y + h - 3; // the muzzle
    if (sp == CAPYBARA) { box(x + w - 3, y + 2, 4, h - 3, c->base); box(x + w - 2, y + h - 3, 3, 2, c->light); px(x + w, y + 2, INK); px(x + w - 1, y + 2, c->extra); }
    else if (sp == DOG) { blob(x + w - 4, my - 1, 6, 4, 1, c->pattern == MASK ? c->extra : c->light); px(x + w + 1, my - 1, INK); px(x + w, my - 1, INK); }
    else if (sp == FOX) { box(x + 1, my, w - 1, 2, c->light); box(x + w - 2, my, 4, 2, c->light); px(x + w + 1, my, INK); on(x + 1, my + 1, c->light); }
    else box(x + w - 6, my, 5, 2, c->light);
    switch (c->pattern) {
    case TABBY: on(x + 4, y, c->extra); on(x + 6, y, c->extra); on(x + 4, y + 1, c->extra); on(x, y + 4, c->extra); on(x + 1, y + 4, c->extra); break;
    case VAN: box(x + 2, y, 6, 2, c->extra); break;
    case CALICO: for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) on(x + i, y + j, c->extra); for (int j = 0; j < 3; j++) for (int i = 6; i < 10; i++) on(x + i, y + j, 0x4A4658); break;
    case SIAMESE: box(x + w - 6, my - 2, 5, 4, c->extra); break;
    case HUSKY: box(x + w - 6, y + 3, 4, 2, c->light); px(x + 6, y + 1, c->light); break;
    case SPOTS: box(x + 3, y + 1, 3, 4, c->extra); break;
    }
    if (sp == CAPYBARA) eye(x + 5, y + 1, INK, shut);
    else if (sp == DOG) { eye(x + 4, y + 3, c->pattern == SPOTS && !shut ? 0xFFFFFF : c->eye, shut); if (!shut) eye(x + 7, y + 2 + 0, c->eye, 0), px(x + 7, y + 3, INK); else px(x + 7, y + 4, INK); }
    else { int e2 = sp == RABBIT ? x + 6 : x + 8, e1 = sp == RABBIT ? x + 3 : x + 4; int ey = y + (sp == FOX ? 2 : 3); eye(e1, ey, c->eye, shut); eye(e2, ey, c->eye2, shut); }
    if (sp == CAT || sp == RABBIT) { int nx = sp == CAT ? x + 6 : x + 5; px(nx, my, 0xF08A94); }
    if ((sp == CAT || sp == RABBIT || sp == FOX) && c->pattern != SIAMESE) on(x + (sp == RABBIT ? 1 : 2), my, 0xF7B0A4);
    if (happy && sp == DOG) { px(x + w - 1, my + 2, 0xF0707E); px(x + w - 1, my + 3, 0xF0707E); }
    lay(a, c->shade);
    if (sp == DOG) { // a hanging ear, over the head
        uint32_t e = c->pattern == MASK || c->pattern == SPOTS ? c->extra : c->shade;
        if (c->pattern == HUSKY) { px(x + 1, y - 2, c->base); box(x + 1, y - 1, 2, 1, c->base); px(x + 6, y - 2, c->base); box(x + 5, y - 1, 2, 1, c->base); lay(a, 0); }
        else { blob(x - 1, y + 1, 3, flat ? 4 : 6, 1, e); lay(a, 0); }
    }
}

static void tail(Art *a, int sp, const Coat *c, int x, int y, int k, int low) { // (x, y): where it leaves the body
    uint32_t t = c->pattern == VAN || c->pattern == SIAMESE || c->pattern == CALICO ? c->extra : c->base;
    if (sp == CAT) {
        if (low) { box(x - 3, y, 5, 2, t); px(x - 4, y - 1 - k, t); px(x - 4, y, t); }
        else { box(x - 1, y - 1, 3, 2, t); box(x - 2, y - 4, 2, 4, t); box(x - 2 - k, y - 7, 2, 3, t); if (k) px(x - 1, y - 5, t); if (c->pattern == TABBY) { px(x - 2, y - 3, c->shade); px(x - 1, y - 3, c->shade); } }
    } else if (sp == DOG) {
        if (low) box(x - 3, y, 5, 2, t);
        else if (c->pattern == MASK || c->pattern == HUSKY) { blob(x - 3 + k, y - 5, 5, 5, 2, c->pattern == HUSKY ? c->light : t); px(x - 1 + k, y - 3, c->shade); box(x - 1, y - 1, 2, 2, t); }
        else { box(x - 1, y - 1, 2, 2, t); box(x - 2 - k, y - 4, 2, 3, t); if (k) px(x - 1, y - 2, t); }
    } else if (sp == FOX) {
        int dy = low ? 0 : -2 - k;
        blob(x - 7, y + dy - 1, 9, 5, 2, c->base); blob(x - 8, y + dy, 4, 3, 1, c->pattern == SOCKS ? c->light : c->base);
    } else if (sp == RABBIT) blob(x - 2, y - 1, 4, 4, 1, c->light);
    lay(a, 0);
}

static void leg(Art *a, const Coat *c, int x, int y, int h, int far) {
    uint32_t f = c->pattern == SOCKS || c->pattern == SIAMESE ? c->extra : c->pattern == TUXEDO || c->pattern == HUSKY ? c->light : far ? c->shade : c->base;
    box(x, y, 2, h, far ? c->shade : c->base);
    box(x, y + h - (c->pattern == SOCKS ? 2 : 1), 2, c->pattern == SOCKS ? 2 : 1, f);
    lay(a, 0);
}

static void coat(const Coat *c, int x, int y, int w, int h) {
    for (int i = 1; i < w - 1; i++) on(x + i, y + h - 1, c->pattern == TUXEDO || c->pattern == HUSKY || c->pattern == SOCKS ? c->light : c->shade);
    if (c->pattern == TABBY) for (int k = 0; k < 3; k++) { on(x + 2 + k * 3, y, c->extra); on(x + 2 + k * 3, y + 1, c->extra); }
    if (c->pattern == CALICO) { for (int j = 0; j < 3; j++) for (int i = 1; i < 5; i++) on(x + i, y + j, 0x4A4658); for (int j = 1; j < 4; j++) for (int i = 6; i < 10; i++) on(x + i, y + j, c->extra); }
    if (c->pattern == SPOTS) { on(x + 2, y + 1, c->extra); on(x + 3, y + 1, c->extra); on(x + 3, y + 2, c->extra); on(x + 6, y + 3, c->extra); on(x + 7, y + 3, c->extra); on(x + 7, y + 4, c->extra); on(x + 5, y, c->extra); }
}

static void beast(Art *a, int sp, const Coat *c, int pose, int f, int blink) {
    const Shape *s = &shapes[sp];
    int bx = 11, by = GROUND - 1 - s->leg - s->bh + 1 - 1, w = s->len, h = s->bh; // the feet end on GROUND - 1, less the outline
    int legy = by + h - 1, ll = s->leg + 1, hx = bx + w - 10 + s->hx + (10 - s->hw), hy = by - s->up;
    int front = bx + w - 3, back = bx + 1;
    int k = f & 1;
    switch (pose) {
    case P_WALK: case P_RUN: {
        static const int st[4] = {1, 0, -1, 0}, lift[4] = {0, 1, 0, 0};
        int g = pose == P_RUN ? 2 : 1, bob = pose == P_RUN ? (f == 1 || f == 3 ? -1 : 0) : 0;
        if (sp == RABBIT) { // it hops
            static const int up[4] = {0, -2, -3, -1}, sp_[4] = {0, 2, 1, -1};
            int u = up[f], q = sp_[f];
            tail(a, sp, c, bx, by + 2 + u, 0, 0);
            leg(a, c, front + 1 + q, legy + u, ll, 1); leg(a, c, back + 1 - q, legy + u, ll, 1);
            blob(bx, by + u, w, h, 2, c->base); coat(c, bx, by + u, w, h); lay(a, 0);
            leg(a, c, front + q, legy + u, ll, 0); leg(a, c, back - q, legy + u, ll, 0);
            head(a, sp, c, hx, hy + u, blink, 0, pose == P_RUN);
            return;
        }
        int o = (f + 2) & 3;
        tail(a, sp, c, bx, by + 1 + bob, k, pose == P_RUN && sp != DOG);
        leg(a, c, front + 1 + st[o] * g - 2, legy, ll - lift[o], 1); leg(a, c, back + 2 + st[f] * g, legy, ll - lift[f], 1);
        blob(bx, by + bob, w, h, 2, c->base); coat(c, bx, by + bob, w, h); lay(a, 0);
        leg(a, c, front + st[f] * g, legy, ll - lift[f], 0); leg(a, c, back + st[o] * g, legy, ll - lift[o], 0);
        head(a, sp, c, hx + (pose == P_RUN), hy + bob + (f & 1), blink, pose == P_RUN, pose == P_RUN);
        return;
    }
    case P_SLEEP: { // curled up, the side going up and down
        int hgt = (sp == CAPYBARA ? 8 : 7) - k, y = GROUND - 1 - hgt;
        blob(bx, y, w + 1, hgt, 3, c->base); coat(c, bx, y, w + 1, hgt); lay(a, 0);
        head(a, sp, c, hx - 1, GROUND - 1 - s->hh, 1, 0, sp == RABBIT);
        if (sp == CAT || sp == FOX) { uint32_t t = c->pattern == VAN || c->pattern == SIAMESE || c->pattern == CALICO ? c->extra : sp == FOX ? c->base : c->shade; blob(bx - 1, GROUND - 4, sp == FOX ? 10 : 9, 3, 1, t); if (sp == FOX) box(bx + 6, GROUND - 4, 2, 3, c->light); lay(a, 0); }
        if (sp == DOG) tail(a, sp, c, bx, GROUND - 3, 0, 1);
        if (sp == RABBIT) { blob(bx - 2, GROUND - 5, 4, 4, 1, c->light); lay(a, 0); }
        return;
    }
    case P_SIT: case P_GROOM: case P_HAPPY: {
        if (sp == CAPYBARA) break;
        int ty = by - 1, sx = bx + 2, sw = 9, sh = GROUND - 1 - ty;
        int hd = pose == P_GROOM ? 2 + k : pose == P_HAPPY ? -k : 0;
        if (sp == RABBIT) tail(a, sp, c, sx - 1, GROUND - 4, 0, 1); else tail(a, sp, c, sx, GROUND - 3, k, sp == CAT || sp == FOX ? 1 : 0);
        blob(sx - 1, GROUND - 7, 8, 6, 2, c->base); blob(sx + 2, ty, sw - 3, sh - 1, 1, c->base);
        if (c->pattern == TABBY) { on(sx, GROUND - 5, c->extra); on(sx + 1, GROUND - 5, c->extra); on(sx, GROUND - 3, c->extra); on(sx + 1, GROUND - 3, c->extra); }
        if (c->pattern == TUXEDO || c->pattern == HUSKY || c->pattern == SOCKS) box(sx + 6, ty + 3, 2, 4, c->light);
        lay(a, 0);
        leg(a, c, sx + 6, GROUND - 5, 4, 0);
        head(a, sp, c, sx + 1 + (pose == P_GROOM), hy - 1 + hd, blink || pose == P_GROOM || (pose == P_HAPPY && sp != DOG), pose == P_HAPPY, 0);
        if (pose == P_GROOM) { box(sx + 8, hy + 6 + k, 3, 4, c->base); box(sx + 8, hy + 5 + k, 3, 2, c->pattern == SOCKS || c->pattern == SIAMESE ? c->extra : c->light); lay(a, c->shade); }
        return;
    }
    case P_STRETCH: { // the front goes down, the back stays up
        tail(a, sp, c, bx, by + 1, k, 0);
        leg(a, c, back, legy, ll, 0); leg(a, c, back + 3, legy, ll, 1);
        blob(bx, by, 7, h, 2, c->base); blob(bx + 3, by + 1, 7, h, 2, c->base); blob(bx + 6, by + 2, 7, h, 2, c->base); lay(a, 0);
        box(bx + w - 2, GROUND - 3, 8 + k, 2, c->base); box(bx + w + 5 + k, GROUND - 3, 1, 2, c->pattern == SOCKS ? c->extra : c->light); lay(a, 0);
        head(a, sp, c, hx, hy + 5, 1, 1, 0);
        return;
    }
    case P_JUMP:
        tail(a, sp, c, bx, by + 1, 1, 0);
        leg(a, c, front + 2, legy - 1, ll, 1); leg(a, c, back - 2, legy, ll, 1);
        blob(bx, by, w, h, 2, c->base); coat(c, bx, by, w, h); lay(a, 0);
        leg(a, c, front + 1, legy, ll, 0); leg(a, c, back - 1, legy, ll, 0);
        head(a, sp, c, hx, hy - 1, 0, 1, 0);
        return;
    }
    int down = pose == P_EAT ? s->up + (sp == CAPYBARA ? 2 : 1) + k : 0, br = pose == P_EAT ? 0 : k; // standing: the chest breathes
    tail(a, sp, c, bx, by + 1, k, 0);
    leg(a, c, front - 1, legy, ll, 1); leg(a, c, back + 2, legy, ll, 1);
    blob(bx, by, w, h, 2, c->base); coat(c, bx, by, w, h); lay(a, 0);
    leg(a, c, front + 1, legy, ll, 0); leg(a, c, back, legy, ll, 0);
    head(a, sp, c, hx + (down ? 1 : 0), hy + down + br, blink, pose == P_HAPPY, 0);
}

static void duck(Art *a, const Coat *c, int pose, int f, int blink) {
    int k = f & 1, sit = pose == P_SLEEP || pose == P_SIT, bx = 12, w = 12, h = 7, by = GROUND - (sit ? 8 : 10) + (pose == P_SLEEP ? k : 0);
    uint32_t orange = 0xF59A2C, hc = c->pattern == MALLARD ? c->extra : c->base;
    static const int st[4] = {1, 0, -1, 0};
    if (!sit) {
        int q = pose == P_WALK || pose == P_RUN ? st[f] : 0, up = pose == P_JUMP;
        box(bx + 4 - q, by + h - 1, 1, 4 - up, orange); box(bx + 4 - q, by + h + 2 - up, 3, 1, orange);
        box(bx + 7 + q, by + h - 1, 1, 4 - up, orange); box(bx + 7 + q, by + h + 2 - up, 3, 1, orange); lay(a, 0);
    }
    blob(bx, by, w, h, 2, c->base); box(bx - 1, by - 1, 3, 3, c->base); px(bx - 2, by - 1, c->pattern == MALLARD ? c->light : c->base);
    for (int i = 2; i < w - 2; i++) on(bx + i, by + h - 1, c->shade);
    if (c->pattern == MALLARD) box(bx + 8, by + 2, 4, 3, 0x8A4A32);
    lay(a, 0);
    int flap = pose == P_JUMP || pose == P_HAPPY || pose == P_RUN;
    if (flap && k) blob(bx + 1, by - 4, 6, 6, 1, c->shade); else blob(bx + 2, by + 2, 7, 4, 1, c->shade);
    if (c->pattern == MALLARD && !(flap && k)) box(bx + 4, by + 4, 3, 1, 0x3C6FD0);
    lay(a, 0);
    int hx = bx + 8, hy = by - 6 + (pose == P_STAND ? k : 0) + ((pose == P_WALK || pose == P_RUN) ? k : 0), shut = blink;
    if (pose == P_EAT) hx += 3, hy = GROUND - 9 + 2 * k;
    if (pose == P_SLEEP) hx -= 3, hy = by - 3, shut = 1;
    if (pose == P_GROOM) hx -= 5, hy = by - 4 + k, shut = 1;
    if (pose != P_SLEEP && pose != P_GROOM) { box(hx + 6, hy + 3, 3, 1, orange); box(hx + 6, hy + 4, 2 + !k, 1, 0xD97C18); }
    else box(hx - 2, hy + 4, 2, 2, orange);
    blob(hx, hy, 7, 7, 2, hc);
    if (c->pattern == MALLARD) box(hx + 1, hy + 6, 5, 1, 0xFFFFFF);
    int ex = pose == P_SLEEP || pose == P_GROOM ? hx + 2 : hx + 4;
    if (shut) box(ex, hy + 3, 2, 1, INK); else { px(ex, hy + 2, INK); px(ex, hy + 3, INK); }
    lay(a, c->shade);
}

static void penguin(Art *a, const Coat *c, int pose, int f, int blink) {
    int k = f & 1;
    uint32_t orange = 0xF5A02E;
    if (pose == P_RUN || pose == P_STRETCH) { // sliding on its belly
        int x = 9, y = GROUND - 9 + (pose == P_STRETCH ? 0 : 0);
        box(x - 2, y + 5, 3, 2, orange); lay(a, 0);
        blob(x, y, 16, 8, 3, c->base); for (int i = 2; i < 15; i++) { on(x + i, y + 6, c->light); on(x + i, y + 7, c->light); } lay(a, 0);
        box(x + 21, y + 2, 2, 1, orange); box(x + 21, y + 3, 1, 1, orange); blob(x + 13, y - 3, 8, 8, 2, c->base); box(x + 17, y, 3, 4, c->light); px(x + 18, y, INK); px(x + 18, y + 1, INK); lay(a, c->shade);
        blob(x + 5 - k, y + 2 - 2 * k, 6, 3, 1, c->shade); lay(a, 0);
        return;
    }
    static const int st[4] = {1, 0, -1, 0};
    int walk = pose == P_WALK, lean = walk ? st[f] : 0, low = pose == P_SLEEP || pose == P_SIT ? 1 : 0;
    int x = 14, y = GROUND - 18 + low, hop = pose == P_JUMP;
    box(x + 1, GROUND - 2 - (walk && f == 1), 4, 1, orange); box(x + 5, GROUND - 2 - (walk && f == 3), 5, 1, orange); lay(a, 0);
    blob(x, y + 6, 10, 10 - low, 2, c->base); blob(x + 4, y + 7, 6, 8 - low, 2, c->light); px(x - 1, y + 14 - low, c->base); lay(a, 0);
    int hx = x + lean + (pose == P_EAT ? 2 : 0), hy = y + (pose == P_EAT ? 3 + 2 * k : pose == P_STAND || pose == P_SLEEP ? k : 0) + (pose == P_SLEEP ? 1 : 0);
    box(hx + 10, hy + 4, 2, 1, orange); box(hx + 10, hy + 5, 1, 1, 0xD97C18);
    blob(hx, hy, 10, 8, 2, c->base); blob(hx + 4, hy + 2, 6, 5, 1, c->light);
    int shut = blink || pose == P_SLEEP || pose == P_GROOM || pose == P_HAPPY;
    if (shut) box(hx + 5, hy + 4, 2, 1, INK); else { px(hx + 6, hy + 3, INK); px(hx + 6, hy + 4, INK); }
    px(hx + 5, hy + 6, 0xF7B0A4);
    lay(a, c->shade);
    int up = (pose == P_HAPPY || hop || pose == P_GROOM) && (k || hop);
    if (up) blob(x - 3, y + 6, 5, 3, 1, c->shade); else blob(x + 1 + lean, y + 8, 3, 6, 1, c->shade);
    lay(a, 0);
}

void art_draw(Art *a, int sp, int coat_, int pose, int f, int blink) {
    memset(a, 0, sizeof *a); clr();
    if (sp < 0 || sp >= SPECIES) sp = CAT;
    if (coat_ < 0 || coat_ >= SPEC[sp].ncoats) coat_ = 0;
    const Coat *c = &SPEC[sp].coats[coat_];
    if (sp == DUCK) duck(a, c, pose, f, blink); else if (sp == PENGUIN) penguin(a, c, pose, f, blink); else beast(a, sp, c, pose, f, blink);
}
