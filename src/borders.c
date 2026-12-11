/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* Borders: LineBorder, EtchedBorder, EmptyBorder, TitledBorder, CompoundBorder. */
#include "nsw_internal.h"

Insets border_get_insets(Border *border, void *c) {
    if (!border || !border->cls->insets) {
        return insets_make(0, 0, 0, 0);
    }
    JComponent *component = NULL;
    if (c != NULL) {
        component = nsw_c(c);
    }
    return border->cls->insets(border, component);
}

static void border_destroy(Border *border) {
    if (border->cls->destroy) {
        border->cls->destroy(border);
    }
    free(border);
}

/* A border can be shared, as in Swing: each user retains it, and the last one to release
 * it frees it. Before, a border set on two components was freed twice. */
void nsw_border_retain(Border *border) {
    if (border != NULL) {
        border->users++;
    }
}
void nsw_border_release(Border *border) {
    if (border == NULL) {
        return;
    }
    border->users--;
    if (border->users <= 0) {
        border_destroy(border);
    }
}

void border_free(Border *border) {
    if (!border) {
        return;
    }
    if (border->users > 0) {
        nsw_fatal("border_free: the border is still used (it is freed with its last user)");
    }
    border_destroy(border);
}

static void *new_border(size_t sz, const BorderClass *cls) {
    Border *border = calloc(1, sz);
    if (!border) {
        nsw_fatal("out of memory");
    }
    border->cls = cls;
    return border;
}

/* ---------------- LineBorder ---------------- */
typedef struct {
    Border base;
    Color color;
    int style;
} LineImpl;

static Insets line_insets(Border *border, JComponent *component) {
    (void)border;
    (void)component;
    return insets_make(1, 1, 1, 1);
}
static void
line_paint(Border *border, JComponent *component, Graphics *g, int x, int y, int w, int h) {
    LineImpl *l = (LineImpl *)border;
    (void)component;
    if (l->color != Color_INHERIT) {
        g->fg = l->color;
    } else if (component && component->enabled) {
        if (component->fg != Color_INHERIT) {
            g->fg = component->fg;
        } else {
            g->fg = nsw_laf->border_fg;
        }
    }
    graphics_draw_box(g, x, y, w, h, l->style);
}
static const BorderClass line_class = {
    .insets = line_insets,
    .paint = line_paint,
};

Border *borderfactory_create_styled_border(Color color, int style) {
    LineImpl *line = new_border(sizeof *line, &line_class);
    line->color = color;
    line->style = style;
    return &line->base;
}
Border *borderfactory_create_line_border(Color color) {
    return borderfactory_create_styled_border(color, BorderStyle_SINGLE);
}
Border *borderfactory_create_etched_border(void) {
    return borderfactory_create_styled_border(Color_INHERIT, BorderStyle_SINGLE);
}

/* ---------------- EmptyBorder ---------------- */
typedef struct {
    Border base;
    Insets in;
} EmptyImpl;
static Insets empty_insets(Border *border, JComponent *component) {
    (void)component;
    return ((EmptyImpl *)border)->in;
}
static const BorderClass empty_class = {
    .insets = empty_insets,
};

Border *borderfactory_create_empty_border(int top, int left, int bottom, int right) {
    EmptyImpl *empty = new_border(sizeof *empty, &empty_class);
    empty->in = insets_make(top, left, bottom, right);
    return &empty->base;
}

/* ---------------- TitledBorder ---------------- */
typedef struct {
    Border base;
    Border *inner;
    char *title;
} TitledImpl;

static Insets titled_insets(Border *border, JComponent *component) {
    TitledImpl *t = (TitledImpl *)border;
    Insets insets;
    if (t->inner) {
        insets = border_get_insets(t->inner, component);
    } else {
        insets = insets_make(0, 0, 0, 0);
    }
    if (insets.top < 1) {
        insets.top = 1; /* the title needs a row */
    }
    return insets;
}
static void
titled_paint(Border *border, JComponent *component, Graphics *g, int x, int y, int w, int h) {
    TitledImpl *t = (TitledImpl *)border;
    if (t->inner && t->inner->cls->paint) {
        Graphics g2 = *g;
        t->inner->cls->paint(t->inner, component, &g2, x, y, w, h);
    }
    if (t->title && *t->title && w > 4) {
        if (component && !component->enabled) {
            g->fg = nsw_disabled_foreground(g->bg);
        } else {
            g->fg = nsw_laf->title_fg;
        }
        g->style = nsw_laf->title_style;
        Graphics g2 = *g;
        /* clip the title so it does not overwrite the corners */
        g2.clip.width = nsw_min(g2.clip.width, nsw_max(0, g->ox + x + w - 1 - g2.clip.x));
        graphics_draw_char(&g2, L' ', x + 1, y);
        int tw = graphics_draw_string(&g2, t->title, x + 2, y);
        graphics_draw_char(&g2, L' ', x + 2 + tw, y);
    }
}
static void titled_destroy(Border *border) {
    TitledImpl *titled = (TitledImpl *)border;
    nsw_border_release(titled->inner);
    free(titled->title);
}
static const BorderClass titled_class = {
    .insets = titled_insets,
    .paint = titled_paint,
    .destroy = titled_destroy,
};

Border *borderfactory_create_titled_border_around(Border *border, const char *title) {
    TitledImpl *titled = new_border(sizeof *titled, &titled_class);
    titled->inner = border;
    nsw_border_retain(border);
    titled->title = nsw_strdup(title);
    return &titled->base;
}
Border *borderfactory_create_titled_border(const char *title) {
    return borderfactory_create_titled_border_around(borderfactory_create_etched_border(), title);
}

/* ---------------- CompoundBorder ---------------- */
typedef struct {
    Border base;
    Border *outside;
    Border *inside;
} CompoundImpl;

static Insets compound_insets(Border *border, JComponent *component) {
    CompoundImpl *compound = (CompoundImpl *)border;
    Insets insets = border_get_insets(compound->outside, component);
    Insets i = border_get_insets(compound->inside, component);
    return insets_make(insets.top + i.top,
                       insets.left + i.left,
                       insets.bottom + i.bottom,
                       insets.right + i.right);
}
static void
compound_paint(Border *border, JComponent *component, Graphics *g, int x, int y, int w, int h) {
    CompoundImpl *compound = (CompoundImpl *)border;
    if (compound->outside && compound->outside->cls->paint) {
        Graphics g2 = *g;
        compound->outside->cls->paint(compound->outside, component, &g2, x, y, w, h);
    }
    Insets insets = border_get_insets(compound->outside, component);
    if (compound->inside && compound->inside->cls->paint) {
        Graphics g2 = *g;
        compound->inside->cls->paint(compound->inside,
                                     component,
                                     &g2,
                                     x + insets.left,
                                     y + insets.top,
                                     w - insets.left - insets.right,
                                     h - insets.top - insets.bottom);
    }
}
static void compound_destroy(Border *border) {
    CompoundImpl *compound = (CompoundImpl *)border;
    nsw_border_release(compound->outside);
    nsw_border_release(compound->inside);
}
static const BorderClass compound_class = {
    .insets = compound_insets,
    .paint = compound_paint,
    .destroy = compound_destroy,
};

Border *borderfactory_create_compound_border(Border *outside, Border *inside) {
    CompoundImpl *compound = new_border(sizeof *compound, &compound_class);
    compound->outside = outside;
    compound->inside = inside;
    nsw_border_retain(outside); /* released by compound_destroy */
    nsw_border_retain(inside);
    return &compound->base;
}
