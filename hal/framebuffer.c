#include "framebuffer.h"

#include <stddef.h>

#if defined(HAL_QEMU_VIRT)
#define UART_BASE       0x09000000UL
#define FW_CFG_BASE     0x09020000UL
#define RAMFB_WIDTH     800U
#define RAMFB_HEIGHT    600U
#define RAMFB_STRIDE    (RAMFB_WIDTH * 4U)
#define FW_CFG_FILE_DIR 0x0019U
#define FW_CFG_DMA_SELECT 0x00000008U
#define FW_CFG_DMA_WRITE  0x00000010U
#else
#ifndef RPI_PERIPHERAL_BASE
#define RPI_PERIPHERAL_BASE 0x3f000000UL
#endif
#define UART_BASE       (RPI_PERIPHERAL_BASE + 0x00201000UL)
#define MBOX_BASE       (RPI_PERIPHERAL_BASE + 0x0000b880UL)
#define RPI_FB_WIDTH    1024U
#define RPI_FB_HEIGHT   768U
#endif

#define UART_DR   0x00U
#define UART_FR   0x18U
#define UART_IBRD 0x24U
#define UART_FBRD 0x28U
#define UART_LCRH 0x2cU
#define UART_CR   0x30U
#define UART_ICR  0x44U
#define UART_FR_TXFF (1U << 5)
#define UART_FR_RXFE (1U << 4)

static volatile uint32_t *framebuffer;
static uint32_t fb_width;
static uint32_t fb_height;
static uint32_t fb_stride;

static void mmio_write32(uintptr_t address, uint32_t value)
{
    *(volatile uint32_t *)address = value;
}

void hal_console_init(void)
{
    mmio_write32(UART_BASE + UART_CR, 0U);
    mmio_write32(UART_BASE + UART_ICR, 0x7ffU);
#if defined(HAL_QEMU_VIRT)
    mmio_write32(UART_BASE + UART_IBRD, 13U);
    mmio_write32(UART_BASE + UART_FBRD, 1U);
#else
    mmio_write32(UART_BASE + UART_IBRD, 26U);
    mmio_write32(UART_BASE + UART_FBRD, 3U);
#endif
    mmio_write32(UART_BASE + UART_LCRH, (3U << 5) | (1U << 4));
    mmio_write32(UART_BASE + UART_CR, (1U << 9) | (1U << 8) | 1U);
}

void hal_console_write(const char *text)
{
    if (text == NULL) {
        return;
    }
    while (*text != '\0') {
        uint32_t timeout = 1000000U;
        while ((*(volatile uint32_t *)(UART_BASE + UART_FR) & UART_FR_TXFF) != 0U &&
               timeout != 0U) {
            --timeout;
        }
        *(volatile uint32_t *)(UART_BASE + UART_DR) = (uint32_t)(uint8_t)*text++;
    }
}

int hal_console_read_char(void)
{
    volatile uint32_t *flags = (volatile uint32_t *)(UART_BASE + UART_FR);
    if ((*flags & UART_FR_RXFE) != 0U) {
        return -1;
    }
    return (int)(*(volatile uint32_t *)(UART_BASE + UART_DR) & 0xffU);
}

#if defined(HAL_QEMU_VIRT)
static uint16_t byte_swap16(uint16_t value)
{
    return (uint16_t)((value << 8) | (value >> 8));
}

static uint32_t byte_swap32(uint32_t value)
{
    return ((value & 0x000000ffU) << 24) |
           ((value & 0x0000ff00U) << 8) |
           ((value & 0x00ff0000U) >> 8) |
           ((value & 0xff000000U) >> 24);
}

static uint64_t byte_swap64(uint64_t value)
{
    return ((uint64_t)byte_swap32((uint32_t)value) << 32) |
           byte_swap32((uint32_t)(value >> 32));
}

