#include "sim_display.hpp"

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(disp);

Display::Display() : buff(FrameBuffer())
{
    sleeping = true;
}

bool Display::bootup_check()
{
    return true;
}

/////////////////////////////////////////////////

bool Display::wake()
{
    sleeping = false;
    return true;
}

void Display::sleep()
{
    sleeping = true;
}

bool Display::update()
{
    uint16_t str_length = ((SIZE / 2) * 3) + 1; 

    for (uint16_t y = 0; y < SIZE; y += 4)
    {
        char output_str[str_length] = {0};
        uint16_t index = 0;
        
        for (uint16_t x = 0; x < SIZE; x += 2)
        {
            uint16_t symbol = gen_utf8_part(buff.get_buff_curr(), x, y);

            output_str[index]     = 0xE2;
            output_str[index + 1] = symbol >> 8;
            output_str[index + 2] = symbol;
            index += 3;
        }
        printk("%s\n", output_str);\
    }

    buff.rotate_buffers();
    return true;
}

void Display::prep_clean_update()
{
    return;
}

FrameBuffer* Display::get_frame_buff()
{
    return &buff;
}

/////////////////////////////////////////////////

uint16_t Display::gen_utf8_part(const uint8_t* buff, uint16_t x, uint16_t y)
{
    char top_6 = 0x0;
    char bot_2 = 0x0;
    uint16_t width = (SIZE+7)/8;

    uint16_t curr_byte = y * width + (x/8);
    uint8_t mask = 0x80 >> x % 8;
    top_6 |= ((buff[curr_byte] & mask) > 0);
    top_6 |= ((buff[curr_byte + width] & mask) > 0) << 1;
    top_6 |= ((buff[curr_byte + (width * 2)] & mask) > 0) << 2;
    bot_2 |= ((buff[curr_byte + (width * 3)] & mask) > 0);

    curr_byte = y * width + ((x+1)/8);
    mask = 0x80 >> (x+1) % 8;
    top_6 |= ((buff[curr_byte] & mask) > 0) << 3;
    top_6 |= ((buff[curr_byte + width] & mask) > 0) << 4;
    top_6 |= ((buff[curr_byte + (width * 2)] & mask) > 0) << 5;
    bot_2 |= ((buff[curr_byte + (width * 3)] & mask) > 0) << 1;
    
    uint16_t output = ( bot_2 << 8) + top_6;
    return 0xA080 + output;
}
