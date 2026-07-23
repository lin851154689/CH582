/*
 * ch582f.ld - CH582F 链接器脚本
 * RISC-V (rv32imac) for WCH CH582F
 *
 * 内存布局:
 *   Flash: 448KB @ 0x00000000 (代码 + 只读数据)
 *   RAM:   32KB  @ 0x20000000 (数据 + BSS + 栈)
 *
 * 注: CH582F 实际有 18KB SRAM + 32KB ROM + 448KB Flash
 *     ROM 区域存放无线协议栈, 用户代码使用 Flash + SRAM
 */

/* 入口点 */
ENTRY(Reset_Handler)

/* 栈大小 (2KB) */
__stack_size = 0x800;

MEMORY
{
    /* Flash: 用户代码区 448KB */
    FLASH (rx)  : ORIGIN = 0x00000000, LENGTH = 448K

    /* SRAM: 用户可用 32KB (实际 18KB SRAM, 剩余由 ROM 映射) */
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 32K
}

/* 栈顶 = RAM 末尾 */
__stack_top = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    /* ═══ 中断向量表 (放在 Flash 起始) ═══ */
    .vectors :
    {
        . = ALIGN(4);
        __vectors_start = .;
        KEEP(*(.vectors))
        . = ALIGN(4);
        __vectors_end = .;
    } > FLASH

    /* ═══ 代码段 ═══ */
    .text :
    {
        . = ALIGN(4);
        __text_start = .;

        *(.text)
        *(.text.*)
        *(.gnu.linkonce.t.*)

        /* 构造函数 / 析构函数 */
        KEEP(*(.init))
        KEEP(*(.fini))

        . = ALIGN(4);
        __text_end = .;
    } > FLASH

    /* ═══ 只读数据 ═══ */
    .rodata :
    {
        . = ALIGN(4);
        __rodata_start = .;

        *(.rodata)
        *(.rodata.*)
        *(.gnu.linkonce.r.*)

        . = ALIGN(4);
        __rodata_end = .;
    } > FLASH

    /* ═══ 已初始化数据 (从 Flash 加载到 RAM) ═══ */
    .data : AT(__rodata_end)
    {
        . = ALIGN(4);
        __data_start = .;

        *(.data)
        *(.data.*)
        *(.gnu.linkonce.d.*)
        *(.sdata)
        *(.sdata.*)

        . = ALIGN(4);
        __data_end = .;
    } > RAM

    /* .data 在 Flash 中的加载地址 */
    __data_load = LOADADDR(.data);

    /* ═══ 未初始化数据 (BSS) ═══ */
    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        __bss_start = .;

        *(.bss)
        *(.bss.*)
        *(.gnu.linkonce.b.*)
        *(.sbss)
        *(.sbss.*)
        *(COMMON)

        . = ALIGN(4);
        __bss_end = .;
    } > RAM

    /* ═══ 堆 (BSS 之后到栈之前) ═══ */
    .heap (NOLOAD) :
    {
        . = ALIGN(8);
        __heap_start = .;

        /* 堆空间: RAM 剩余空间减去栈 */
        . = __stack_top - __stack_size;

        __heap_end = .;
    } > RAM

    /* ═══ 栈 ═══ */
    .stack (NOLOAD) :
    {
        . = ALIGN(16);
        __stack_bottom = .;
        . += __stack_size;
        __stack_top_actual = .;
    } > RAM

    /* ═══ 调试信息 (不加载) ═══ */
    /DISCARD/ :
    {
        *(.comment)
        *(.note.*)
        *(.eh_frame)
        *(.eh_frame_hdr)
    }

    /* ═══ 断言: 确保不超 RAM ═══ */
    ASSERT(__bss_end <= __heap_start, "Error: RAM overflow - BSS exceeds available space")
    ASSERT(__stack_top_actual <= __stack_top, "Error: Stack overflow - no room for stack")
}

/* 提供 C 运行时符号 */
PROVIDE(__stack = __stack_top);
PROVIDE(_end = __bss_end);
PROVIDE(end = __bss_end);
