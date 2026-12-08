#include "apps.h"
#include "framebuffer.h"
#include "gui.h"

#define COLOR_PANEL 0x00e5e9eeU
#define COLOR_TEXT 0x00212a35U
#define COLOR_MUTED 0x00717d89U
#define COLOR_BLUE 0x004f91d9U

void app_files_draw(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
{
    if (width < 250U || height < 140U) {
        return;
    }

    uint32_t side_width = width / 3U;
    hal_fb_fill_rect(x, y, side_width, height, COLOR_PANEL);
    gui_draw_text("HOME", x + 12U, y + 14U, COLOR_BLUE);
    gui_draw_text("DOCUMENTS", x + 12U, y + 36U, COLOR_MUTED);
    gui_draw_text("DOWNLOADS", x + 12U, y + 58U, COLOR_MUTED);
    gui_draw_text("MUSIC", x + 12U, y + 80U, COLOR_MUTED);
    gui_draw_text("PICTURES", x + 12U, y + 102U, COLOR_MUTED);

    uint32_t list_x = x + side_width + 16U;
    gui_draw_text("PEELOS DEMO FILES", list_x, y + 14U, COLOR_TEXT);
    gui_draw_text("DOCUMENTS", list_x, y + 42U, COLOR_TEXT);
    gui_draw_text("DOWNLOADS", list_x, y + 64U, COLOR_TEXT);
    gui_draw_text("MUSIC", list_x, y + 86U, COLOR_TEXT);
    gui_draw_text("PICTURES", list_x, y + 108U, COLOR_TEXT);
    gui_draw_text("NO DISK IS MOUNTED", list_x, y + 142U, COLOR_MUTED);
    gui_draw_text("VFS SUPPORT IS NOT IMPLEMENTED",
                  list_x, y + 164U, COLOR_MUTED);
}
