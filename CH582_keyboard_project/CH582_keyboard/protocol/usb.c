/**
 * @file usb.c
 * @brief USB HID Device Protocol Implementation
 *
 * Implements USB HID keyboard + consumer control device for CH582.
 * Based on WCH CH58x USB device controller with internal PHY.
 *
 * Endpoints:
 *   EP0: Control (enumeration, HID Get/Set Report)
 *   EP1 IN: Interrupt - Keyboard report (8 bytes, Report ID 0x01)
 *   EP2 IN: Interrupt - Consumer report (2 bytes, Report ID 0x02)
 *
 * Supports HID Boot Protocol for BIOS/UEFI compatibility.
 */

#include "usb.h"
#include "../core/hid.h"
#include "../driver/board_config.h"
#include "../driver/ch58x_reg.h"
#include <string.h>

/* ============================================================
 * USB Descriptors
 * ============================================================ */

/* Device Descriptor */
static const uint8_t device_descriptor[] = {
    18,           /* bLength */
    0x01,         /* bDescriptorType: Device */
    0x00, 0x02,   /* bcdUSB: USB 2.0 */
    0x00,         /* bDeviceClass: Defined at interface level */
    0x00,         /* bDeviceSubClass */
    0x00,         /* bDeviceProtocol */
    64,           /* bMaxPacketSize0: 64 bytes */
    (USB_VID & 0xFF), (USB_VID >> 8),   /* idVendor: 0x4348 */
    (USB_PID & 0xFF), (USB_PID >> 8),   /* idProduct: 0x5801 */
    (USB_BCD_DEVICE & 0xFF), (USB_BCD_DEVICE >> 8), /* bcdDevice */
    0x01,         /* iManufacturer: String index 1 */
    0x02,         /* iProduct: String index 2 */
    0x03,         /* iSerialNumber: String index 3 */
    0x01          /* bNumConfigurations */
};

/* Report Descriptor: Keyboard + Consumer */
static const uint8_t hid_report_descriptor[] = {
    /* === Keyboard Collection (Report ID 1) === */
    0x05, 0x01,        /* Usage Page (Generic Desktop) */
    0x09, 0x06,        /* Usage (Keyboard) */
    0xA1, 0x01,        /* Collection (Application) */
    0x85, 0x01,        /*   Report ID (1) */

    /* Modifier keys (8 bits) */
    0x05, 0x07,        /*   Usage Page (Keyboard/Keypad) */
    0x19, 0xE0,        /*   Usage Minimum (Left Control) */
    0x29, 0xE7,        /*   Usage Maximum (Right GUI) */
    0x15, 0x00,        /*   Logical Minimum (0) */
    0x25, 0x01,        /*   Logical Maximum (1) */
    0x75, 0x01,        /*   Report Size (1) */
    0x95, 0x08,        /*   Report Count (8) */
    0x81, 0x02,        /*   Input (Data, Variable, Absolute) */

    /* Reserved byte */
    0x95, 0x01,        /*   Report Count (1) */
    0x75, 0x08,        /*   Report Size (8) */
    0x81, 0x01,        /*   Input (Constant) */

    /* LED output report (5 bits + 3 pad) */
    0x05, 0x08,        /*   Usage Page (LEDs) */
    0x19, 0x01,        /*   Usage Minimum (Num Lock) */
    0x29, 0x05,        /*   Usage Maximum (Kana) */
    0x95, 0x05,        /*   Report Count (5) */
    0x75, 0x01,        /*   Report Size (1) */
    0x91, 0x02,        /*   Output (Data, Variable, Absolute) */
    0x95, 0x01,        /*   Report Count (1) */
    0x75, 0x03,        /*   Report Size (3) */
    0x91, 0x01,        /*   Output (Constant, padding) */

    /* Key array (6 keys) */
    0x05, 0x07,        /*   Usage Page (Keyboard/Keypad) */
    0x19, 0x00,        /*   Usage Minimum (0) */
    0x29, 0xFF,        /*   Usage Maximum (255) */
    0x15, 0x00,        /*   Logical Minimum (0) */
    0x26, 0xFF, 0x00,  /*   Logical Maximum (255) */
    0x95, 0x06,        /*   Report Count (6) */
    0x75, 0x08,        /*   Report Size (8) */
    0x81, 0x00,        /*   Input (Data, Array) */

    0xC0,              /* End Collection */

    /* === Consumer Collection (Report ID 2) === */
    0x05, 0x0C,        /* Usage Page (Consumer) */
    0x09, 0x01,        /* Usage (Consumer Control) */
    0xA1, 0x01,        /* Collection (Application) */
    0x85, 0x02,        /*   Report ID (2) */
    0x15, 0x00,        /*   Logical Minimum (0) */
    0x26, 0xFF, 0x03,  /*   Logical Maximum (1023) */
    0x19, 0x00,        /*   Usage Minimum (0) */
    0x2A, 0xFF, 0x03,  /*   Usage Maximum (1023) */
    0x95, 0x01,        /*   Report Count (1) */
    0x75, 0x10,        /*   Report Size (16) */
    0x81, 0x00,        /*   Input (Data, Array) */
    0xC0               /* End Collection */
};

