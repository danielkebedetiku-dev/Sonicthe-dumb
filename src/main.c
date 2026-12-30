#include <jo/jo.h>
#include "collision.h"
#include "player.h"

void my_draw(void) {
    player_update();
    player_draw(0, 0);
}

void jo_main(void) {
    jo_core_init(JO_COLOR_Black);
    collision_init();
    player_init();
    jo_core_add_callback(my_draw);
    jo_core_run();
}
