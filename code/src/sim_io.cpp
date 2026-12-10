#include "sim_io.hpp"
#include "events.hpp"

#include <cstdio>
#include <nsi_main.h>

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(io);

K_MSGQ_DEFINE(evt_msgq, sizeof(Event), 16, 1);

IO::IO()
{
    struct rtc_time start_time = {.tm_mday = 1, .tm_mon  = 0,
                                  .tm_year = 127, .tm_wday = 5,};
    rtc_datetime = start_time;
}

bool IO::bootup_check()
{
	return true;
}

/////////////////////////////////////////////////

Event IO::wait_for_event()
{
    Event evt = EvNone;
    char input;

    fflush(stdout);

    while (true)
    {
        printf("Enter choice (1=minute, 2=alarm, 3=Up, 4=Mid, 5=Down, q=exit): ");
        if (scanf("%c", &input) == 1) 
        {
            switch (input) 
            {
                case '1':
                    evt = EvMinute;
                    add_minute();
                    break;
                case '2':
                    evt = EvAlarm;
                    break;
                case '3':
                    evt = EvBtnUp;
                    break;
                case '4':
                    evt = EvBtnMid;
                    break;
                case '5':
                    evt = EvBtnDown;
                    break;
                case 'q':
                case 'Q':
                    // There's definitely a better way of doing this
                    nsi_exit(0);
                    break;
                default:
                    evt = EvNone;
                    break;
            }
        }
        while ( (input = getchar()) != '\n' && input != EOF ) { }
        if (evt != EvNone) {break;}
    }
    
    LOG_DBG("Received event: %i", evt);
    return evt;
}

Event IO::wait_For_event_ms(uint16_t ms, bool finish_timeout)
{
    return wait_for_event();
}

bool IO::buffer_has_ev()
{
    return k_msgq_num_used_get(&evt_msgq) > 0;
}

bool IO::get_datetime(rtc_time* datetime)
{
    memcpy(datetime, &rtc_datetime, sizeof(struct rtc_time));
    return true;
}

bool IO::set_datetime(const rtc_time datetime)
{
    // TODO: improve date validity check
    if (datetime.tm_sec  < 0 || datetime.tm_sec  > 59 ||
        datetime.tm_min  < 0 || datetime.tm_min  > 59 ||
        datetime.tm_hour < 0 || datetime.tm_hour > 23 ||
        datetime.tm_wday < 0 || datetime.tm_wday > 6  ||
        datetime.tm_mday < 1 || datetime.tm_mday > 31)
    {
        return false;
    }

    rtc_datetime = datetime;
    return true;
}

bool IO::get_time_str(char (*buffer)[6])
{
    sprintf(*buffer,"%02d:%02d", rtc_datetime.tm_hour, rtc_datetime.tm_min);
    LOG_DBG("get time str: %s", *buffer);
    return true;
}

bool IO::get_dow_str(char (*buffer)[4])
{
    const char days[7][4] = {"mon", "tue", "wed", "thu", "fri", "sat", "sun"};
    sprintf(*buffer,"%s", days[rtc_datetime.tm_wday]);
    LOG_DBG("get dow str: %s", *buffer);
    return true;
}

bool IO::get_date_str(char (*buffer)[7])
{
    const char months[12][4] = {"jan", "feb", "mar", "apr" , "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec"};
    sprintf(*buffer,"%s", months[rtc_datetime.tm_mon]);
    LOG_DBG("get date str: %s", *buffer);
    return true;
}

void IO::add_minute()
{
   rtc_datetime.tm_min++;

    if(rtc_datetime.tm_min >= 60)
    {
        rtc_datetime.tm_min = 0;
        rtc_datetime.tm_hour++;
    }
    else
    {
        return;
    }

    if(rtc_datetime.tm_min >= 24)
    {
        rtc_datetime.tm_hour = 0;
        rtc_datetime.tm_wday = (rtc_datetime.tm_wday + 1) % 7;
        rtc_datetime.tm_mday += 1;
    }
    else
    {
        return;
    }

    int days_in_month[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if(rtc_datetime.tm_mday >= days_in_month[rtc_datetime.tm_mon])
    {
        rtc_datetime.tm_mday = 0;
        rtc_datetime.tm_mon++;
    }
    else
    {
        return;
    }

    if(rtc_datetime.tm_mon >= 12)
    {
        rtc_datetime.tm_mon = 0;
        rtc_datetime.tm_year += 1;
    }
    else
    {
        return;
    } 
}