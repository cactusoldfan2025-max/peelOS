#ifndef PEELOS_FRAMEBUFFER_H
#define PEELOS_FRAMEBUFFER_H

#include <stdint.h>

int hal_fb_init(void);
uint32_t hal_fb_width(void);
uint32_t hal_fb_height(void);
void hal_fb_clear(uint32_t color);
void hal_fb_fill_rect(uint32_t x, uint32_t y, uint32_t width, uint32_t height,
                      uint32_t color);
void hal_fb_put_pixel(uint32_t x, uint32_t y, uint32_t color);

void hal_console_init(void);
void hal_console_write(const char *text);
int hal_console_read_char(void);

#endif
