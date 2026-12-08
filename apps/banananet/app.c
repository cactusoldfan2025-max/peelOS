#include "apps.h"
#include "framebuffer.h"
#include "gui.h"

#define COLOR_PANEL 0x00e5e9eeU
#define COLOR_WINDOW 0x00f4f6f8U
#define COLOR_TEXT 0x00212a35U
#define COLOR_MUTED 0x00717d89U
#define COLOR_BLUE 0x004f91d9U

void app_banananet_draw(uint32_t x, uint32_t y, uint32_t width,
                        uint32_t height, uint32_t accent)
{
    if (width < 250U || height < 140U) {
        return;
    }

    hal_fb_fill_rect(x, y, width, height, COLOR_WINDOW);
    hal_fb_fill_rect(x, y, width, 30U, COLOR_PANEL);
    gui_draw_text("BACK  FORWARD  HOME", x + 12U, y + 11U, COLOR_MUTED);
    hal_fb_fill_rect(x + 190U, y + 6U, width - 202U, 20U, COLOR_WINDOW);
    gui_draw_text("HTTPS://START.BANANANET/", x + 198U, y + 12U, COLOR_TEXT);

    gui_draw_text("BANANANET", x + 28U, y + 56U, accent);
    gui_draw_text("YOUR WEB, YOUR WAY", x + 28U, y + 82U, COLOR_TEXT);
    hal_fb_fill_rect(x + 28U, y + 106U, width - 56U, 28U, COLOR_PANEL);
    gui_draw_text("SEARCH OR ENTER AN ADDRESS", x + 38U, y + 116U,
                  COLOR_MUTED);
    gui_draw_text("OFFLINE DEMO: NETWORKING IS NOT AVAILABLE",
                  x + 28U, y + 150U, COLOR_BLUE);
    gui_draw_text("PAGE RENDERING AND TLS ARE UNDER DEVELOPMENT",
                  x + 28U, y + 174U, COLOR_MUTED);
}
