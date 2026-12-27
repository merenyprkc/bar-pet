#include "world.h"
#include <math.h>
#include <string.h>

static uint32_t rnd(World *w) { uint32_t s = w->seed; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return w->seed = s; }
static float rf(World *w, float a, float b) { return a + (b - a) * (rnd(w) % 10000) / 10000.0f; }
#define HALF 12.0f

typedef struct { float walk, run, jump; int w[A_HAPPY + 1]; } Nature;
//                                       walk run jump   idle walk run sit sleep groom stretch eat happy
static const Nature nature[SPECIES] = {
    [CAT] = {11, 38, 62, {14, 26, 8, 14, 12, 14, 6, 6, 0}}, [DOG] = {14, 42, 56, {14, 32, 16, 12, 7, 3, 5, 8, 3}},
    [FOX] = {13, 40, 60, {14, 30, 12, 12, 10, 7, 6, 8, 0}}, [RABBIT] = {15, 40, 54, {18, 32, 12, 10, 8, 10, 2, 14, 0}},
    [DUCK] = {9, 24, 44, {16, 36, 8, 10, 8, 10, 0, 14, 4}}, [PENGUIN] = {8, 32, 40, {18, 36, 14, 0, 9, 4, 4, 6, 9}},
    [CAPYBARA] = {7, 22, 34, {34, 26, 2, 0, 20, 0, 0, 18, 0}}};

void world_init(World *w, uint32_t seed) { memset(w, 0, sizeof *w); w->seed = seed ? seed : 1; w->width = 400; w->headroom = 40; w->next_ball = 60; }

static void begin(World *w, Pet *p, int act) {
    p->act = act; p->anim = 0; p->other = -1;
    if (act != A_SLEEP && p->bubble == B_Z) p->bubble = B_NONE;
    switch (act) {
    case A_IDLE: p->t = rf(w, 1.5f, 5); if (rnd(w) % 3 == 0) p->dir = -p->dir; break;
    case A_WALK: case A_RUN: {
        float reach = act == A_RUN ? rf(w, 60, 190) : rf(w, 25, 130), lo = HALF, hi = w->width - HALF;
        int d = rnd(w) % 100 < 62 ? p->dir : -p->dir;
        p->target = p->x + d * reach;
        if (p->target < lo || p->target > hi) p->target = p->x - d * reach;
        if (p->target < lo) p->target = lo;
        if (p->target > hi) p->target = hi;
        p->t = 60; break; }
    case A_SIT: p->t = rf(w, 4, 12); break;
    case A_SLEEP: p->t = rf(w, 12, 30); break;
    case A_GROOM: p->t = rf(w, 3, 6); break;
    case A_STRETCH: p->t = rf(w, 1.6f, 2.6f); break;
    case A_EAT: p->t = rf(w, 4, 8); break;
    case A_HAPPY: p->t = rf(w, 1.5f, 3); break;
    case A_BALL: p->t = 20; break;
    case A_CHASE: case A_FLEE: p->t = rf(w, 4, 7); break;
    }
}
static void bubble(Pet *p, int b, float t) { p->bubble = b; p->bub_t = t; }
static void hop(World *w, Pet *p) { // no higher than the room over the pet
    float v = nature[p->species].jump, most = sqrtf(2 * 190 * (w->headroom > 2 ? w->headroom : 2));
    if (p->y <= 0 && p->vy <= 0) p->vy = v < most ? v : most;
}
Pet *world_add(World *w, int species, int coat) {
    if (w->n == MAX_PETS) return 0;
    Pet *p = &w->pet[w->n++];
    memset(p, 0, sizeof *p);
    p->species = species; p->coat = coat; p->dir = rnd(w) & 1 ? 1 : -1; p->x = rf(w, HALF, w->width - HALF); p->blink = rf(w, 1, 5);
    p->rest = rf(w, 10, 30);
    begin(w, p, A_IDLE);
    return p;
}
void world_ball(World *w) {
    int d = rnd(w) & 1;
    w->ball = (Ball){1, d ? 6 : w->width - 6, 14 < w->headroom + 14 ? 12 : 6, (d ? 1 : -1) * rf(w, 50, 90), 20, 26};
    w->next_ball = rf(w, 150, 360);
    int first = w->n ? (int)(rnd(w) % w->n) : 0, players = 0;
    for (int i = 0; i < w->n && players < 3; i++) { // up to three come running, a sleeper now and then
        Pet *p = &w->pet[(first + i) % w->n];
        if (p->act == A_SLEEP && rnd(w) % 3) continue;
        if (p->species == CAPYBARA && rnd(w) % 4) continue; // not worth getting up for
        begin(w, p, A_BALL); bubble(p, B_BANG, 0.9f); p->kick = 0; players++;
    }
}

