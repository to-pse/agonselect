/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "select.h"
#include "models.h"
#include <ez80math.h>

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

/* Yaw is one turn per byte. Q8 products fit in native ADL integers. */
static int sine(uint8_t a)
{
    unsigned i = a & 63;
    int v = quarter[a & 64 ? 64 - i : i] >> 6;
    return a & 128 ? -v : v;
}

static int screen_x(const Preview *v, int dx)
{
    return av_display_x(v->display, v->x, dx);
}

static bool contour(const Preview *v, const int8_t points[][2], unsigned count,
                    int dx, int dy, int scale, uint8_t a)
{
    int s = sine(a), c = sine(a + 64);
    for (unsigned i = 0; i < count; ++i) {
        int x = points[i][0], y = points[i][1];
        int u = dx + ((x*c - y*s) * scale >> 8);
        int w = dy + ((x*s + y*c) * scale >> 8);
        if (v->small) { u /= 2; w /= 2; }
        if (!av_plot_absolute(v->pen, i ? AV_PLOT_DRAW : AV_PLOT_MOVE,
                              screen_x(v, u), v->y + w)) return false;
    }
    return true;
}

bool ship_preview(const Preview *v, uint8_t a)
{
    return contour(v, rock, COUNT(rock), -92, -32, 1, a) &&
           contour(v, chip, COUNT(chip), 92, 26, 1, -a) &&
           contour(v, pebble, COUNT(pebble), 66, -53, 1, a) &&
           contour(v, ship, COUNT(ship), 0, 0, 4, a + 128);
}

bool tank_preview(const Preview *v, uint8_t a)
{
    int s = sine(a), c = sine(a + 64);
    int x[COUNT(tank_model)], y[COUNT(tank_model)];
    for (unsigned i = 0; i < COUNT(tank_model); ++i) {
        const int8_t *p = tank_model[i];
        int side = (p[0]*c + p[2]*s) >> 8;
        int forward = (p[2]*c - p[0]*s) >> 8;
        /* Look slightly down onto the deck. Depth stays above 128. */
        unsigned depth = 256 - (forward >> 1);
        int zoom = v->small ? 1 : 2;
        int down = 23 - p[1] + (forward >> 2);
        x[i] = screen_x(v, ezm_project_signed12(side * zoom, depth));
        y[i] = v->y + ezm_project_signed12(down * zoom, depth);
    }
    for (unsigned i = 0; i < COUNT(tank_edges); ++i) {
        unsigned from = tank_edges[i][0], to = tank_edges[i][1];
        if (!av_plot_line(v->pen, x[from], y[from], x[to], y[to], AV_PLOT_REVERSIBLE))
            return false;
    }
    return true;
}