/* Configuration Descriptor (includes Interface + HID + Endpoints) */
static const uint8_t config_descriptor[] = {
    /* Configuration Descriptor */
    9,             /* bLength */
    0x02,          /* bDescriptorType: Configuration */
    41, 0x00,      /* wTotalLength: 9+9+9+7+7 = 41 */
    0x01,          /* bNumInterfaces */
    0x01,          /* bConfigurationValue */
    0x00,          /* iConfiguration */
    0xA0,          /* bmAttributes: Bus-powered, Remote Wakeup */
    250,           /* bMaxPower: 500mA */

    /* Interface Descriptor */
    9,             /* bLength */
    0x04,          /* bDescriptorType: Interface */
    0x00,          /* bInterfaceNumber */
    0x00,          /* bAlternateSetting */
    0x02,          /* bNumEndpoints: 2 */
    0x03,          /* bInterfaceClass: HID */
    0x01,          /* bInterfaceSubClass: Boot */
    0x01,          /* bInterfaceProtocol: Keyboard */
    0x00,          /* iInterface */

    /* HID Descriptor */
    9,             /* bLength */
    0x21,          /* bDescriptorType: HID */
    0x11, 0x01,    /* bcdHID: 1.11 */
    0x00,          /* bCountryCode */
    0x01,          /* bNumDescriptors */
    0x22,          /* bDescriptorType: Report */
    sizeof(hid_report_descriptor) & 0xFF,
    (sizeof(hid_report_descriptor) >> 8) & 0xFF, /* wDescriptorLength */

    /* Endpoint 1 IN (Keyboard) */
    7,             /* bLength */
    0x05,          /* bDescriptorType: Endpoint */
    0x81,          /* bEndpointAddress: EP1 IN */
    0x03,          /* bmAttributes: Interrupt */
    16, 0x00,      /* wMaxPacketSize: 16 bytes (Report ID + 8-byte keyboard report) */
    1,             /* bInterval: 1ms */

    /* Endpoint 2 IN (Consumer) */
    7,             /* bLength */
    0x05,          /* bDescriptorType: Endpoint */
    0x82,          /* bEndpointAddress: EP2 IN */
    0x03,          /* bmAttributes: Interrupt */
    4, 0x00,       /* wMaxPacketSize: 4 bytes */
    1              /* bInterval: 1ms */
};

/* ============================================================
 * String Descriptors
 * ============================================================ */

/* String 0: Language ID (English US) */
static const uint8_t string0[] = {
    4, 0x03, 0x09, 0x04  /* English (US) */
};