static void choose(World *w, Pet *p) {
    const int *q = nature[p->species].w;
    if (p->act == A_SLEEP && (p->species == CAT || p->species == DOG || p->species == FOX || p->species == RABBIT)) { begin(w, p, A_STRETCH); return; }
    if (p->act == A_WALK || p->act == A_RUN) { if (rnd(w) % 3) { begin(w, p, A_IDLE); return; } }
    int sum = 0, act = 0;
    for (int i = 0; i <= A_HAPPY; i++) sum += i == p->act ? 0 : q[i];
    int r = rnd(w) % sum;
    for (act = 0; act <= A_HAPPY; act++) { int v = act == p->act ? 0 : q[act]; if (r < v) break; r -= v; }
    begin(w, p, act);
    if (act == A_HAPPY) { bubble(p, B_NOTE, 1.5f); hop(w, p); }
}
static int go(World *w, Pet *p, float to, float speed, float dt) { // true on arrival
    float d = to - p->x, s = speed * dt;
    if (fabsf(d) > 0.5f) p->dir = d > 0 ? 1 : -1;
    if (fabsf(d) <= s) { p->x = to; return 1; }
    p->x += d > 0 ? s : -s;
    return 0;
}
static int busy(const Pet *p) { return p->act == A_SLEEP || p->act >= A_BALL; }

void world_step(World *w, float dt) {
    Ball *b = &w->ball;
    if (b->on) {
        b->vy -= 160 * dt; b->x += b->vx * dt; b->y += b->vy * dt; b->life -= dt;
        if (b->y < 0) { b->y = 0; b->vy = b->vy < -14 ? -b->vy * 0.6f : 0; b->vx *= 0.86f; }
        if (b->y == 0) b->vx *= 1 - 0.7f * dt;
        if (b->x < 3) { b->x = 3; b->vx = fabsf(b->vx); }
        if (b->x > w->width - 3) { b->x = w->width - 3; b->vx = -fabsf(b->vx); }
        if (b->life <= 0) b->on = 0;
    } else if (w->n && (w->next_ball -= dt) <= 0) world_ball(w);
    for (int i = 0; i < w->n; i++) {
        Pet *p = &w->pet[i];
        const Nature *na = &nature[p->species];
        p->anim += dt; p->rest -= dt; p->kick -= dt; p->t -= dt;
        if ((p->blink -= dt) < -0.15f) p->blink = rf(w, 2, 6);
        if (p->bubble && (p->bub_t -= dt) <= 0) p->bubble = B_NONE;
        if (p->y > 0 || p->vy > 0) { p->vy -= 190 * dt; p->y += p->vy * dt; if (p->y <= 0) p->y = p->vy = 0; }
        if (p->hover == 1 && !busy(p)) { p->hover = 2; begin(w, p, A_HAPPY); bubble(p, B_HEART, 1.6f); } // the pointer came by
        if (p->hover && p->act == A_HAPPY) p->t = 0.5f;
        switch (p->act) {
        case A_WALK: if (go(w, p, p->target, na->walk, dt)) p->t = 0; break;
        case A_RUN: if (go(w, p, p->target, na->run, dt)) p->t = 0; else if (p->species != PENGUIN && rnd(w) % 90 == 0) hop(w, p); break;
        case A_SLEEP: if (!p->bubble) bubble(p, B_Z, 3); break;
        case A_BALL:
            if (!b->on) { begin(w, p, A_HAPPY); bubble(p, B_HEART, 1.5f); break; }
            if (go(w, p, b->x - (b->x > p->x ? 7 : -7), na->run, dt) || fabsf(b->x - p->x) < 8) {
                if (b->y < 10 && p->kick <= 0) { // a kick
                    int d = b->x > p->x ? 1 : -1; if (b->x < 30) d = 1; if (b->x > w->width - 30) d = -1;
                    b->vx = d * rf(w, 45, 105); b->vy = w->headroom > 8 ? rf(w, 25, 65) : rf(w, 10, 30); p->kick = rf(w, 0.7f, 1.6f); hop(w, p);
                }
            }
            break;
        case A_CHASE: case A_FLEE: {
            Pet *o = p->other >= 0 && p->other < w->n ? &w->pet[p->other] : 0;
            if (!o || (o->act != A_CHASE && o->act != A_FLEE)) { p->t = 0; break; }
            if (p->act == A_FLEE) { if (go(w, p, p->target, na->run, dt)) { p->target = p->target > w->width / 2 ? rf(w, HALF, w->width * 0.4f) : rf(w, w->width * 0.6f, w->width - HALF); hop(w, p); } }
            else if (fabsf(o->x - p->x) > 20) go(w, p, o->x, na->run * 1.08f, dt);
            break; }
        }
        if (p->x < HALF) p->x = HALF;
        if (p->x > w->width - HALF) p->x = w->width - HALF;
        // two that meet: a hello, or a game of tag
        if (!busy(p) && p->rest <= 0) for (int j = 0; j < w->n; j++) {
            Pet *o = &w->pet[j];
            if (j == i || busy(o) || o->rest > 0 || fabsf(o->x - p->x) > 26 || fabsf(o->x - p->x) < 12) continue;
            p->rest = rf(w, 30, 80); o->rest = rf(w, 30, 80);
            if (rnd(w) % 5 < 2 && p->species != CAPYBARA && o->species != CAPYBARA) {
                begin(w, p, A_CHASE); begin(w, o, A_FLEE); o->t = p->t + 0.3f; p->other = j; o->other = i;
                o->target = o->x > w->width / 2 ? rf(w, HALF, w->width * 0.4f) : rf(w, w->width * 0.6f, w->width - HALF);
                bubble(o, B_BANG, 0.8f);
            } else {
                begin(w, p, A_HAPPY); begin(w, o, A_HAPPY); p->dir = o->x > p->x ? 1 : -1; o->dir = -p->dir;
                bubble(p, B_HEART, 2); bubble(o, B_HEART, 2);
            }
            break;
        }
        if (p->t <= 0 && p->y <= 0) choose(w, p);
    }
}

