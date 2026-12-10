#include "io.hpp"
#include "events.hpp"

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/rtc.h>


#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(io);

const struct device *rtc_dev = DEVICE_DT_GET(DT_NODELABEL(ds3231_rtc));

static const struct gpio_dt_spec btn_up  = GPIO_DT_SPEC_GET_OR(DT_NODELABEL(pin_up), gpios, {0});
static const struct gpio_dt_spec btn_mid = GPIO_DT_SPEC_GET_OR(DT_NODELABEL(pin_mid), gpios, {0});
static const struct gpio_dt_spec btn_dwn = GPIO_DT_SPEC_GET_OR(DT_NODELABEL(pin_dwn), gpios, {0});
static const struct gpio_dt_spec rtc_int = GPIO_DT_SPEC_GET_OR(DT_NODELABEL(pin_rtc), gpios, {0});

#define MASK_BTN_UP   BIT(DT_GPIO_PIN(DT_NODELABEL(pin_up),  gpios))
#define MASK_BTN_MID  BIT(DT_GPIO_PIN(DT_NODELABEL(pin_mid), gpios))
#define MASK_BTN_DWN  BIT(DT_GPIO_PIN(DT_NODELABEL(pin_dwn), gpios))

K_MSGQ_DEFINE(evt_msgq, sizeof(Event), 16, 1);
static struct gpio_callback combined_cb;
static struct k_work_delayable gpio_isr_delayable;
static gpio_port_pins_t pins_buff;

static void rtc_callback(const struct device *dev,
                         uint16_t id,
                         void *user_data)
{
    ARG_UNUSED(dev);
    ARG_UNUSED(id);
    ARG_UNUSED(user_data);

    LOG_DBG("RTC event: %i", id);
    Event evt = EvNone;
    if (id == 0) {evt = EvMinute;}
    if (id == 1) {evt = EvAlarm;}

    if (k_msgq_put(&evt_msgq, &evt, K_NO_WAIT) != 0) 
    {
        LOG_WRN("Event queue full, dropped minute ev!");
    }
}

void gpio_isr_worker(struct k_work *work)
{
    Event evt = EvNone;
    int btn_up_pressed = pins_buff & MASK_BTN_UP;
    int btn_mid_pressed = pins_buff & MASK_BTN_MID;
    int btn_dwn_pressed = pins_buff & MASK_BTN_DWN;

    if (btn_mid_pressed) {evt = EvBtnMid;}
    else if (btn_dwn_pressed) {evt = EvBtnDown;}
    else if (btn_up_pressed)  {evt = EvBtnUp;}

    LOG_DBG("GPIO event: %i", evt);
    if (k_msgq_put(&evt_msgq, &evt, K_NO_WAIT) != 0) 
    {
        LOG_WRN("Event queue full, dropped input event %x", evt);
    }
}

void gpio_isr(const struct device *dev, struct gpio_callback *cb, gpio_port_pins_t pins)
{
    pins_buff = pins;
    k_work_reschedule(&gpio_isr_delayable, K_MSEC(25));
}

/////////////////////////////////////////////////

IO::IO()
{
    
}

