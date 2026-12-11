/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* JProgressBar, JSlider and JSpinner (SpinnerNumberModel, SpinnerListModel and SpinnerDateModel).
 */
#include "nsw_internal.h"
#include <stdio.h>
#include <math.h>

static void fire_change_list(NswList *list, void *src) {
    ChangeEvent e = {
        .source = src,
    };
    for (int i = 0; i < list->n; i++) {
        NswRec *r = NSW_REC(list, i);
        ((ChangeListener)r->fn)(&e, r->data);
    }
}

/* ======================= JProgressBar ======================= */
struct JProgressBar {
    JComponent base;
    int orientation;
    int min;
    int max;
    int value;
    bool string_painted;
    bool indeterminate;
    char *string;
    Timer *anim;
    int anim_pos;
    int anim_dir;
    NswList change_l;
};
static const ComponentClass jprogressbar_class;
static JProgressBar *as_pb(JProgressBar *bar) {
    return nsw_cast(bar, &jprogressbar_class);
}

static Dimension pb_pref(JComponent *component) {
    JProgressBar *bar = (JProgressBar *)component;
    if (bar->orientation == SwingConstants_VERTICAL) {
        return dimension_make(1, 8);
    } else {
        return dimension_make(20, 1);
    }
}
static Dimension pb_max(JComponent *component) {
    JProgressBar *bar = (JProgressBar *)component;
    if (bar->orientation == SwingConstants_VERTICAL) {
        return dimension_make(1, NSW_INFINITE);
    } else {
        return dimension_make(NSW_INFINITE, 1);
    }
}

static void pb_paint(JComponent *component, Graphics *g) {
    JProgressBar *bar = (JProgressBar *)component;
    Insets insets = jcontainer_get_insets(component);
    int w = component->bounds.width - insets.left - insets.right;
    int h = component->bounds.height - insets.top - insets.bottom;
    Graphics track = *g;
    if (nsw_laf->field_bg == Color_DEFAULT) {
        track.bg = Color_DEFAULT;
    } else {
        track.bg = Color_BLACK;
    }
    track.fg = nsw_laf->progress_fg;
    graphics_fill_rect(&track, insets.left, insets.top, w, h);
    double frac = jprogressbar_get_percent_complete(bar);
    if (bar->orientation == SwingConstants_VERTICAL) {
        int filled = (int)(frac * h + 0.5);
        for (int y = 0; y < filled; y++) {
            for (int x = 0; x < w; x++) {
                graphics_draw_char(&track,
                                   nsw_glyph(L'█', L'#'),
                                   insets.left + x,
                                   insets.top + h - 1 - y);
            }
        }
        return;
    }
    int y = insets.top + (h - 1) / 2;
    if (bar->indeterminate) {
        int bw = nsw_max(2, w / 5);
        for (int x = 0; x < bw && bar->anim_pos + x < w; x++) {
            graphics_draw_char(&track, nsw_glyph(L'█', L'#'), insets.left + bar->anim_pos + x, y);
        }
    } else {
        for (int yy = insets.top; yy < insets.top + h; yy++) {
            nsw_draw_partial_bar(&track, insets.left, yy, w, frac);
        }
    }
    if (bar->string_painted) {
        char buf[64];
        const char *s = bar->string;
        if (!s) {
            snprintf(buf, sizeof buf, "%d%%", (int)(frac * 100 + 0.5));
            s = buf;
        }
        int n;
        wchar_t *ws = nsw_utf8_to_wcs(s, &n);
        int tw = nsw_wcs_width(ws, n);
        int x = insets.left + (w - tw) / 2;
        int filled;
        if (bar->indeterminate) {
            filled = -1;
        } else {
            filled = (int)(frac * w);
        }
        for (int i = 0; i < n; i++) {
            Graphics t = track;
            bool inside = (x - insets.left) < filled;
            if (inside) {
                t.bg = nsw_laf->progress_fg;
                t.fg = Color_BLACK;
                if (nsw_laf->progress_fg == Color_DEFAULT) {
                    t.style = Font_REVERSE;
                }
            } else {
                t.fg = Color_BRIGHT_WHITE;
                if (nsw_laf->progress_fg == Color_DEFAULT) {
                    t.fg = Color_DEFAULT;
                }
            }
            t.style |= Font_BOLD;
            graphics_draw_char(&t, ws[i], x, y);
            x += nsw_wc_width(ws[i]);
        }
        free(ws);
    }
}

static void pb_tick(ActionEvent *e, void *data) {
    (void)e;
    JProgressBar *bar = data;
    int w = nsw_max(1, bar->base.bounds.width);
    int bw = nsw_max(2, w / 5);
    bar->anim_pos += bar->anim_dir;
    if (bar->anim_pos <= 0) {
        bar->anim_pos = 0;
        bar->anim_dir = 1;
    }
    if (bar->anim_pos + bw >= w) {
        bar->anim_pos = nsw_max(0, w - bw);
        bar->anim_dir = -1;
    }
}

