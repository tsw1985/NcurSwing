/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* Graphics: clipped drawing on the ncurses screen, and Look & Feel. */
#include "nsw_internal.h"
#include <langinfo.h>
#include <wctype.h>
#include <stdio.h>
#include <stddef.h>
#include <strings.h>

/* ======================= Look & Feel ======================= */
static LookAndFeel laf_metal = {
    .name = "Metal",
    .unicode = true,
    .button_brackets = false,
    .arrow_focus_traversal = true,
    .desktop_bg = Color_BLACK,
    .desktop_fg = Color_GRAY,
    .desktop_char = L'░',
    .background = Color_BLUE,
    .foreground = Color_WHITE,
    .button_bg = Color_WHITE,
    .button_fg = Color_BLACK,
    .button_style = Font_PLAIN,
    .button_focus_bg = Color_CYAN,
    .button_focus_fg = Color_BRIGHT_WHITE,
    .button_focus_style = Font_BOLD,
    .field_bg = Color_CYAN,
    .field_fg = Color_BLACK,
    .field_style = Font_PLAIN,
    .field_focus_bg = Color_WHITE,
    .field_focus_fg = Color_BLACK,
    .field_focus_style = Font_PLAIN,
    .selection_bg = Color_CYAN,
    .selection_fg = Color_BLACK,
    .selection_style = Font_PLAIN,
    .focus_bg = Color_CYAN,
    .focus_fg = Color_BLACK,
    .focus_style = Font_PLAIN,
    .disabled_fg = Color_GRAY,
    .title_fg = Color_BRIGHT_WHITE,
    .title_style = Font_BOLD,
    .border_fg = Color_WHITE,
    .menu_bg = Color_WHITE,
    .menu_fg = Color_BLACK,
    .menu_sel_bg = Color_GREEN,
    .menu_sel_fg = Color_BLACK,
    .header_bg = Color_WHITE,
    .header_fg = Color_BLACK,
    .header_style = Font_BOLD,
    .tooltip_bg = Color_YELLOW,
    .tooltip_fg = Color_BLACK,
    .scrollbar_fg = Color_CYAN,
    .scrollbar_bg = Color_BLUE,
    .tab_bg = Color_BLUE,
    .tab_fg = Color_WHITE,
    .tab_sel_bg = Color_CYAN,
    .tab_sel_fg = Color_BLACK,
    .progress_fg = Color_BRIGHT_GREEN,
    .desktop_pane_bg = Color_BLACK,
    .shadows = true,
};

static LookAndFeel laf_dark = {
    .name = "Dark",
    .unicode = true,
    .button_brackets = false,
    .arrow_focus_traversal = true,
    .desktop_bg = Color_BLACK,
    .desktop_fg = Color_GRAY,
    .desktop_char = L' ',
    .background = Color_BLACK,
    .foreground = Color_WHITE,
    .button_bg = Color_GRAY,
    .button_fg = Color_BRIGHT_WHITE,
    .button_style = Font_PLAIN,
    .button_focus_bg = Color_MAGENTA,
    .button_focus_fg = Color_BRIGHT_WHITE,
    .button_focus_style = Font_BOLD,
    .field_bg = Color_GRAY,
    .field_fg = Color_BRIGHT_WHITE,
    .field_style = Font_PLAIN,
    .field_focus_bg = Color_WHITE,
    .field_focus_fg = Color_BLACK,
    .field_focus_style = Font_PLAIN,
    .selection_bg = Color_MAGENTA,
    .selection_fg = Color_BRIGHT_WHITE,
    .selection_style = Font_PLAIN,
    .focus_bg = Color_MAGENTA,
    .focus_fg = Color_BRIGHT_WHITE,
    .focus_style = Font_PLAIN,
    .disabled_fg = Color_GRAY,
    .title_fg = Color_BRIGHT_MAGENTA,
    .title_style = Font_BOLD,
    .border_fg = Color_GRAY,
    .menu_bg = Color_GRAY,
    .menu_fg = Color_BRIGHT_WHITE,
    .menu_sel_bg = Color_MAGENTA,
    .menu_sel_fg = Color_BRIGHT_WHITE,
    .header_bg = Color_GRAY,
    .header_fg = Color_BRIGHT_WHITE,
    .header_style = Font_BOLD,
    .tooltip_bg = Color_YELLOW,
    .tooltip_fg = Color_BLACK,
    .scrollbar_fg = Color_WHITE,
    .scrollbar_bg = Color_GRAY,
    .tab_bg = Color_BLACK,
    .tab_fg = Color_WHITE,
    .tab_sel_bg = Color_MAGENTA,
    .tab_sel_fg = Color_BRIGHT_WHITE,
    .progress_fg = Color_BRIGHT_MAGENTA,
    .desktop_pane_bg = Color_GRAY,
    .shadows = true,
};

