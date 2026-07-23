/**
 * @file ch58x_reg.h
 * @brief CH582/CH58x RISC-V MCU Register Definitions
 *
 * Minimal register definitions for USB HID keyboard firmware.
 * Based on CH582 datasheet and WCH EVT reference.
 * When compiling with MounRiver Studio, you may replace this with
 * the official CH58x_common.h from the WCH SDK.
 */

#ifndef __CH58X_REG_H__
#define __CH58X_REG_H__

#include <stdint.h>

/* ============================================================
 * Memory Map Base Addresses
 * ============================================================ */
#define FLASH_BASE          0x00000000UL
#define SRAM_BASE           0x20000000UL

/* ============================================================
 * System Clock
 * ============================================================ */

/* System clock source selection */
#define CLK_SOURCE_HSE      0x00
#define CLK_SOURCE_HSI      0x01
#define CLK_SOURCE_PLL_60MHz  0x02
#define CLK_SOURCE_PLL_48MHz  0x03
#define CLK_SOURCE_PLL_32MHz  0x04

/* Clock configuration register (simplified) */
#define R32_SAFE_ACCESS_SIG1  (*((volatile uint32_t *)0x40001040))
#define R32_SAFE_ACCESS_SIG2  (*((volatile uint32_t *)0x40001044))
#define R8_SAFE_ACCESS_SIG    (*((volatile uint8_t  *)0x40001040))
#define R8_SAFE_ACCESS_SIG1   0x57
#define R8_SAFE_ACCESS_SIG2   0xA8

/* System clock configuration */
#define R8_HFCK_PWR_CTRL     (*((volatile uint8_t  *)0x40001046))
#define R16_CLK_SYS_CFG      (*((volatile uint16_t *)0x40001048))

/* Clock PLL config */
#define RB_CLK_PLL_MOD        0x01    /* PLL mode bit */
#define RB_CLK_SYS_MOD        0x02    /* System clock source select */

/* System clock prescaler */
#define CLK_SYS_DIV_MASK      0x1F
#define CLK_SYS_DIV_1         0x00
#define CLK_SYS_DIV_2         0x01
#define CLK_SYS_DIV_4         0x02
#define CLK_SYS_DIV_8         0x03

/* ============================================================
 * GPIO Registers - Port A
 * ============================================================ */
#define R32_PA_DIR            (*((volatile uint32_t *)0x40001000))
#define R32_PA_PIN            (*((volatile uint32_t *)0x40001004))
#define R32_PA_OUT            (*((volatile uint32_t *)0x40001008))
#define R32_PA_CLR            (*((volatile uint32_t *)0x4000100C))
#define R32_PA_PU             (*((volatile uint32_t *)0x40001010))
#define R32_PA_PD_DRV         (*((volatile uint32_t *)0x40001014))

/* ============================================================
 * GPIO Registers - Port B
 * ============================================================ */
#define R32_PB_DIR            (*((volatile uint32_t *)0x40001020))
#define R32_PB_PIN            (*((volatile uint32_t *)0x40001024))
#define R32_PB_OUT            (*((volatile uint32_t *)0x40001028))
#define R32_PB_CLR            (*((volatile uint32_t *)0x4000102C))
#define R32_PB_PU             (*((volatile uint32_t *)0x40001030))
#define R32_PB_PD_DRV         (*((volatile uint32_t *)0x40001034))

/* GPIO Pin Masks */
#define GPIO_Pin_0            (1UL << 0)
#define GPIO_Pin_1            (1UL << 1)
#define GPIO_Pin_2            (1UL << 2)
#define GPIO_Pin_3            (1UL << 3)
#define GPIO_Pin_4            (1UL << 4)
#define GPIO_Pin_5            (1UL << 5)
#define GPIO_Pin_6            (1UL << 6)
#define GPIO_Pin_7            (1UL << 7)
#define GPIO_Pin_8            (1UL << 8)
#define GPIO_Pin_9            (1UL << 9)
#define GPIO_Pin_10           (1UL << 10)
#define GPIO_Pin_11           (1UL << 11)
#define GPIO_Pin_12           (1UL << 12)
#define GPIO_Pin_13           (1UL << 13)
#define GPIO_Pin_14           (1UL << 14)
#define GPIO_Pin_15           (1UL << 15)
#define GPIO_Pin_16           (1UL << 16)
#define GPIO_Pin_17           (1UL << 17)
#define GPIO_Pin_18           (1UL << 18)
#define GPIO_Pin_19           (1UL << 19)
#define GPIO_Pin_20           (1UL << 20)
#define GPIO_Pin_21           (1UL << 21)
#define GPIO_Pin_22           (1UL << 22)
#define GPIO_Pin_23           (1UL << 23)