static void pb_destroy(JComponent *component) {
    JProgressBar *bar = (JProgressBar *)component;
    timer_free(bar->anim);
    free(bar->string);
    nsw_list_free_all(&bar->change_l);
}

static const ComponentClass jprogressbar_class = {
    .name = "JProgressBar",
    .super = &nsw_jcomponent_class,
    .paint = pb_paint,
    .preferred_size = pb_pref,
    .maximum_size = pb_max,
    .destroy = pb_destroy,
};

JProgressBar *jprogressbar_new_orientation(int o, int min, int max) {
    JProgressBar *bar = nsw_new_component(sizeof(JProgressBar), &jprogressbar_class);
    bar->orientation = o;
    bar->min = min;
    bar->max = nsw_max(min, max);
    bar->value = min;
    bar->anim_dir = 1;
    return bar;
}
JProgressBar *jprogressbar_new(int min, int max) {
    return jprogressbar_new_orientation(SwingConstants_HORIZONTAL, min, max);
}
void jprogressbar_set_value(JProgressBar *bar, int v) {
    as_pb(bar);
    v = nsw_max(bar->min, nsw_min(v, bar->max));
    if (v == bar->value) {
        return;
    }
    bar->value = v;
    fire_change_list(&bar->change_l, bar);
}
int jprogressbar_get_value(JProgressBar *bar) {
    return as_pb(bar)->value;
}
/* as in Swing's BoundedRangeModel: min <= value <= max always holds */
void jprogressbar_set_minimum(JProgressBar *bar, int v) {
    as_pb(bar);
    bar->min = v;
    if (bar->max < v) {
        bar->max = v;
    }
    if (bar->value < v) {
        jprogressbar_set_value(bar, v);
    }
}
void jprogressbar_set_maximum(JProgressBar *bar, int v) {
    as_pb(bar);
    bar->max = v;
    if (bar->min > v) {
        bar->min = v;
    }
    if (bar->value > v) {
        jprogressbar_set_value(bar, v);
    }
}
double jprogressbar_get_percent_complete(JProgressBar *bar) {
    as_pb(bar);
    if (bar->max <= bar->min) {
        return 0;
    }
    /* in double: "max - min" does not fit in an int for very wide ranges */
    return ((double)bar->value - bar->min) / ((double)bar->max - bar->min);
}
void jprogressbar_set_string_painted(JProgressBar *bar, bool b) {
    as_pb(bar)->string_painted = b;
}
void jprogressbar_set_string(JProgressBar *bar, const char *s) {
    as_pb(bar);
    nsw_set_string(&bar->string, s);
}
void jprogressbar_set_indeterminate(JProgressBar *bar, bool b) {
    as_pb(bar);
    bar->indeterminate = b;
    if (b && !bar->anim) {
        bar->anim = timer_new(70, pb_tick, bar);
    }
    if (b) {
        timer_start(bar->anim);
    } else if (bar->anim) {
        timer_stop(bar->anim);
    }
}
void jprogressbar_add_change_listener(JProgressBar *bar, ChangeListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&as_pb(bar)->change_l, &r);
}

/* ======================= JSlider ======================= */
struct JSlider {
    JComponent base;
    int orientation;
    int min;
    int max;
    int value;
    int major;
    int minor;
    bool paint_ticks;
    bool paint_labels;
    bool snap;
    bool inverted;
    bool adjusting;
    NswList change_l;
};
static const ComponentClass jslider_class;
static JSlider *as_sl(JSlider *slider) {
    return nsw_cast(slider, &jslider_class);
}

static Dimension sl_pref(JComponent *component) {
    JSlider *slider = (JSlider *)component;
    int extra = 0; /* rows (or columns) for ticks and labels */
    if (slider->paint_ticks) {
        extra += 1;
    }
    if (slider->paint_labels) {
        extra += 1;
    }
    if (slider->orientation == SwingConstants_VERTICAL) {
        int lw = 0;
        if (slider->paint_labels) {
            char b[32];
            snprintf(b, sizeof b, "%d", slider->max);
            lw = (int)strlen(b) + 1;
            snprintf(b, sizeof b, "%d", slider->min);
            lw = nsw_max(lw, (int)strlen(b) + 1);
        }
        int width = 1 + lw;
        if (slider->paint_ticks) {
            width += 1;
        }
        return dimension_make(width, 10);
    }
    return dimension_make(24, 1 + extra);
}
static Dimension sl_max(JComponent *component) {
    JSlider *slider = (JSlider *)component;
    Dimension size = sl_pref(component);
    if (slider->orientation == SwingConstants_VERTICAL) {
        return dimension_make(size.width, NSW_INFINITE);
    } else {
        return dimension_make(NSW_INFINITE, size.height);
    }
}

