#ifdef CONFIG_BOARD_EPD_WATCH_V2_4
#include "display.hpp"
#include "io.hpp"
#endif

#ifdef CONFIG_BOARD_NATIVE_SIM
#include "sim_display.hpp"
#include "sim_io.hpp"
#endif

#include <zephyr/kernel.h>

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(main);

int main(void)
{
    LOG_INF("Watch turned on");
    Display disp;

    if (!disp.bootup_check()) {return -1;}

    while(true)
    {
        k_msleep(1000);
        LOG_INF("Watch loop");
        disp.prep_clean_update();
        disp.get_frame_buff()->draw_text("TE:ST", 100, 75, 10, AnchorCenter);
        disp.wake();
        disp.update();
        disp.sleep();
        k_msleep(10000);
    }

    return 0;
}
