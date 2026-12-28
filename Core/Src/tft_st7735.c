#include "tft_st7735.h"
#include "system.h"

#define TFT_CS_PORT    GPIOA
#define TFT_CS_PIN     4U
#define TFT_SCK_PIN    5U
#define TFT_MOSI_PIN   7U
#define TFT_DC_PORT    GPIOB
#define TFT_DC_PIN     0U
#define TFT_RST_PIN    1U
#define TFT_BLK_PIN    2U

#define TFT_CS_LOW()    GPIO_WritePin(TFT_CS_PORT, TFT_CS_PIN, 0U)
#define TFT_CS_HIGH()   GPIO_WritePin(TFT_CS_PORT, TFT_CS_PIN, 1U)
#define TFT_DC_LOW()    GPIO_WritePin(TFT_DC_PORT, TFT_DC_PIN, 0U)
#define TFT_DC_HIGH()   GPIO_WritePin(TFT_DC_PORT, TFT_DC_PIN, 1U)
#define TFT_RST_LOW()   GPIO_WritePin(TFT_DC_PORT, TFT_RST_PIN, 0U)
#define TFT_RST_HIGH()  GPIO_WritePin(TFT_DC_PORT, TFT_RST_PIN, 1U)
#define TFT_BLK(on)     GPIO_WritePin(TFT_DC_PORT, TFT_BLK_PIN, (on) ? 1U : 0U)

static void SPI_WriteByte(uint8_t d)
{
    while (!(SPI1->SR & SPI_SR_TXE)) { }
    SPI1->DR = d;
}

static void WriteCmd(uint8_t cmd)
{
    TFT_CS_LOW();
    TFT_DC_LOW();
    SPI_WriteByte(cmd);
    while (SPI1->SR & SPI_SR_BSY) { }
    TFT_CS_HIGH();
}

static void WriteData(uint8_t d)
{
    TFT_CS_LOW();
    TFT_DC_HIGH();
    SPI_WriteByte(d);
    while (SPI1->SR & SPI_SR_BSY) { }
    TFT_CS_HIGH();
}

static void WriteCmdSeq(uint8_t cmd, const uint8_t *data, uint8_t len)
{
    WriteCmd(cmd);
    for (uint8_t i = 0; i < len; i++) WriteData(data[i]);
}

static void BeginPixels(void)
{
    TFT_CS_LOW();
    TFT_DC_HIGH();
}

static void SendPixel(uint16_t color)
{
    SPI_WriteByte((uint8_t)(color >> 8));
    SPI_WriteByte((uint8_t)(color & 0xFFU));
}

static void EndPixels(void)
{
    while (SPI1->SR & SPI_SR_BSY) { }
    TFT_CS_HIGH();
}

static void SetAddress(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint8_t buf[4];
    buf[0] = 0x00U; buf[1] = (uint8_t)x0; buf[2] = 0x00U; buf[3] = (uint8_t)x1;
    WriteCmdSeq(0x2AU, buf, 4U);
    buf[0] = 0x00U; buf[1] = (uint8_t)y0; buf[2] = 0x00U; buf[3] = (uint8_t)y1;
    WriteCmdSeq(0x2BU, buf, 4U);
    WriteCmd(0x2CU);
}