static int sl_len(JSlider *slider) {
    if (slider->orientation == SwingConstants_VERTICAL) {
        return nsw_max(2, slider->base.bounds.height);
    }
    return nsw_max(2, slider->base.bounds.width);
}
static int value_to_pos(JSlider *slider, int v) {
    int len = sl_len(slider) - 1;
    double f;
    if (slider->max > slider->min) {
        f = ((double)v - slider->min) /
            ((double)slider->max - slider->min); /* double: no int overflow */
    } else {
        f = 0;
    }
    bool inv = slider->inverted ^ (slider->orientation == SwingConstants_VERTICAL);
    if (inv) {
        f = 1 - f;
    }
    return (int)(f * len + 0.5);
}
static int pos_to_value(JSlider *slider, int p) {
    int len = sl_len(slider) - 1;
    double f = (double)nsw_max(0, nsw_min(p, len)) / len;
    bool inv = slider->inverted ^ (slider->orientation == SwingConstants_VERTICAL);
    if (inv) {
        f = 1 - f;
    }
    return slider->min + (int)(f * ((double)slider->max - slider->min) + 0.5);
}

/* one tick of the slider at value "v" (and its label, for a major tick) */
static void sl_paint_tick(JSlider *s, Graphics *g, int v, bool major) {
    bool vert = s->orientation == SwingConstants_VERTICAL;
    int len = sl_len(s);
    int p = value_to_pos(s, v);
    if (s->paint_ticks) {
        wchar_t t;
        if (major && vert) {
            t = nsw_glyph(L'╴', L'|');
        } else if (major) {
            t = nsw_glyph(L'╵', L'|');
        } else {
            t = nsw_glyph(L'·', L'.');
        }
        if (vert) {
            graphics_draw_char(g, t, 1, p);
        } else {
            graphics_draw_char(g, t, p, 1);
        }
    }
    if (!s->paint_labels || !major) {
        return;
    }
    char b[32];
    snprintf(b, sizeof b, "%d", v);
    int lw = (int)strlen(b);
    if (vert) {
        int x = 2;
        if (s->paint_ticks) {
            x = 3;
        }
        graphics_draw_string(g, b, x, p);
        return;
    }
    int x = p - lw / 2;
    if (x < 0) {
        x = 0;
    }
    if (x + lw > len) {
        x = len - lw;
    }
    int y = 1;
    if (s->paint_ticks) {
        y = 2;
    }
    graphics_draw_string(g, b, x, y);
}

static void sl_paint(JComponent *component, Graphics *g) {
    JSlider *s = (JSlider *)component;
    bool focus = jcomponent_has_focus(component);
    bool vert = s->orientation == SwingConstants_VERTICAL;
    int len = sl_len(s);
    const wchar_t *box = nsw_box_chars(BorderStyle_SINGLE);
    for (int i = 0; i < len; i++) {
        if (vert) {
            graphics_draw_char(g, box[1], 0, i);
        } else {
            graphics_draw_char(g, box[0], i, 0);
        }
    }
    if (s->paint_ticks || s->paint_labels) {
        /* minor ticks first, then the major ones (drawn over them, with their labels).
         * The loops go tick by tick (not value by value) and use "long long", so a huge
         * range is fast and "value + spacing" can never overflow. */
        if (s->minor > 0) {
            for (long long v = s->min; v <= s->max; v += s->minor) {
                sl_paint_tick(s, g, (int)v, false);
            }
        }
        if (s->major > 0) {
            for (long long v = s->min; v <= s->max; v += s->major) {
                sl_paint_tick(s, g, (int)v, true);
            }
        }
    }
    Graphics k = *g;
    if (focus) {
        k.bg = nsw_laf->button_focus_bg;
        k.fg = nsw_laf->button_focus_fg;
        k.style = nsw_laf->button_focus_style | Font_BOLD;
    } else {
        k.style = Font_BOLD;
    }
    int p = value_to_pos(s, s->value);
    wchar_t knob;
    if (nsw_laf->unicode) {
        knob = L'█';
    } else {
        knob = L'O';
    }
    if (vert) {
        graphics_draw_char(&k, knob, 0, p);
    } else {
        graphics_draw_char(&k, knob, p, 0);
    }
}

static int snap_value(JSlider *slider, int v) {
    int step;
    if (slider->minor > 0) {
        step = slider->minor;
    } else {
        step = slider->major;
    }
    if (!slider->snap || step <= 0) {
        return v;
    }
    double k = floor(((double)v - slider->min) / step + 0.5);
    return (int)(slider->min + k * step);
}

static void sl_set(JSlider *slider, int v) {
    v = nsw_max(slider->min, nsw_min(v, slider->max));
    if (v == slider->value) {
        return;
    }
    slider->value = v;
    fire_change_list(&slider->change_l, slider);
}

