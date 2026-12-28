#ifndef __TOUCH_TTP223_H
#define __TOUCH_TTP223_H

#include <stdint.h>

#define TOUCH_FEED  0U
#define TOUCH_PLAY  1U
#define TOUCH_MODE  2U
#define TOUCH_OK    3U
#define TOUCH_COUNT 4U

typedef enum
{
    TOUCH_EV_NONE = 0,
    TOUCH_EV_SHORT,
    TOUCH_EV_LONG,
    TOUCH_EV_LONG_RELEASE
} TouchEvent;

void Touch_Init(void);
TouchEvent Touch_Poll(uint8_t key, uint32_t now_ms);
uint8_t Touch_IsPressed(uint8_t key);

#endif
