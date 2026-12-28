#include "pet_app.h"
#include "pet_anim.h"
#include "system.h"
#include "buzzer.h"
#include "eeprom_24c02.h"
#include "rtc_ds1302.h"

#define PET_SAVE_MAGIC    0x50U
#define PET_BANK_A_ADDR   0x00U
#define PET_BANK_B_ADDR   0x20U
#define PET_SAVE_SIZE     17U
#define DEMO_ACCEL        12U
#define HUNGRY_THRESHOLD  70U

PetContext g_pet;

static uint8_t CRC8(const uint8_t *d, uint8_t len)
{
    uint8_t crc = 0U;
    for (uint8_t i = 0U; i < len; i++)
    {
        crc ^= d[i];
        for (uint8_t b = 0U; b < 8U; b++)
            crc = (crc & 0x80U) ? (uint8_t)((crc << 1) ^ 0x07U) : (uint8_t)(crc << 1);
    }
    return crc;
}

static uint32_t ReadU32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void WriteU32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFU);
    p[1] = (uint8_t)((v >> 8) & 0xFFU);
    p[2] = (uint8_t)((v >> 16) & 0xFFU);
    p[3] = (uint8_t)((v >> 24) & 0xFFU);
}

static uint8_t Clamp100(uint32_t v)
{
    return (v > 100U) ? 100U : (uint8_t)v;
}

static uint8_t ValidRemind(uint8_t m)
{
    return (m == 15U || m == 30U || m == 45U || m == 60U) ? m : 30U;
}

static void ApplyAttrSteps(uint32_t steps)
{
    for (uint32_t i = 0U; i < steps; i++)
    {
        uint32_t h = (uint32_t)g_pet.hunger + 1U;
        uint32_t m = (uint32_t)g_pet.mood - 1U;
        if (g_pet.hunger >= 80U && m >= 1U) m--;
        g_pet.hunger = Clamp100(h);
        g_pet.mood = (uint8_t)m;
    }
}

static void Pet_SaveState(void)
{
    uint8_t buf[PET_SAVE_SIZE];
    uint32_t now = DS1302_GetTimestamp();
    g_pet.last_ts = now;
    g_pet.save_seq++;

    buf[0] = PET_SAVE_MAGIC;
    buf[1] = g_pet.save_seq;
    buf[2] = g_pet.hunger;
    buf[3] = g_pet.mood;
    buf[4] = g_pet.remind_min;
    buf[5] = g_pet.demo_mode;
    buf[6] = g_pet.feed_count;
    buf[7] = 0U;
    WriteU32(&buf[8], now);
    WriteU32(&buf[12], g_pet.last_active_ts);
    buf[16] = CRC8(buf, 16U);

    uint8_t addr = (g_pet.save_seq & 1U) ? PET_BANK_B_ADDR : PET_BANK_A_ADDR;
    if (!EEPROM_WriteBytes(addr, buf, PET_SAVE_SIZE))
        DBG_PutStr("EEPROM write fail\r\n");
    g_pet.last_save_ms = g_tick_ms;
}

