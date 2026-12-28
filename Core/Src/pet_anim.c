#include "pet_anim.h"
#include "pet_app.h"
#include "tft_st7735.h"
#include "rtc_ds1302.h"

static const uint8_t HEART_11X7[14] =
{
    0x31U, 0x80U,
    0x7BU, 0xC0U,
    0x7FU, 0xC0U,
    0x3FU, 0x80U,
    0x1FU, 0x00U,
    0x0EU, 0x00U,
    0x04U, 0x00U
};

static uint16_t FaceColor(uint8_t state)
{
    switch (state)
    {
        case PET_STATE_HAPPY:   return RGB565(255, 224, 110);
        case PET_STATE_EATING:  return RGB565(255, 215, 130);
        case PET_STATE_HUNGRY:  return RGB565(255, 195, 145);
        case PET_STATE_SLEEP:   return RGB565(205, 215, 245);
        case PET_STATE_REMIND:  return RGB565(255, 165, 165);
        case PET_STATE_SETTING: return RGB565(170, 232, 220);
        default:                return RGB565(255, 225, 145);
    }
}

static void DrawHeart(uint16_t x, uint16_t y, uint16_t color)
{
    TFT_DrawBitmap1bpp(x, y, 11U, 7U, HEART_11X7, color);
}

static void DrawBar(uint16_t x, uint16_t y, uint8_t value, uint16_t color)
{
    TFT_DrawRect(x, y, 36U, 6U, TFT_DARKGRAY);
    uint16_t fill = (uint16_t)((uint32_t)value * 34U / 100U);
    if (fill > 0U) TFT_FillRect((uint16_t)(x + 1U), (uint16_t)(y + 1U), fill, 4U, color);
}

static void DrawStatusBars(void)
{
    TFT_FillRect(0U, 0U, TFT_WIDTH, 20U, RGB565(245, 250, 255));
    TFT_DrawString(3U, 6U, "H:", TFT_DARKGRAY, 1U);
    DrawBar(17U, 6U, g_pet.hunger, g_pet.hunger >= 70U ? TFT_RED : TFT_ORANGE);
    TFT_DrawString(58U, 6U, "M:", TFT_DARKGRAY, 1U);
    DrawBar(72U, 6U, g_pet.mood, g_pet.mood >= 50U ? TFT_GREEN : TFT_BLUE);
}

static void DrawFooter(uint32_t remain_min)
{
    TFT_FillRect(0U, 106U, TFT_WIDTH, 22U, RGB565(220, 235, 248));
    TFT_FillRect(0U, 106U, TFT_WIDTH, 1U, RGB565(165, 195, 225));

    const char *label = "IDLE";
    uint16_t color = TFT_DARKGRAY;
    switch (g_pet.state)
    {
        case PET_STATE_HAPPY:   label = "HAPPY";  color = TFT_GREEN;  break;
        case PET_STATE_EATING:  label = "EAT";    color = TFT_ORANGE; break;
        case PET_STATE_HUNGRY:  label = "HUNGRY"; color = TFT_RED;    break;
        case PET_STATE_SLEEP:   label = "SLEEP";  color = TFT_BLUE;   break;
        case PET_STATE_REMIND:  label = "SIT !";  color = TFT_RED;    break;
        case PET_STATE_SETTING: label = "SET";    color = TFT_BLUE;   break;
        default: break;
    }
    TFT_DrawString(4U, 112U, label, color, 1U);

    if (g_pet.state == PET_STATE_SETTING)
    {
        char buf[16];
        buf[0] = 'R'; buf[1] = 'E'; buf[2] = 'M'; buf[3] = ' ';
        buf[4] = (char)('0' + (g_pet.remind_min / 10U));
        buf[5] = (char)('0' + (g_pet.remind_min % 10U));
        buf[6] = 'M'; buf[7] = '\0';
        TFT_DrawString(78U, 112U, buf, TFT_DARKGRAY, 1U);
    }
    else if (g_pet.state == PET_STATE_REMIND)
    {
        TFT_DrawString(72U, 112U, "STAND UP!", TFT_RED, 1U);
    }
    else
    {
        char buf[16];
        buf[0] = 'S'; buf[1] = 'I'; buf[2] = 'T'; buf[3] = ' ';
        buf[4] = (char)('0' + ((remain_min / 10U) % 10U));
        buf[5] = (char)('0' + (remain_min % 10U));
        buf[6] = 'M'; buf[7] = '\0';
        TFT_DrawString(82U, 112U, buf, TFT_DARKGRAY, 1U);
    }
    if (g_pet.demo_mode) TFT_DrawString(44U, 112U, "DEMO", TFT_RED, 1U);
}