/* GPIO Direction: 0 = Input, 1 = Output */
/* GPIO Pull-Up: 1 = Pull-up enabled */

/* ============================================================
 * Pin Function Configuration (AF / Remap)
 * ============================================================ */
#define R32_PIN_CONFIG        (*((volatile uint32_t *)0x40001018))
#define R32_PIN_CONFIG2       (*((volatile uint32_t *)0x4000101C))

/* USB pin function enable bits */
#define RB_PIN_USB_EN         (1UL << 4)    /* USB D+/D- pin function */

/* ============================================================
 * USB Device Controller Registers
 * ============================================================ */
#define USB_BASE_ADDR         0x40023400UL

#define R8_USB_CTRL           (*((volatile uint8_t  *)(USB_BASE_ADDR + 0x00)))
#define R8_USB_INT_EN         (*((volatile uint8_t  *)(USB_BASE_ADDR + 0x02)))
#define R8_USB_DEV_AD         (*((volatile uint8_t  *)(USB_BASE_ADDR + 0x03)))
#define R32_USB_OTG_HO        (*((volatile uint32_t *)(USB_BASE_ADDR + 0x04)))
#define R8_USB_MIS_ST         (*((volatile uint8_t  *)(USB_BASE_ADDR + 0x05)))
#define R8_USB_INT_FG         (*((volatile uint8_t  *)(USB_BASE_ADDR + 0x06)))
#define R8_USB_INT_ST         (*((volatile uint8_t  *)(USB_BASE_ADDR + 0x07)))
#define R16_USB_RX_LEN        (*((volatile uint16_t *)(USB_BASE_ADDR + 0x08)))
#define R32_USB_BUF_MODE      (*((volatile uint32_t *)(USB_BASE_ADDR + 0x0C)))

/* Endpoint 0 */
#define R32_UEP0_DMA          (*((volatile uint32_t *)(USB_BASE_ADDR + 0x10)))
#define R8_UEP0_T_LEN         (*((volatile uint8_t  *)(USB_BASE_ADDR + 0x16)))
#define R8_UEP0_CTRL          (*((volatile uint8_t  *)(USB_BASE_ADDR + 0x17)))

/* Endpoint 1 */
#define R32_UEP1_DMA          (*((volatile uint32_t *)(USB_BASE_ADDR + 0x18)))
#define R8_UEP1_T_LEN         (*((volatile uint8_t  *)(USB_BASE_ADDR + 0x1E)))
#define R8_UEP1_CTRL          (*((volatile uint8_t  *)(USB_BASE_ADDR + 0x1F)))

/* Endpoint 2 */
#define R32_UEP2_DMA          (*((volatile uint32_t *)(USB_BASE_ADDR + 0x20)))
#define R8_UEP2_T_LEN         (*((volatile uint8_t  *)(USB_BASE_ADDR + 0x26)))
#define R8_UEP2_CTRL          (*((volatile uint8_t  *)(USB_BASE_ADDR + 0x27)))

/* Endpoint 3 */
#define R32_UEP3_DMA          (*((volatile uint32_t *)(USB_BASE_ADDR + 0x28)))
#define R8_UEP3_T_LEN         (*((volatile uint8_t  *)(USB_BASE_ADDR + 0x2E)))
#define R8_UEP3_CTRL          (*((volatile uint8_t  *)(USB_BASE_ADDR + 0x2F)))

/* Endpoint 4 */
#define R32_UEP4_DMA          (*((volatile uint32_t *)(USB_BASE_ADDR + 0x30)))
#define R8_UEP4_T_LEN         (*((volatile uint8_t  *)(USB_BASE_ADDR + 0x36)))
#define R8_UEP4_CTRL          (*((volatile uint8_t  *)(USB_BASE_ADDR + 0x37)))

/* ---- USB Control Register Bits ---- */
#define UC_CLR_ALL            0x01    /* Clear all USB interrupts & FIFO */
#define UC_DEV_PU_EN          0x02    /* USB device enable & internal pullup */
#define UC_INT_BUSY           0x04    /* Auto interrupt (return NAK until data handled) */
#define UC_RESET_SIE          0x08    /* Reset USB protocol processor */
#define UC_SYS_CTRL0          0x10    /* USB PHY config bit 0 */
#define UC_SYS_CTRL1          0x20    /* USB PHY config bit 1 */
#define UC_LOW_SPEED          0x40    /* USB low-speed mode (0=full-speed) */
#define UC_RDY                0x80    /* USB device & PHY ready */