static uint32_t fw_cfg_read_be32(void)
{
    volatile uint8_t *data = (volatile uint8_t *)FW_CFG_BASE;
    uint32_t byte0 = data[0];
    uint32_t byte1 = data[0];
    uint32_t byte2 = data[0];
    uint32_t byte3 = data[0];
    return (byte0 << 24) | (byte1 << 16) | (byte2 << 8) | byte3;
}

static uint16_t fw_cfg_find_ramfb(void)
{
    volatile uint16_t *selector = (volatile uint16_t *)(FW_CFG_BASE + 8U);
    volatile uint8_t *data = (volatile uint8_t *)FW_CFG_BASE;
    *selector = byte_swap16(FW_CFG_FILE_DIR);

    uint32_t count = fw_cfg_read_be32();
    for (uint32_t entry = 0U; entry < count && entry < 512U; ++entry) {
        (void)fw_cfg_read_be32();
        uint8_t selector_high = data[0];
        uint8_t selector_low = data[0];
        uint16_t file_selector =
            (uint16_t)(((uint16_t)selector_high << 8) | selector_low);
        (void)data[0];
        (void)data[0];

        char name[56];
        for (size_t i = 0U; i < sizeof(name); ++i) {
            name[i] = (char)data[0];
        }
        static const char ramfb_name[] = "etc/ramfb";
        size_t i = 0U;
        while (i < sizeof(ramfb_name) - 1U && name[i] == ramfb_name[i]) {
            ++i;
        }
        if (i == sizeof(ramfb_name) - 1U && name[i] == '\0') {
            return file_selector;
        }
    }
    return 0U;
}

struct fw_cfg_dma_access {
    uint32_t control;
    uint32_t length;
    uint64_t address;
} __attribute__((aligned(8)));

struct ramfb_config {
    uint64_t address;
    uint32_t fourcc;
    uint32_t flags;
    uint32_t width;
    uint32_t height;
    uint32_t stride;
} __attribute__((packed, aligned(4)));

static uint32_t ramfb_pixels[RAMFB_WIDTH * RAMFB_HEIGHT]
    __attribute__((aligned(4096)));
static struct ramfb_config ramfb_config __attribute__((aligned(8)));
static struct fw_cfg_dma_access dma_access __attribute__((aligned(8)));

static int qemu_fb_init(void)
{
    uint16_t selector = fw_cfg_find_ramfb();
    if (selector == 0U) {
        return 0;
    }

    ramfb_config.address = byte_swap64((uint64_t)(uintptr_t)ramfb_pixels);
    ramfb_config.fourcc = byte_swap32(0x34325258U); /* XRGB8888 */
    ramfb_config.flags = 0U;
    ramfb_config.width = byte_swap32(RAMFB_WIDTH);
    ramfb_config.height = byte_swap32(RAMFB_HEIGHT);
    ramfb_config.stride = byte_swap32(RAMFB_STRIDE);

    dma_access.control =
        byte_swap32(((uint32_t)selector << 16) |
                    FW_CFG_DMA_SELECT | FW_CFG_DMA_WRITE);
    dma_access.length = byte_swap32((uint32_t)sizeof(ramfb_config));
    dma_access.address = byte_swap64((uint64_t)(uintptr_t)&ramfb_config);
    __asm__ volatile("dmb sy" ::: "memory");
    *(volatile uint64_t *)(FW_CFG_BASE + 0x10U) =
        byte_swap64((uint64_t)(uintptr_t)&dma_access);

    volatile uint32_t *control = (volatile uint32_t *)&dma_access.control;
    uint32_t timeout = 10000000U;
    while (*control != 0U && timeout != 0U) {
        --timeout;
    }
    if (timeout == 0U) {
        return 0;
    }

    framebuffer = ramfb_pixels;
    fb_width = RAMFB_WIDTH;
    fb_height = RAMFB_HEIGHT;
    fb_stride = RAMFB_STRIDE;
    return 1;
}
#else
static volatile uint32_t mailbox[36] __attribute__((aligned(16)));