static void sl_key(JComponent *component, KeyEvent *e) {
    JSlider *slider = (JSlider *)component;
    int step;
    if (slider->snap && (slider->minor > 0 || slider->major > 0)) {
        if (slider->minor > 0) {
            step = slider->minor;
        } else {
            step = slider->major;
        }
    } else {
        step = 1;
    }
    int block;
    if (slider->major > 0) {
        block = slider->major;
    } else {
        block = nsw_max(1, (int)(((double)slider->max - slider->min) / 10));
    }
    int sign;
    if (slider->inverted) {
        sign = -1;
    } else {
        sign = 1;
    }
    switch (e->key_code) {
        case VK_LEFT:
        case VK_DOWN:
            sl_set(slider, slider->value - sign * step);
            break;
        case VK_RIGHT:
        case VK_UP:
            sl_set(slider, slider->value + sign * step);
            break;
        case VK_PAGE_DOWN:
            sl_set(slider, slider->value - sign * block);
            break;
        case VK_PAGE_UP:
            sl_set(slider, slider->value + sign * block);
            break;
        case VK_HOME:
            sl_set(slider, slider->min);
            break;
        case VK_END:
            sl_set(slider, slider->max);
            break;
        default:
            return;
    }
    e->consumed = true;
}

static void sl_mouse(JComponent *component, MouseEvent *e) {
    JSlider *slider = (JSlider *)component;
    int p;
    if (slider->orientation == SwingConstants_VERTICAL) {
        p = e->y;
    } else {
        p = e->x;
    }
    if (e->id == MouseEvent_MOUSE_PRESSED && e->button == 1) {
        slider->adjusting = true;
        nsw_mouse_capture = component;
        sl_set(slider, snap_value(slider, pos_to_value(slider, p)));
        e->consumed = true;
    } else if (e->id == MouseEvent_MOUSE_DRAGGED) {
        sl_set(slider, snap_value(slider, pos_to_value(slider, p)));
        e->consumed = true;
    } else if (e->id == MouseEvent_MOUSE_RELEASED) {
        if (slider->adjusting) {
            slider->adjusting = false;
            fire_change_list(&slider->change_l, slider);
        }
    } else if (e->id == MouseEvent_MOUSE_WHEEL) {
        int step = 1;
        if (slider->minor > 0) {
            step = slider->minor;
        }
        sl_set(slider, slider->value - e->wheel_rotation * step);
        e->consumed = true;
    }
}

static void sl_destroy(JComponent *component) {
    nsw_list_free_all(&((JSlider *)component)->change_l);
}

static const ComponentClass jslider_class = {
    .name = "JSlider",
    .super = &nsw_jcomponent_class,
    .paint = sl_paint,
    .preferred_size = sl_pref,
    .maximum_size = sl_max,
    .process_key = sl_key,
    .process_mouse = sl_mouse,
    .destroy = sl_destroy,
};

JSlider *jslider_new_orientation(int o, int min, int max, int value) {
    JSlider *slider = nsw_new_component(sizeof(JSlider), &jslider_class);
    slider->orientation = o;
    slider->min = min;
    slider->max = nsw_max(min + 1, max);
    slider->value = nsw_max(min, nsw_min(value, max));
    slider->base.focusable = true;
    return slider;
}
JSlider *jslider_new(int min, int max, int value) {
    return jslider_new_orientation(SwingConstants_HORIZONTAL, min, max, value);
}
void jslider_set_value(JSlider *slider, int v) {
    sl_set(as_sl(slider), v);
}
int jslider_get_value(JSlider *slider) {
    return as_sl(slider)->value;
}
/* as in Swing's BoundedRangeModel: min <= value <= max always holds */
void jslider_set_minimum(JSlider *slider, int v) {
    as_sl(slider);
    slider->min = v;
    if (slider->max < v) {
        slider->max = v;
    }
    if (slider->value < v) {
        sl_set(slider, v);
    }
    nsw_invalidate();
}
void jslider_set_maximum(JSlider *slider, int v) {
    as_sl(slider);
    slider->max = v;
    if (slider->min > v) {
        slider->min = v;
    }
    if (slider->value > v) {
        sl_set(slider, v);
    }
    nsw_invalidate();
}
void jslider_set_major_tick_spacing(JSlider *slider, int n) {
    as_sl(slider)->major = n;
    nsw_invalidate();
}
void jslider_set_minor_tick_spacing(JSlider *slider, int n) {
    as_sl(slider)->minor = n;
    nsw_invalidate();
}
void jslider_set_paint_ticks(JSlider *slider, bool b) {
    as_sl(slider)->paint_ticks = b;
    nsw_invalidate();
}
void jslider_set_paint_labels(JSlider *slider, bool b) {
    as_sl(slider)->paint_labels = b;
    nsw_invalidate();
}
void jslider_set_snap_to_ticks(JSlider *slider, bool b) {
    as_sl(slider)->snap = b;
}
void jslider_set_inverted(JSlider *slider, bool b) {
    as_sl(slider)->inverted = b;
}
bool jslider_get_value_is_adjusting(JSlider *slider) {
    return as_sl(slider)->adjusting;
}
void jslider_add_change_listener(JSlider *slider, ChangeListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&as_sl(slider)->change_l, &r);
}

/* ======================= JSpinner ======================= */
struct SpinnerModel {
    bool is_list;
    double value;
    double min;
    double max;
    double step;
    NswList items;
    int index;
    /* SpinnerDateModel (0.4.0) */
    bool is_date;
    time_t date;
    time_t dmin;
    time_t dmax;
    int field;
    char *format;
    int users; /* spinners using this model: the last one frees it */
};

