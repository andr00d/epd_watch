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
    IO io;

    if (!io.bootup_check()) {return -1;}
    if (!disp.bootup_check()) {return -1;}
    LOG_INF("Watch bootup finished");

    while(true)
    {
        Event ev = io.wait_for_event();
        LOG_INF("Received ev: %i", ev);
        if (ev != EvMinute) {continue;}
        
        char time_buff[6] = {0x0};
        io.get_time_str(&time_buff);
        LOG_INF("Time: %s", time_buff);
        disp.get_frame_buff()->draw_text(time_buff, 100, 75, 10, AnchorCenter);
        
        disp.wake();
        disp.update();
        disp.sleep();
    }

    return 0;
}