// ---- drawing
typedef struct { int pose, frame, blink; } Look;
static Look look(const Pet *p, const Ball *b) {
    Look l = {P_STAND, 0, p->blink < 0};
    float fps = 1.4f;
    int moving = p->act == A_BALL || p->act == A_FLEE || p->act == A_CHASE;
    (void)b;
    switch (p->act) {
    case A_WALK: l.pose = P_WALK; fps = 7; break;
    case A_RUN: case A_BALL: case A_CHASE: case A_FLEE: l.pose = P_RUN; fps = 11; break;
    case A_SIT: l.pose = P_SIT; fps = 1.2f; break;
    case A_SLEEP: l.pose = P_SLEEP; fps = 0.8f; break;
    case A_GROOM: l.pose = P_GROOM; fps = 4; break;
    case A_STRETCH: l.pose = P_STRETCH; fps = 1.5f; break;
    case A_EAT: l.pose = P_EAT; fps = 3; break;
    case A_HAPPY: l.pose = P_HAPPY; fps = 4; break;
    }
    if (moving && p->act == A_BALL && p->species != PENGUIN && b->on && fabsf(b->x - p->x) < 8 && fabsf(b->vx) < 6) l.pose = P_STAND;
    if (p->y > 0 && p->act != A_SLEEP && !(p->species == PENGUIN && l.pose == P_RUN)) l.pose = P_JUMP;
    l.frame = (int)(p->anim * fps) % art_frames(l.pose);
    return l;
}
static void put(Canvas *c, int x, int y, int s, uint32_t col) {
    for (int j = y < 0 ? 0 : y; j < y + s && j < c->h; j++) for (int i = x < 0 ? 0 : x; i < x + s && i < c->w; i++) c->px[j * c->w + i] = col;
}
void art_blit(Canvas *c, const Art *a, int x, int y, int s, int flip) {
    for (int j = 0; j < CH; j++) for (int i = 0; i < CW; i++) { uint32_t q = a->px[j][flip ? CW - 1 - i : i]; if (q) put(c, x + i * s, y + j * s, s, q); }
}
static void stamp(Canvas *c, const char *const *rows, int n, int x, int y, int s, uint32_t a, uint32_t b, int flip) {
    for (int j = 0; j < n; j++) { int len = (int)strlen(rows[j]); for (int i = 0; i < len; i++) {
        char k = rows[j][flip ? len - 1 - i : i]; uint32_t q = k == '#' ? 0xFF2A2130 : k == 'a' ? a : k == 'b' ? b : k == 'w' ? 0xFFFFFFFF : 0;
        if (q) put(c, x + i * s, y + j * s, s, q); } }
}
static const char *const HEART[] = {" ## ## ", "#aa#aa#", "#awaaa#", "#aaaaa#", " #aaa# ", "  #a#  ", "   #   "};
static const char *const ZED[] = {"######", "#wwww#", "####w#", " #w## ", "#w####", "#wwww#", "######"};
static const char *const BANG[] = {"####", "#aa#", "#aa#", "#aa#", "####", "#aa#", "####"};
static const char *const NOTE[] = {"  #####", "  #aaa#", "  #a#a#", " ##a#a#", "#aa#aa#", "#aa#aa#", " ## ## "};
static const char *const BALLS[2][7] = {{"  ###  ", " #aaw# ", "#aaaww#", "#aaaaa#", "#bbaaa#", " #bba# ", "  ###  "}, {"  ###  ", " #baa# ", "#bbaaa#", "#aaaaa#", "#aaaww#", " #aaw# ", "  ###  "}};
static const char *const FISH[] = {"#  ### ", "a##aaa#", "aaaaa#a", "a##aaa#", "#  ### "};
static const char *const BONE[] = {"##   ##", "#w###w#", "#wwwww#", "#w###w#", "##   ##"};
static const char *const CARROT[] = {"     # ", "#### bb", "#aaaabb", "#### bb", "     # "};
static const char *const BREAD[] = {" ##### ", "#aaaaa#", "#abbba#", " #aaa# ", "  ###  "};
static const char *const MELON[] = {"#######", "#aaaaa#", "#a#a#a#", " #bbb# ", "  ###  "};