/* Helper: create UTF-16LE string descriptor */
static const uint8_t string_manufacturer[] = {
    18, 0x03,             /* bLength, bDescriptorType */
    'W', 0, 'C', 0, 'H', 0, ' ', 0,
    'K', 0, 'B', 0, 'D', 0
};

static const uint8_t string_product[] = {
    30, 0x03,
    'C', 0, 'H', 0, '5', 0, '8', 0, '2', 0, ' ', 0,
    'K', 0, 'e', 0, 'y', 0, 'b', 0, 'o', 0, 'a', 0, 'r', 0, 'd', 0
};

static const uint8_t string_serial[] = {
    14, 0x03,
    '0', 0, '0', 0, '0', 0, '1', 0,
    '0', 0, '0', 0
};

/* ============================================================
 * Internal State
 * ============================================================ */

static usb_state_t usb_state = USB_STATE_DEFAULT;
static uint8_t usb_address = 0;
static uint8_t usb_configuration = 0;
static uint8_t hid_protocol = 1;  /* 0=Boot, 1=Report */
static uint8_t hid_idle_rate = 0;

/* Endpoint buffers (in USB SRAM) */
static uint8_t ep0_buf[64] __attribute__((aligned(4)));
static uint8_t ep1_buf[16] __attribute__((aligned(4)));
static uint8_t ep2_buf[4]  __attribute__((aligned(4)));

/* ============================================================
 * Internal: EP0 Setup Packet Handling
 * ============================================================ */

/* Standard USB request types */
#define USB_REQ_GET_DESCRIPTOR    0x06
#define USB_REQ_SET_ADDRESS       0x05
#define USB_REQ_SET_CONFIGURATION 0x09
#define USB_REQ_GET_CONFIGURATION 0x08
#define USB_REQ_GET_STATUS        0x00
#define USB_REQ_SET_IDLE          0x0A
#define USB_REQ_GET_IDLE          0x02
#define USB_REQ_SET_PROTOCOL      0x0B
#define USB_REQ_GET_PROTOCOL      0x03

/* Descriptor types */
#define DESC_TYPE_DEVICE          0x01
#define DESC_TYPE_CONFIGURATION   0x02
#define DESC_TYPE_STRING          0x03
#define DESC_TYPE_HID             0x21
#define DESC_TYPE_REPORT          0x22

/* Setup packet structure (8 bytes) */
typedef struct {
    uint8_t  bmRequestType;
    uint8_t  bRequest;
    uint16_t wValue;
    uint16_t wIndex;
    uint16_t wLength;
} __attribute__((packed)) setup_packet_t;

static setup_packet_t setup_pkt;

/**
 * Handle a SETUP transaction on EP0
 */
