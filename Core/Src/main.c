#include "system.h"
#include "tft_st7735.h"
#include "touch_ttp223.h"
#include "buzzer.h"
#include "eeprom_24c02.h"
#include "rtc_ds1302.h"
#include "pet_app.h"
#include "pet_anim.h"

int main(void)
{
    TFT_Init();
    Buzzer_Init();
    Touch_Init();
    EEPROM_Init();
    DS1302_Init();

    /* TTP223 上电后需要约 0.5s 自校准，避免开机误触发 */
    Delay_ms(700U);
    Pet_Init();

    DBG_PutStr("\r\nSTM32 Desktop Pet v1.0 ready\r\n");

    uint32_t last_sec = g_tick_ms;
    uint32_t last_frame = g_tick_ms;
    uint32_t frame = 0U;

    while (1)
    {
        uint32_t now = g_tick_ms;

        for (uint8_t k = 0U; k < TOUCH_COUNT; k++)
        {
            TouchEvent ev = Touch_Poll(k, now);
            if (ev != TOUCH_EV_NONE)
                Pet_HandleTouch(k, ev);
        }

        if ((now - last_sec) >= 1000U)
        {
            last_sec = now;
            Pet_Update1s();
        }

        if ((now - last_frame) >= 80U)
        {
            last_frame = now;
            frame++;
            Anim_Render(frame);
        }

        Pet_PeriodicSave();
    }
}