static void DrawFaceBase(uint16_t cx, uint16_t cy, uint8_t state, uint32_t frame)
{
    uint16_t face = FaceColor(state);
    TFT_FillCircle((uint16_t)(cx - 29U), (uint16_t)(cy - 27U), 9U, face);
    TFT_FillCircle((uint16_t)(cx + 29U), (uint16_t)(cy - 27U), 9U, face);
    TFT_FillCircle(cx, cy, 38U, face);
    TFT_DrawCircle(cx, cy, 38U, RGB565(215, 175, 110));
    TFT_FillCircle((uint16_t)(cx - 22U), (uint16_t)(cy + 10U), 6U, TFT_PINK);
    TFT_FillCircle((uint16_t)(cx + 22U), (uint16_t)(cy + 10U), 6U, TFT_PINK);
    (void)frame;
}

static void DrawEyes(uint16_t cx, uint16_t cy, uint8_t state, uint32_t frame)
{
    uint16_t exL = (uint16_t)(cx - 15U);
    uint16_t exR = (uint16_t)(cx + 15U);
    uint16_t ey  = (uint16_t)(cy - 8U);

    if (state == PET_STATE_SLEEP)
    {
        TFT_DrawLine((int16_t)(exL - 6), (int16_t)(ey + 2), (int16_t)exL, (int16_t)(ey + 6), TFT_DARKGRAY);
        TFT_DrawLine((int16_t)exL, (int16_t)(ey + 6), (int16_t)(exL + 6), (int16_t)(ey + 2), TFT_DARKGRAY);
        TFT_DrawLine((int16_t)(exR - 6), (int16_t)(ey + 2), (int16_t)exR, (int16_t)(ey + 6), TFT_DARKGRAY);
        TFT_DrawLine((int16_t)exR, (int16_t)(ey + 6), (int16_t)(exR + 6), (int16_t)(ey + 2), TFT_DARKGRAY);
        return;
    }
    if (state == PET_STATE_HAPPY)
    {
        TFT_DrawLine((int16_t)(exL - 6), (int16_t)(ey + 3), (int16_t)exL, (int16_t)(ey - 4), TFT_DARKGRAY);
        TFT_DrawLine((int16_t)exL, (int16_t)(ey - 4), (int16_t)(exL + 6), (int16_t)(ey + 3), TFT_DARKGRAY);
        TFT_DrawLine((int16_t)(exR - 6), (int16_t)(ey + 3), (int16_t)exR, (int16_t)(ey - 4), TFT_DARKGRAY);
        TFT_DrawLine((int16_t)exR, (int16_t)(ey - 4), (int16_t)(exR + 6), (int16_t)(ey + 3), TFT_DARKGRAY);
        return;
    }
    if ((state == PET_STATE_IDLE || state == PET_STATE_SETTING) && (frame % 28U >= 26U))
    {
        TFT_FillRect((uint16_t)(exL - 6U), ey, 12U, 2U, TFT_DARKGRAY);
        TFT_FillRect((uint16_t)(exR - 6U), ey, 12U, 2U, TFT_DARKGRAY);
        return;
    }

    uint8_t r = (state == PET_STATE_REMIND) ? 8U : 7U;
    TFT_FillCircle(exL, ey, r, TFT_DARKGRAY);
    TFT_FillCircle(exR, ey, r, TFT_DARKGRAY);
    TFT_FillCircle((uint16_t)(exL - 2U), (uint16_t)(ey - 2U), 2U, TFT_WHITE);
    TFT_FillCircle((uint16_t)(exR - 2U), (uint16_t)(ey - 2U), 2U, TFT_WHITE);

    if (state == PET_STATE_HUNGRY)
    {
        TFT_DrawLine((int16_t)(exL - 8), (int16_t)(ey - 12), (int16_t)(exL - 2), (int16_t)(ey - 9), TFT_DARKGRAY);
        TFT_DrawLine((int16_t)(exR + 8), (int16_t)(ey - 12), (int16_t)(exR + 2), (int16_t)(ey - 9), TFT_DARKGRAY);
        TFT_FillCircle((uint16_t)(exR + 7U), (uint16_t)(ey + 10U), 3U, TFT_BLUE);
    }
}