static LookAndFeel laf_plain = {
    .name = "Plain",
    .unicode = true,
    .button_brackets = true,
    .arrow_focus_traversal = true,
    .desktop_bg = Color_DEFAULT,
    .desktop_fg = Color_DEFAULT,
    .desktop_char = L' ',
    .background = Color_DEFAULT,
    .foreground = Color_DEFAULT,
    .button_bg = Color_DEFAULT,
    .button_fg = Color_DEFAULT,
    .button_style = Font_PLAIN,
    .button_focus_bg = Color_DEFAULT,
    .button_focus_fg = Color_DEFAULT,
    .button_focus_style = Font_REVERSE,
    .field_bg = Color_DEFAULT,
    .field_fg = Color_DEFAULT,
    .field_style = Font_UNDERLINE,
    .field_focus_bg = Color_DEFAULT,
    .field_focus_fg = Color_DEFAULT,
    .field_focus_style = Font_UNDERLINE | Font_BOLD,
    .selection_bg = Color_DEFAULT,
    .selection_fg = Color_DEFAULT,
    .selection_style = Font_REVERSE,
    .focus_bg = Color_DEFAULT,
    .focus_fg = Color_DEFAULT,
    .focus_style = Font_REVERSE,
    .disabled_fg = Color_DEFAULT,
    .title_fg = Color_DEFAULT,
    .title_style = Font_BOLD,
    .border_fg = Color_DEFAULT,
    .menu_bg = Color_DEFAULT,
    .menu_fg = Color_DEFAULT,
    .menu_sel_bg = Color_DEFAULT,
    .menu_sel_fg = Color_DEFAULT,
    .header_bg = Color_DEFAULT,
    .header_fg = Color_DEFAULT,
    .header_style = Font_BOLD | Font_UNDERLINE,
    .tooltip_bg = Color_DEFAULT,
    .tooltip_fg = Color_DEFAULT,
    .scrollbar_fg = Color_DEFAULT,
    .scrollbar_bg = Color_DEFAULT,
    .tab_bg = Color_DEFAULT,
    .tab_fg = Color_DEFAULT,
    .tab_sel_bg = Color_DEFAULT,
    .tab_sel_fg = Color_DEFAULT,
    .progress_fg = Color_DEFAULT,
    .desktop_pane_bg = Color_DEFAULT,
    .shadows = false,
};

static LookAndFeel g_laf;
LookAndFeel *nsw_laf = NULL;
static bool g_laf_chosen = false;

static bool locale_is_utf8(void) {
    const char *cs = nl_langinfo(CODESET);
    return cs && (strstr(cs, "UTF-8") || strstr(cs, "utf8") || strstr(cs, "UTF8"));
}

static void apply_laf(const LookAndFeel *src) {
    g_laf = *src;
    nsw_laf = &g_laf;
}

static void choose_glyph_set(void); /* below, with the console symbols */

void nsw_laf_init(void) {
    if (!nsw_laf) {
        const char *env = getenv("NSWING_LAF"); /* NSWING_LAF=Plain ./app */
        const LookAndFeel *src = &laf_metal;
        if (env && (strcmp(env, "Plain") == 0 || strcmp(env, "System") == 0)) {
            src = &laf_plain;
        } else if (env && strcmp(env, "Dark") == 0) {
            src = &laf_dark;
        }
        apply_laf(src);
        if (env && (strchr(env, '/') || strstr(env, ".theme"))) {
            uimanager_load_theme(env);
        }
    }
    if (nsw_initialized) {
        if (!has_colors() && !g_laf_chosen) {
            apply_laf(&laf_plain);
        }
        if (!locale_is_utf8()) {
            g_laf.unicode = false;
            g_laf.desktop_char = L' ';
        }
        choose_glyph_set();
    }
}

LookAndFeel *uimanager_get_look_and_feel(void) {
    if (!nsw_laf) {
        apply_laf(&laf_metal);
    }
    return nsw_laf;
}

bool uimanager_set_look_and_feel(const char *name) {
    const LookAndFeel *src = NULL;
    if (!name) {
        return false;
    }
    if (strcmp(name, "Metal") == 0) {
        src = &laf_metal;
    } else if (strcmp(name, "Plain") == 0 || strcmp(name, "System") == 0) {
        src = &laf_plain;
    } else if (strcmp(name, "Dark") == 0) {
        src = &laf_dark;
    }
    if (!src) {
        return false;
    }
    apply_laf(src);
    g_laf_chosen = true;
    nsw_laf_init();
    nsw_invalidate();
    return true;
}

/* ======================= colors ======================= */
/* xterm palette: 16 system colors, 6x6x6 cube and 24 grays */
static void palette_rgb(int i, int *r, int *g, int *b) {
    static const unsigned char sys[16][3] = {
        {0, 0, 0},
        {205, 0, 0},
        {0, 205, 0},
        {205, 205, 0},
        {0, 0, 238},
        {205, 0, 205},
        {0, 205, 205},
        {229, 229, 229},
        {127, 127, 127},
        {255, 0, 0},
        {0, 255, 0},
        {255, 255, 0},
        {92, 92, 255},
        {255, 0, 255},
        {0, 255, 255},
        {255, 255, 255},
    };
    static const int lv[6] = {0, 95, 135, 175, 215, 255};
    if (i < 16) {
        *r = sys[i][0];
        *g = sys[i][1];
        *b = sys[i][2];
    } else if (i < 232) {
        i -= 16;
        *r = lv[i / 36];
        *g = lv[(i / 6) % 6];
        *b = lv[i % 6];
    } else {
        int v = 8 + 10 * (i - 232);
        *r = v;
        *g = v;
        *b = v;
    }
}

