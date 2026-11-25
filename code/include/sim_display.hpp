#ifndef _SIM_DISPLAY_HPP_
#define _SIM_DISPLAY_HPP_

#include "frame_buffer.hpp"
#include <string.h>

class Display 
{
public:
    Display();
    bool bootup_check();

    bool wake();
    void sleep();
    bool update();

    void prep_clean_update();
    FrameBuffer* get_frame_buff();

private:
    uint16_t gen_utf8_part(const uint8_t* data, uint16_t x, uint16_t y); 

    FrameBuffer buff;
    bool sleeping;
};

#endif