SpinnerModel *spinnerdatemodel_new(time_t value, time_t min, time_t max, int field) {
    SpinnerModel *model = calloc(1, sizeof *model);
    if (!model) {
        nsw_fatal("out of memory");
    }
    model->is_date = true;
    if (value) {
        model->date = value;
    } else {
        model->date = time(NULL);
    }
    model->dmin = min;
    model->dmax = max;
    if (field) {
        model->field = field;
    } else {
        model->field = Calendar_DAY_OF_MONTH;
    }
    model->format = nsw_strdup("%Y-%m-%d");
    return model;
}

SpinnerModel *spinnernumbermodel_new(double value, double min, double max, double step) {
    SpinnerModel *model = calloc(1, sizeof *model);
    if (!model) {
        nsw_fatal("out of memory");
    }
    model->value = value;
    model->min = min;
    model->max = max;
    if (step != 0) {
        model->step = step;
    } else {
        model->step = 1;
    }
    return model;
}
SpinnerModel *spinnerlistmodel_new(const char *items[], int n) {
    SpinnerModel *model = calloc(1, sizeof *model);
    if (!model) {
        nsw_fatal("out of memory");
    }
    model->is_list = true;
    for (int i = 0; i < n; i++) {
        nsw_list_add(&model->items, nsw_strdup(items[i]));
    }
    return model;
}

struct JSpinner {
    JComponent base;
    SpinnerModel *m;
    JTextField *editor;
    int decimals;
    int columns;
    NswList change_l;
};
static const ComponentClass jspinner_class;
static JSpinner *as_sp(JSpinner *spinner) {
    return nsw_cast(spinner, &jspinner_class);
}

/* ---- dates ---- */
static int conv_field(char conv) {
    switch (conv) {
        case 'Y':
        case 'y':
        case 'G':
        case 'C':
            return Calendar_YEAR;
        case 'm':
        case 'b':
        case 'B':
        case 'h':
            return Calendar_MONTH;
        case 'd':
        case 'e':
        case 'j':
        case 'a':
        case 'A':
        case 'u':
        case 'w':
            return Calendar_DAY_OF_MONTH;
        case 'V':
        case 'U':
        case 'W':
            return Calendar_WEEK_OF_YEAR;
        case 'H':
        case 'I':
        case 'k':
        case 'l':
        case 'p':
            return Calendar_HOUR_OF_DAY;
        case 'M':
            return Calendar_MINUTE;
        case 'S':
            return Calendar_SECOND;
        default:
            return 0;
    }
}

/* formats the date and records which characters belong to which field */
typedef struct {
    int start;
    int end;
    int field;
} DateSpan;
static int
date_format(const SpinnerModel *model, char *out, size_t n, DateSpan *spans, int max_spans) {
    struct tm tm;
    localtime_r(&model->date, &tm);
    size_t k = 0;
    int ns = 0;
    int chars = 0;
    const char *f = model->format;
    out[0] = 0;
    while (*f && k + 1 < n) {
        char piece[64];
        size_t pl;
        int field = 0;
        if (*f == '%' && f[1]) {
            char tok[4] = {'%', 0, 0, 0};
            const char *g = f + 1;
            if (*g == 'E' || *g == 'O' || *g == '-') {
                tok[1] = *g;
                tok[2] = g[1];
                g++;
            } else {
                tok[1] = *g;
            }
            field = conv_field(*g);
            pl = strftime(piece, sizeof piece, tok, &tm);
            f = g + 1;
        } else {
            piece[0] = *f;
            f++;
            pl = 1;
            piece[1] = 0;
        }
        if (k + pl >= n) {
            break;
        }
        memcpy(out + k, piece, pl);
        out[k + pl] = 0;
        int w;
        wchar_t *ws = nsw_utf8_to_wcs(piece, &w);
        free(ws);
        if (field && spans && ns < max_spans) {
            spans[ns].start = chars;
            spans[ns].end = chars + w;
            spans[ns].field = field;
            ns++;
        }
        chars += w;
        k += pl;
    }
    return ns;
}

static time_t date_add(time_t t, int field, int amount) {
    struct tm tm;
    localtime_r(&t, &tm);
    int mday = tm.tm_mday;
    switch (field) {
        case Calendar_YEAR:
            tm.tm_year += amount;
            break;
        case Calendar_MONTH:
            tm.tm_mon += amount;
            break;
        case Calendar_WEEK_OF_YEAR:
            tm.tm_mday += 7 * amount;
            break;
        case Calendar_HOUR_OF_DAY:
            tm.tm_hour += amount;
            break;
        case Calendar_MINUTE:
            tm.tm_min += amount;
            break;
        case Calendar_SECOND:
            tm.tm_sec += amount;
            break;
        default:
            tm.tm_mday += amount;
            break;
    }
    tm.tm_isdst = -1;
    if (field == Calendar_YEAR || field == Calendar_MONTH) {
        /* 31 January + 1 month = 28/29 February, as java.util.Calendar does */
        struct tm probe = tm;
        probe.tm_mday = 1;
        probe.tm_isdst = -1;
        mktime(&probe);
        int y = probe.tm_year + 1900;
        int mo = probe.tm_mon;
        static const int dim[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        int days = dim[mo] + (mo == 1 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0));
        tm.tm_year = probe.tm_year;
        tm.tm_mon = probe.tm_mon;
        tm.tm_mday = nsw_min(mday, days);
    }
    return mktime(&tm);
}