static int nearest_in(int r, int g, int b, int from, int to) {
    int best = from;
    long bd = -1;
    for (int i = from; i < to; i++) {
        int pr;
        int pg;
        int pb;
        palette_rgb(i, &pr, &pg, &pb);
        long d = (long)(r - pr) * (r - pr) * 3 + (long)(g - pg) * (g - pg) * 4 +
                 (long)(b - pb) * (b - pb) * 2;
        if (bd < 0 || d < bd) {
            bd = d;
            best = i;
        }
    }
    return best;
}

Color color_rgb(int r, int g, int b) {
    return Color_RGB(r, g, b);
}
Color color_index(int i) {
    if (i >= 0 && i <= 255) {
        return i;
    } else {
        return Color_DEFAULT;
    }
}
/* The color of disabled text on the background bg: the Look & Feel's disabled_fg, unless it is
 * the same color as bg (the Dark theme paints buttons gray, and its disabled color is gray too:
 * the text could not be seen). Then the background or the foreground of the theme. */
Color nsw_disabled_foreground(Color bg) {
    if (nsw_laf->disabled_fg != bg) {
        return nsw_laf->disabled_fg;
    }
    if (nsw_laf->background != bg) {
        return nsw_laf->background;
    }
    return nsw_laf->foreground;
}

int color_get_terminal_colors(void) {
    if (nsw_initialized && has_colors()) {
        return COLORS;
    } else {
        return 0;
    }
}

/* a Color as a terminal color number (-1 = default); bright colors on 8-color
 * terminals become bold */
static int resolve_color(Color c, attr_t *extra, bool fg) {
    if (c < 0) {
        return -1;
    }
    int ncol;
    if (has_colors()) {
        ncol = COLORS;
    } else {
        ncol = 8;
    }
    if (c & Color_RGB_FLAG) {
        int r = (c >> 16) & 255;
        int g = (c >> 8) & 255;
        int b = c & 255;
        if (ncol >= 256) {
            c = nearest_in(r, g, b, 16, 256);
        } else {
            c = nearest_in(r, g, b, 0, 16);
        }
        /* an exact system color is preferred when it exists */
        if (ncol >= 256) {
            int s16 = nearest_in(r, g, b, 0, 16);
            int pr;
            int pg;
            int pb;
            palette_rgb(s16, &pr, &pg, &pb);
            if (pr == r && pg == g && pb == b) {
                c = s16;
            }
        }
    }
    if (c > 255) {
        return -1;
    }
    if (c >= 16 && ncol < 256) {
        int r;
        int g;
        int b;
        palette_rgb(c, &r, &g, &b);
        c = nearest_in(r, g, b, 0, 16);
    }
    if (c >= 8 && ncol < 16) {
        c -= 8;
        if (fg && extra) {
            *extra |= A_BOLD;
        }
    }
    if (c >= ncol) {
        c = c % 8;
    }
    return c;
}

typedef struct {
    int key;
    short pair;
} PairSlot;
static PairSlot *g_pair_tab;
static int g_pair_cap;
static int g_pair_used;
static int g_next_pair = 1;

void nsw_reset_color_pairs(void) {
    free(g_pair_tab);
    g_pair_tab = NULL;
    g_pair_cap = 0;
    g_pair_used = 0;
    g_next_pair = 1;
}

static short *pair_slot(int key) {
    if (g_pair_used * 2 >= g_pair_cap) {
        int ncap;
        if (g_pair_cap) {
            ncap = g_pair_cap * 2;
        } else {
            ncap = 256;
        }
        PairSlot *nt = calloc((size_t)ncap, sizeof *nt);
        if (!nt) {
            nsw_fatal("out of memory");
        }
        for (int i = 0; i < g_pair_cap; i++) {
            if (!g_pair_tab[i].pair) {
                continue;
            }
            unsigned h = (unsigned)g_pair_tab[i].key * 2654435761u;
            int j = (int)(h % (unsigned)ncap);
            while (nt[j].pair) {
                j = (j + 1) % ncap;
            }
            nt[j] = g_pair_tab[i];
        }
        free(g_pair_tab);
        g_pair_tab = nt;
        g_pair_cap = ncap;
    }
    unsigned h = (unsigned)key * 2654435761u;
    int j = (int)(h % (unsigned)g_pair_cap);
    while (g_pair_tab[j].pair && g_pair_tab[j].key != key) {
        j = (j + 1) % g_pair_cap;
    }
    g_pair_tab[j].key = key;
    return &g_pair_tab[j].pair;
}

