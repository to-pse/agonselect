/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "select.h"
#include <agonvec/text.h>
#include <agonvec/vdp.h>
#include <string.h>

enum { BLACK, STEEL, WHITE, ACCENT };
static av_vdp video;
static av_display display;
static av_plot_writer pen;
static uint8_t packet[1024];

/* Submit a short group of strokes at a time, never a partial glyph. */
static bool flush(void)
{
    bool ok = av_vdp_send(&video, packet, av_plot_size(&pen));
    av_plot_reset(&pen);
    return ok;
}

static bool ink(uint8_t colour)
{
    uint8_t gcol[] = {18, 0, colour};
    return av_vdp_send(&video, gcol, sizeof gcol);
}

static bool label(int x, int y, unsigned height, const char *s)
{
    av_text_size size;
    av_text_layout center = {x, y, 0, AV_ANCHOR_CENTER, AV_ANCHOR_CENTER, AV_TEXT_QUESTION};
    return av_text_prepare(&size, &display, height) &&
           av_text_write(&pen, &size, &center, s, strlen(s)) == AV_TEXT_OK && flush();
}

static bool line(int x, int y, int u, int v)
{
    return av_plot_line(&pen, x, y, u, v, AV_PLOT_REVERSIBLE);
}

static bool heading(void)
{
    if (!ink(ACCENT)) return false;
    for (int d = -1; d <= 1; d += 2) {
        int edge = av_display_x(&display, 320, d*182);
        for (int i = -1; i <= 1; ++i)
            if (!line(edge + d*6*i, 53 + i*7, 320 + d*(274 + i*12), 53 + i*7))
                return false;
        int x = 320 + d*301;
        if (!line(x - d*13, 209, x, 226) || !line(x, 226, x - d*13, 243)) return false;
    }
    return flush() && label(322, 55, 36, "AGONSELECT") &&
           ink(WHITE) && label(320, 53, 36, "AGONSELECT");
}

static bool frame(int x, bool small)
{
    int half = small ? 89 : 151, top = small ? 150 : 103, bottom = 450 - top;
    if (!ink(small ? STEEL : ACCENT)) return false;
    for (int d = -1; d <= 1; d += 2) {
        int edge = x + d*half, inner = edge - d*28;
        if (!line(inner, top, edge - d*9, top) ||
            !line(edge - d*9, top, edge, top+9) || !line(edge, top+9, edge, top+30) ||
            !line(inner, bottom, edge - d*9, bottom) ||
            !line(edge - d*9, bottom, edge, bottom-9) ||
            !line(edge, bottom-9, edge, bottom-30)) return false;
    }
    return flush();
}

static bool footer(unsigned current, const char *error)
{
    for (unsigned i = 0; i < game_count; ++i) {
        int x = 320 + 32*(int)i - 16*(int)(game_count-1);
        if (!ink(i == current ? ACCENT : STEEL) ||
            !line(x-12, 376, x+12, 376) || !line(x-12, 378, x+12, 378) ||
            !flush()) return false;
    }
    if (error) return ink(WHITE) && label(320, 431, 18, error);
    return ink(WHITE) && label(110, 416, 12, "LEFT / RIGHT") &&
           label(320, 416, 12, "FIRE / SPACE / ENTER") &&
           label(530, 416, 12, "Q / ESC") &&
           ink(ACCENT) && label(110, 443, 12, "SELECT") &&
           label(320, 443, 12, "START") && label(530, 443, 12, "EXIT");
}

bool screen_open(av_aspect aspect)
{
    static const uint8_t palette[] = {
        19, BLACK, 255, 0, 0, 0,       19, STEEL, 255, 85, 170, 170,
        19, WHITE, 255, 255, 255, 255, 19, ACCENT, 255, 255, 85, 0
    };
    av_vdp_init(&video);
    return av_display_init(&display, aspect) && av_plot_init(&pen, packet, sizeof packet) &&
           av_vdp_enter(&video) && av_vdp_send(&video, palette, sizeof palette);
}

bool screen_draw(unsigned current, uint8_t angle, bool redraw, const char *error)
{
    /* Expand the selected slot. With more than two games show its next neighbour. */
    int x = current & 1 ? 429 : 211;
    Preview active = {&pen, &display, x, 201, false};
    if (redraw) {
        static const uint8_t clear = 16;
        const Game *next = &games[(current + 1) % game_count];
        Preview other = {&pen, &display, current & 1 ? 148 : 492, 209, true};
        uint8_t theme[] = {19, ACCENT, 255, 255, 85, 0};
        if (current == 1) { theme[3] = 85; theme[4] = 255; theme[5] = 85; }
        if (!av_vdp_send(&video, theme, sizeof theme) ||
            !av_vdp_send(&video, &clear, 1) || !heading() ||
            !frame(other.x, true) || !next->preview(&other, 28) || !flush() ||
            !label(other.x, 268, 14, next->name) ||
            !frame(x, false) || !label(x, 309, 26, games[current].name) ||
            !footer(current, error)) return false;
    } else {
        /* Both video pages already contain all fixed strokes. */
        if (!ink(BLACK) || !av_plot_absolute(&pen, AV_PLOT_MOVE, x-140, 113) ||
            !av_plot_absolute(&pen, AV_PLOT_DOT_FILL, x+140, 286) || !flush()) return false;
    }
    return ink(WHITE) && games[current].preview(&active, angle) && flush() &&
           av_vdp_send(&video, av_vdp_swap, sizeof av_vdp_swap) && av_vdp_pixel(&video, true);
}

bool screen_close(void)
{
    return av_vdp_leave(&video);
}
