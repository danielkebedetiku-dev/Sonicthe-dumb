#include <jo/jo.h>
#include "collision.h"
#include "player.h"
#include "level_auto.h"

static int first_map_tile = 0;
static int cam_x = 0;
static int cam_y = 0;

void update_camera(void) {
    int target_x = player_get_x() - 160; /* Centrera Sonic horisontellt (320/2) */
    int target_y = player_get_y() - 112; /* Centrera Sonic vertikalt (224/2) */

    /* Mjuk kameraföljning */
    cam_x += (target_x - cam_x) / 4;
    cam_y += (target_y - cam_y) / 4;

#if LEVEL_HAS_MAP
    int max_cam_x = (MAP_COLS * TILE_SIZE) - 320;
    int max_cam_y = (MAP_ROWS * TILE_SIZE) - 224;
    if (cam_x < 0) cam_x = 0;
    if (cam_y < 0) cam_y = 0;
    if (max_cam_x > 0 && cam_x > max_cam_x) cam_x = max_cam_x;
    if (max_cam_y > 0 && cam_y > max_cam_y) cam_y = max_cam_y;
#endif
}

void draw_level(void) {
#if LEVEL_HAS_MAP
    int start_col = cam_x / TILE_SIZE;
    int end_col   = start_col + (320 / TILE_SIZE) + 2;
    int start_row = cam_y / TILE_SIZE;
    int end_row   = start_row + (224 / TILE_SIZE) + 2;

    if (start_col < 0) start_col = 0;
    if (start_row < 0) start_row = 0;
    if (end_col > MAP_COLS) end_col = MAP_COLS;
    if (end_row > MAP_ROWS) end_row = MAP_ROWS;

    for (int r = start_row; r < end_row; r++) {
        for (int c = start_col; c < end_col; c++) {
            unsigned short tile_id = auto_level_grid[r][c];
            if (tile_id > 0) {
                /* Jo Engine utgår från skärmens mitt (0,0), därav -160 och -112 */
                int screen_x = (c * TILE_SIZE) - cam_x - 160 + 8;
                int screen_y = (r * TILE_SIZE) - cam_y - 112 + 8;
                jo_sprite_draw3D(first_map_tile + tile_id, screen_x, screen_y, 520);
            }
        }
    }
#endif
}

void my_draw(void) {
    player_update();
    update_camera();
    draw_level();
    player_draw(cam_x + 160, cam_y + 112);
}

void jo_main(void) {
    jo_core_init(JO_COLOR_Black);
    collision_init();

#if LEVEL_HAS_MAP
    first_map_tile = jo_sprite_add_tga_tileset(JO_ROOT_DIR, "TILESET.TGA", JO_COLOR_Transparent, TILE_SIZE, TILE_SIZE, NUM_UNIQUE_TILES);
#endif

    player_init();
    jo_core_add_callback(my_draw);
    jo_core_run();
}
