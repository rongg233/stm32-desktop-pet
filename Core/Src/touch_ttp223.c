#include "touch_ttp223.h"
#include "system.h"

#define TOUCH_PORT GPIOA
#define TOUCH_DEBOUNCE_MS  15U
#define TOUCH_LONG_MS      1200U
#define TOUCH_SCAN_MS      5U

typedef struct
{
    uint8_t  stable;
    uint8_t  candidate;
    uint8_t  debounce;
    uint8_t  long_fired;
    uint32_t press_ms;
    uint32_t last_scan_ms;
} TouchState;

static TouchState s_touch[TOUCH_COUNT];

static uint8_t Touch_ReadRaw(uint8_t key)
{
    return (GPIOA->IDR & (1UL << key)) ? 1U : 0U;
}

void Touch_Init(void)
{
    for (uint8_t i = 0U; i < TOUCH_COUNT; i++)
    {
        GPIO_ConfigPin(TOUCH_PORT, (uint8_t)i, 0U, 1U); /* 浮空输入，TTP223 推挽输出 */
        s_touch[i].stable = 0U;
        s_touch[i].candidate = 0U;
        s_touch[i].debounce = 0U;
        s_touch[i].long_fired = 0U;
        s_touch[i].press_ms = 0U;
        s_touch[i].last_scan_ms = 0U;
    }
}

uint8_t Touch_IsPressed(uint8_t key)
{
    if (key >= TOUCH_COUNT) return 0U;
    return s_touch[key].stable;
}

TouchEvent Touch_Poll(uint8_t key, uint32_t now_ms)
{
    if (key >= TOUCH_COUNT) return TOUCH_EV_NONE;
    TouchState *st = &s_touch[key];
    if ((now_ms - st->last_scan_ms) < TOUCH_SCAN_MS) return TOUCH_EV_NONE;
    st->last_scan_ms = now_ms;

    uint8_t raw = Touch_ReadRaw(key);
    if (raw != st->candidate)
    {
        st->candidate = raw;
        st->debounce = 0U;
        return TOUCH_EV_NONE;
    }
    if (st->debounce < TOUCH_DEBOUNCE_MS)
    {
        st->debounce += TOUCH_SCAN_MS;
        return TOUCH_EV_NONE;
    }
    if (raw == st->stable)
    {
        /* 按住超过 TOUCH_LONG_MS 时产生一次长按事件，松手时再产生 LONG_RELEASE */
        if (st->stable && !st->long_fired &&
            (now_ms - st->press_ms) >= TOUCH_LONG_MS)
        {
            st->long_fired = 1U;
            return TOUCH_EV_LONG;
        }
        return TOUCH_EV_NONE;
    }

    uint8_t was = st->stable;
    st->stable = raw;
    if (raw)
    {
        st->press_ms = now_ms;
        st->long_fired = 0U;
        return TOUCH_EV_NONE;
    }

    if (st->long_fired)
    {
        st->long_fired = 0U;
        return TOUCH_EV_LONG_RELEASE;
    }
    if (was && ((now_ms - st->press_ms) >= 40U))
        return TOUCH_EV_SHORT;
    return TOUCH_EV_NONE;
}
