#include "player.h"
#include "collision.h"
#include "sprites_auto.h"

/* Fysikkonstanter i fixed-point för Sega Saturn */
#define ACCEL       jo_float2fixed(0.046875f)
#define DECEL       jo_float2fixed(0.5f)
#define FRICTION    jo_float2fixed(0.046875f)
#define TOP_SPEED   jo_float2fixed(6.0f)
#define PEEL_SPEED  jo_float2fixed(10.0f)
#define GRAVITY     jo_float2fixed(0.21875f)
#define JUMP_FORCE  jo_float2fixed(-6.5f)

static SonicPlayer sonic;
static int anim_ids[13];
static jo_fixed spindash_rev = 0;

static int load_anim(const char *filename, int frame_count, int speed) {
    int first_tile = jo_sprite_add_tga_tileset(JO_ROOT_DIR, filename, JO_COLOR_Transparent, SONIC_FRAME_W, SONIC_FRAME_H, frame_count);
    return jo_create_sprite_anim(first_tile, frame_count, speed);
}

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

    /* Laddar in varje rutblocks-TGA med exakt antal rutor från convert_assets.py */
    anim_ids[STATE_IDLE]     = load_anim(SPRITE_IDLE_FILE,     SPRITE_IDLE_FRAMES,     8);
    anim_ids[STATE_WALK]     = load_anim(SPRITE_WALK_FILE,     SPRITE_WALK_FRAMES,     5);
    anim_ids[STATE_RUN]      = load_anim(SPRITE_RUN_FILE,      SPRITE_RUN_FRAMES,      3);
    anim_ids[STATE_PEELOUT]  = load_anim(SPRITE_PEELOUT_FILE,  SPRITE_PEELOUT_FRAMES,  2);
    anim_ids[STATE_ROLL]     = load_anim(SPRITE_ROLL_FILE,     SPRITE_ROLL_FRAMES,     3);
    anim_ids[STATE_SPINDASH] = load_anim(SPRITE_SPINDASH_FILE, SPRITE_SPINDASH_FRAMES, 2);
    anim_ids[STATE_JUMP]     = anim_ids[STATE_ROLL];
    anim_ids[STATE_CROUCH]   = load_anim(SPRITE_CROUCH_FILE,   SPRITE_CROUCH_FRAMES,   6);
    anim_ids[STATE_SKID]     = load_anim(SPRITE_SKID_FILE,     SPRITE_SKID_FRAMES,     4);
    anim_ids[STATE_SPRING]   = load_anim(SPRITE_SPRING_FILE,   SPRITE_SPRING_FRAMES,   5);
    anim_ids[STATE_PUSH]     = load_anim(SPRITE_PUSH_FILE,     SPRITE_PUSH_FRAMES,     6);
    anim_ids[STATE_LEDGE]    = load_anim(SPRITE_LEDGE_FILE,    SPRITE_LEDGE_FRAMES,    6);
    anim_ids[STATE_DEAD]     = load_anim(SPRITE_DEAD_FILE,     SPRITE_DEAD_FRAMES,     8);

    for (int i = 0; i < 13; i++) {
        jo_start_sprite_anim_loop(anim_ids[i]);
    }
}