void Pet_Init(void)
{
    uint32_t now = DS1302_GetTimestamp();
    g_pet.hunger = 30U;
    g_pet.mood = 80U;
    g_pet.remind_min = 30U;
    g_pet.demo_mode = 0U;
    g_pet.feed_count = 0U;
    g_pet.state = PET_STATE_IDLE;
    g_pet.state_until_ms = 0U;
    g_pet.last_ts = now;
    g_pet.last_active_ts = now;
    g_pet.last_save_ms = g_tick_ms;
    g_pet.save_seq = 0U;
    g_pet.hungry_notified = 0U;

    uint8_t bankA[PET_SAVE_SIZE], bankB[PET_SAVE_SIZE];
    uint8_t okA = EEPROM_ReadBytes(PET_BANK_A_ADDR, bankA, PET_SAVE_SIZE);
    uint8_t okB = EEPROM_ReadBytes(PET_BANK_B_ADDR, bankB, PET_SAVE_SIZE);
    int validA = (okA && bankA[0] == PET_SAVE_MAGIC && bankA[16] == CRC8(bankA, 16U));
    int validB = (okB && bankB[0] == PET_SAVE_MAGIC && bankB[16] == CRC8(bankB, 16U));
    uint8_t *use = 0;

    if (validA && validB)
        use = ((int8_t)(bankA[1] - bankB[1]) >= 0) ? bankA : bankB;
    else if (validA) use = bankA;
    else if (validB) use = bankB;

    if (use)
    {
        g_pet.hunger = Clamp100(use[2]);
        g_pet.mood = Clamp100(use[3]);
        g_pet.remind_min = ValidRemind(use[4]);
        g_pet.demo_mode = (use[5] != 0U) ? 1U : 0U;
        g_pet.feed_count = use[6];
        g_pet.save_seq = use[1];

        uint32_t saved_ts = ReadU32(&use[8]);
        uint32_t elapsed = (now >= saved_ts) ? (now - saved_ts) : 0U;
        if (elapsed > 86400U) elapsed = 86400U; /* 离线补算最多 24 小时 */
        ApplyAttrSteps(elapsed / 60U);
        g_pet.last_active_ts = now;
        g_pet.last_ts = now;
        DBG_PutStr("EEPROM restored, offline=");
        DBG_U32(elapsed);
        DBG_PutStr("s\r\n");
    }
    else
    {
        Pet_SaveState();
        DBG_PutStr("EEPROM blank, defaults saved\r\n");
    }

    if (g_pet.hunger >= HUNGRY_THRESHOLD)
    {
        g_pet.state = PET_STATE_HUNGRY;
        g_pet.hungry_notified = 1U;
    }
    Anim_Init();
}

uint32_t Pet_RemainingSitMinutes(void)
{
    uint32_t accel = g_pet.demo_mode ? DEMO_ACCEL : 1U;
    uint32_t limit = (g_pet.remind_min * 60U) / accel;
    uint32_t passed = (g_pet.last_ts >= g_pet.last_active_ts) ?
                      (g_pet.last_ts - g_pet.last_active_ts) : 0U;
    uint32_t remain = (passed < limit) ? (limit - passed) : 0U;
    return (remain + 59U) / 60U;
}

void Pet_Update1s(void)
{
    RtcTime rt;
    DS1302_GetTime(&rt);
    uint32_t now = DS1302_TimeToTimestamp(&rt);
    uint32_t elapsed = (now >= g_pet.last_ts) ? (now - g_pet.last_ts) : 0U;
    if (elapsed > 3600U) elapsed = 3600U;
    g_pet.last_ts = now;

    uint32_t accel = g_pet.demo_mode ? DEMO_ACCEL : 1U;
    uint32_t steps = (elapsed * accel) / 60U;
    if (g_pet.state == PET_STATE_SLEEP) steps = (steps + 1U) / 2U;
    ApplyAttrSteps(steps);

    if ((g_pet.state == PET_STATE_HAPPY || g_pet.state == PET_STATE_EATING) &&
        (g_tick_ms >= g_pet.state_until_ms))
    {
        if (g_pet.state == PET_STATE_EATING)
        {
            g_pet.state = PET_STATE_HAPPY;
            g_pet.state_until_ms = g_tick_ms + 2000U;
        }
        else
        {
            g_pet.state = PET_STATE_IDLE;
        }
    }

    uint32_t sit_limit = (g_pet.remind_min * 60U) / accel;
    uint32_t idle_sec = (now >= g_pet.last_active_ts) ? (now - g_pet.last_active_ts) : 0U;
    if (g_pet.state != PET_STATE_REMIND && idle_sec >= sit_limit)
    {
        g_pet.state = PET_STATE_REMIND;
        Buzzer_Play(MELODY_REMIND);
        DBG_PutStr("SIT REMIND\r\n");
        return;
    }

    if (g_pet.state == PET_STATE_REMIND || g_pet.state == PET_STATE_SETTING) return;

    if (g_pet.hunger >= HUNGRY_THRESHOLD)
    {
        if (g_pet.state != PET_STATE_HUNGRY)
        {
            g_pet.state = PET_STATE_HUNGRY;
            if (!g_pet.hungry_notified)
            {
                Buzzer_Play(MELODY_HUNGRY);
                g_pet.hungry_notified = 1U;
            }
        }
        return;
    }

    g_pet.hungry_notified = 0U;
    uint32_t idle_limit = g_pet.demo_mode ? 30U : 180U;
    int night = (rt.hour >= 23U || rt.hour < 7U) ? 1 : 0;
    if ((idle_sec >= idle_limit) || (night && idle_sec >= 60U))
        g_pet.state = PET_STATE_SLEEP;
    else
        g_pet.state = PET_STATE_IDLE;
}