static short color_pair(Color fgc, Color bgc, attr_t *extra) {
    if (!nsw_initialized || !has_colors()) {
        return 0;
    }
    int fg = resolve_color(fgc, extra, true);
    int bg = resolve_color(bgc, NULL, false);
    int key = (fg + 1) * 257 + (bg + 1);
    short *p = pair_slot(key);
    if (*p == 0) {
        int limit;
        if (COLOR_PAIRS < 32767) {
            limit = COLOR_PAIRS;
        } else {
            limit = 32767;
        }
        if (g_next_pair >= limit) {
            return 0;
        }
        init_pair((short)g_next_pair, (short)fg, (short)bg);
        *p = (short)g_next_pair;
        g_next_pair++;
        g_pair_used++;
    }
    return *p;
}

Color color_decode(const char *s) {
    if (!s) {
        return Color_INHERIT;
    }
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    static const struct {
        const char *n;
        Color c;
    } names[] = {
        {"default", Color_DEFAULT},
        {"inherit", Color_INHERIT},
        {"black", Color_BLACK},
        {"red", Color_RED},
        {"green", Color_GREEN},
        {"yellow", Color_YELLOW},
        {"blue", Color_BLUE},
        {"magenta", Color_MAGENTA},
        {"cyan", Color_CYAN},
        {"white", Color_WHITE},
        {"light_gray", Color_LIGHT_GRAY},
        {"light_grey", Color_LIGHT_GRAY},
        {"gray", Color_GRAY},
        {"grey", Color_GRAY},
        {"dark_gray", Color_DARK_GRAY},
        {"dark_grey", Color_DARK_GRAY},
        {"bright_red", Color_BRIGHT_RED},
        {"bright_green", Color_BRIGHT_GREEN},
        {"bright_yellow", Color_BRIGHT_YELLOW},
        {"bright_blue", Color_BRIGHT_BLUE},
        {"bright_magenta", Color_BRIGHT_MAGENTA},
        {"bright_cyan", Color_BRIGHT_CYAN},
        {"bright_white", Color_BRIGHT_WHITE},
        {"orange", Color_RGB(255, 135, 0)},
        {"purple", Color_RGB(135, 0, 175)},
        {"pink", Color_RGB(255, 135, 175)},
        {"brown", Color_RGB(135, 95, 0)},
        {"navy", Color_RGB(0, 0, 135)},
        {"teal", Color_RGB(0, 135, 135)},
        {"olive", Color_RGB(135, 135, 0)},
    };
    char low[32];
    size_t n = 0;
    for (;
         s[n] && n < sizeof low - 1 && s[n] != ' ' && s[n] != '\t' && s[n] != '\r' && s[n] != '\n';
         n++) {
        char ch = s[n];
        if (ch >= 'A' && ch <= 'Z') {
            ch = (char)(ch - 'A' + 'a'); /* to lower case */
        } else if (ch == '-') {
            ch = '_';
        }
        low[n] = ch;
    }
    low[n] = 0;
    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) {
        if (strcmp(low, names[i].n) == 0) {
            return names[i].c;
        }
    }
    unsigned r;
    unsigned g;
    unsigned b;
    char tail;
    if (low[0] == '#' && n == 7 && sscanf(low + 1, "%2x%2x%2x%c", &r, &g, &b, &tail) == 3) {
        return Color_RGB((int)r, (int)g, (int)b);
    }
    if (low[0] == '#' && n == 4 && sscanf(low + 1, "%1x%1x%1x%c", &r, &g, &b, &tail) == 3) {
        return Color_RGB((int)(r * 17), (int)(g * 17), (int)(b * 17));
    }
    if (sscanf(s, "rgb(%3u,%3u,%3u%c", &r, &g, &b, &tail) == 4 && tail == ')' && r < 256 &&
        g < 256 && b < 256) {
        /* "%3u": at most 3 digits each, so a huge number can never overflow */
        return Color_RGB((int)r, (int)g, (int)b);
    }
    char *end;
    long v = strtol(low, &end, 10);
    if (*low && !*end && v >= 0 && v <= 255) {
        return (Color)v;
    }
    return Color_INHERIT; /* unknown */
}