static bool date_parse(const SpinnerModel *model, const char *text, time_t *out) {
    struct tm tm;
    localtime_r(&model->date, &tm); /* fields absent from the format keep their value */
    const char *end = strptime(text, model->format, &tm);
    if (!end) {
        return false;
    }
    while (*end == ' ') {
        end++;
    }
    if (*end) {
        return false;
    }
    tm.tm_isdst = -1;
    time_t t = mktime(&tm);
    if (t == (time_t)-1) {
        return false;
    }
    if ((model->dmin && t < model->dmin) || (model->dmax && t > model->dmax)) {
        return false;
    }
    *out = t;
    return true;
}

static void sp_show(JSpinner *spinner) {
    char buf[64];
    if (spinner->m->is_date) {
        char d[128];
        int caret = jtextfield_get_caret_position(spinner->editor);
        date_format(spinner->m, d, sizeof d, NULL, 0);
        jtextfield_set_text(spinner->editor, d);
        jtextfield_set_caret_position(spinner->editor, caret);
        return;
    }
    if (spinner->m->is_list) {
        if (spinner->m->items.n > 0) {
            jtextfield_set_text(spinner->editor, spinner->m->items.items[spinner->m->index]);
        } else {
            jtextfield_set_text(spinner->editor, "");
        }
        return;
    }
    snprintf(buf, sizeof buf, "%.*f", spinner->decimals, spinner->m->value);
    jtextfield_set_text(spinner->editor, buf);
}

static void sp_changed(JSpinner *spinner) {
    sp_show(spinner);
    fire_change_list(&spinner->change_l, spinner);
}

static void sp_commit(JSpinner *spinner) {
    const char *t = jtextfield_get_text(spinner->editor);
    if (spinner->m->is_date) {
        time_t v;
        if (date_parse(spinner->m, t, &v) && v != spinner->m->date) {
            spinner->m->date = v;
            sp_changed(spinner);
            return;
        }
        sp_show(spinner);
        return;
    }
    if (spinner->m->is_list) {
        for (int i = 0; i < spinner->m->items.n; i++) {
            if (!strcmp(spinner->m->items.items[i], t)) {
                if (i != spinner->m->index) {
                    spinner->m->index = i;
                    sp_changed(spinner);
                }
                return;
            }
        }
        sp_show(spinner);
        return;
    }
    char tmp[64];
    snprintf(tmp, sizeof tmp, "%s", t);
    for (char *p = tmp; *p; p++) {
        if (*p == ',') {
            *p = '.';
        }
    }
    char *end;
    double v = strtod(tmp, &end);
    if (*tmp && !*end && v >= spinner->m->min && v <= spinner->m->max) {
        if (v != spinner->m->value) {
            spinner->m->value = v;
            sp_changed(spinner);
            return;
        }
    }
    sp_show(spinner);
}

static int date_field_at_caret(JSpinner *spinner) {
    char d[128];
    DateSpan sp[32];
    int n = date_format(spinner->m, d, sizeof d, sp, 32);
    int c = jtextfield_get_caret_position(spinner->editor);
    for (int i = 0; i < n; i++) {
        if (c >= sp[i].start && c <= sp[i].end) {
            return sp[i].field;
        }
    }
    return spinner->m->field;
}

static void sp_step(JSpinner *spinner, int dir) {
    sp_commit(spinner);
    if (spinner->m->is_date) {
        int amount = dir; /* a date moves one unit at a time, even with Page Up/Down */
        if (dir > 1) {
            amount = 1;
        } else if (dir < -1) {
            amount = -1;
        }
        time_t v = date_add(spinner->m->date, date_field_at_caret(spinner), amount);
        if (spinner->m->dmin && v < spinner->m->dmin) {
            v = spinner->m->dmin;
        }
        if (spinner->m->dmax && v > spinner->m->dmax) {
            v = spinner->m->dmax;
        }
        if (v != spinner->m->date) {
            spinner->m->date = v;
            sp_changed(spinner);
        }
        return;
    }
    if (spinner->m->is_list) {
        int n = spinner->m->items.n;
        if (!n) {
            return;
        }
        int i = nsw_max(0, nsw_min(n - 1, spinner->m->index + dir));
        if (i != spinner->m->index) {
            spinner->m->index = i;
            sp_changed(spinner);
        }
        return;
    }
    double v = spinner->m->value + dir * spinner->m->step;
    if (v > spinner->m->max) {
        v = spinner->m->max;
    }
    if (v < spinner->m->min) {
        v = spinner->m->min;
    }
    if (v != spinner->m->value) {
        spinner->m->value = v;
        sp_changed(spinner);
    }
}