void TFT_Init(void)
{
    GPIO_ConfigPin(GPIOA, TFT_CS_PIN, 3U, 0U);
    GPIO_ConfigPin(GPIOA, TFT_SCK_PIN, 3U, 2U);
    GPIO_ConfigPin(GPIOA, TFT_MOSI_PIN, 3U, 2U);
    GPIO_ConfigPin(GPIOB, TFT_DC_PIN, 3U, 0U);
    GPIO_ConfigPin(GPIOB, TFT_RST_PIN, 3U, 0U);
    GPIO_ConfigPin(GPIOB, TFT_BLK_PIN, 3U, 0U);

    SPI1->CR1 = SPI_CR1_MSTR | SPI_CR1_BR_DIV4 | SPI_CR1_SSM | SPI_CR1_SSI;
    SPI1->CR1 |= SPI_CR1_SPE;

    TFT_CS_HIGH();
    TFT_DC_HIGH();
    TFT_RST_LOW();
    Delay_ms(20U);
    TFT_RST_HIGH();
    Delay_ms(120U);

    WriteCmd(0x01U);
    Delay_ms(150U);
    WriteCmd(0x11U);
    Delay_ms(120U);

    { const uint8_t d[] = {0x01U, 0x2CU, 0x2CU}; WriteCmdSeq(0xB1U, d, 3U); }
    { const uint8_t d[] = {0x01U, 0x2CU, 0x2CU}; WriteCmdSeq(0xB2U, d, 3U); }
    { const uint8_t d[] = {0x01U, 0x2CU, 0x2CU, 0x01U, 0x2CU, 0x2CU}; WriteCmdSeq(0xB3U, d, 6U); }
    { const uint8_t d[] = {0x07U}; WriteCmdSeq(0xB4U, d, 1U); }
    { const uint8_t d[] = {0xA2U, 0x02U, 0x84U}; WriteCmdSeq(0xC0U, d, 3U); }
    { const uint8_t d[] = {0xC5U}; WriteCmdSeq(0xC1U, d, 1U); }
    { const uint8_t d[] = {0x0AU, 0x00U}; WriteCmdSeq(0xC2U, d, 2U); }
    { const uint8_t d[] = {0x8AU, 0x2AU}; WriteCmdSeq(0xC3U, d, 2U); }
    { const uint8_t d[] = {0x8AU, 0xEEU}; WriteCmdSeq(0xC4U, d, 2U); }
    { const uint8_t d[] = {0x0EU}; WriteCmdSeq(0xC5U, d, 1U); }

#if ST7735_INVERSION
    WriteCmd(0x21U);
#else
    WriteCmd(0x20U);
#endif
    { uint8_t mad = ST7735_MADCTL_VAL; WriteCmdSeq(0x36U, &mad, 1U); }
    { uint8_t col = 0x55U; WriteCmdSeq(0x3AU, &col, 1U); }

    {
        uint8_t addr[] = {0x00U, 0x00U, 0x00U, (uint8_t)(TFT_WIDTH - 1U)};
        WriteCmdSeq(0x2AU, addr, 4U);
        addr[3] = (uint8_t)(TFT_HEIGHT - 1U);
        WriteCmdSeq(0x2BU, addr, 4U);
    }
    WriteCmd(0x13U);
    Delay_ms(10U);
    WriteCmd(0x29U);
    Delay_ms(120U);

    TFT_SetBacklight(1U);
    TFT_FillScreen(TFT_BG);
}

void TFT_SetBacklight(uint8_t on)
{
    TFT_BLK(on);
}

void TFT_FillScreen(uint16_t color)
{
    TFT_FillRect(0U, 0U, TFT_WIDTH, TFT_HEIGHT, color);
}

void TFT_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (x >= TFT_WIDTH || y >= TFT_HEIGHT || w == 0U || h == 0U) return;
    if (w > TFT_WIDTH - x)  w = TFT_WIDTH - x;
    if (h > TFT_HEIGHT - y) h = TFT_HEIGHT - y;

    SetAddress(x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));
    BeginPixels();
    for (uint32_t i = 0U; i < (uint32_t)w * (uint32_t)h; i++)
        SendPixel(color);
    EndPixels();
}

void TFT_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
    if (x >= TFT_WIDTH || y >= TFT_HEIGHT) return;
    TFT_FillRect(x, y, 1U, 1U, color);
}

static uint16_t isqrt_u32(uint32_t n)
{
    if (n == 0U) return 0U;
    uint32_t x = n;
    uint32_t y = (x + 1U) >> 1;
    while (y < x) { x = y; y = (x + n / x) >> 1; }
    return (uint16_t)x;
}

void TFT_FillCircle(uint16_t cx, uint16_t cy, uint16_t r, uint16_t color)
{
    for (int16_t dy = -(int16_t)r; dy <= (int16_t)r; dy++)
    {
        uint32_t rr = (uint32_t)r * (uint32_t)r;
        uint32_t dd = (uint32_t)(dy * dy);
        if (dd > rr) continue;
        uint16_t dx = isqrt_u32(rr - dd);
        uint16_t py = (uint16_t)((int32_t)cy + dy);
        if (cx >= dx)
            TFT_FillRect((uint16_t)(cx - dx), py, (uint16_t)(2U * dx + 1U), 1U, color);
        else
            TFT_FillRect(0U, py, (uint16_t)(cx + dx + 1U), 1U, color);
    }
}

void TFT_DrawCircle(uint16_t cx, uint16_t cy, uint16_t r, uint16_t color)
{
    for (int16_t dy = -(int16_t)r; dy <= (int16_t)r; dy++)
    {
        uint32_t rr = (uint32_t)r * (uint32_t)r;
        uint32_t dd = (uint32_t)(dy * dy);
        if (dd > rr) continue;
        uint16_t dx = isqrt_u32(rr - dd);
        uint16_t py = (uint16_t)((int32_t)cy + dy);
        if (cx >= dx) TFT_DrawPixel((uint16_t)(cx - dx), py, color);
        TFT_DrawPixel((uint16_t)(cx + dx), py, color);
    }
}