/* ======================= themes (UIManager.put / theme files) ======================= */
enum {
    K_COLOR,
    K_STYLE,
    K_BOOL,
    K_CHAR,
    K_NAME,
    K_BASE
};
typedef struct {
    const char *key;
    int type;
    size_t off;
} LafKey;
#define LK(f, t) \
    { #f, t, offsetof(LookAndFeel, f) }
static const LafKey g_keys[] = {
    {"base", K_BASE, 0},
    LK(name, K_NAME),
    LK(unicode, K_BOOL),
    LK(button_brackets, K_BOOL),
    LK(arrow_focus_traversal, K_BOOL),
    LK(shadows, K_BOOL),
    LK(desktop_bg, K_COLOR),
    LK(desktop_fg, K_COLOR),
    LK(desktop_char, K_CHAR),
    LK(background, K_COLOR),
    LK(foreground, K_COLOR),
    LK(button_bg, K_COLOR),
    LK(button_fg, K_COLOR),
    LK(button_style, K_STYLE),
    LK(button_focus_bg, K_COLOR),
    LK(button_focus_fg, K_COLOR),
    LK(button_focus_style, K_STYLE),
    LK(field_bg, K_COLOR),
    LK(field_fg, K_COLOR),
    LK(field_style, K_STYLE),
    LK(field_focus_bg, K_COLOR),
    LK(field_focus_fg, K_COLOR),
    LK(field_focus_style, K_STYLE),
    LK(selection_bg, K_COLOR),
    LK(selection_fg, K_COLOR),
    LK(selection_style, K_STYLE),
    LK(focus_bg, K_COLOR),
    LK(focus_fg, K_COLOR),
    LK(focus_style, K_STYLE),
    LK(disabled_fg, K_COLOR),
    LK(title_fg, K_COLOR),
    LK(title_style, K_STYLE),
    LK(border_fg, K_COLOR),
    LK(menu_bg, K_COLOR),
    LK(menu_fg, K_COLOR),
    LK(menu_sel_bg, K_COLOR),
    LK(menu_sel_fg, K_COLOR),
    LK(header_bg, K_COLOR),
    LK(header_fg, K_COLOR),
    LK(header_style, K_STYLE),
    LK(tooltip_bg, K_COLOR),
    LK(tooltip_fg, K_COLOR),
    LK(scrollbar_fg, K_COLOR),
    LK(scrollbar_bg, K_COLOR),
    LK(tab_bg, K_COLOR),
    LK(tab_fg, K_COLOR),
    LK(tab_sel_bg, K_COLOR),
    LK(tab_sel_fg, K_COLOR),
    LK(progress_fg, K_COLOR),
    LK(desktop_pane_bg, K_COLOR),
};

const char **uimanager_get_keys(int *count) {
    static const char *list[sizeof g_keys / sizeof g_keys[0] + 1];
    int n = (int)(sizeof g_keys / sizeof g_keys[0]);
    for (int i = 0; i < n; i++) {
        list[i] = g_keys[i].key;
    }
    list[n] = NULL;
    if (count) {
        *count = n;
    }
    return list;
}

static bool parse_style(const char *v, int *out) {
    int st = 0;
    char buf[128];
    snprintf(buf, sizeof buf, "%s", v);
    for (char *tok = strtok(buf, "|+, \t"); tok; tok = strtok(NULL, "|+, \t")) {
        for (char *p = tok; *p; p++) {
            if (*p >= 'A' && *p <= 'Z') {
                *p = (char)(*p + 32);
            }
        }
        if (!strcmp(tok, "plain") || !strcmp(tok, "none")) {
            continue;
        } else if (!strcmp(tok, "bold")) {
            st |= Font_BOLD;
        } else if (!strcmp(tok, "italic")) {
            st |= Font_ITALIC;
        } else if (!strcmp(tok, "underline")) {
            st |= Font_UNDERLINE;
        } else if (!strcmp(tok, "reverse")) {
            st |= Font_REVERSE;
        } else if (!strcmp(tok, "dim")) {
            st |= Font_DIM;
        } else if (!strcmp(tok, "blink")) {
            st |= Font_BLINK;
        } else {
            return false;
        }
    }
    *out = st;
    return true;
}

static bool parse_bool(const char *v, bool *out) {
    if (!strcasecmp(v, "true") || !strcasecmp(v, "yes") || !strcasecmp(v, "on") ||
        !strcmp(v, "1")) {
        *out = true;
        return true;
    }
    if (!strcasecmp(v, "false") || !strcasecmp(v, "no") || !strcasecmp(v, "off") ||
        !strcmp(v, "0")) {
        *out = false;
        return true;
    }
    return false;
}

static char g_laf_name[64];

bool uimanager_put(const char *key, const char *value) {
    if (!key || !value) {
        return false;
    }
    if (!nsw_laf) {
        apply_laf(&laf_metal);
    }
    for (size_t i = 0; i < sizeof g_keys / sizeof g_keys[0]; i++) {
        const LafKey *k = &g_keys[i];
        if (strcmp(k->key, key) != 0) {
            continue;
        }
        char *field = (char *)&g_laf + k->off;
        switch (k->type) {
            case K_BASE: {
                const LookAndFeel *src = NULL;
                if (!strcasecmp(value, "Metal")) {
                    src = &laf_metal;
                } else if (!strcasecmp(value, "Dark")) {
                    src = &laf_dark;
                } else if (!strcasecmp(value, "Plain") || !strcasecmp(value, "System")) {
                    src = &laf_plain;
                }
                if (!src) {
                    return false;
                }
                apply_laf(src);
                break;
            }
            case K_NAME:
                snprintf(g_laf_name, sizeof g_laf_name, "%s", value);
                g_laf.name = g_laf_name;
                break;
            case K_COLOR: {
                Color c = color_decode(value);
                if (c == Color_INHERIT && strcasecmp(value, "inherit") != 0) {
                    return false;
                }
                *(Color *)field = c;
                break;
            }
            case K_STYLE: {
                int st;
                if (!parse_style(value, &st)) {
                    return false;
                }
                *(int *)field = st;
                break;
            }
            case K_BOOL: {
                bool b;
                if (!parse_bool(value, &b)) {
                    return false;
                }
                *(bool *)field = b;
                break;
            }
            case K_CHAR: {
                int n;
                wchar_t *w = nsw_utf8_to_wcs(value, &n);
                bool ok = n == 1;
                if (ok) {
                    *(wchar_t *)field = w[0];
                }
                free(w);
                if (!ok) {
                    return false;
                }
                break;
            }
        }
        g_laf_chosen = true;
        nsw_laf_init();
        nsw_invalidate();
        return true;
    }
    return false;
}

static char *trim(char *p) {
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    char *e = p + strlen(p);
    while (e > p && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n')) {
        e--;
        *e = 0;
    }
    return p;
}

bool uimanager_load_theme(const char *path) {
    FILE *f;
    if (path) {
        f = fopen(path, "r");
    } else {
        f = NULL;
    }
    if (!f) {
        if (!nsw_initialized) {
            fprintf(stderr, "NcurSwing: cannot open theme '%s'\n", nsw_str_or(path, "(null)"));
        }
        return false;
    }
    char line[512];
    int ln = 0;
    bool ok = true;
    while (fgets(line, sizeof line, f)) {
        ln++;
        char *p = trim(line);
        if (!*p || *p == '#' || *p == ';' || *p == '[') {
            continue;
        }
        char *eq = strchr(p, '=');
        if (!eq) {
            eq = strchr(p, ':');
        }
        if (!eq) {
            ok = false;
            if (!nsw_initialized) {
                fprintf(stderr, "%s:%d: expected key = value\n", path, ln);
            }
            continue;
        }
        *eq = 0;
        char *key = trim(p);
        char *val = trim(eq + 1);
        /* inline comment: " # ..." (a color like #ff0000 is kept) */
        char *c = strstr(val, " #");
        if (c && (c[2] == ' ' || c[2] == 0)) {
            *c = 0;
            val = trim(val);
        }
        for (char *q = key; *q; q++) {
            if (*q >= 'A' && *q <= 'Z') {
                *q = (char)(*q + 32);
            }
            if (*q == '.' || *q == '-') {
                *q = '_';
            }
        }
        if (!uimanager_put(key, val)) {
            ok = false;
            if (!nsw_initialized) {
                fprintf(stderr, "%s:%d: invalid '%s = %s'\n", path, ln, key, val);
            }
        }
    }
    fclose(f);
    return ok;
}

static attr_t style_attrs(int style) {
    attr_t a = A_NORMAL;
    if (style & Font_BOLD) {
        a |= A_BOLD;
    }
    if (style & Font_UNDERLINE) {
        a |= A_UNDERLINE;
    }
    if (style & Font_REVERSE) {
        a |= A_REVERSE;
    }
    if (style & Font_DIM) {
        a |= A_DIM;
    }
    if (style & Font_BLINK) {
        a |= A_BLINK;
    }
#ifdef A_ITALIC
    if (style & Font_ITALIC) {
        a |= A_ITALIC;
    }
#endif
    return a;
}

/* ======================= Graphics ======================= */
void graphics_init_screen(Graphics *g) {
    g->win = stdscr;
    g->ox = 0;
    g->oy = 0;
    g->clip = rectangle_make(0, 0, COLS, LINES);
    g->fg = nsw_laf->foreground;
    g->bg = nsw_laf->background;
    g->style = 0;
}

void graphics_set_color(Graphics *g, Color fg) {
    g->fg = fg;
}
void graphics_set_background(Graphics *g, Color bg) {
    g->bg = bg;
}
Color graphics_get_color(Graphics *g) {
    return g->fg;
}
Color graphics_get_background(Graphics *g) {
    return g->bg;
}
void graphics_set_font_style(Graphics *g, int s) {
    g->style = s;
}
int graphics_get_font_style(Graphics *g) {
    return g->style;
}

/* ---------------- the Linux text console ----------------
 * The fonts of the Linux console (TERM=linux, the screen of Ctrl+Alt+F3) only have the
 * classic PC symbols (CP437). Every symbol the library draws that is not among them is
 * replaced here by the closest one the console has. NSWING_GLYPHS=console forces it on any
 * terminal, NSWING_GLYPHS=full turns it off. */
static bool g_console_glyphs = false;

static void choose_glyph_set(void) {
    const char *forced = getenv("NSWING_GLYPHS");
    const char *term = getenv("TERM");
    if (forced != NULL && strcmp(forced, "ascii") == 0) {
        g_laf.unicode = false; /* as with a locale that is not UTF-8 */
        g_laf.desktop_char = L' ';
        g_console_glyphs = false;
    } else if (forced != NULL && strcmp(forced, "console") == 0) {
        g_console_glyphs = true;
    } else if (forced != NULL && strcmp(forced, "full") == 0) {
        g_console_glyphs = false;
    } else {
        g_console_glyphs = term != NULL && strncmp(term, "linux", 5) == 0;
    }
}

bool nsw_console_glyphs(void) {
    return g_console_glyphs;
}

static wchar_t console_glyph(wchar_t wc) {
    switch (wc) {
        case L'×':
            return L'x';
        case L'━':
            return L'═'; /* heavy lines: double lines */
        case L'┃':
            return L'║';
        case L'┏':
            return L'╔';
        case L'┓':
            return L'╗';
        case L'┗':
            return L'╚';
        case L'┛':
            return L'╝';
        case L'╭': /* rounded corners: square ones */
            return L'┌';
        case L'╮':
            return L'┐';
        case L'╯':
            return L'┘';
        case L'╰':
            return L'└';
        case L'╴':
            return L'─';
        case L'╵':
            return L'│';
        case L'▉': /* eighths of a block (progress bars) */
        case L'▊':
        case L'▋':
            return L'█';
        case L'▍':
            return L'▌';
        case L'▎':
        case L'▏':
            return L' ';
        case L'□':
            return L'■';
        case L'❐':
            return L'▬';
        case L'△':
            return L'↑';
        case L'▽':
            return L'↓';
        case L'▶':
        case L'▸':
            return L'►';
        case L'◀':
        case L'◂':
            return L'◄';
        case L'▾':
            return L'▼';
        case L'◢':
            return L'┘';
        case L'✓':
            return L'√';
        default:
            return wc;
    }
}

/* Without UTF-8 (LANG=C on a minimal server, or NSWING_GLYPHS=ascii) the terminal can only
 * show ASCII: accented letters lose the accent ("Ferretería" -> "Ferreteria"), lines become
 * - | +, anything else becomes '?'. The library's own symbols already have ASCII forms. */
static wchar_t ascii_glyph(wchar_t wc) {
    static const char latin1_letters[] =
        "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
    if (wc < 128) {
        return wc;
    }
    if (wc >= 0xC0 && wc <= 0xFF) {
        return (wchar_t)latin1_letters[wc - 0xC0];
    }
    switch (wc) {
        case 0xA1: /* ¡ */
            return '!';
        case 0xBF: /* ¿ */
            return '?';
        case 0xAA: /* ª */
            return 'a';
        case 0xBA: /* º */
            return 'o';
        case 0x20AC: /* € */
            return 'E';
        case 0xAB: /* « */
        case 0xBB: /* » */
            return '"';
        case 0xB7: /* · */
            return '.';
        default:
            break;
    }
    if (wc >= 0x2500 && wc <= 0x257F) { /* box drawing */
        if (wc == L'─' || wc == L'═' || wc == L'━') {
            return '-';
        }
        if (wc == L'│' || wc == L'║' || wc == L'┃') {
            return '|';
        }
        return '+';
    }
    if (wc >= 0x2580 && wc <= 0x259F) { /* blocks and shades */
        return '#';
    }
    return '?';
}

static void put_wc(Graphics *g, int x, int y, wchar_t wc, int width, int style) {
    if (g_console_glyphs) {
        wc = console_glyph(wc);
    }
    if (!nsw_laf->unicode && wc >= 128) {
        wc = ascii_glyph(wc);
        width = 1;
    }
    int ax = g->ox + x;
    int ay = g->oy + y;
    if (ay < g->clip.y || ay >= g->clip.y + g->clip.height) {
        return;
    }
    if (ax < g->clip.x || ax + width > g->clip.x + g->clip.width) {
        return;
    }
    attr_t a = style_attrs(style);
    short pair = color_pair(g->fg, g->bg, &a);
    wchar_t s[2] = {wc, 0};
    cchar_t cc;
    setcchar(&cc, s, a, pair, NULL);
    mvwadd_wch(g->win, ay, ax, &cc);
}

void graphics_draw_char(Graphics *g, wchar_t ch, int x, int y) {
    put_wc(g, x, y, ch, nsw_wc_width(ch), g->style);
}

void nsw_draw_wcs(Graphics *g, const wchar_t *s, int n, int x, int y) {
    for (int i = 0; i < n; i++) {
        wchar_t c = s[i];
        if (c < 32) {
            c = L' ';
        }
        int w = nsw_wc_width(c);
        put_wc(g, x, y, c, w, g->style);
        x += w;
    }
}

int graphics_draw_string(Graphics *g, const char *utf8, int x, int y) {
    int n;
    wchar_t *w = nsw_utf8_to_wcs(utf8, &n);
    nsw_draw_wcs(g, w, n, x, y);
    int width = nsw_wcs_width(w, n);
    free(w);
    return width;
}

void nsw_draw_mnemonic_string(Graphics *g, const char *text, int x, int y, wchar_t mnemonic) {
    int n;
    wchar_t *w = nsw_utf8_to_wcs(text, &n);
    bool done = (mnemonic == 0);
    for (int i = 0; i < n; i++) {
        wchar_t c = w[i];
        if (c < 32) {
            c = L' '; /* control characters are shown as spaces */
        }
        int cw = nsw_wc_width(c);
        int st = g->style;
        if (!done && towupper(c) == towupper(mnemonic)) {
            st |= Font_UNDERLINE;
            done = true;
        }
        put_wc(g, x, y, c, cw, st);
        x += cw;
    }
    free(w);
}

void graphics_fill_rect(Graphics *g, int x, int y, int w, int h) {
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            put_wc(g, x + i, y + j, L' ', 1, g->style);
        }
    }
}