bool IO::bootup_check()
{
    if (!device_is_ready(rtc_dev)) 
    {
        LOG_ERR("Error when setting up I2C interface!");
        return false;
    }

	int ret1 = gpio_is_ready_dt(&btn_up);
	int ret2 = gpio_is_ready_dt(&btn_mid);
	int ret3 = gpio_is_ready_dt(&btn_dwn);
    
    if (!ret1 || !ret2 || !ret3) 
    {
        LOG_ERR("GPIO is not ready. (%i, %i, %i)", ret1, ret2, ret3);
        return false;
    }



	ret1 = gpio_pin_configure_dt(&btn_up,  GPIO_INPUT);
	ret2 = gpio_pin_configure_dt(&btn_mid, GPIO_INPUT);
	ret3 = gpio_pin_configure_dt(&btn_dwn, GPIO_INPUT);

    if (ret1 != 0 || ret2 != 0 || ret3 != 0) 
    {
        LOG_ERR("Error when setting up GPIO pins! (%i, %i, %i)", ret1, ret2, ret3);
        return false;
    }

    ret1 = gpio_pin_interrupt_configure_dt(&btn_up,  GPIO_INT_EDGE_FALLING);
    ret2 = gpio_pin_interrupt_configure_dt(&btn_mid, GPIO_INT_EDGE_FALLING);
    ret3 = gpio_pin_interrupt_configure_dt(&btn_dwn, GPIO_INT_EDGE_FALLING);

    if (ret1 != 0 || ret2 != 0 || ret3 != 0) 
    {
        LOG_ERR("Error when setting up GPIO pin interrupts! (%i, %i, %i)", ret1, ret2, ret3);
        return false;
    }

    gpio_init_callback(&combined_cb, gpio_isr, MASK_BTN_UP | MASK_BTN_MID | MASK_BTN_DWN);
    gpio_add_callback(btn_mid.port, &combined_cb);
    k_work_init_delayable(&gpio_isr_delayable, gpio_isr_worker);




    uint8_t ret_rtc_0 = rtc_alarm_set_callback(rtc_dev, 0, rtc_callback, NULL);
    uint8_t ret_rtc_1 = rtc_alarm_set_callback(rtc_dev, 1, rtc_callback, NULL);

    if (ret_rtc_0 != 0 || ret_rtc_1 != 0) 
    {
        LOG_ERR("Error when setting up RTC callbacks! (%i, %i)", ret_rtc_0, ret_rtc_1);
        return false;
    }

    struct rtc_time alarm_time = {.tm_sec = 0,};
    int ret_rtc_3 = rtc_alarm_set_time(rtc_dev, 0, RTC_ALARM_TIME_MASK_SECOND, &alarm_time);

    if (ret_rtc_3) 
    {
        LOG_ERR("Error when setting up RTC minutes! (%i)", ret_rtc_3);
        return false;
    }

    struct rtc_time start_time = {.tm_mday = 1, .tm_mon  = 0,
                                  .tm_year = 127, .tm_wday = 5,};
    set_datetime(start_time);

    return true;
}

/////////////////////////////////////////////////

Event IO::wait_for_event()
{
    Event evt = EvNone;
    int result = k_msgq_get(&evt_msgq, &evt, K_FOREVER);
    LOG_DBG("Received event: %i", result);
    return evt;
}

Event IO::wait_For_event_ms(uint16_t ms, bool finish_timeout)
{
    Event evt = EvNone;

    if (finish_timeout)
    {
        k_msleep(ms);
        if (k_msgq_get(&evt_msgq, &evt, K_NO_WAIT) != 0)
        {
            evt = EvNone;
        }
        return evt;
    }

    if (k_msgq_get(&evt_msgq, &evt, K_MSEC(ms)) != 0)
    {
        evt = EvNone;
    }
    return evt;
}

bool IO::buffer_has_ev()
{
    return k_msgq_num_used_get(&evt_msgq) > 0;
}

bool IO::get_datetime(rtc_time* datetime)
{
    int ret = rtc_get_time(rtc_dev, datetime);
    return (ret == 0);
}

bool IO::set_datetime(const rtc_time datetime)
{
    int ret = rtc_set_time(rtc_dev, &datetime);

    if (ret == -EINVAL)
    {
        LOG_ERR("Provided datetime is invalid.");
        return false;
    }

    return (ret == 0);
}

bool IO::get_time_str(char (*buffer)[6])
{
    struct rtc_time datetime;
    bool data_get = get_datetime(&datetime);
    if (!data_get) {return false;}

    sprintf(*buffer,"%02d:%02d", datetime.tm_hour, datetime.tm_min);
    LOG_DBG("get time str: %s", *buffer);
    return true;
}

bool IO::get_dow_str(char (*buffer)[4])
{
    struct rtc_time datetime;
    bool data_get = get_datetime(&datetime);
    if (!data_get) {return false;}
    
    const char days[7][4] = {"mon", "tue", "wed", "thu", "fri", "sat", "sun"};
    sprintf(*buffer,"%s", days[datetime.tm_wday]);
    LOG_DBG("get dow str: %s", *buffer);
    return true;
}

bool IO::get_date_str(char (*buffer)[7])
{
    struct rtc_time datetime;
    bool data_get = get_datetime(&datetime);
    if (!data_get) {return false;}
    
    const char months[12][4] = {"jan", "feb", "mar", "apr" , "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec"};
    sprintf(*buffer,"%s", months[datetime.tm_mon]);
    LOG_DBG("get date str: %s", *buffer);
    return true;
}
