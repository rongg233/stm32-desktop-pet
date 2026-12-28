#include "system.h"

extern void Buzzer_Tick(void);

volatile uint32_t g_tick_ms = 0;

void GPIO_ConfigPin(GPIO_TypeDef *port, uint8_t pin, uint8_t mode, uint8_t cnf)
{
    uint32_t shift = (uint32_t)(pin & 0x07U) * 4U;
    __IO uint32_t *cr = (pin < 8U) ? &port->CRL : &port->CRH;
    *cr &= ~(0x0FUL << shift);
    *cr |= (((uint32_t)(mode & 0x03U) | ((uint32_t)(cnf & 0x03U) << 2)) << shift);
}

void GPIO_WritePin(GPIO_TypeDef *port, uint8_t pin, uint8_t state)
{
    if (state)
        port->BSRR = (1UL << pin);
    else
        port->BSRR = (1UL << (pin + 16U));
}

void SystemInit(void)
{
    FLASH_REG->ACR = (FLASH_REG->ACR & ~FLASH_ACR_LATENCY_MASK) |
                     FLASH_ACR_LATENCY_2 | FLASH_ACR_PRFTBE;

    RCC->CR |= RCC_CR_HSEON;
    while (!(RCC->CR & RCC_CR_HSERDY)) { }

    RCC->CFGR = RCC_CFGR_PLLSRC | RCC_CFGR_PLLMUL9 |
                RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_ADCPRE_DIV6;
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY)) { }

    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW_MASK) | RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS_MASK) != RCC_CFGR_SWS_PLL) { }

    RCC->APB2ENR = RCC_APB2ENR_AFIOEN | RCC_APB2ENR_IOPAEN |
                   RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPCEN |
                   RCC_APB2ENR_SPI1EN | RCC_APB2ENR_USART1EN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN | RCC_APB1ENR_PWREN;

    AFIO->MAPR |= AFIO_MAPR_SWJ_CFG_JTAGDISABLE;

    SysTick->LOAD = (SYSTEM_CORE_CLOCK / SYS_TICK_HZ) - 1UL;
    SysTick->VAL = 0UL;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE | SysTick_CTRL_TICKINT | SysTick_CTRL_ENABLE;

    GPIO_ConfigPin(GPIOA, 9U, 3U, 2U);
    GPIO_ConfigPin(GPIOA, 10U, 0U, 1U);
    USART1->BRR = SYSTEM_CORE_CLOCK / 115200UL;
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
}

void Delay_ms(uint32_t ms)
{
    uint32_t start = g_tick_ms;
    while ((g_tick_ms - start) < ms) { }
}

void SysTick_Handler(void)
{
    g_tick_ms++;
    Buzzer_Tick();
}

void DBG_PutChar(char ch)
{
    while (!(USART1->SR & USART_SR_TXE)) { }
    USART1->DR = (uint16_t)(uint8_t)ch;
}

void DBG_PutStr(const char *s)
{
    if (!s) return;
    while (*s) DBG_PutChar(*s++);
}

void DBG_U32(uint32_t v)
{
    char buf[11];
    uint8_t i = 0;
    if (v == 0) { DBG_PutChar('0'); return; }
    while (v > 0U) { buf[i++] = (char)('0' + (v % 10U)); v /= 10U; }
    while (i > 0U) DBG_PutChar(buf[--i]);
}

void DBG_PutHex(uint8_t v)
{
    static const char hex[] = "0123456789ABCDEF";
    DBG_PutChar(hex[(v >> 4) & 0x0FU]);
    DBG_PutChar(hex[v & 0x0FU]);
}
