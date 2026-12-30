#ifndef PLAYER_H
#define PLAYER_H

#include <jo/jo.h>

typedef enum {
    STATE_IDLE,
    STATE_WALK,
    STATE_RUN,
    STATE_PEELOUT,
    STATE_ROLL,
    STATE_SPINDASH,
    STATE_JUMP,
    STATE_CROUCH,
    STATE_SKID,
    STATE_SPRING,
    STATE_PUSH,
    STATE_LEDGE,
    STATE_DEAD
} SonicState;

typedef struct {
    jo_fixed x;
    jo_fixed y;
    jo_fixed gsp;      /* Ground speed */
    jo_fixed xsp;      /* X speed */
    jo_fixed ysp;      /* Y speed */
    unsigned char angle;
    SonicState state;
    bool facing_left;
    bool grounded;
} SonicPlayer;

void player_init(void);
void player_update(void);
void player_draw(int camera_x, int camera_y);
int player_get_x(void);
int player_get_y(void);

#endif
