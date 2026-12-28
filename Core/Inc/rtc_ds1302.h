#ifndef __RTC_DS1302_H
#define __RTC_DS1302_H

#include <stdint.h>

typedef struct
{
    uint16_t year;   /* 2000 + yy */
    uint8_t  month;
    uint8_t  day;
    uint8_t  hour;
    uint8_t  minute;
    uint8_t  second;
} RtcTime;

void DS1302_Init(void);
void DS1302_GetTime(RtcTime *t);
void DS1302_SetTime(const RtcTime *t);
uint32_t DS1302_GetTimestamp(void);
uint32_t DS1302_TimeToTimestamp(const RtcTime *t);

#endif