/* ---- USB Interrupt Enable Bits ---- */
#define UIE_SUSPEND           0x01    /* USB suspend interrupt */
#define UIE_TRANSFER          0x02    /* USB transfer complete interrupt */
#define UIE_BUS_RST           0x04    /* USB bus reset interrupt */
#define UIE_DEV_SOF           0x08    /* USB SOF interrupt */
#define UIE_DEV_NAK           0x10    /* USB NAK interrupt */
#define UIE_FIFO_OV           0x40    /* FIFO overflow interrupt */
#define UIE_DEV_SUSPEND       0x01

/* ---- USB Interrupt Flag Bits ---- */
#define UIF_TRANSFER          0x02    /* USB transfer complete */
#define UIF_BUS_RST           0x04    /* USB bus reset */
#define UIF_SUSPEND           0x08    /* USB suspend */
#define UIF_FIFO_OV           0x10    /* FIFO overflow */

/* ---- USB Interrupt Status Bits ---- */
#define UIS_TOKEN_MASK        0x30    /* Token PID mask */
#define UIS_TOKEN_OUT         0x00
#define UIS_TOKEN_IN          0x10
#define UIS_TOKEN_SETUP       0x20
#define UIS_ENDP_MASK         0x0F    /* Endpoint number */
#define UIS_SETUP_ACT         0x40    /* SETUP action */

/* ---- USB Misc Status Bits ---- */
#define UMS_SOF_ACT           0x01    /* SOF active */
#define UMS_SUSPEND           0x04    /* USB suspended */
#define UMS_DEV_ATTACH        0x10    /* Device attached */

/* ---- Endpoint Control Bits ---- */
#define UEP_T_RES_MASK        0x03    /* TX response mask */
#define UEP_T_RES_ACK         0x00    /* ACK (data ready) */
#define UEP_T_RES_NAK         0x02    /* NAK (no data) */
#define UEP_T_RES_STALL       0x03    /* STALL */
#define UEP_R_RES_MASK        0x0C    /* RX response mask */
#define UEP_R_RES_ACK         0x00    /* ACK (ready to receive) */
#define UEP_R_RES_NAK         0x08    /* NAK (not ready) */
#define UEP_R_RES_STALL       0x0C    /* STALL */
#define UEP_T_TOG             0x04    /* TX data toggle */
#define UEP_R_TOG             0x10    /* RX data toggle */
#define UEP_AUTO_TOG          0x20    /* Auto data toggle */

/* USB internal buffer (endpoint RAM) base address */
#define USB_SRAM_BASE         0x20008000UL

/* Endpoint DMA buffer pointers (in USB SRAM) */
#define UEP0_DMA_ADDR         (USB_SRAM_BASE + 0x0000)
#define UEP1_DMA_ADDR         (USB_SRAM_BASE + 0x0040)
#define UEP2_DMA_ADDR         (USB_SRAM_BASE + 0x0080)
#define UEP3_DMA_ADDR         (USB_SRAM_BASE + 0x00C0)

/* ============================================================
 * SysTick Timer
 * ============================================================ */

/* CH582 uses the RISC-V machine timer for SysTick */
#define SysTick_BASE          0xE000E010UL

/* Standard RISC-V CSR for machine timer */
/* mtime at 0x0200BFF8, mtimecmp at 0x02004000 (WCH-specific) */

/* Simple millisecond delay (busy-wait) */
static inline void delay_ms(uint32_t ms) {
    volatile uint32_t count = ms * 60000; /* ~60MHz clock, ~60000 cycles/ms */
    while (count--) {
        __asm__ volatile("nop");
    }
}

static inline void delay_us(uint32_t us) {
    volatile uint32_t count = us * 60; /* ~60MHz clock, ~60 cycles/us */
    while (count--) {
        __asm__ volatile("nop");
    }
}

/* ============================================================
 * System Reset
 * ============================================================ */
#define R8_RST_WDOG_CTRL      (*((volatile uint8_t  *)0x40001060))
#define R16_RST_CFG           (*((volatile uint16_t *)0x40001062))

/* ============================================================
 * Power Management
 * ============================================================ */
#define R8_HFCK_PWR_CTRL2     (*((volatile uint8_t  *)0x40001047))
#define R32_SLEEP_CTRL        (*((volatile uint32_t *)0x40001050))
#define R32_SLEEP_STATUS      (*((volatile uint32_t *)0x40001054))

/* Sleep mode */
#define RB_SLP_PWR_DLY        0x01
#define RB_SLP_GPIO_WAKE      0x02
#define RB_SLP_USB_WAKE       0x04

