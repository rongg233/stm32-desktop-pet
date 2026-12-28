.syntax unified
.cpu cortex-m3
.thumb

.global g_pfnVectors
.global Default_Handler
.global Reset_Handler

.section .isr_vector,"a",%progbits
.type g_pfnVectors, %object
g_pfnVectors:
    .word _estack
    .word Reset_Handler
    .word NMI_Handler
    .word HardFault_Handler
    .word MemManage_Handler
    .word BusFault_Handler
    .word UsageFault_Handler
    .word 0
    .word 0
    .word 0
    .word 0
    .word SVC_Handler
    .word DebugMon_Handler
    .word 0
    .word PendSV_Handler
    .word SysTick_Handler
    .rept 60
    .word Default_Handler
    .endr
.size g_pfnVectors, .-g_pfnVectors

.section .text.Reset_Handler,"ax",%progbits
.type Reset_Handler, %function
Reset_Handler:
    ldr   sp, =_estack

    ldr   r0, =_sidata
    ldr   r1, =_sdata
    ldr   r2, =_edata
1:  cmp   r1, r2
    bhs   2f
    ldr   r3, [r0], #4
    str   r3, [r1], #4
    b     1b
2:
    ldr   r1, =_sbss
    ldr   r2, =_ebss
    movs  r0, #0
3:  cmp   r1, r2
    bhs   4f
    str   r0, [r1], #4
    b     3b
4:
    bl    SystemInit
    bl    main
5:  b     5b
.size Reset_Handler, .-Reset_Handler

.section .text.Default_Handler,"ax",%progbits
.type Default_Handler, %function
Default_Handler:
    b     Default_Handler
.size Default_Handler, .-Default_Handler

.macro define_default_handler name
    .weak \name
    .thumb_set \name, Default_Handler
.endm

define_default_handler NMI_Handler
define_default_handler HardFault_Handler
define_default_handler MemManage_Handler
define_default_handler BusFault_Handler
define_default_handler UsageFault_Handler
define_default_handler SVC_Handler
define_default_handler DebugMon_Handler
define_default_handler PendSV_Handler
define_default_handler SysTick_Handler