void TFT_DrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color)
{
    int16_t dx = (x1 > x0) ? (int16_t)(x1 - x0) : (int16_t)(x0 - x1);
    int16_t dy = (y1 > y0) ? (int16_t)(y1 - y0) : (int16_t)(y0 - y1);
    int16_t sx = (x0 < x1) ? 1 : -1;
    int16_t sy = (y0 < y1) ? 1 : -1;
    int16_t err = dx - dy;
    while (1)
    {
        if (x0 >= 0 && y0 >= 0) TFT_DrawPixel((uint16_t)x0, (uint16_t)y0, color);
        if (x0 == x1 && y0 == y1) break;
        int16_t e2 = (int16_t)(err * 2);
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx)  { err += dx; y0 += sy; }
    }
}

void TFT_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    TFT_FillRect(x, y, w, 1U, color);
    TFT_FillRect(x, (uint16_t)(y + h - 1U), w, 1U, color);
    TFT_FillRect(x, y, 1U, h, color);
    TFT_FillRect((uint16_t)(x + w - 1U), y, 1U, h, color);
}

static const uint8_t FONT_5X7[46][7] =
{
    {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, /* 0 */
    {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, /* 1 */
    {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}, /* 2 */
    {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E}, /* 3 */
    {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, /* 4 */
    {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, /* 5 */
    {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, /* 6 */
    {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, /* 7 */
    {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, /* 8 */
    {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}, /* 9 */
    {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}, /* A */
    {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, /* B */
    {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}, /* C */
    {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E}, /* D */
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, /* E */
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, /* F */
    {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}, /* G */
    {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, /* H */
    {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, /* I */
    {0x07,0x02,0x02,0x02,0x02,0x12,0x0C}, /* J */
    {0x11,0x12,0x14,0x18,0x14,0x12,0x11}, /* K */
    {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}, /* L */
    {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, /* M */
    {0x11,0x19,0x15,0x13,0x11,0x11,0x11}, /* N */
    {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}, /* O */
    {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, /* P */
    {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, /* Q */
    {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}, /* R */
    {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}, /* S */
    {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}, /* T */
    {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}, /* U */
    {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}, /* V */
    {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}, /* W */
    {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}, /* X */
    {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}, /* Y */
    {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}, /* Z */
    {0x00,0x04,0x04,0x00,0x04,0x04,0x00}, /* : */
    {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}, /* - */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00}, /* space */
    {0x01,0x01,0x02,0x04,0x08,0x10,0x10}, /* / */
    {0x04,0x04,0x04,0x04,0x04,0x00,0x04}, /* ! */
    {0x19,0x19,0x02,0x04,0x08,0x13,0x13}, /* % */
    {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}, /* + */
    {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C}, /* . */
    {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}, /* = */
    {0x00,0x00,0x00,0x00,0x00,0x04,0x08}  /* , */
};

static int16_t FontIndex(char ch)
{
    if (ch >= '0' && ch <= '9') return (int16_t)(ch - '0');
    if (ch >= 'A' && ch <= 'Z') return (int16_t)(10 + (ch - 'A'));
    if (ch >= 'a' && ch <= 'z') return (int16_t)(10 + (ch - 'a'));
    switch (ch)
    {
        case ':': return 36;
        case '-': return 37;
        case ' ': return 38;
        case '/': return 39;
        case '!': return 40;
        case '%': return 41;
        case '+': return 42;
        case '.': return 43;
        case '=': return 44;
        case ',': return 45;
        default:  return 38;
    }
}

void TFT_DrawChar(uint16_t x, uint16_t y, char ch, uint16_t color, uint8_t scale)
{
    if (scale == 0U) scale = 1U;
    int16_t idx = FontIndex(ch);
    const uint8_t *rows = FONT_5X7[idx];
    for (uint8_t r = 0; r < 7U; r++)
    {
        uint8_t bits = rows[r];
        for (uint8_t c = 0; c < 5U; c++)
        {
            if (bits & (0x10U >> c))
                TFT_FillRect((uint16_t)(x + c * scale), (uint16_t)(y + r * scale), scale, scale, color);
        }
    }
}

void TFT_DrawString(uint16_t x, uint16_t y, const char *s, uint16_t color, uint8_t scale)
{
    if (scale == 0U) scale = 1U;
    uint16_t cx = x;
    while (*s)
    {
        TFT_DrawChar(cx, y, *s, color, scale);
        cx = (uint16_t)(cx + 6U * scale);
        s++;
    }
}

void TFT_DrawBitmap1bpp(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                        const uint8_t *data, uint16_t color)
{
    if (!data) return;
    uint16_t rowBytes = (uint16_t)((w + 7U) / 8U);
    for (uint16_t r = 0; r < h; r++)
    {
        for (uint16_t c = 0; c < w; c++)
        {
            uint8_t byte = data[r * rowBytes + (c >> 3)];
            if (byte & (0x80U >> (c & 7U)))
                TFT_DrawPixel((uint16_t)(x + c), (uint16_t)(y + r), color);
        }
    }
}
