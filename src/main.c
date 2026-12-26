/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "select.h"
#include <agonvec/cli.h>
#include <agonvec/mos_clock.h>
#include <agonvec/mos_env.h>
#include <agonvec/mos_input.h>

enum { EXIT_MENU = 64 };

/* MOS 3.0.2 keyboard_lookup numbers are one-based. */
static bool key(const volatile uint8_t *map, unsigned n)
{
    return map[(n - 1) / 8] & (1u << ((n - 1) % 8));
}

static uint8_t controls(const volatile uint8_t *map)
{
    av_input_sample sample;
    av_mos_input_read(&sample, map);
    uint8_t held = av_input_union(&sample, AV_JOY_BOTH);
    if (key(map, 74) || key(map, 61)) held |= AV_INPUT_FIRE1; /* Return, keypad */
    if (key(map, 17) || key(map, 113)) held |= EXIT_MENU;     /* Q, Escape */
    return held & (AV_INPUT_LEFT | AV_INPUT_RIGHT | AV_INPUT_FIRE1 | EXIT_MENU);
}

/* Each visit starts with fresh hardware state. Only the index survives RUNBIN. */
static int browse(unsigned *current, const char *error)
{
    const volatile uint8_t *map = av_mos_input_init();
    av_clock clock;
    av_clock_init(&clock, av_mos_now(), 2, 4);
    uint8_t angle = 28, redraw = 2;
    uint8_t previous = 0xff; /* Require a neutral sample on entry and after a press. */
    uint8_t pending = 0;
    for (;;) {
        uint8_t held = controls(map);
        /* Keep animating, but never pass a held trigger on to the game or MOS. */
        if (pending && !held) return pending == EXIT_MENU ? 0 : 1;
        if (!previous && held) {
            if (held & EXIT_MENU) pending = EXIT_MENU;
            else if (held & AV_INPUT_FIRE1) pending = AV_INPUT_FIRE1;
            else if (held == AV_INPUT_LEFT || held == AV_INPUT_RIGHT) {
                unsigned step = held == AV_INPUT_RIGHT ? 1 : game_count - 1;
                *current = (*current + step) % game_count;
                redraw = 2;
                angle = 28;
                error = NULL;
            }
        }
        previous = held;
        uint8_t ticks = av_clock_advance(&clock, av_mos_now());
        if (!ticks && !redraw) continue;
        angle += ticks;
        if (!screen_draw(*current, angle, redraw != 0, error)) return -1;
        if (redraw) --redraw;
    }
}

int main(int argc, char **argv)
{
    static const av_cli_option *const options[] = {
        &av_cli_aspect, &av_cli_version, &av_cli_help, NULL
    };
    av_cli_args args;
    av_config config;
    av_cli_status status = av_cli_parse(&args, argc, argv, options, NULL);
    if (status != AV_CLI_OK) {
        mos_puts("AGONSELECT " VERSION " [--aspect=4:3|16:9]\r\n", 0, 0);
        return 0;
    }
    if (av_config_resolve(&config, &args.config, NULL, av_mos_env_read, NULL) != AV_CONFIG_OK ||
        !read_config()) return 0;

    unsigned current = 0;
    const char *error = NULL;
    for (;;) {
        int action = screen_open(config.aspect.value) ? browse(&current, error) : -1;
        if (!screen_close() || action < 0) {
            mos_puts("AGONSELECT: display error\r\n", 0, 0);
            return 1;
        }
        if (!action) return 0;
        error = launch(&games[current]);
    }
}
