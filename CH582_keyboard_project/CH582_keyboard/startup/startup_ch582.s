/*
 * startup_ch582.s - CH582F RISC-V 启动代码
 * Startup assembly for WCH CH582F (rv32imac)
 *
 * 功能:
 * - 定义中断向量表 (Interrupt vector table)
 * - 初始化栈指针 (Stack pointer init)
 * - 清零 BSS 段 (BSS zero-clear)
 * - 跳转到 main() (Jump to main)
 */

    .section .vectors, "ax"
    .globl _start
    .type  _start, @function

/* ============================================================
 * 中断向量表 / Interrupt Vector Table
 * CH582 RISC-V 使用 WCH 自定义中断快速入口
 * ============================================================ */
    .align 4
_vector_table:
    j   Reset_Handler       /* 0x00 - Reset */
    j   Default_Handler     /* 0x04 - NMI */
    j   Default_Handler     /* 0x08 - HardFault */
    j   Default_Handler     /* 0x0C - reserved */
    j   Default_Handler     /* 0x10 - reserved */
    j   Default_Handler     /* 0x14 - reserved */
    j   Default_Handler     /* 0x18 - reserved */
    j   Default_Handler     /* 0x1C - reserved */
    j   Default_Handler     /* 0x20 - reserved */
    j   Default_Handler     /* 0x24 - reserved */
    j   Default_Handler     /* 0x28 - reserved */
    j   Default_Handler     /* 0x2C - reserved */
    j   SysTick_Handler     /* 0x30 - SysTick */
    j   Default_Handler     /* 0x34 - reserved */
    j   Default_Handler     /* 0x38 - SWI */
    j   Default_Handler     /* 0x3C - reserved */

    /* 外设中断 (Peripheral interrupts) */
    j   TIMER0_IRQHandler   /* 0x40 - TMR0 */
    j   Default_Handler     /* 0x44 - GPIOA */
    j   Default_Handler     /* 0x48 - GPIOB */
    j   Default_Handler     /* 0x4C - SPI0 */
    j   Default_Handler     /* 0x50 - BB_IRQHandler (2.4G RF) */
    j   Default_Handler     /* 0x54 - LLE_IRQHandler */
    j   USB_IRQHandler      /* 0x58 - USB */
    j   Default_Handler     /* 0x5C - USB2 */
    j   Default_Handler     /* 0x60 - UART0 */
    j   Default_Handler     /* 0x64 - UART1 */
    j   Default_Handler     /* 0x68 - RTC */
    j   Default_Handler     /* 0x6C - ADC */
    j   Default_Handler     /* 0x70 - I2C */
    j   Default_Handler     /* 0x74 - PWMX */
    j   Default_Handler     /* 0x78 - TMR1 */
    j   Default_Handler     /* 0x7C - TMR2 */
    j   Default_Handler     /* 0x80 - UART2 */
    j   Default_Handler     /* 0x84 - UART3 */
    j   Default_Handler     /* 0x88 - WDOG */
    .space (256 - 0x8C)     /* 填充到 256 字节 */

/* ============================================================
 * 复位处理函数 / Reset Handler
 * ============================================================ */
    .section .text.Reset_Handler
    .globl Reset_Handler
    .type  Reset_Handler, @function

Reset_Handler:
    /* 1. 禁用全局中断 / Disable global interrupts */
    csrw    mstatus, zero

    /* 2. 设置栈指针 / Set stack pointer */
    la      sp, __stack_top

    /* 3. 设置全局指针 / Set global pointer */
    .option push
    .option norelax
    la      gp, __global_pointer$
    .option pop

    /* 4. 清零 BSS 段 / Zero-clear BSS section */
    la      t0, __bss_start
    la      t1, __bss_end
_bss_clear:
    bge     t0, t1, _bss_done
    sw      zero, 0(t0)
    addi    t0, t0, 4
    j       _bss_clear
_bss_done:

    /* 5. 复制 .data 段从 Flash 到 RAM */
    la      t0, __data_load      /* Flash 源地址 */
    la      t1, __data_start     /* RAM 目标地址 */
    la      t2, __data_end       /* RAM 结束地址 */
_data_copy:
    bge     t1, t2, _data_done
    lw      t3, 0(t0)
    sw      t3, 0(t1)
    addi    t0, t0, 4
    addi    t1, t1, 4
    j       _data_copy
_data_done:

    /* 6. 配置 WCH 中断快速入口 / Configure WCH fast interrupt */
    la      t0, _vector_table
    csrw    0x804, t0            /* mtvec = vector table base (WCH specific) */

    /* 7. 使能全局中断 / Enable global interrupts */
    li      t0, 0x0888           /* MIE + MPIE */
    csrw    mstatus, t0

    /* 8. 跳转到 main() / Jump to main */
    jal     main

    /* 9. main 返回后死循环 / Infinite loop if main returns */
_halt:
    j       _halt

    .size Reset_Handler, . - Reset_Handler

/* ============================================================
 * 默认中断处理函数 / Default Interrupt Handler
 * ============================================================ */
    .section .text.Default_Handler
    .weak  Default_Handler
    .type  Default_Handler, @function

Default_Handler:
    /* WCH 快速中断入口 / WCH fast interrupt entry */
    /* 保存上下文 / Save context */
    addi    sp, sp, -16
    sw      t0, 0(sp)
    sw      t1, 4(sp)
    sw      t2, 8(sp)
    sw      ra, 12(sp)

    /* 读取中断原因 / Read interrupt cause */
    csrr    t0, mcause
    /* TODO: 分发到具体 ISR / Dispatch to specific ISR */

    /* 恢复上下文 / Restore context */
    lw      t0, 0(sp)
    lw      t1, 4(sp)
    lw      t2, 8(sp)
    lw      ra, 12(sp)
    addi    sp, sp, 16
    mret

    .size Default_Handler, . - Default_Handler

/* ============================================================
 * 弱符号: 外设 ISR (用户代码可覆盖) / Weak peripheral ISRs
 * ============================================================ */
    .section .text
    .weak  SysTick_Handler
    .type  SysTick_Handler, @function
SysTick_Handler:
    addi    sp, sp, -16
    sw      ra, 12(sp)
    /* 用户定义的 SysTick ISR 会覆盖此弱符号 */
    lw      ra, 12(sp)
    addi    sp, sp, 16
    mret
    .size  SysTick_Handler, . - SysTick_Handler

/* ============================================================
 * 全局指针符号 / Global pointer symbol
 * ============================================================ */
    .section .sdata
    .globl __global_pointer$
    .hidden __global_pointer$
    .type  __global_pointer$, @object
    .align 2
__global_pointer$:
    .word  0
