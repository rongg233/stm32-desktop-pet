#ifndef __SYSTEM_H
#define __SYSTEM_H

#include <stdint.h>
#include "stm32f103xb.h"

#define SYS_TICK_HZ   1000UL
#define SYSTEM_CORE_CLOCK 72000000UL

#if defined(__CC_ARM) || defined(__ARMCC_VERSION)
  #define CPU_NOP() __nop()
#else
  #define CPU_NOP() __asm__ volatile ("nop")
#endif

extern volatile uint32_t g_tick_ms;

void SystemInit(void);
void Delay_ms(uint32_t ms);
void GPIO_ConfigPin(GPIO_TypeDef *port, uint8_t pin, uint8_t mode, uint8_t cnf);
void GPIO_WritePin(GPIO_TypeDef *port, uint8_t pin, uint8_t state);

void DBG_PutChar(char ch);
void DBG_PutStr(const char *s);
void DBG_U32(uint32_t v);
void DBG_PutHex(uint8_t v);

#endif
