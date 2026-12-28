#ifndef __TFT_ST7735_H
#define __TFT_ST7735_H

#include <stdint.h>

#define TFT_WIDTH   128U
#define TFT_HEIGHT  128U

/* 若你的屏幕颜色反相或画面镜像，修改下面两个宏后重新编译即可 */
#define ST7735_INVERSION   1
#define ST7735_MADCTL_VAL  0xC0U

#define RGB565(r, g, b) ((uint16_t)((((uint16_t)(r) & 0xF8U) << 8) | \
                                    (((uint16_t)(g) & 0xFCU) << 3) | \
                                    (((uint16_t)(b) >> 3))))

#define TFT_BLACK      RGB565(0,   0,   0)
#define TFT_WHITE      RGB565(255, 255, 255)
#define TFT_RED        RGB565(255,  70,  70)
#define TFT_GREEN      RGB565( 70, 210, 120)
#define TFT_BLUE       RGB565( 70, 140, 245)
#define TFT_YELLOW     RGB565(255, 215,  70)
#define TFT_PINK       RGB565(255, 130, 175)
#define TFT_ORANGE     RGB565(255, 155,  70)
#define TFT_CYAN       RGB565( 90, 220, 230)
#define TFT_LIGHTGRAY  RGB565(205, 215, 225)
#define TFT_DARKGRAY   RGB565( 55,  62,  75)
#define TFT_BG         RGB565(232, 244, 252)

void TFT_Init(void);
void TFT_SetBacklight(uint8_t on);
void TFT_FillScreen(uint16_t color);
void TFT_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void TFT_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void TFT_DrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
void TFT_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void TFT_FillCircle(uint16_t cx, uint16_t cy, uint16_t r, uint16_t color);
void TFT_DrawCircle(uint16_t cx, uint16_t cy, uint16_t r, uint16_t color);
void TFT_DrawChar(uint16_t x, uint16_t y, char ch, uint16_t color, uint8_t scale);
void TFT_DrawString(uint16_t x, uint16_t y, const char *s, uint16_t color, uint8_t scale);
void TFT_DrawBitmap1bpp(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                        const uint8_t *data, uint16_t color);

#endif
