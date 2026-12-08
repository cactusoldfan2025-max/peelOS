#include "apps.h"
#include "framebuffer.h"
#include "gui.h"

#define COLOR_MUTED 0x00717d89U
#define COLOR_TEXT 0x00212a35U

void app_settings_draw(uint32_t x, uint32_t y, uint32_t accent)
{
    gui_draw_text("DISPLAY", x + 24U, y + 20U, COLOR_TEXT);
    gui_draw_text("FRAMEBUFFER DEFAULT RESOLUTION", x + 24U, y + 44U,
                  COLOR_MUTED);
    gui_draw_text("ACCENT COLOR - PRESS T TO CHANGE", x + 24U, y + 68U,
                  COLOR_MUTED);
    gui_draw_text("SERIAL CONSOLE INPUT ONLY", x + 24U, y + 92U, COLOR_MUTED);
    hal_fb_fill_rect(x + 24U, y + 118U, 32U, 18U, accent);
}