static const wchar_t box_sets[5][6] = {
    {L'─', L'│', L'┌', L'┐', L'└', L'┘'},
    {L'═', L'║', L'╔', L'╗', L'╚', L'╝'},
    {L'─', L'│', L'╭', L'╮', L'╰', L'╯'},
    {L'━', L'┃', L'┏', L'┓', L'┗', L'┛'},
    {L'-', L'|', L'+', L'+', L'+', L'+'},
};

const wchar_t *nsw_box_chars(int style) {
    if (style < 0 || style > 4) {
        style = 0;
    }
    if (nsw_laf && !nsw_laf->unicode) {
        style = BorderStyle_ASCII;
    }
    return box_sets[style];
}

void graphics_draw_box(Graphics *g, int x, int y, int w, int h, int style) {
    if (w <= 0 || h <= 0) {
        return;
    }
    const wchar_t *b = nsw_box_chars(style);
    if (h == 1) {
        for (int i = 0; i < w; i++) {
            graphics_draw_char(g, b[0], x + i, y);
        }
        return;
    }
    if (w == 1) {
        for (int j = 0; j < h; j++) {
            graphics_draw_char(g, b[1], x, y + j);
        }
        return;
    }
    for (int i = 1; i < w - 1; i++) {
        graphics_draw_char(g, b[0], x + i, y);
        graphics_draw_char(g, b[0], x + i, y + h - 1);
    }
    for (int j = 1; j < h - 1; j++) {
        graphics_draw_char(g, b[1], x, y + j);
        graphics_draw_char(g, b[1], x + w - 1, y + j);
    }
    graphics_draw_char(g, b[2], x, y);
    graphics_draw_char(g, b[3], x + w - 1, y);
    graphics_draw_char(g, b[4], x, y + h - 1);
    graphics_draw_char(g, b[5], x + w - 1, y + h - 1);
}

