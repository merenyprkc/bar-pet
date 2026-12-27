// The pets' pixel art. Everything is drawn from code: no image files.
#pragma once
#include <stdint.h>
#define CW 40 // the canvas of one pet, in art pixels
#define CH 32
#define GROUND 31 // the row under the feet
enum { CAT, DOG, FOX, RABBIT, DUCK, PENGUIN, CAPYBARA, SPECIES };
enum { P_STAND, P_WALK, P_RUN, P_SIT, P_SLEEP, P_GROOM, P_STRETCH, P_EAT, P_JUMP, P_HAPPY, POSES };
typedef struct { const char *name; uint32_t base, shade, light, extra, eye, eye2; int pattern; } Coat;
typedef struct { const char *name; const Coat *coats; int ncoats; } Species;
extern const Species SPEC[SPECIES];
typedef struct { uint32_t px[CH][CW]; } Art; // 0xAARRGGBB, facing right
void art_draw(Art *a, int species, int coat, int pose, int frame, int blink);
int art_frames(int pose);
