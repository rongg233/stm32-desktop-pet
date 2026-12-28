#include "buzzer.h"
#include "stm32f103xb.h"
#include "system.h"

#define BUZ_TIM_CLK_HZ 1000000UL

typedef struct
{
    uint16_t freq;
    uint16_t dur_ms;
} Note;

static const Note s_feed[]    = {{523,80},{659,80},{784,180},{0,0}};
static const Note s_play[]    = {{659,70},{880,70},{1047,150},{0,0}};
static const Note s_remind[]  = {{880,160},{0,90},{880,160},{0,90},{1047,260},{0,0}};
static const Note s_hungry[]  = {{392,130},{330,200},{0,0}};
static const Note s_ok[]      = {{784,60},{1047,120},{0,0}};
static const Note s_mode[]    = {{600,55},{0,0}};

static const Note *s_seq = 0;
static uint8_t  s_index = 0U;
static uint16_t s_left_ms = 0U;

void Buzzer_Init(void)
{
    GPIO_ConfigPin(GPIOB, 8U, 3U, 2U); /* PB8 = TIM4_CH3 复用推挽 */

    TIM4->CR1 = 0U;
    TIM4->PSC = 72U - 1U;
    TIM4->ARR = 1000U - 1U;
    TIM4->CCR3 = 0U;
    TIM4->CCMR2 = TIM_CCMR2_OC3M_PWM1 | TIM_CCMR2_OC3PE;
    TIM4->CCER = TIM_CCER_CC3E;
    TIM4->EGR = TIM_EGR_UG;
    TIM4->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
}

static void Buzzer_SetFreq(uint16_t freq)
{
    if (freq == 0U)
    {
        TIM4->CCR3 = 0U;
        return;
    }
    uint32_t arr = BUZ_TIM_CLK_HZ / freq;
    if (arr < 2U) arr = 2U;
    TIM4->ARR = (uint32_t)(arr - 1U);
    TIM4->CCR3 = arr >> 1;
}

void Buzzer_Play(uint8_t melody_id)
{
    switch (melody_id)
    {
        case MELODY_FEED:   s_seq = s_feed;   break;
        case MELODY_PLAY:   s_seq = s_play;   break;
        case MELODY_REMIND: s_seq = s_remind; break;
        case MELODY_HUNGRY: s_seq = s_hungry; break;
        case MELODY_OK:     s_seq = s_ok;     break;
        case MELODY_MODE:   s_seq = s_mode;   break;
        default:            s_seq = s_ok;     break;
    }
    s_index = 0U;
    s_left_ms = 0U;
    Buzzer_SetFreq(s_seq[0].freq);
    s_left_ms = s_seq[0].dur_ms;
}

void Buzzer_Stop(void)
{
    s_seq = 0;
    s_index = 0U;
    s_left_ms = 0U;
    TIM4->CCR3 = 0U;
}

uint8_t Buzzer_IsPlaying(void)
{
    return (s_seq != 0) ? 1U : 0U;
}

void Buzzer_Tick(void)
{
    if (!s_seq) return;
    if (s_left_ms > 0U)
    {
        s_left_ms--;
        return;
    }
    s_index++;
    if (s_seq[s_index].freq == 0U && s_seq[s_index].dur_ms == 0U)
    {
        Buzzer_Stop();
        return;
    }
    Buzzer_SetFreq(s_seq[s_index].freq);
    s_left_ms = s_seq[s_index].dur_ms;
}
