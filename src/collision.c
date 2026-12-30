#include "collision.h"
#include "level_auto.h"

void collision_init(void) {
    /* Banans data laddas direkt från level_auto.h */
}

SensorResult collision_check_floor(jo_fixed x, jo_fixed y) {
    SensorResult res = { 0, 0, false };
    int px = jo_fixed2int(x);
    int py = jo_fixed2int(y);

    int tile_x = px / TILE_SIZE;
    int tile_y = py / TILE_SIZE;

#if LEVEL_HAS_MAP
    if (tile_x < 0 || tile_x >= MAP_COLS || tile_y < 0 || tile_y >= MAP_ROWS) {
        return res;
    }

    unsigned short tile_id = auto_level_grid[tile_y][tile_x];
    if (tile_id == 0) return res;

    int local_x = px % TILE_SIZE;
    if (local_x < 0) local_x += TILE_SIZE;

    unsigned char surface_height = auto_tile_heights[tile_id][local_x];
    if (surface_height > 0) {
        int floor_y = (tile_y * TILE_SIZE) + (TILE_SIZE - surface_height);
        res.distance = floor_y - py;
        res.angle = auto_tile_angles[tile_id];
        res.collided = (res.distance <= 0 && res.distance >= -16);
    }
#else
    /* Reservmark om ingen karta hittades */
    if (py >= 180) {
        res.distance = 180 - py;
        res.angle = 0;
        res.collided = true;
    }
#endif

    return res;
}
