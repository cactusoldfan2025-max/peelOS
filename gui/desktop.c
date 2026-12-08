#include "framebuffer.h"
#include "apps.h"
#include "gui.h"

#include <stddef.h>
#include <stdint.h>

#define COLOR_DESKTOP 0x00131a24U
#define COLOR_TOPBAR 0x001d2632U
#define COLOR_WINDOW 0x00f4f6f8U
#define COLOR_TITLE 0x00232d39U
#define COLOR_PANEL 0x00e5e9eeU
#define COLOR_TEXT 0x00212a35U
#define COLOR_MUTED 0x00717d89U
#define COLOR_YELLOW 0x00ffd447U
#define COLOR_BLUE 0x004f91d9U
#define COLOR_GREEN 0x0047b881U
#define COLOR_RED 0x00df6b64U
#define COLOR_SHADOW 0x00080d14U
#define COLOR_ACCENT 0x00ffd447U

static const uint8_t *glyph(char character)
{
    static const uint8_t blank[7] = {0, 0, 0, 0, 0, 0, 0};
    static const uint8_t letters[26][7] = {
        {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30},
        {14, 17, 16, 16, 16, 17, 14}, {30, 17, 17, 17, 17, 17, 30},
        {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
        {14, 17, 16, 23, 17, 17, 15}, {17, 17, 17, 31, 17, 17, 17},
        {14, 4, 4, 4, 4, 4, 14}, {7, 2, 2, 2, 18, 18, 12},
        {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
        {17, 27, 21, 21, 17, 17, 17}, {17, 25, 21, 19, 17, 17, 17},
        {14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16},
        {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
        {15, 16, 16, 14, 1, 1, 30}, {31, 4, 4, 4, 4, 4, 4},
        {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4},
        {17, 17, 17, 21, 21, 21, 10}, {17, 17, 10, 4, 10, 17, 17},
        {17, 17, 10, 4, 4, 4, 4}, {31, 1, 2, 4, 8, 16, 31}
    };
    static const uint8_t digits[10][7] = {
        {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14},
        {14, 17, 1, 2, 4, 8, 31}, {30, 1, 1, 14, 1, 1, 30},
        {2, 6, 10, 18, 31, 2, 2}, {31, 16, 16, 30, 1, 1, 30},
        {14, 16, 16, 30, 17, 17, 14}, {31, 1, 2, 4, 8, 8, 8},
        {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 1, 14}
    };
    static const uint8_t dash[7] = {0, 0, 0, 31, 0, 0, 0};
    static const uint8_t dot[7] = {0, 0, 0, 0, 0, 12, 12};
    static const uint8_t slash[7] = {1, 2, 2, 4, 8, 8, 16};
    static const uint8_t colon[7] = {0, 12, 12, 0, 12, 12, 0};

    if (character >= 'a' && character <= 'z') {
        character = (char)(character - 'a' + 'A');
    }
    if (character >= 'A' && character <= 'Z') {
        return letters[character - 'A'];
    }
    if (character >= '0' && character <= '9') {
        return digits[character - '0'];
    }
    switch (character) {
    case '-':
    case '_':
        return dash;
    case '.':
        return dot;
    case '/':
        return slash;
    case ':':
        return colon;
    default:
        return blank;
    }
}

static void draw_text(const char *text, uint32_t x, uint32_t y, uint32_t color)
{
    for (; *text != '\0'; ++text) {
        if (*text == ' ') {
            x += 4U;
            continue;
        }
        const uint8_t *rows = glyph(*text);
        for (uint32_t row = 0U; row < 7U; ++row) {
            for (uint32_t column = 0U; column < 5U; ++column) {
                if ((rows[row] & (1U << (4U - column))) != 0U) {
                    hal_fb_put_pixel(x + column, y + row, color);
                }
            }
        }
        x += 6U;
    }
}

void gui_draw_text(const char *text, uint32_t x, uint32_t y, uint32_t color)
{
    draw_text(text, x, y, color);
}

static void draw_window(uint32_t x, uint32_t y, uint32_t width, uint32_t height,
                        const char *title)
{
    hal_fb_fill_rect(x + 4U, y + 5U, width, height, COLOR_SHADOW);
    hal_fb_fill_rect(x, y, width, height, COLOR_WINDOW);
    hal_fb_fill_rect(x, y, width, 30U, COLOR_TITLE);
    hal_fb_fill_rect(x + 12U, y + 12U, 8U, 8U, COLOR_RED);
    hal_fb_fill_rect(x + 26U, y + 12U, 8U, 8U, COLOR_YELLOW);
    hal_fb_fill_rect(x + 40U, y + 12U, 8U, 8U, COLOR_GREEN);
    draw_text(title, x + 60U, y + 11U, COLOR_WINDOW);
}

static void draw_desktop_icon(uint32_t x, uint32_t y, uint32_t color,
                             const char *initial, const char *label)
{
    hal_fb_fill_rect(x, y, 34U, 34U, color);
    draw_text(initial, x + 14U, y + 13U, COLOR_WINDOW);
    draw_text(label, x - 5U, y + 40U, COLOR_WINDOW);
}

static void draw_browser(uint32_t width, uint32_t height)
{
    uint32_t x = width / 4U;
    uint32_t y = 52U;
    uint32_t window_width = width - x - 22U;
    uint32_t window_height = height / 2U + 12U;
    if (window_width < 390U || window_height < 220U) {
        return;
    }

    draw_window(x, y, window_width, window_height, "BANANANET");
    hal_fb_fill_rect(x + 12U, y + 40U, window_width - 24U, 32U, COLOR_PANEL);
    draw_text("BACK  FORWARD  HOME", x + 22U, y + 52U, COLOR_MUTED);
    hal_fb_fill_rect(x + 194U, y + 46U, window_width - 218U, 20U, COLOR_WINDOW);
    draw_text("HTTPS://START.BANANANET/", x + 202U, y + 52U, COLOR_TEXT);

    uint32_t content_y = y + 84U;
    hal_fb_fill_rect(x + 12U, content_y, window_width - 24U,
                     window_height - 96U, COLOR_WINDOW);
    hal_fb_fill_rect(x + 30U, content_y + 20U, 5U, 46U, COLOR_YELLOW);
    draw_text("YOUR WEB, YOUR WAY", x + 48U, content_y + 24U, COLOR_TEXT);
    draw_text("BANANANET BROWSER PREVIEW", x + 48U, content_y + 48U,
              COLOR_BLUE);
    hal_fb_fill_rect(x + 48U, content_y + 72U, window_width - 96U, 28U,
                     COLOR_PANEL);
    draw_text("SEARCH OR ENTER AN ADDRESS", x + 58U, content_y + 82U,
              COLOR_MUTED);
    draw_text("OFFLINE PREVIEW - NETWORKING IS UNDER CONSTRUCTION",
              x + 48U, content_y + 118U, COLOR_MUTED);
}

static void draw_file_explorer(uint32_t width, uint32_t height)
{
    uint32_t x = 26U;
    uint32_t y = height / 2U + 38U;
    uint32_t window_width = width * 45U / 100U;
    uint32_t window_height = height / 3U + 38U;
    if (window_width < 250U || window_height < 150U ||
        y + window_height > height - 58U) {
        y = height - window_height - 66U;
    }
    if (y < 62U) {
        return;
    }

    draw_window(x, y, window_width, window_height, "FILES");
    uint32_t side_width = window_width / 3U;
    hal_fb_fill_rect(x, y + 30U, side_width, window_height - 30U, COLOR_PANEL);
    draw_text("HOME", x + 12U, y + 48U, COLOR_BLUE);
    draw_text("DOCUMENTS", x + 12U, y + 68U, COLOR_MUTED);
    draw_text("DOWNLOADS", x + 12U, y + 88U, COLOR_MUTED);
    draw_text("MUSIC", x + 12U, y + 108U, COLOR_MUTED);
    draw_text("PICTURES", x + 12U, y + 128U, COLOR_MUTED);

    uint32_t list_x = x + side_width + 12U;
    draw_text("NAME", list_x, y + 48U, COLOR_MUTED);
    hal_fb_fill_rect(list_x, y + 62U, window_width - side_width - 24U,
                     1U, COLOR_PANEL);
    draw_text("DOCUMENTS", list_x, y + 76U, COLOR_TEXT);
    draw_text("DOWNLOADS", list_x, y + 98U, COLOR_TEXT);
    draw_text("MUSIC", list_x, y + 120U, COLOR_TEXT);
    draw_text("PICTURES", list_x, y + 142U, COLOR_TEXT);
}

static void draw_desktop(uint32_t width, uint32_t height)
{
    hal_fb_clear(COLOR_DESKTOP);
    hal_fb_fill_rect(0U, 0U, width, 3U, COLOR_YELLOW);
    hal_fb_fill_rect(0U, 3U, width, 27U, COLOR_TOPBAR);
    draw_text("PEELOS", 14U, 13U, COLOR_YELLOW);
    draw_text("0 DESKTOP  1 BANANANET  2 FILES  3 SETTINGS", 82U, 13U,
              COLOR_WINDOW);
    draw_text("NANA KERNEL", width - 122U, 13U, COLOR_WINDOW);

    draw_desktop_icon(26U, 72U, COLOR_BLUE, "B", "BROWSER");
    draw_desktop_icon(26U, 132U, COLOR_YELLOW, "F", "FILES");
    draw_desktop_icon(26U, 192U, COLOR_GREEN, "S", "SETTINGS");

    draw_browser(width, height);
    draw_file_explorer(width, height);

    uint32_t dock_width = 250U;
    uint32_t dock_x = (width - dock_width) / 2U;
    uint32_t dock_y = height - 48U;
    hal_fb_fill_rect(dock_x, dock_y, dock_width, 38U, COLOR_TOPBAR);
    hal_fb_fill_rect(dock_x + 12U, dock_y + 8U, 22U, 22U, COLOR_BLUE);
    hal_fb_fill_rect(dock_x + 48U, dock_y + 8U, 22U, 22U, COLOR_YELLOW);
    hal_fb_fill_rect(dock_x + 84U, dock_y + 8U, 22U, 22U, COLOR_GREEN);
    hal_fb_fill_rect(dock_x + 120U, dock_y + 8U, 22U, 22U, COLOR_RED);
    draw_text("B", dock_x + 21U, dock_y + 15U, COLOR_WINDOW);
    draw_text("F", dock_x + 56U, dock_y + 15U, COLOR_TEXT);
    draw_text("S", dock_x + 92U, dock_y + 15U, COLOR_WINDOW);
}

static void draw_app(uint32_t width, uint32_t height, uint32_t app,
                     uint32_t accent)
{
    const char *title = app == 1U ? "BANANANET" :
                        app == 2U ? "FILES" : "SETTINGS";
    hal_fb_clear(COLOR_DESKTOP);
    hal_fb_fill_rect(0U, 0U, width, 3U, accent);
    hal_fb_fill_rect(0U, 3U, width, 27U, COLOR_TOPBAR);
    draw_text("PEELOS", 14U, 13U, accent);
    draw_text("0 DESKTOP  1 BANANANET  2 FILES  3 SETTINGS",
              82U, 13U, COLOR_WINDOW);

    uint32_t x = 28U;
    uint32_t y = 48U;
    uint32_t window_width = width - 56U;
    uint32_t window_height = height - 108U;
    if (window_width < 300U || window_height < 170U) {
        return;
    }
    draw_window(x, y, window_width, window_height, title);

    uint32_t content_x = x + 12U;
    uint32_t content_y = y + 40U;
    uint32_t content_width = window_width - 24U;
    uint32_t content_height = window_height - 52U;
    if (app == 1U) {
        app_banananet_draw(content_x, content_y, content_width,
                           content_height, accent);
    } else if (app == 2U) {
        app_files_draw(content_x, content_y, content_width, content_height);
    } else {
        app_settings_draw(content_x, content_y, accent);
    }
}

void gui_run(void)
{
    uint32_t width = hal_fb_width();
    uint32_t height = hal_fb_height();
    uint32_t app = 0U;
    uint32_t accent = COLOR_ACCENT;
    if (width < 400U || height < 300U) {
        hal_console_write("peelOS C desktop: framebuffer is too small.\r\n");
        return;
    }

    draw_desktop(width, height);
    hal_console_write(
        "peelOS C desktop ready. Serial keys: 0 desktop, 1 browser, 2 files, 3 settings, t accent.\r\n");
    for (;;) {
        int key = hal_console_read_char();
        if (key >= '0' && key <= '3') {
            app = (uint32_t)(key - '0');
            if (app == 0U) {
                draw_desktop(width, height);
            } else {
                draw_app(width, height, app, accent);
            }
        } else if ((key == 't' || key == 'T') && app == 3U) {
            accent = accent == COLOR_ACCENT ? COLOR_BLUE : COLOR_ACCENT;
            draw_app(width, height, app, accent);
        } else {
            __asm__ volatile("yield" ::: "memory");
        }
    }
}