void player_update(void) {
    bool jump_pressed = jo_is_pad1_key_down(JO_KEY_A) || jo_is_pad1_key_down(JO_KEY_B) || jo_is_pad1_key_down(JO_KEY_C);

    /* Spindash-hantering när Sonic hukar */
    if (sonic.grounded && sonic.state == STATE_CROUCH && jump_pressed) {
        sonic.state = STATE_SPINDASH;
        spindash_rev = jo_float2fixed(8.0f);
        return;
    }

    if (sonic.state == STATE_SPINDASH) {
        if (jo_is_pad1_key_pressed(JO_KEY_DOWN)) {
            if (jump_pressed && spindash_rev < jo_float2fixed(12.0f)) {
                spindash_rev += jo_float2fixed(2.0f);
            }
            return;
        } else {
            /* Släpp iväg Spindash */
            sonic.gsp = sonic.facing_left ? -spindash_rev : spindash_rev;
            sonic.state = STATE_ROLL;
            spindash_rev = 0;
        }
    }

    /* Horisontell styrning */
    if (jo_is_pad1_key_pressed(JO_KEY_LEFT)) {
        if (sonic.gsp > 0) {
            sonic.gsp -= DECEL;
            if (sonic.grounded) sonic.state = STATE_SKID;
        } else if (sonic.gsp > -TOP_SPEED) {
            sonic.gsp -= ACCEL;
        }
        sonic.facing_left = true;
    } else if (jo_is_pad1_key_pressed(JO_KEY_RIGHT)) {
        if (sonic.gsp < 0) {
            sonic.gsp += DECEL;
            if (sonic.grounded) sonic.state = STATE_SKID;
        } else if (sonic.gsp < TOP_SPEED) {
            sonic.gsp += ACCEL;
        }
        sonic.facing_left = false;
    } else {
        /* Friktion */
        if (sonic.gsp > 0) {
            sonic.gsp = (sonic.gsp - FRICTION < 0) ? 0 : sonic.gsp - FRICTION;
        } else if (sonic.gsp < 0) {
            sonic.gsp = (sonic.gsp + FRICTION > 0) ? 0 : sonic.gsp + FRICTION;
        }
    }

    /* Hopp */
    if (sonic.grounded && sonic.state != STATE_CROUCH && jump_pressed) {
        sonic.ysp = JUMP_FORCE;
        sonic.grounded = false;
        sonic.state = STATE_JUMP;
    }

    /* Rörelse längs markvinkeln eller i luften */
    if (sonic.grounded) {
        sonic.xsp = jo_fixed_mult(sonic.gsp, jo_cos(sonic.angle));
        sonic.ysp = jo_fixed_mult(sonic.gsp, -jo_sin(sonic.angle));
    } else {
        sonic.ysp += GRAVITY;
    }

    sonic.x += sonic.xsp;
    sonic.y += sonic.ysp;

    /* Kontrollera markkollision */
    SensorResult floor = collision_check_floor(sonic.x, sonic.y + jo_int2fixed(24));
    if (floor.collided && sonic.ysp >= 0) {
        sonic.y += jo_int2fixed(floor.distance);
        sonic.angle = floor.angle;
        sonic.ysp = 0;
        sonic.grounded = true;
    } else {
        sonic.grounded = false;
    }

    /* Välj rätt rutblocks-animation efter hastighet och tillstånd */
    if (sonic.grounded && sonic.state != STATE_ROLL) {
        jo_fixed abs_gsp = JO_ABS(sonic.gsp);
        if (abs_gsp == 0) {
            sonic.state = jo_is_pad1_key_pressed(JO_KEY_DOWN) ? STATE_CROUCH : STATE_IDLE;
        } else if (abs_gsp >= PEEL_SPEED) {
            sonic.state = STATE_PEELOUT;
        } else if (abs_gsp >= jo_float2fixed(4.5f)) {
            sonic.state = STATE_RUN;
        } else if (sonic.state != STATE_SKID) {
            sonic.state = STATE_WALK;
        }
    }
}

void player_draw(int camera_x, int camera_y) {
    int draw_x = jo_fixed2int(sonic.x) - camera_x;
    int draw_y = jo_fixed2int(sonic.y) - camera_y;
    int current_sprite = jo_get_sprite_anim_frame(anim_ids[sonic.state]);

    if (sonic.facing_left) {
        jo_sprite_enable_horizontal_flip();
    }
    jo_sprite_draw3D_and_rotate(current_sprite, draw_x, draw_y, 500, sonic.angle);
    jo_sprite_disable_horizontal_flip();
}

int player_get_x(void) {
    return jo_fixed2int(sonic.x);
}

int player_get_y(void) {
    return jo_fixed2int(sonic.y);
}