uint32_t world_look(const World *w, int s) {
    uint32_t h = 2166136261u;
#define MIX(v) (h = (h ^ (uint32_t)(v)) * 16777619u)
    for (int i = 0; i < w->n; i++) {
        const Pet *p = &w->pet[i]; Look l = look(p, &w->ball);
        MIX((int)(p->x * s)); MIX((int)(p->y * s)); MIX(l.pose * 64 + l.frame * 8 + l.blink * 2 + (p->dir > 0)); MIX(p->species * 16 + p->coat); MIX(p->bubble * 8 + (p->hover != 0)); MIX(p->act);
        if (p->bubble) MIX((int)(p->bub_t * 5));
    }
    if (w->ball.on) { MIX((int)(w->ball.x * s)); MIX((int)(w->ball.y * s)); }
    return h;
}
void world_draw(const World *w, Canvas *c, int s, int ground) {
    for (int i = 0; i < w->n; i++) {
        const Pet *p = &w->pet[i]; Look l = look(p, &w->ball); Art a;
        art_draw(&a, p->species, p->coat, l.pose, l.frame, l.blink);
        int x = (int)(p->x * s), y = (int)(p->y * s);
        art_blit(c, &a, x - CW * s / 2, ground - (CH - 1) * s - y, s, p->dir < 0);
        if (p->act == A_EAT) {
            int fx = x + (p->dir > 0 ? 9 * s : -16 * s), fy = ground - 5 * s;
            switch (p->species) {
            case CAT: case PENGUIN: stamp(c, FISH, 5, fx, fy, s, 0xFF7FB4D8, 0, p->dir < 0); break;
            case DOG: case FOX: stamp(c, BONE, 5, fx, fy, s, 0, 0, 0); break;
            case RABBIT: stamp(c, CARROT, 5, fx, fy, s, 0xFFF58A32, 0xFF5BB04C, p->dir < 0); break;
            case DUCK: stamp(c, BREAD, 5, fx, fy, s, 0xFFC98544, 0xFFF3D6A2, 0); break;
            default: stamp(c, MELON, 5, fx, fy, s, 0xFFEF5B62, 0xFF58B368, 0);
            }
        }
        if (p->bubble) {
            int rise = p->bubble == B_Z ? (int)((3 - p->bub_t) * 2.5f) : (int)(p->bub_t * 4) & 1;
            int bx = x + p->dir * 6 * s - 3 * s, by = ground - (p->act == A_SLEEP ? 22 : 30) * s - y - rise * s;
            if (by < 0) { by = 0; if (p->act != A_SLEEP || ground < 22 * s) bx += p->dir * 12 * s; } // no room overhead: beside the head
            if (p->bubble == B_HEART) stamp(c, HEART, 7, bx, by, s, 0xFFF0566E, 0, 0);
            if (p->bubble == B_Z) stamp(c, ZED, 7, bx, by, s, 0, 0, 0);
            if (p->bubble == B_BANG) stamp(c, BANG, 7, bx, by, s, 0xFFFFD34D, 0, 0);
            if (p->bubble == B_NOTE) stamp(c, NOTE, 7, bx, by, s, 0xFF8FD6F2, 0, 0);
        }
    }
    if (w->ball.on && (w->ball.life > 2 || (int)(w->ball.life * 8) & 1)) {
        int f = ((int)w->ball.x / 6) & 1;
        stamp(c, BALLS[f], 7, (int)(w->ball.x * s) - 3 * s, ground - 7 * s - (int)(w->ball.y * s), s, 0xFFE8505B, 0xFFB9323F, 0);
    }
}
