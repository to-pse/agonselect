/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "select.h"
#include <agon/mos.h>
#include <agonvec/mos_env.h>
#include <string.h>

#define CONFIG_FILE "/mos/agonselect.cfg"

static Game table[] = {
    {"agonoids", "AGONOIDS", "/agonoids.bin", "", ship_preview},
    {"agonzone", "AGONZONE", "/agonzone.bin", "", tank_preview}
};
const Game *const games = table;
const unsigned game_count = sizeof table / sizeof table[0];

/* Preserve S01's fail-closed policy: no custom path lists or macros. */
static bool standard_path(void)
{
    char path[sizeof "/mos/"];
    return av_mos_env_read(NULL, "Moslet$Path", path, sizeof path) == AV_ENV_OK &&
           !strcmp(path, "/mos/");
}

static bool word(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_' || c == '-';
}

static bool valid_path(const char *p)
{
    size_t n = strlen(p);
    if (n < 6 || p[0] != '/') return false;
    if ((p[1] | 32) == 'm' && (p[2] | 32) == 'o' &&
        (p[3] | 32) == 's' && p[4] == '/') return false;
    /* No empty components, relative segments, wildcards or MOS prefixes. */
    for (size_t i = 1; i < n-4; ++i) {
        if (p[i] == '/') {
            if (p[i-1] == '/') return false;
        } else if (!word(p[i])) return false;
    }
    return p[n-5] != '/' && p[n-4] == '.' && (p[n-3] | 32) == 'b' &&
           (p[n-2] | 32) == 'i' && (p[n-1] | 32) == 'n';
}

static bool valid_args(const char *p)
{
    /* Literal --option or --option=value tokens. No MOS expansion/escaping. */
    bool start = true, value = false;
    for (size_t i = 0; p[i]; ++i) {
        char c = p[i];
        if (c == ' ') {
            start = true;
            value = false;
        } else if (start) {
            if (c != '-' || p[i+1] != '-' || !word(p[i+2])) return false;
            ++i;
            start = false;
        } else if (!value && c == '=') {
            if (!p[i+1] || p[i+1] == ' ') return false;
            value = true;
        } else if (!word(c) && !(value && (c == '.' || c == ':' || c == '/'))) {
            return false;
        }
    }
    return true;
}

static char *trim(char *s)
{
    while (*s == ' ' || *s == '\t') ++s;
    char *end = s + strlen(s);
    while (end > s && (end[-1] == ' ' || end[-1] == '\t')) *--end = 0;
    return s;
}

static const char *setting(char *line)
{
    char *key = trim(line);
    if (!*key || *key == '#') return NULL;
    char *value = strchr(key, '=');
    if (!value) return "expected key=value";
    *value++ = 0;
    key = trim(key);
    value = trim(value);
    for (unsigned i = 0; i < game_count; ++i) {
        Game *g = &table[i];
        size_t n = strlen(g->key);
        if (strncmp(key, g->key, n)) continue;
        if (!strcmp(key + n, ".path")) {
            if (strlen(value) >= sizeof g->path || !valid_path(value))
                return "invalid or too long .path (absolute BIN outside /mos/ required)";
            strcpy(g->path, value);
            return NULL;
        }
        if (!strcmp(key + n, ".args")) {
            if (strlen(value) >= sizeof g->args || !valid_args(value))
                return "invalid or too long .args (use --option or --option=value)";
            strcpy(g->args, value);
            return NULL;
        }
    }
    return "unknown key";
}

static bool fail(const char *reason)
{
    mos_puts(CONFIG_FILE ": ", 0, 0);
    mos_puts(reason, 0, 0);
    mos_puts("\r\n", 0, 0);
    return false;
}

bool read_config(void)
{
    if (!standard_path()) return fail("expected Moslet$Path = /mos/");
    FIL file;
    uint8_t rc = ffs_fopen(&file, CONFIG_FILE, FA_READ);
    if (rc == FR_NO_FILE) return true;
    if (rc != FR_OK) return fail("open failed");
    char data[513];
    size_t n = ffs_fread(&file, data, sizeof data - 1);
    bool eof = ffs_feof(&file), error = ffs_ferror(&file);
    if (ffs_fclose(&file) != FR_OK || error || n >= sizeof data) return fail("read failed");
    if (!eof) return fail("maximum 512 bytes");

    data[n] = 0;
    char *line = data;
    for (size_t i = 0; i <= n; ++i) {
        if (i == n || data[i] == '\n') {
            data[i] = 0;
            if (data + i > line && data[i-1] == '\r') data[i-1] = 0;
            const char *reason = setting(line);
            if (reason) return fail(reason);
            line = data + i + 1;
        } else if ((unsigned char)data[i] < 32 && data[i] != '\t' &&
                   !(data[i] == '\r' && data[i+1] == '\n')) {
            return fail("invalid control character");
        }
    }
    return true;
}

const char *launch(const Game *game)
{
    if (!standard_path()) return "CHECK MOSLET PATH";
    if (!valid_path(game->path)) return "INVALID GAME PATH";
    if (!valid_args(game->args)) return "INVALID ARGUMENTS";
    FILINFO info;
    if (ffs_stat(&info, game->path) != FR_OK) return "GAME NOT FOUND";
    if (info.fsize > 0x70000UL) return "GAME TOO LARGE";

    /* RUNBIN mutates its input. Keep the table intact across launches. */
    static const char prefix[] = "%RUNBIN ";
    char cmd[sizeof prefix + sizeof game->path + sizeof game->args];
    strcpy(cmd, prefix);
    strcpy(cmd + sizeof prefix - 1, game->path);
    if (*game->args) {
        char *end = cmd + strlen(cmd);
        *end++ = ' ';
        strcpy(end, game->args);
    }
    return mos_oscli(cmd, NULL, 0) ? "RUNBIN FAILED" : NULL;
}