static int mailbox_call(uint8_t channel)
{
    uint32_t message = ((uint32_t)(uintptr_t)mailbox & 0x3ffffff0U) | 0x40000000U | channel;
    volatile uint32_t *read = (volatile uint32_t *)(MBOX_BASE + 0x00U);
    volatile uint32_t *status = (volatile uint32_t *)(MBOX_BASE + 0x18U);
    volatile uint32_t *write = (volatile uint32_t *)(MBOX_BASE + 0x20U);
    uint32_t timeout = 10000000U;

    while ((*status & 0x80000000U) != 0U && timeout != 0U) {
        --timeout;
    }
    if (timeout == 0U) {
        return 0;
    }
    __asm__ volatile("dmb sy" ::: "memory");
    *write = message;

    timeout = 10000000U;
    while (timeout != 0U) {
        while ((*status & 0x40000000U) != 0U && timeout != 0U) {
            --timeout;
        }
        if (timeout == 0U) {
            break;
        }
        uint32_t response = *read;
        if (response == message) {
            __asm__ volatile("dmb sy" ::: "memory");
            return mailbox[1] == 0x80000000U;
        }
    }
    return 0;
}

static int rpi_fb_init(void)
{
    const uint32_t tags[] = {
        0x00048003U, 8U, 8U, RPI_FB_WIDTH, RPI_FB_HEIGHT,
        0x00048004U, 8U, 8U, RPI_FB_WIDTH, RPI_FB_HEIGHT,
        0x00048005U, 4U, 4U, 32U,
        0x00048006U, 4U, 4U, 1U,
        0x00040001U, 8U, 8U, 4096U, 0U,
        0x00040008U, 4U, 4U, 0U,
        0U
    };

    mailbox[0] = 8U + (uint32_t)sizeof(tags);
    mailbox[1] = 0U;
    for (size_t i = 0U; i < sizeof(tags) / sizeof(tags[0]); ++i) {
        mailbox[2U + i] = tags[i];
    }
    if (!mailbox_call(8U)) {
        return 0;
    }

    uint32_t address = mailbox[23];
    uint32_t size = mailbox[24];
    uint32_t pitch = mailbox[28];
    if (address == 0U || size == 0U || pitch < RPI_FB_WIDTH * 4U) {
        return 0;
    }
    framebuffer = (volatile uint32_t *)(uintptr_t)(address & 0x3fffffffU);
    fb_width = RPI_FB_WIDTH;
    fb_height = RPI_FB_HEIGHT;
    fb_stride = pitch;
    return 1;
}
#endif

int hal_fb_init(void)
{
#if defined(HAL_QEMU_VIRT)
    return qemu_fb_init();
#else
    return rpi_fb_init();
#endif
}

uint32_t hal_fb_width(void)
{
    return fb_width;
}

uint32_t hal_fb_height(void)
{
    return fb_height;
}

void hal_fb_clear(uint32_t color)
{
    hal_fb_fill_rect(0U, 0U, fb_width, fb_height, color);
}

void hal_fb_fill_rect(uint32_t x, uint32_t y, uint32_t width, uint32_t height,
                      uint32_t color)
{
    if (framebuffer == NULL || x >= fb_width || y >= fb_height) {
        return;
    }
    if (width > fb_width - x) {
        width = fb_width - x;
    }
    if (height > fb_height - y) {
        height = fb_height - y;
    }
    uint32_t pitch_pixels = fb_stride / 4U;
    for (uint32_t row = y; row < y + height; ++row) {
        volatile uint32_t *pixel = framebuffer + row * pitch_pixels + x;
        for (uint32_t column = 0U; column < width; ++column) {
            pixel[column] = color;
        }
    }
}

void hal_fb_put_pixel(uint32_t x, uint32_t y, uint32_t color)
{
    if (framebuffer != NULL && x < fb_width && y < fb_height) {
        framebuffer[(y * fb_stride / 4U) + x] = color;
    }
}
