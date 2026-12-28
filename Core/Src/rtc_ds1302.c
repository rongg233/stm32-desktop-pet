#include "rtc_ds1302.h"
#include "system.h"

#define DS1302_RST_HIGH() GPIO_WritePin(GPIOB, 14U, 1U)
#define DS1302_RST_LOW()  GPIO_WritePin(GPIOB, 14U, 0U)
#define DS1302_CLK_HIGH() GPIO_WritePin(GPIOB, 12U, 1U)
#define DS1302_CLK_LOW()  GPIO_WritePin(GPIOB, 12U, 0U)
#define DS1302_DAT_HIGH() GPIO_WritePin(GPIOB, 13U, 1U)
#define DS1302_DAT_LOW()  GPIO_WritePin(GPIOB, 13U, 0U)
#define DS1302_DAT_READ() ((GPIOB->IDR & (1UL << 13U)) ? 1U : 0U)

static void DS1302_Delay(void)
{
    for (volatile uint8_t i = 0U; i < 40U; i++) { CPU_NOP(); }
}

static void DS1302_WriteByte(uint8_t d)
{
    GPIO_ConfigPin(GPIOB, 13U, 3U, 0U);
    for (uint8_t i = 0U; i < 8U; i++)
    {
        if (d & 0x01U) DS1302_DAT_HIGH(); else DS1302_DAT_LOW();
        DS1302_Delay();
        DS1302_CLK_HIGH();
        DS1302_Delay();
        DS1302_CLK_LOW();
        d >>= 1;
    }
}

static uint8_t DS1302_ReadByte(void)
{
    uint8_t d = 0U;
    GPIO_ConfigPin(GPIOB, 13U, 0U, 1U);
    for (uint8_t i = 0U; i < 8U; i++)
    {
        DS1302_CLK_LOW();
        DS1302_Delay();
        if (DS1302_DAT_READ()) d |= (uint8_t)(1U << i);
        DS1302_CLK_HIGH();
        DS1302_Delay();
    }
    DS1302_CLK_LOW();
    GPIO_ConfigPin(GPIOB, 13U, 3U, 0U);
    return d;
}

static uint8_t DS1302_ReadReg(uint8_t addr)
{
    uint8_t v;
    DS1302_RST_LOW();
    DS1302_CLK_LOW();
    DS1302_RST_HIGH();
    DS1302_WriteByte((uint8_t)(addr | 0x01U));
    v = DS1302_ReadByte();
    DS1302_RST_LOW();
    return v;
}

static void DS1302_WriteReg(uint8_t addr, uint8_t val)
{
    DS1302_RST_LOW();
    DS1302_CLK_LOW();
    DS1302_RST_HIGH();
    DS1302_WriteByte(addr & 0xFEU);
    DS1302_WriteByte(val);
    DS1302_RST_LOW();
}

static uint8_t BcdToBin(uint8_t bcd)
{
    return (uint8_t)(((bcd >> 4) & 0x0FU) * 10U + (bcd & 0x0FU));
}

static uint8_t BinToBcd(uint8_t bin)
{
    return (uint8_t)(((bin / 10U) << 4) | (bin % 10U));
}

static uint8_t IsLeapYear(uint16_t y)
{
    return (((y % 4U == 0U) && (y % 100U != 0U)) || (y % 400U == 0U)) ? 1U : 0U;
}

static uint8_t DaysInMonth(uint16_t y, uint8_t m)
{
    static const uint8_t md[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    if (m == 2U && IsLeapYear(y)) return 29U;
    return (m >= 1U && m <= 12U) ? md[m] : 30U;
}

void DS1302_Init(void)
{
    GPIO_ConfigPin(GPIOB, 12U, 3U, 0U); /* CLK 推挽输出 */
    GPIO_ConfigPin(GPIOB, 13U, 3U, 0U); /* DAT 推挽输出（读时切输入） */
    GPIO_ConfigPin(GPIOB, 14U, 3U, 0U); /* RST 推挽输出 */
    DS1302_RST_LOW();
    DS1302_CLK_LOW();

    DS1302_WriteReg(0x8EU, 0x00U); /* 关闭写保护 */
    DS1302_WriteReg(0x90U, 0x00U); /* 关闭涓流充电 */

    uint8_t sec = DS1302_ReadReg(0x81U);
    if ((sec & 0x80U) != 0U || BcdToBin(sec & 0x7FU) > 59U)
    {
        RtcTime t = {2026U, 1U, 1U, 0U, 0U, 0U};
        DS1302_SetTime(&t);
    }
}

void DS1302_GetTime(RtcTime *t)
{
    if (!t) return;
    t->second = BcdToBin(DS1302_ReadReg(0x81U) & 0x7FU);
    t->minute = BcdToBin(DS1302_ReadReg(0x83U) & 0x7FU);
    t->hour   = BcdToBin(DS1302_ReadReg(0x85U) & 0x3FU);
    t->day    = BcdToBin(DS1302_ReadReg(0x87U) & 0x3FU);
    t->month  = BcdToBin(DS1302_ReadReg(0x89U) & 0x1FU);
    t->year   = (uint16_t)(2000U + BcdToBin(DS1302_ReadReg(0x8DU)));
}

void DS1302_SetTime(const RtcTime *t)
{
    if (!t) return;
    DS1302_WriteReg(0x8EU, 0x00U);
    DS1302_WriteReg(0x80U, BinToBcd(t->second));
    DS1302_WriteReg(0x82U, BinToBcd(t->minute));
    DS1302_WriteReg(0x84U, BinToBcd(t->hour));
    DS1302_WriteReg(0x86U, BinToBcd(t->day));
    DS1302_WriteReg(0x88U, BinToBcd(t->month));
    DS1302_WriteReg(0x8CU, BinToBcd((uint8_t)(t->year - 2000U)));
    DS1302_WriteReg(0x8EU, 0x80U);
}

uint32_t DS1302_TimeToTimestamp(const RtcTime *t)
{
    if (!t) return 0U;
    uint32_t days = 0U;
    for (uint16_t y = 2000U; y < t->year; y++)
        days += IsLeapYear(y) ? 366U : 365U;
    for (uint8_t m = 1U; m < t->month; m++)
        days += DaysInMonth(t->year, m);
    days += (t->day > 0U) ? (uint32_t)(t->day - 1U) : 0U;
    return days * 86400UL + (uint32_t)t->hour * 3600UL +
           (uint32_t)t->minute * 60UL + (uint32_t)t->second;
}

uint32_t DS1302_GetTimestamp(void)
{
    RtcTime t;
    DS1302_GetTime(&t);
    return DS1302_TimeToTimestamp(&t);
}