static Dimension spin_pref(JComponent *component) {
    JSpinner *spinner = (JSpinner *)component;
    int w = spinner->columns;
    if (w <= 0 && spinner->m->is_date) {
        char d[128];
        date_format(spinner->m, d, sizeof d, NULL, 0);
        w = nsw_string_width(d) + 1;
    }
    if (w <= 0) {
        if (spinner->m->is_list) {
            for (int i = 0; i < spinner->m->items.n; i++) {
                w = nsw_max(w, nsw_string_width(spinner->m->items.items[i]));
            }
            w += 1;
        } else {
            char b[64];
            double biggest = spinner->m->max;
            if (biggest > 1e9) {
                biggest = 1e9;
            }
            double smallest = spinner->m->min;
            if (smallest < -1e9) {
                smallest = -1e9;
            }
            snprintf(b, sizeof b, "%.*f", spinner->decimals, biggest);
            w = (int)strlen(b) + 2;
            snprintf(b, sizeof b, "%.*f", spinner->decimals, smallest);
            w = nsw_max(w, (int)strlen(b) + 2);
        }
    }
    return dimension_make(w + 2, 1);
}

static void spin_layout(JComponent *component) {
    JSpinner *spinner = (JSpinner *)component;
    ((JComponent *)spinner->editor)->bounds =
        rectangle_make(0, 0, nsw_max(1, component->bounds.width - 2), 1);
}

static void spin_paint(JComponent *component, Graphics *g) {
    JSpinner *s = (JSpinner *)component;
    bool focus = jcomponent_has_focus(s->editor);
    Graphics b = *g;
    if (focus) {
        b.bg = nsw_laf->button_focus_bg;
    } else {
        b.bg = nsw_laf->button_bg;
    }
    if (focus) {
        b.fg = nsw_laf->button_focus_fg;
    } else {
        b.fg = nsw_laf->button_fg;
    }
    if (focus) {
        b.style = nsw_laf->button_focus_style;
    } else {
        b.style = nsw_laf->button_style;
    }
    int w = component->bounds.width;
    graphics_draw_char(&b, nsw_glyph(L'▲', L'+'), w - 2, 0);
    graphics_draw_char(&b, nsw_glyph(L'▼', L'-'), w - 1, 0);
}

static void spin_key(JComponent *component, KeyEvent *e) {
    JSpinner *spinner = (JSpinner *)component;
    if (e->modifiers & (InputEvent_CTRL_DOWN_MASK | InputEvent_ALT_DOWN_MASK)) {
        return;
    }
    if (e->key_code == VK_UP) {
        sp_step(spinner, 1);
    } else if (e->key_code == VK_DOWN) {
        sp_step(spinner, -1);
    } else if (e->key_code == VK_PAGE_UP) {
        sp_step(spinner, 10);
    } else if (e->key_code == VK_PAGE_DOWN) {
        sp_step(spinner, -10);
    } else {
        return;
    }
    e->consumed = true;
}

static void spin_mouse(JComponent *component, MouseEvent *e) {
    JSpinner *spinner = (JSpinner *)component;
    if (e->id == MouseEvent_MOUSE_PRESSED && e->button == 1) {
        int w = component->bounds.width;
        if (e->x == w - 2) {
            sp_step(spinner, 1);
        } else if (e->x == w - 1) {
            sp_step(spinner, -1);
        } else {
            return;
        }
        jcomponent_request_focus(spinner->editor);
        e->consumed = true;
    } else if (e->id == MouseEvent_MOUSE_WHEEL) {
        sp_step(spinner, -e->wheel_rotation);
        e->consumed = true;
    }
}

static void spinner_model_destroy(SpinnerModel *model) {
    nsw_list_free_all(&model->items);
    free(model->format);
    free(model);
}

void spinnermodel_free(SpinnerModel *model) {
    if (model == NULL) {
        return;
    }
    if (model->users > 0) {
        nsw_fatal("spinnermodel_free: a JSpinner still uses this model "
                  "(it is freed together with the spinner)");
    }
    spinner_model_destroy(model);
}

static void spin_destroy(JComponent *component) {
    JSpinner *spinner = (JSpinner *)component;
    nsw_list_free_all(&spinner->change_l);
    if (spinner->m) {
        spinner->m->users--;
        if (spinner->m->users <= 0) { /* the last spinner frees the shared model */
            spinner_model_destroy(spinner->m);
        }
    }
}

static const ComponentClass jspinner_class = {
    .name = "JSpinner",
    .super = &nsw_jcomponent_class,
    .paint = spin_paint,
    .preferred_size = spin_pref,
    .do_layout = spin_layout,
    .process_key = spin_key,
    .process_mouse = spin_mouse,
    .destroy = spin_destroy,
};

