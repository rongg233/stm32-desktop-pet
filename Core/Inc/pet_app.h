#ifndef __PET_APP_H
#define __PET_APP_H

#include <stdint.h>
#include "touch_ttp223.h"

typedef struct
{
    uint8_t  hunger;          /* 0..100，越大越饿 */
    uint8_t  mood;            /* 0..100，越大越开心 */
    uint8_t  remind_min;      /* 久坐提醒间隔：15/30/45/60 分钟 */
    uint8_t  demo_mode;       /* 1 = 答辩演示加速（12 倍） */
    uint8_t  feed_count;      /* 累计喂食次数 */
    uint8_t  state;           /* PET_STATE_* */
    uint32_t state_until_ms;  /* 临时状态截止时间（g_tick_ms） */
    uint32_t last_ts;         /* 最近一次 RTC 时间戳（秒） */
    uint32_t last_active_ts;  /* 最近一次用户交互的 RTC 时间戳 */
    uint32_t last_save_ms;    /* 最近一次 EEPROM 保存的 tick */
    uint8_t  save_seq;        /* 双 Bank 递增序号 */
    uint8_t  hungry_notified; /* 饥饿提示音只播一次 */
} PetContext;

extern PetContext g_pet;

void Pet_Init(void);
void Pet_Update1s(void);
void Pet_HandleTouch(uint8_t key, TouchEvent ev);
uint32_t Pet_RemainingSitMinutes(void);
void Pet_PeriodicSave(void);

#endif