static void usb_handle_setup(void)
{
    uint8_t req_type = setup_pkt.bmRequestType & 0x60;  /* Standard/Class/Vendor */
    uint8_t request  = setup_pkt.bRequest;
    uint8_t desc_type = (setup_pkt.wValue >> 8) & 0xFF;
    uint8_t desc_idx  = setup_pkt.wValue & 0xFF;
    uint16_t length   = setup_pkt.wLength;

    /* --- Standard Requests --- */
    if (req_type == 0x00) {
        switch (request) {
        case USB_REQ_GET_DESCRIPTOR:
            switch (desc_type) {
            case DESC_TYPE_DEVICE:
                memcpy(ep0_buf, device_descriptor,
                       length < sizeof(device_descriptor) ? length : sizeof(device_descriptor));
                R8_UEP0_T_LEN = length < sizeof(device_descriptor) ? length : sizeof(device_descriptor);
                break;

            case DESC_TYPE_CONFIGURATION:
                memcpy(ep0_buf, config_descriptor,
                       length < sizeof(config_descriptor) ? length : sizeof(config_descriptor));
                R8_UEP0_T_LEN = length < sizeof(config_descriptor) ? length : sizeof(config_descriptor);
                break;

            case DESC_TYPE_HID:
                /* Return the HID descriptor (embedded in config descriptor) */
                memcpy(ep0_buf, &config_descriptor[18], 9);
                R8_UEP0_T_LEN = 9;
                break;

            case DESC_TYPE_REPORT:
                memcpy(ep0_buf, hid_report_descriptor,
                       length < sizeof(hid_report_descriptor) ? length : sizeof(hid_report_descriptor));
                R8_UEP0_T_LEN = length < sizeof(hid_report_descriptor) ? length : sizeof(hid_report_descriptor);
                break;

            case DESC_TYPE_STRING:
                if (desc_idx == 0) {
                    memcpy(ep0_buf, string0, string0[0]);
                    R8_UEP0_T_LEN = string0[0];
                } else if (desc_idx == 1) {
                    memcpy(ep0_buf, string_manufacturer, string_manufacturer[0]);
                    R8_UEP0_T_LEN = string_manufacturer[0];
                } else if (desc_idx == 2) {
                    memcpy(ep0_buf, string_product, string_product[0]);
                    R8_UEP0_T_LEN = string_product[0];
                } else if (desc_idx == 3) {
                    memcpy(ep0_buf, string_serial, string_serial[0]);
                    R8_UEP0_T_LEN = string_serial[0];
                } else {
                    ep0_buf[0] = 2; ep0_buf[1] = 0x03;
                    R8_UEP0_T_LEN = 2;
                }
                break;

            default:
                R8_UEP0_CTRL = UEP_T_RES_STALL;
                return;
            }
            R8_UEP0_CTRL = UEP_T_RES_ACK | UEP_R_RES_ACK;
            break;

        case USB_REQ_SET_ADDRESS:
            usb_address = (uint8_t)(setup_pkt.wValue & 0x7F);
            /* Address is set after status stage ACK */
            R8_UEP0_T_LEN = 0;
            R8_UEP0_CTRL = UEP_T_RES_ACK | UEP_R_RES_ACK;
            break;

        case USB_REQ_SET_CONFIGURATION:
            usb_configuration = (uint8_t)(setup_pkt.wValue & 0xFF);
            if (usb_configuration) {
                usb_state = USB_STATE_CONFIGURED;
                /* Configure EP1 and EP2 */
                R32_UEP1_DMA = (uint32_t)(uintptr_t)ep1_buf;
                R8_UEP1_CTRL = UEP_T_RES_NAK | UEP_R_RES_NAK;
                R8_UEP1_T_LEN = 0;

                R32_UEP2_DMA = (uint32_t)(uintptr_t)ep2_buf;
                R8_UEP2_CTRL = UEP_T_RES_NAK | UEP_R_RES_NAK;
                R8_UEP2_T_LEN = 0;
            } else {
                usb_state = USB_STATE_ADDRESS;
            }
            R8_UEP0_T_LEN = 0;
            R8_UEP0_CTRL = UEP_T_RES_ACK | UEP_R_RES_ACK;
            break;

        case USB_REQ_GET_CONFIGURATION:
            ep0_buf[0] = usb_configuration;
            R8_UEP0_T_LEN = 1;
            R8_UEP0_CTRL = UEP_T_RES_ACK;
            break;

        case USB_REQ_GET_STATUS:
            ep0_buf[0] = 0;
            ep0_buf[1] = 0;
            R8_UEP0_T_LEN = 2;
            R8_UEP0_CTRL = UEP_T_RES_ACK;
            break;

        default:
            R8_UEP0_CTRL = UEP_T_RES_STALL;
            break;
        }
    }

    /* --- HID Class Requests --- */
    if (req_type == 0x20) {  /* Class request */
        switch (request) {
        case USB_REQ_SET_IDLE:
            hid_idle_rate = (uint8_t)(setup_pkt.wValue >> 8);
            R8_UEP0_T_LEN = 0;
            R8_UEP0_CTRL = UEP_T_RES_ACK | UEP_R_RES_ACK;
            break;

        case USB_REQ_GET_IDLE:
            ep0_buf[0] = hid_idle_rate;
            R8_UEP0_T_LEN = 1;
            R8_UEP0_CTRL = UEP_T_RES_ACK;
            break;

        case USB_REQ_SET_PROTOCOL:
            hid_protocol = (uint8_t)(setup_pkt.wValue & 0xFF);
            R8_UEP0_T_LEN = 0;
            R8_UEP0_CTRL = UEP_T_RES_ACK | UEP_R_RES_ACK;
            break;

        case USB_REQ_GET_PROTOCOL:
            ep0_buf[0] = hid_protocol;
            R8_UEP0_T_LEN = 1;
            R8_UEP0_CTRL = UEP_T_RES_ACK;
            break;

        case 0x01: /* GET_REPORT */
            if ((setup_pkt.wValue >> 8) == 0x01) {
                /* Keyboard report */
                const hid_keyboard_report_t *rpt = hid_get_keyboard_report();
                memcpy(ep0_buf, rpt, HID_KEYBOARD_REPORT_SIZE);
                R8_UEP0_T_LEN = HID_KEYBOARD_REPORT_SIZE;
            } else if ((setup_pkt.wValue >> 8) == 0x02) {
                /* Consumer report */
                const hid_consumer_report_t *rpt = hid_get_consumer_report();
                memcpy(ep0_buf, rpt, HID_CONSUMER_REPORT_SIZE);
                R8_UEP0_T_LEN = HID_CONSUMER_REPORT_SIZE;
            }
            R8_UEP0_CTRL = UEP_T_RES_ACK;
            break;

        case 0x09: /* SET_REPORT */
            /* Accept and ignore output reports (LED state) */
            R8_UEP0_T_LEN = 0;
            R8_UEP0_CTRL = UEP_T_RES_ACK | UEP_R_RES_ACK;
            break;

        default:
            R8_UEP0_CTRL = UEP_T_RES_STALL;
            break;
        }
    }
}

