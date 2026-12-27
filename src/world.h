// What the pets do and how they are drawn on the strip. Nothing here knows about Windows.
#pragma once
#include "art.h"
#define MAX_PETS 12
#define NAME_LEN 17
enum { A_IDLE, A_WALK, A_RUN, A_SIT, A_SLEEP, A_GROOM, A_STRETCH, A_EAT, A_HAPPY, A_BALL, A_CHASE, A_FLEE, ACTS };
enum { B_NONE, B_HEART, B_Z, B_BANG, B_NOTE };
typedef struct {
    int species, coat;
    uint16_t name[NAME_LEN]; // UTF-16
    float x, y, vy, target, t, anim, rest, kick, blink, bub_t;
    int dir, act, bubble, other, hover;
} Pet;
typedef struct { int on; float x, y, vx, vy, life; } Ball;
typedef struct {
    Pet pet[MAX_PETS]; int n;
    Ball ball; float next_ball;
    float width;    // the strip, in art pixels
    float headroom; // free art pixels over a standing pet; little of it means low jumps
    uint32_t seed;
} World;
typedef struct { uint32_t *px; int w, h; } Canvas;
void world_init(World *w, uint32_t seed);
Pet *world_add(World *w, int species, int coat);
void world_step(World *w, float dt);
void world_ball(World *w);
uint32_t world_look(const World *w, int scale);                    // changes when the picture does
void world_draw(const World *w, Canvas *c, int scale, int ground); // ground: the canvas row under the feet
void art_blit(Canvas *c, const Art *a, int x, int y, int scale, int flip);
