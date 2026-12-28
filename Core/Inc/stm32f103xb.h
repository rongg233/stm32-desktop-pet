#ifndef __STM32F103XB_H
#define __STM32F103XB_H

#include <stdint.h>

#define __IO volatile

#define FLASH_BASE            0x08000000UL
#define SRAM_BASE             0x20000000UL
#define PERIPH_BASE           0x40000000UL
#define APB1PERIPH_BASE       PERIPH_BASE
#define APB2PERIPH_BASE       (PERIPH_BASE + 0x00010000UL)
#define AHBPERIPH_BASE        (PERIPH_BASE + 0x00020000UL)

#define RCC_BASE              (AHBPERIPH_BASE + 0x00001000UL)
#define FLASH_REG_BASE        (AHBPERIPH_BASE + 0x00002000UL)
#define CRC_BASE              (AHBPERIPH_BASE + 0x00003000UL)

#define AFIO_BASE             (APB2PERIPH_BASE + 0x00000000UL)
#define EXTI_BASE             (APB2PERIPH_BASE + 0x00000400UL)
#define GPIOA_BASE            (APB2PERIPH_BASE + 0x00000800UL)
#define GPIOB_BASE            (APB2PERIPH_BASE + 0x00000C00UL)
#define GPIOC_BASE            (APB2PERIPH_BASE + 0x00001000UL)
#define GPIOD_BASE            (APB2PERIPH_BASE + 0x00001400UL)
#define ADC1_BASE             (APB2PERIPH_BASE + 0x00002400UL)
#define TIM1_BASE             (APB2PERIPH_BASE + 0x00002C00UL)
#define SPI1_BASE             (APB2PERIPH_BASE + 0x00003000UL)
#define USART1_BASE           (APB2PERIPH_BASE + 0x00003800UL)

#define TIM2_BASE             (APB1PERIPH_BASE + 0x00000000UL)
#define TIM3_BASE             (APB1PERIPH_BASE + 0x00000400UL)
#define TIM4_BASE             (APB1PERIPH_BASE + 0x00000800UL)
#define I2C1_BASE             (APB1PERIPH_BASE + 0x00005400UL)
#define PWR_BASE              (APB1PERIPH_BASE + 0x00007000UL)

#define SCS_BASE              (0xE000E000UL)
#define SysTick_BASE          (SCS_BASE + 0x0010UL)
#define NVIC_BASE             (SCS_BASE + 0x0100UL)
#define SCB_BASE              (SCS_BASE + 0x0D00UL)

typedef struct
{
    __IO uint32_t CR;
    __IO uint32_t CFGR;
    __IO uint32_t CIR;
    __IO uint32_t APB2RSTR;
    __IO uint32_t APB1RSTR;
    __IO uint32_t AHBENR;
    __IO uint32_t APB2ENR;
    __IO uint32_t APB1ENR;
    __IO uint32_t BDCR;
    __IO uint32_t CSR;
} RCC_TypeDef;

typedef struct
{
    __IO uint32_t ACR;
    __IO uint32_t KEYR;
    __IO uint32_t OPTKEYR;
    __IO uint32_t SR;
    __IO uint32_t CR;
    __IO uint32_t AR;
    __IO uint32_t RESERVED;
    __IO uint32_t OBR;
    __IO uint32_t WRPR;
} FLASH_TypeDef;

typedef struct
{
    __IO uint32_t CRL;
    __IO uint32_t CRH;
    __IO uint32_t IDR;
    __IO uint32_t ODR;
    __IO uint32_t BSRR;
    __IO uint32_t BRR;
    __IO uint32_t LCKR;
} GPIO_TypeDef;

typedef struct
{
    __IO uint32_t EVCR;
    __IO uint32_t MAPR;
    __IO uint32_t EXTICR[4];
    uint32_t      RESERVED0;
    __IO uint32_t MAPR2;
} AFIO_TypeDef;

typedef struct
{
    __IO uint16_t CR1;
    uint16_t      RESERVED0;
    __IO uint16_t CR2;
    uint16_t      RESERVED1;
    __IO uint16_t SR;
    uint16_t      RESERVED2;
    __IO uint16_t DR;
    uint16_t      RESERVED3;
    __IO uint16_t CRCPR;
    uint16_t      RESERVED4;
    __IO uint16_t RXCRCR;
    uint16_t      RESERVED5;
    __IO uint16_t TXCRCR;
    uint16_t      RESERVED6;
} SPI_TypeDef;

typedef struct
{
    __IO uint32_t CR1;
    __IO uint32_t CR2;
    __IO uint32_t SMCR;
    __IO uint32_t DIER;
    __IO uint32_t SR;
    __IO uint32_t EGR;
    __IO uint32_t CCMR1;
    __IO uint32_t CCMR2;
    __IO uint32_t CCER;
    __IO uint32_t CNT;
    __IO uint32_t PSC;
    __IO uint32_t ARR;
    __IO uint32_t RCR;
    __IO uint32_t CCR1;
    __IO uint32_t CCR2;
    __IO uint32_t CCR3;
    __IO uint32_t CCR4;
    __IO uint32_t BDTR;
    __IO uint32_t DCR;
    __IO uint32_t DMAR;
} TIM_TypeDef;