/* ============================================================
 * Public API Implementation
 * ============================================================ */

void usb_init(void)
{
    /* Enable USB pin function on PA11/PA12 */
    R32_PIN_CONFIG |= RB_PIN_USB_EN;

    /* Reset USB controller */
    R8_USB_CTRL = UC_RESET_SIE | UC_CLR_ALL;
    delay_us(10);
    R8_USB_CTRL = 0;

    /* Configure USB as full-speed device with internal pull-up */
    R8_USB_CTRL = UC_DEV_PU_EN | UC_SYS_CTRL0;

    /* Enable interrupts */
    R8_USB_INT_EN = UIE_TRANSFER | UIE_BUS_RST | UIE_SUSPEND;

    /* Setup EP0 DMA */
    R32_UEP0_DMA = (uint32_t)(uintptr_t)ep0_buf;
    R8_UEP0_CTRL = UEP_R_RES_ACK;  /* Ready to receive on EP0 */
    R8_UEP0_T_LEN = 0;

    /* EP1/EP2 initially NAK */
    R8_UEP1_CTRL = UEP_T_RES_NAK | UEP_R_RES_NAK;
    R8_UEP2_CTRL = UEP_T_RES_NAK | UEP_R_RES_NAK;

    /* Set USB device ready */
    R8_USB_CTRL |= UC_RDY;

    usb_state = USB_STATE_DEFAULT;
    usb_address = 0;
    usb_configuration = 0;
}

