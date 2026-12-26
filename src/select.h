/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef AGONSELECT_H
#define AGONSELECT_H

#include <agonvec/display.h>
#include <agonvec/plot.h>

#define VERSION "0.1.0"

typedef struct {
    av_plot_writer *pen;
    const av_display *display;
    int x, y;
    bool small;
} Preview;

typedef struct {
    const char *key, *name;
    char path[64], args[80];
    bool (*preview)(const Preview *, uint8_t angle);
} Game;

extern const Game *const games;
extern const unsigned game_count;
bool read_config(void);
const char *launch(const Game *game);
bool ship_preview(const Preview *view, uint8_t angle);
bool tank_preview(const Preview *view, uint8_t angle);

bool screen_open(av_aspect aspect);
bool screen_draw(unsigned current, uint8_t angle, bool redraw, const char *error);
bool screen_close(void);

#endif