void graphics_draw_rect(Graphics *g, int x, int y, int w, int h) {
    graphics_draw_box(g, x, y, w, h, BorderStyle_SINGLE);
}

void graphics_draw_hline(Graphics *g, int x, int y, int len) {
    const wchar_t *b = nsw_box_chars(BorderStyle_SINGLE);
    for (int i = 0; i < len; i++) {
        graphics_draw_char(g, b[0], x + i, y);
    }
}

void graphics_draw_vline(Graphics *g, int x, int y, int len) {
    const wchar_t *b = nsw_box_chars(BorderStyle_SINGLE);
    for (int j = 0; j < len; j++) {
        graphics_draw_char(g, b[1], x, y + j);
    }
}

/* bar with 1/8-cell precision (JProgressBar, JSlider) */
void nsw_draw_partial_bar(Graphics *g, int x, int y, int width, double fraction) {
    static const wchar_t parts[] = {L' ', L'▏', L'▎', L'▍', L'▌', L'▋', L'▊', L'▉', L'█'};
    if (fraction < 0) {
        fraction = 0;
    }
    if (fraction > 1) {
        fraction = 1;
    }
    int eighths = (int)(fraction * width * 8 + 0.5);
    for (int i = 0; i < width; i++) {
        int e = eighths - i * 8;
        if (e <= 0) {
            break;
        }
        if (e > 8) {
            e = 8;
        }
        if (nsw_laf->unicode) {
            graphics_draw_char(g, parts[e], x + i, y);
        } else if (e >= 4) {
            graphics_draw_char(g, L'#', x + i, y);
        }
    }
}

/* window shadow: darkens the cells already painted */
void nsw_draw_shadow(Rectangle r) {
    if (!nsw_laf->shadows) {
        return;
    }
    attr_t extra = 0;
    short pair = color_pair(Color_GRAY, Color_BLACK, &extra);
    for (int y = r.y + 1; y <= r.y + r.height; y++) {
        for (int x = r.x + 2; x <= r.x + r.width + 1; x++) {
            bool right = (x >= r.x + r.width);
            bool bottom = (y == r.y + r.height);
            if (!right && !bottom) {
                continue;
            }
            if (x < 0 || y < 0 || x >= COLS || y >= LINES) {
                continue;
            }
            cchar_t cc;
            if (mvwin_wch(stdscr, y, x, &cc) == ERR) {
                continue;
            }
            wchar_t wc[CCHARW_MAX + 1];
            attr_t a;
            short p;
            if (getcchar(&cc, wc, &a, &p, NULL) == ERR) {
                continue;
            }
            setcchar(&cc, wc, extra, pair, NULL);
            mvwadd_wch(stdscr, y, x, &cc);
        }
    }
}