void usb_isr(void)
{
    uint8_t int_flag = R8_USB_INT_FG;
    uint8_t int_status = R8_USB_INT_ST;

    if (int_flag & UIF_BUS_RST) {
        /* Bus Reset: re-enumerate */
        R8_USB_INT_FG = UIF_BUS_RST;  /* Clear flag */
        R8_USB_DEV_AD = 0;
        usb_state = USB_STATE_DEFAULT;
        usb_address = 0;
        usb_configuration = 0;
        R8_UEP0_CTRL = UEP_R_RES_ACK;
        return;
    }

    if (int_flag & UIF_TRANSFER) {
        uint8_t token = int_status & UIS_TOKEN_MASK;
        uint8_t endp  = int_status & UIS_ENDP_MASK;

        if (token == UIS_TOKEN_SETUP && endp == 0) {
            /* SETUP packet on EP0 */
            memcpy(&setup_pkt, ep0_buf, 8);
            usb_handle_setup();

        } else if (token == UIS_TOKEN_IN && endp == 0) {
            /* IN completed on EP0 */
            /* If we just sent SET_ADDRESS status, apply the address */
            if (usb_address && usb_state == USB_STATE_DEFAULT) {
                R8_USB_DEV_AD = usb_address;
                usb_state = USB_STATE_ADDRESS;
            }
            R8_UEP0_CTRL = UEP_R_RES_ACK;
            R8_UEP0_T_LEN = 0;

        } else if (token == UIS_TOKEN_OUT && endp == 0) {
            /* OUT on EP0 (e.g., SET_REPORT data stage) */
            R8_UEP0_CTRL = UEP_T_RES_ACK;

        } else if (token == UIS_TOKEN_IN && endp == 1) {
            /* EP1 IN completed: keyboard report sent */
            R8_UEP1_CTRL = (R8_UEP1_CTRL & ~UEP_T_RES_MASK) | UEP_T_RES_NAK;

        } else if (token == UIS_TOKEN_IN && endp == 2) {
            /* EP2 IN completed: consumer report sent */
            R8_UEP2_CTRL = (R8_UEP2_CTRL & ~UEP_T_RES_MASK) | UEP_T_RES_NAK;
        }

        R8_USB_INT_FG = UIF_TRANSFER;
        return;
    }

    if (int_flag & UIF_SUSPEND) {
        R8_USB_INT_FG = UIF_SUSPEND;
        usb_state = USB_STATE_SUSPEND;
        return;
    }
}

usb_state_t usb_get_state(void)
{
    return usb_state;
}

uint8_t usb_is_ready(void)
{
    return (usb_state == USB_STATE_CONFIGURED);
}

int usb_send_report(uint8_t report_id, const uint8_t *data, uint8_t len)
{
    if (usb_state != USB_STATE_CONFIGURED) {
        return -1;
    }

    if (report_id == REPORT_ID_KEYBOARD) {
        /* Check if EP1 is busy */
        if ((R8_UEP1_CTRL & UEP_T_RES_MASK) != UEP_T_RES_NAK) {
            return -1;  /* Previous transfer not yet complete */
        }
        /* Prepend report ID */
        ep1_buf[0] = REPORT_ID_KEYBOARD;
        if (len > 15) len = 15;  /* EP1 max packet = 16, minus 1 for report ID */
        memcpy(&ep1_buf[1], data, len);
        R8_UEP1_T_LEN = 1 + len;
        R8_UEP1_CTRL = (R8_UEP1_CTRL & ~UEP_T_RES_MASK) | UEP_T_RES_ACK;

    } else if (report_id == REPORT_ID_CONSUMER) {
        if ((R8_UEP2_CTRL & UEP_T_RES_MASK) != UEP_T_RES_NAK) {
            return -1;
        }
        ep2_buf[0] = REPORT_ID_CONSUMER;
        if (len > 2) len = 2;
        memcpy(&ep2_buf[1], data, len);
        R8_UEP2_T_LEN = 1 + len;
        R8_UEP2_CTRL = (R8_UEP2_CTRL & ~UEP_T_RES_MASK) | UEP_T_RES_ACK;

    } else {
        return -1;
    }

    return 0;
}

uint8_t usb_hid_get_report_pending(void)
{
    /* Check if host requested a GET_REPORT via control transfer */
    return 0; /* Simplified: no pending request tracking */
}
