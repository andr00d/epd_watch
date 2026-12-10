#ifndef _SIM_IO_HPP_
#define _SIM_IO_HPP_

#include "events.hpp"

#include <cstdint>
#include <zephyr/drivers/rtc.h>

class IO 
{
public:
    IO();
    bool bootup_check();

    Event wait_for_event();
    Event wait_For_event_ms(uint16_t ms, bool finish_timeout);
    bool buffer_has_ev();

	bool get_datetime(rtc_time* datetime);
	bool set_datetime(const rtc_time datetime);

    bool get_time_str(char (*buffer)[6]);
    bool get_dow_str(char (*buffer)[4]);
    bool get_date_str(char (*buffer)[7]);

private:
    void add_minute();

    struct rtc_time rtc_datetime;
};

#endif