static void editor_action(ActionEvent *e, void *data) {
    (void)e;
    sp_commit(data);
}
static void editor_focus_lost(FocusEvent *e, void *data) {
    (void)e;
    sp_commit(data);
}

JSpinner *jspinner_new(SpinnerModel *model) {
    JSpinner *spinner = nsw_new_component(sizeof(JSpinner), &jspinner_class);
    if (model) {
        spinner->m = model;
    } else {
        spinner->m = spinnernumbermodel_new(0, -1e15, 1e15, 1);
    }
    spinner->m->users++;
    if (!spinner->m->is_list && !spinner->m->is_date) {
        bool integral = spinner->m->step == floor(spinner->m->step) &&
                        spinner->m->value == floor(spinner->m->value);
        if (integral) {
            spinner->decimals = 0;
        } else {
            spinner->decimals = 2;
        }
    }
    spinner->editor = jtextfield_new(0);
    jtextfield_add_action_listener(spinner->editor, editor_action, spinner);
    FocusListener focus_listener = {
        .focus_lost = editor_focus_lost,
        .user_data = spinner,
    };
    jcomponent_add_focus_listener(spinner->editor, &focus_listener);
    jcontainer_add(spinner, spinner->editor);
    sp_show(spinner);
    if (spinner->m->is_date) { /* the caret starts on the model's calendar field */
        char d[128];
        DateSpan sp[32];
        int n = date_format(spinner->m, d, sizeof d, sp, 32);
        for (int i = 0; i < n; i++) {
            if (sp[i].field == spinner->m->field) {
                jtextfield_set_caret_position(spinner->editor, sp[i].start);
                break;
            }
        }
    }
    return spinner;
}
double jspinner_get_value(JSpinner *spinner) {
    as_sp(spinner);
    if (spinner->m->is_date) {
        return (double)spinner->m->date;
    }
    if (spinner->m->is_list) {
        return spinner->m->index;
    } else {
        return spinner->m->value;
    }
}
const char *jspinner_get_text(JSpinner *spinner) {
    return jtextfield_get_text(as_sp(spinner)->editor);
}
void jspinner_set_value(JSpinner *spinner, double v) {
    as_sp(spinner);
    if (spinner->m->is_date) {
        jspinner_set_date(spinner, (time_t)v);
        return;
    }
    if (spinner->m->is_list) {
        jspinner_set_list_index(spinner, (int)v);
        return;
    }
    v = fmax(spinner->m->min, fmin(v, spinner->m->max));
    if (v != spinner->m->value) {
        spinner->m->value = v;
        sp_changed(spinner);
    } else {
        sp_show(spinner);
    }
}
void jspinner_set_list_index(JSpinner *spinner, int i) {
    as_sp(spinner);
    if (!spinner->m->is_list || i < 0 || i >= spinner->m->items.n) {
        return;
    }
    if (i != spinner->m->index) {
        spinner->m->index = i;
        sp_changed(spinner);
    }
}
int jspinner_get_list_index(JSpinner *spinner) {
    return as_sp(spinner)->m->index;
}
void jspinner_set_decimals(JSpinner *spinner, int d) {
    as_sp(spinner)->decimals = d;
    sp_show(spinner);
    nsw_invalidate();
}
void jspinner_set_columns(JSpinner *spinner, int c) {
    as_sp(spinner)->columns = c;
    nsw_invalidate();
}
void jspinner_add_change_listener(JSpinner *spinner, ChangeListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&as_sp(spinner)->change_l, &r);
}

/* ======================= SpinnerDateModel API ======================= */
static SpinnerModel *as_date(JSpinner *spinner) {
    as_sp(spinner);
    if (!spinner->m->is_date) {
        nsw_fatal("JSpinner: the model is not a SpinnerDateModel");
    }
    return spinner->m;
}
void jspinner_set_date_format(JSpinner *spinner, const char *fmt) {
    SpinnerModel *model = as_date(spinner);
    if (fmt != NULL && fmt[0] != '\0') {
        nsw_set_string(&model->format, fmt);
    } else {
        nsw_set_string(&model->format, "%Y-%m-%d");
    }
    sp_show(spinner);
    char d[128];
    DateSpan sp[32];
    int n = date_format(model, d, sizeof d, sp, 32);
    for (int i = 0; i < n; i++) {
        if (sp[i].field == model->field) {
            jtextfield_set_caret_position(spinner->editor, sp[i].start);
            break;
        }
    }
    nsw_invalidate();
}
time_t jspinner_get_date(JSpinner *spinner) {
    return as_date(spinner)->date;
}
void jspinner_set_date(JSpinner *spinner, time_t t) {
    SpinnerModel *model = as_date(spinner);
    if (model->dmin && t < model->dmin) {
        t = model->dmin;
    }
    if (model->dmax && t > model->dmax) {
        t = model->dmax;
    }
    if (t != model->date) {
        model->date = t;
        sp_changed(spinner);
    } else {
        sp_show(spinner);
    }
}