void Pet_HandleTouch(uint8_t key, TouchEvent ev)
{
    if (ev == TOUCH_EV_NONE || ev == TOUCH_EV_LONG_RELEASE) return;

    uint32_t now = DS1302_GetTimestamp();
    g_pet.last_active_ts = now;
    g_pet.last_ts = now;

    if (g_pet.state == PET_STATE_REMIND)
    {
        g_pet.state = PET_STATE_IDLE;
        Buzzer_Play(MELODY_OK);
        Pet_SaveState();
        DBG_PutStr("Remind dismissed\r\n");
        return;
    }

    if (ev == TOUCH_EV_LONG)
    {
        if (key == TOUCH_OK)
        {
            g_pet.demo_mode ^= 1U;
            Buzzer_Play(MELODY_OK);
            Pet_SaveState();
            DBG_PutStr("Toggle demo mode\r\n");
        }
        else if (key == TOUCH_MODE)
        {
            g_pet.state = (g_pet.state == PET_STATE_SETTING) ? PET_STATE_IDLE : PET_STATE_SETTING;
            Buzzer_Play(MELODY_MODE);
            Pet_SaveState();
        }
        return;
    }

    if (ev != TOUCH_EV_SHORT) return;

    switch (key)
    {
        case TOUCH_FEED:
            if (g_pet.state == PET_STATE_SETTING) break;
            g_pet.hunger = (g_pet.hunger > 25U) ? (uint8_t)(g_pet.hunger - 25U) : 0U;
            g_pet.mood = (g_pet.mood < 95U) ? (uint8_t)(g_pet.mood + 5U) : 100U;
            g_pet.feed_count++;
            g_pet.hungry_notified = 0U;
            g_pet.state = PET_STATE_EATING;
            g_pet.state_until_ms = g_tick_ms + 3000U;
            Buzzer_Play(MELODY_FEED);
            Pet_SaveState();
            DBG_PutStr("FEED\r\n");
            break;

        case TOUCH_PLAY:
            if (g_pet.state == PET_STATE_SETTING) break;
            g_pet.mood = (g_pet.mood < 85U) ? (uint8_t)(g_pet.mood + 15U) : 100U;
            g_pet.hunger = (g_pet.hunger < 97U) ? (uint8_t)(g_pet.hunger + 3U) : 100U;
            g_pet.state = PET_STATE_HAPPY;
            g_pet.state_until_ms = g_tick_ms + 2500U;
            Buzzer_Play(MELODY_PLAY);
            Pet_SaveState();
            DBG_PutStr("PLAY\r\n");
            break;

        case TOUCH_MODE:
            if (g_pet.state == PET_STATE_SETTING)
            {
                static const uint8_t opts[4] = {15U, 30U, 45U, 60U};
                for (uint8_t i = 0U; i < 4U; i++)
                {
                    if (g_pet.remind_min == opts[i])
                    {
                        g_pet.remind_min = opts[(i + 1U) & 3U];
                        break;
                    }
                }
                Pet_SaveState();
            }
            else
            {
                g_pet.state = PET_STATE_SETTING;
            }
            Buzzer_Play(MELODY_MODE);
            break;

        case TOUCH_OK:
            if (g_pet.state == PET_STATE_SETTING)
            {
                g_pet.state = PET_STATE_IDLE;
                Pet_SaveState();
            }
            else
            {
                g_pet.state = PET_STATE_HAPPY;
                g_pet.state_until_ms = g_tick_ms + 1200U;
            }
            Buzzer_Play(MELODY_OK);
            break;

        default:
            break;
    }
}

void Pet_PeriodicSave(void)
{
    uint32_t period_ms = g_pet.demo_mode ? 60000U : 300000U;
    if ((g_tick_ms - g_pet.last_save_ms) >= period_ms)
        Pet_SaveState();
}