static void DrawMouth(uint16_t cx, uint16_t cy, uint8_t state, uint32_t frame)
{
    uint16_t my = (uint16_t)(cy + 12U);
    switch (state)
    {
        case PET_STATE_HAPPY:
            TFT_FillCircle(cx, my, 9U, TFT_DARKGRAY);
            TFT_FillCircle(cx, (uint16_t)(my + 5U), 5U, TFT_PINK);
            break;
        case PET_STATE_EATING:
            if (frame & 1U)
                TFT_FillCircle(cx, my, 7U, TFT_DARKGRAY);
            else
                TFT_FillRect((uint16_t)(cx - 7U), my, 14U, 3U, TFT_DARKGRAY);
            break;
        case PET_STATE_HUNGRY:
            TFT_DrawLine((int16_t)(cx - 9), (int16_t)(my + 2), (int16_t)(cx - 3), (int16_t)(my - 2), TFT_DARKGRAY);
            TFT_DrawLine((int16_t)(cx - 3), (int16_t)(my - 2), (int16_t)(cx + 3), (int16_t)(my + 2), TFT_DARKGRAY);
            TFT_DrawLine((int16_t)(cx + 3), (int16_t)(my + 2), (int16_t)(cx + 9), (int16_t)(my - 2), TFT_DARKGRAY);
            break;
        case PET_STATE_SLEEP:
            TFT_DrawCircle(cx, (uint16_t)(my + 2U), 4U, TFT_DARKGRAY);
            break;
        case PET_STATE_REMIND:
            TFT_FillCircle(cx, my, 6U, TFT_DARKGRAY);
            break;
        default:
            TFT_DrawLine((int16_t)(cx - 8), (int16_t)my, (int16_t)(cx - 3), (int16_t)(my + 4), TFT_DARKGRAY);
            TFT_DrawLine((int16_t)(cx - 3), (int16_t)(my + 4), (int16_t)(cx + 3), (int16_t)(my + 4), TFT_DARKGRAY);
            TFT_DrawLine((int16_t)(cx + 3), (int16_t)(my + 4), (int16_t)(cx + 8), (int16_t)my, TFT_DARKGRAY);
            break;
    }
}

static void DrawDecor(uint8_t state, uint32_t frame)
{
    uint16_t y;
    switch (state)
    {
        case PET_STATE_HAPPY:
            y = (uint16_t)(24U - (frame % 12U));
            DrawHeart(10U, y, TFT_RED);
            DrawHeart(104U, (uint16_t)(34U - ((frame + 4U) % 12U)), TFT_PINK);
            break;
        case PET_STATE_EATING:
            TFT_FillCircle((uint16_t)(106U - (frame % 4U)), 90U, 5U, RGB565(245, 235, 200));
            TFT_DrawCircle((uint16_t)(106U - (frame % 4U)), 90U, 5U, TFT_ORANGE);
            break;
        case PET_STATE_HUNGRY:
            TFT_FillRect(96U, 26U, 20U, 14U, TFT_WHITE);
            TFT_DrawRect(96U, 26U, 20U, 14U, TFT_RED);
            TFT_DrawString(103U, 29U, "!", TFT_RED, 1U);
            TFT_FillRect(10U, 88U, 22U, 8U, TFT_ORANGE);
            TFT_FillCircle(21U, 87U, 5U, TFT_WHITE);
            break;
        case PET_STATE_SLEEP:
            TFT_DrawString((uint16_t)(94U + (frame % 5U)), (uint16_t)(30U - ((frame / 2U) % 10U)), "Z", TFT_BLUE, 1U);
            TFT_DrawString((uint16_t)(104U + (frame % 5U)), (uint16_t)(20U - ((frame / 2U) % 10U)), "z", TFT_BLUE, 1U);
            break;
        case PET_STATE_REMIND:
            if (frame & 1U)
            {
                TFT_DrawRect(1U, 21U, 126U, 84U, TFT_RED);
                TFT_FillRect(6U, 26U, 18U, 14U, TFT_WHITE);
                TFT_DrawRect(6U, 26U, 18U, 14U, TFT_RED);
                TFT_DrawString(13U, 29U, "!", TFT_RED, 1U);
            }
            break;
        case PET_STATE_SETTING:
            TFT_DrawString(8U, 28U, "REM", TFT_BLUE, 1U);
            TFT_FillRect(8U, 38U, 30U, 4U, TFT_LIGHTGRAY);
            TFT_FillRect(8U, 38U, (uint16_t)(g_pet.remind_min / 2U), 4U, TFT_BLUE);
            break;
        default:
            if ((frame / 12U) & 1U) DrawHeart(102U, 30U, TFT_PINK);
            break;
    }
}

void Anim_Init(void)
{
    TFT_FillScreen(TFT_BG);
    TFT_FillRect(0U, 104U, TFT_WIDTH, 2U, RGB565(185, 210, 235));
}

void Anim_Render(uint32_t frame)
{
    uint32_t remain_min = Pet_RemainingSitMinutes();
    DrawStatusBars();
    TFT_FillRect(0U, 21U, TFT_WIDTH, 84U, TFT_BG);
    TFT_FillRect(0U, 104U, TFT_WIDTH, 2U, RGB565(185, 210, 235));

    int16_t bob = 0;
    if (g_pet.state == PET_STATE_IDLE) bob = (frame % 20U < 10U) ? 0 : -2;
    if (g_pet.state == PET_STATE_HAPPY) bob = (frame % 4U < 2U) ? -4 : 0;
    if (g_pet.state == PET_STATE_EATING) bob = (frame & 1U) ? -2 : 0;

    uint16_t cx = 64U;
    uint16_t cy = (uint16_t)((int16_t)62 + bob);
    DrawFaceBase(cx, cy, g_pet.state, frame);
    DrawEyes(cx, cy, g_pet.state, frame);
    DrawMouth(cx, cy, g_pet.state, frame);
    DrawDecor(g_pet.state, frame);
    DrawFooter(remain_min);
}
