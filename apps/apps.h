#ifndef PEELOS_APPS_H
#define PEELOS_APPS_H

#include <stdint.h>

void app_banananet_draw(uint32_t x, uint32_t y, uint32_t width,
                        uint32_t height, uint32_t accent);
void app_files_draw(uint32_t x, uint32_t y, uint32_t width, uint32_t height);
void app_settings_draw(uint32_t x, uint32_t y, uint32_t accent);

#endif
