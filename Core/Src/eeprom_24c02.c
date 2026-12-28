#include "eeprom_24c02.h"
#include "system.h"

#define EEPROM_I2C_ADDR_W  0xA0U
#define EEPROM_I2C_ADDR_R  0xA1U
#define EEPROM_PAGE_SIZE   16U

static void SDA_Out(void) { GPIO_ConfigPin(GPIOB, 7U, 3U, 1U); }
static void SDA_In(void)  { GPIO_ConfigPin(GPIOB, 7U, 0U, 1U); }
static void SCL_High(void) { GPIO_WritePin(GPIOB, 6U, 1U); }
static void SCL_Low(void)  { GPIO_WritePin(GPIOB, 6U, 0U); }
static void SDA_High(void) { GPIO_WritePin(GPIOB, 7U, 1U); }
static void SDA_Low(void)  { GPIO_WritePin(GPIOB, 7U, 0U); }
static uint8_t SDA_Read(void) { return (GPIOB->IDR & (1UL << 7U)) ? 1U : 0U; }

static void I2C_Delay(void)
{
    for (volatile uint16_t i = 0U; i < 120U; i++)
    {
        CPU_NOP();
    }
}

static void I2C_Start(void)
{
    SDA_Out();
    SCL_High();
    I2C_Delay();
    SDA_Low();
    I2C_Delay();
    SCL_Low();
}

static void I2C_Stop(void)
{
    SDA_Out();
    SCL_Low();
    I2C_Delay();
    SDA_Low();
    I2C_Delay();
    SCL_High();
    I2C_Delay();
    SDA_High();
    I2C_Delay();
}

static uint8_t I2C_WaitAck(void)
{
    uint8_t ack;
    SDA_In();
    I2C_Delay();
    SCL_High();
    I2C_Delay();
    ack = (SDA_Read() == 0U) ? 1U : 0U;
    SCL_Low();
    SDA_Out();
    return ack;
}

static uint8_t I2C_WriteByte(uint8_t d)
{
    SDA_Out();
    for (uint8_t i = 0U; i < 8U; i++)
    {
        if (d & 0x80U) SDA_High(); else SDA_Low();
        I2C_Delay();
        SCL_High();
        I2C_Delay();
        SCL_Low();
        d <<= 1;
    }
    return I2C_WaitAck();
}

static uint8_t I2C_ReadByte(uint8_t send_ack)
{
    uint8_t d = 0U;
    SDA_In();
    for (uint8_t i = 0U; i < 8U; i++)
    {
        SCL_Low();
        I2C_Delay();
        SCL_High();
        I2C_Delay();
        d = (uint8_t)(d << 1);
        if (SDA_Read()) d |= 0x01U;
    }
    SCL_Low();
    SDA_Out();
    if (send_ack) SDA_Low(); else SDA_High();
    I2C_Delay();
    SCL_High();
    I2C_Delay();
    SCL_Low();
    SDA_High();
    return d;
}

void EEPROM_Init(void)
{
    GPIO_ConfigPin(GPIOB, 6U, 3U, 1U); /* SCL 开漏 */
    GPIO_ConfigPin(GPIOB, 7U, 3U, 1U); /* SDA 开漏 */
    SCL_High();
    SDA_High();
}

uint8_t EEPROM_WriteBytes(uint8_t addr, const uint8_t *buf, uint8_t len)
{
    if (!buf) return 0U;
    while (len > 0U)
    {
        uint8_t page_remain = EEPROM_PAGE_SIZE - (addr % EEPROM_PAGE_SIZE);
        uint8_t chunk = (len < page_remain) ? len : page_remain;

        I2C_Start();
        if (!I2C_WriteByte(EEPROM_I2C_ADDR_W)) { I2C_Stop(); return 0U; }
        if (!I2C_WriteByte(addr)) { I2C_Stop(); return 0U; }
        for (uint8_t i = 0U; i < chunk; i++)
        {
            if (!I2C_WriteByte(buf[i])) { I2C_Stop(); return 0U; }
        }
        I2C_Stop();
        Delay_ms(6U);
        addr = (uint8_t)(addr + chunk);
        buf += chunk;
        len = (uint8_t)(len - chunk);
    }
    return 1U;
}

uint8_t EEPROM_ReadBytes(uint8_t addr, uint8_t *buf, uint8_t len)
{
    if (!buf) return 0U;
    I2C_Start();
    if (!I2C_WriteByte(EEPROM_I2C_ADDR_W)) { I2C_Stop(); return 0U; }
    if (!I2C_WriteByte(addr)) { I2C_Stop(); return 0U; }
    I2C_Start();
    if (!I2C_WriteByte(EEPROM_I2C_ADDR_R)) { I2C_Stop(); return 0U; }
    for (uint8_t i = 0U; i < len; i++)
    {
        buf[i] = I2C_ReadByte((i + 1U) < len ? 1U : 0U);
    }
    I2C_Stop();
    return 1U;
}
