#include "player.h"
#include "collision.h"

/* Fysikkonstanter baserade på klassisk 16-bitars Sonic i fixed-point */
#define ACCEL       jo_float2fixed(0.046875f)
#define DECEL       jo_float2fixed(0.5f)
#define FRICTION    jo_float2fixed(0.046875f)
#define TOP_SPEED   jo_float2fixed(6.0f)
#define GRAVITY     jo_float2fixed(0.21875f)
#define JUMP_FORCE  jo_float2fixed(-6.5f)

static SonicPlayer sonic;
static int sprite_ids[13];

void player_init(void) {
    sonic.x = jo_int2fixed(64);
    sonic.y = jo_int2fixed(100);
    sonic.gsp = 0;
    sonic.xsp = 0;
    sonic.ysp = 0;
    sonic.angle = 0;
    sonic.state = STATE_IDLE;
    sonic.facing_left = false;
    sonic.grounded = false;

    /* Laddar in dina uppladdade sprites (anpassa bredd/höjd efter varje bildruta) */
    sprite_ids[STATE_IDLE]     = jo_sprite_add_tga_tileset(JO_ROOT_DIR, "S_IDLE.TGA", JO_COLOR_Transparent, 32, 40, 4);
    sprite_ids[STATE_WALK]     = jo_sprite_add_tga_tileset(JO_ROOT_DIR, "S_WALK.TGA", JO_COLOR_Transparent, 32, 40, 6);
    sprite_ids[STATE_RUN]      = jo_sprite_add_tga_tileset(JO_ROOT_DIR, "S_RUN.TGA", JO_COLOR_Transparent, 32, 40, 4);
    sprite_ids[STATE_ROLL]     = jo_sprite_add_tga_tileset(JO_ROOT_DIR, "S_ROLL.TGA", JO_COLOR_Transparent, 32, 32, 5);
    sprite_ids[STATE_SPINDASH] = jo_sprite_add_tga_tileset(JO_ROOT_DIR, "S_DASH.TGA", JO_COLOR_Transparent, 32, 32, 6);
    sprite_ids[STATE_CROUCH]   = jo_sprite_add_tga_tileset(JO_ROOT_DIR, "S_DUCK.TGA", JO_COLOR_Transparent, 32, 40, 2);
}

void player_update(void) {
    /* Horisontell styrning (D-pad Vänster / Höger) */
    if (jo_is_pad1_key_pressed(JO_KEY_LEFT)) {
        if (sonic.gsp > 0) {
            sonic.gsp -= DECEL;
            sonic.state = STATE_SKID;
        } else if (sonic.gsp > -TOP_SPEED) {
            sonic.gsp -= ACCEL;
        }
        sonic.facing_left = true;
    } else if (jo_is_pad1_key_pressed(JO_KEY_RIGHT)) {
        if (sonic.gsp < 0) {
            sonic.gsp += DECEL;
            sonic.state = STATE_SKID;
        } else if (sonic.gsp < TOP_SPEED) {
            sonic.gsp += ACCEL;
        }
        sonic.facing_left = false;
    } else {
        /* Friktion när ingen knapp hålls inne */
        if (sonic.gsp > 0) {
            sonic.gsp = (sonic.gsp - FRICTION < 0) ? 0 : sonic.gsp - FRICTION;
        } else if (sonic.gsp < 0) {
            sonic.gsp = (sonic.gsp + FRICTION > 0) ? 0 : sonic.gsp + FRICTION;
        }
    }

    /* Hopp med A, B eller C */
    if (sonic.grounded && (jo_is_pad1_key_down(JO_KEY_A) || jo_is_pad1_key_down(JO_KEY_B) || jo_is_pad1_key_down(JO_KEY_C))) {
        sonic.ysp = JUMP_FORCE;
        sonic.grounded = false;
        sonic.state = STATE_JUMP;
    }

    /* Beräkna rörelse utifrån markvinkel (360-graders momentum) */
    if (sonic.grounded) {
        sonic.xsp = jo_fixed_mult(sonic.gsp, jo_cos(sonic.angle));
        sonic.ysp = jo_fixed_mult(sonic.gsp, -jo_sin(sonic.angle));
    } else {
        sonic.ysp += GRAVITY;
    }

    sonic.x += sonic.xsp;
    sonic.y += sonic.ysp;

    /* Kontrollera markkollision */
    SensorResult floor = collision_check_floor(sonic.x, sonic.y + jo_int2fixed(20));
    if (floor.collided && sonic.ysp >= 0) {
        sonic.y += jo_int2fixed(floor.distance);
        sonic.angle = floor.angle;
        sonic.ysp = 0;
        sonic.grounded = true;
    } else {
        sonic.grounded = false;
    }

    /* Uppdatera animationstillstånd på marken */
    if (sonic.grounded) {
        jo_fixed abs_gsp = JO_ABS(sonic.gsp);
        if (abs_gsp == 0) {
            sonic.state = jo_is_pad1_key_pressed(JO_KEY_DOWN) ? STATE_CROUCH : STATE_IDLE;
        } else if (abs_gsp >= jo_float2fixed(4.5f)) {
            sonic.state = STATE_RUN;
        } else {
            sonic.state = STATE_WALK;
        }
    }
}

void player_draw(int camera_x, int camera_y) {
    int draw_x = jo_fixed2int(sonic.x) - camera_x;
    int draw_y = jo_fixed2int(sonic.y) - camera_y;

    if (sonic.facing_left) {
        jo_sprite_enable_horizontal_flip();
    }
    jo_sprite_draw3D_and_rotate(sprite_ids[sonic.state], draw_x, draw_y, 500, sonic.angle);
    jo_sprite_disable_horizontal_flip();
}
