#include <stdio.h>
#include <time.h>
#include <math.h>

#include "lvgl/lvgl.h"

#include "co5300_spidev.h"


static lv_display_t * display;


unsigned int millis() {
    struct timespec _t;
    clock_gettime(CLOCK_REALTIME, &_t);
    return (unsigned int)(_t.tv_sec*1000 + lround(_t.tv_nsec/1e6));
}

void init_display (void)
{
    lv_init();
    lv_tick_set_cb(&millis);
    display = co5300_display_create(0, 0, 466, 466);
}

void create_spinner (void)
{
    lv_obj_t * spinner = lv_spinner_create(lv_screen_active());
    lv_obj_set_size(spinner, 100, 100);
    lv_obj_center(spinner);
    lv_spinner_set_anim_params(spinner, 10000, 200);
}


int main (void)
{
    printf("Initializing display\n");
    init_display();
    printf("Creating spinner\n");
    create_spinner();
    while (1)
    {
        lv_timer_handler();
    }

    return 0;
}