/* ============================================================
 * Interrupt Control (WCH RISC-V extended)
 * ============================================================ */
/* WCH fast interrupt mode CSRs */
#define WCH_CSR_MSTATUS       0x300
#define WCH_CSR_MIE           0x304
#define WCH_CSR_MTVEC         0x305

/* Enable global interrupts */
static inline void __enable_irq(void) {
    __asm__ volatile("csrs mstatus, 8"); /* Set MIE bit */
}

static inline void __disable_irq(void) {
    __asm__ volatile("csrc mstatus, 8"); /* Clear MIE bit */
}

/* Wait for interrupt (low-power idle) */
static inline void __wfi(void) {
    __asm__ volatile("wfi");
}

/* ============================================================
 * SysTick Timer (using WCH hardware timer)
 * ============================================================ */

/* WCH SysTick-like timer using PFIC */
#define PFIC_BASE             0xE000E000UL
#define PFIC_ISPR             (*((volatile uint32_t *)(PFIC_BASE + 0x0028)))
#define PFIC_IENR             (*((volatile uint32_t *)(PFIC_BASE + 0x0040)))
#define PFIC_IPR              (*((volatile uint32_t *)(PFIC_BASE + 0x0044)))

/* Timer0 for SysTick */
#define TMR0_BASE             0x40003000UL
#define R16_TMR0_CTRL_DMA     (*((volatile uint16_t *)(TMR0_BASE + 0x00)))
#define R16_TMR0_COUNT        (*((volatile uint16_t *)(TMR0_BASE + 0x04)))
#define R16_TMR0_CNT_END      (*((volatile uint16_t *)(TMR0_BASE + 0x08)))
#define R32_TMR0_FIFO         (*((volatile uint32_t *)(TMR0_BASE + 0x0C)))
#define R16_TMR0_DMA_NOW      (*((volatile uint16_t *)(TMR0_BASE + 0x10)))
#define R16_TMR0_DMA_BEG      (*((volatile uint16_t *)(TMR0_BASE + 0x14)))
#define R16_TMR0_DMA_END      (*((volatile uint16_t *)(TMR0_BASE + 0x18)))
#define R8_TMR0_CTRL_MOD      (*((volatile uint8_t  *)(TMR0_BASE + 0x1C)))
#define R8_TMR0_INTER_EN      (*((volatile uint8_t  *)(TMR0_BASE + 0x10)))

/* Timer control modes */
#define TMR0_MODE_REPEAT      0x00
#define TMR0_MODE_CAPTURE     0x01
#define TMR0_MODE_COUNTER     0x02
#define TMR0_MODE_PWM         0x03

/* Timer interrupt enable */
#define TMR0_IE               0x01
#define TMR0_IE_CMP           0x02

/* Timer prescaler (in CTRL_DMA register) */
#define TMR0_PRESCALER_MASK   0x0007
#define TMR0_PRESCALER_NONE   0x0000
#define TMR0_PRESCALER_DIV2   0x0001
#define TMR0_PRESCALER_DIV4   0x0002
#define TMR0_PRESCALER_DIV8   0x0003
#define TMR0_PRESCALER_DIV16  0x0004
#define TMR0_PRESCALER_DIV64  0x0005
#define TMR0_PRESCALER_DIV256 0x0006
#define TMR0_PRESCALER_DIV1024 0x0007

/* Timer enable */
#define TMR0_ENABLE           0x0010

/* ============================================================
 * Interrupt Vector Numbers (CH582)
 * ============================================================ */
#define INT_NO_NMI            1
#define INT_NO_HARDFAULT      2
#define INT_NO_BLE_LLE        3
#define INT_NO_BLE            4
#define INT_NO_BB             5
#define INT_NO_LLE_TIMEOUT    6
#define INT_NO_USB            7     /* USB interrupt */
#define INT_NO_USB2           8     /* USB2 (host) interrupt */
#define INT_NO_USBHS          9
#define INT_NO_UART0          10
#define INT_NO_UART1          11
#define INT_NO_UART2          12
#define INT_NO_UART3          13
#define INT_NO_SPI            14
#define INT_NO_TMR0           15    /* Timer 0 */
#define INT_NO_TMR1           16    /* Timer 1 */
#define INT_NO_TMR2           17    /* Timer 2 */
#define INT_NO_TMR3           18    /* Timer 3 */
#define INT_NO_GPIO           20
#define INT_NO_ADC            22
#define INT_NO_PWM            25
#define INT_NO_RTC            27

#endif /* __CH58X_REG_H__ */