typedef struct
{
    __IO uint16_t SR;
    uint16_t      RESERVED0;
    __IO uint16_t DR;
    uint16_t      RESERVED1;
    __IO uint16_t BRR;
    uint16_t      RESERVED2;
    __IO uint16_t CR1;
    uint16_t      RESERVED3;
    __IO uint16_t CR2;
    uint16_t      RESERVED4;
    __IO uint16_t CR3;
    uint16_t      RESERVED5;
    __IO uint16_t GTPR;
    uint16_t      RESERVED6;
} USART_TypeDef;

typedef struct
{
    __IO uint32_t CTRL;
    __IO uint32_t LOAD;
    __IO uint32_t VAL;
    __IO uint32_t CALIB;
} SysTick_TypeDef;

#define RCC              ((RCC_TypeDef *)RCC_BASE)
#define FLASH_REG        ((FLASH_TypeDef *)FLASH_REG_BASE)
#define GPIOA            ((GPIO_TypeDef *)GPIOA_BASE)
#define GPIOB            ((GPIO_TypeDef *)GPIOB_BASE)
#define GPIOC            ((GPIO_TypeDef *)GPIOC_BASE)
#define GPIOD            ((GPIO_TypeDef *)GPIOD_BASE)
#define AFIO             ((AFIO_TypeDef *)AFIO_BASE)
#define SPI1             ((SPI_TypeDef *)SPI1_BASE)
#define TIM4             ((TIM_TypeDef *)TIM4_BASE)
#define USART1           ((USART_TypeDef *)USART1_BASE)
#define SysTick          ((SysTick_TypeDef *)SysTick_BASE)

#define RCC_CR_HSEON             (1UL << 16)
#define RCC_CR_HSERDY            (1UL << 17)
#define RCC_CR_PLLON             (1UL << 24)
#define RCC_CR_PLLRDY            (1UL << 25)

#define RCC_CFGR_SW_MASK         0x00000003UL
#define RCC_CFGR_SW_PLL          0x00000002UL
#define RCC_CFGR_SWS_MASK        0x0000000CUL
#define RCC_CFGR_SWS_PLL         0x00000008UL
#define RCC_CFGR_PLLSRC          (1UL << 16)
#define RCC_CFGR_PLLMUL9         (7UL << 18)
#define RCC_CFGR_PPRE1_DIV2      (4UL << 8)
#define RCC_CFGR_ADCPRE_DIV6     (2UL << 14)

#define RCC_APB2ENR_AFIOEN       (1UL << 0)
#define RCC_APB2ENR_IOPAEN       (1UL << 2)
#define RCC_APB2ENR_IOPBEN       (1UL << 3)
#define RCC_APB2ENR_IOPCEN       (1UL << 4)
#define RCC_APB2ENR_SPI1EN       (1UL << 12)
#define RCC_APB2ENR_USART1EN     (1UL << 14)
#define RCC_APB1ENR_TIM4EN       (1UL << 4)
#define RCC_APB1ENR_PWREN        (1UL << 28)

#define FLASH_ACR_LATENCY_MASK   0x07UL
#define FLASH_ACR_LATENCY_2      0x02UL
#define FLASH_ACR_PRFTBE         (1UL << 4)

#define AFIO_MAPR_SWJ_CFG_JTAGDISABLE (2UL << 24)

#define SPI_CR1_CPOL             (1UL << 1)
#define SPI_CR1_CPHA             (1UL << 0)
#define SPI_CR1_MSTR             (1UL << 2)
#define SPI_CR1_BR_DIV4          (1UL << 3)
#define SPI_CR1_SPE              (1UL << 6)
#define SPI_CR1_SSM              (1UL << 9)
#define SPI_CR1_SSI              (1UL << 8)
#define SPI_SR_TXE               (1UL << 1)
#define SPI_SR_RXNE              (1UL << 0)
#define SPI_SR_BSY               (1UL << 7)

#define TIM_CR1_CEN              (1UL << 0)
#define TIM_CR1_ARPE             (1UL << 7)
#define TIM_CCMR1_OC2M_PWM1      (6UL << 8)
#define TIM_CCMR2_OC3M_PWM1      (6UL << 4)
#define TIM_CCMR2_OC3PE          (1UL << 3)
#define TIM_CCER_CC3E            (1UL << 8)
#define TIM_EGR_UG               (1UL << 0)

#define USART_SR_TXE             (1UL << 7)
#define USART_SR_RXNE            (1UL << 5)
#define USART_CR1_UE             (1UL << 13)
#define USART_CR1_RE             (1UL << 2)
#define USART_CR1_TE             (1UL << 3)

#define SysTick_CTRL_ENABLE      (1UL << 0)
#define SysTick_CTRL_TICKINT     (1UL << 1)
#define SysTick_CTRL_CLKSOURCE   (1UL << 2)
#define SysTick_CTRL_COUNTFLAG   (1UL << 16)

static inline void __NVIC_EnableIRQ(uint8_t irq)
{
    volatile uint32_t *iser = (volatile uint32_t *)(NVIC_BASE + 0x00UL);
    iser[irq >> 5] = 1UL << (irq & 0x1FUL);
}

#endif
