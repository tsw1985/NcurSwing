/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* JLabel, JSeparator and Box (fillers). */
#include "nsw_internal.h"

/* ======================= JLabel ======================= */
struct JLabel {
    JComponent base;
    char *text;
    int halign;
    int valign;
    JComponent *label_for;
};

static Dimension label_pref(JComponent *component) {
    JLabel *l = (JLabel *)component;
    int w = 0;
    int h = 1;
    int cur = 0;
    int n;
    wchar_t *t = nsw_utf8_to_wcs(l->text, &n);
    for (int i = 0; i < n; i++) {
        if (t[i] == L'\n') {
            w = nsw_max(w, cur);
            cur = 0;
            h++;
        } else {
            cur += nsw_wc_width(t[i]);
        }
    }
    w = nsw_max(w, cur);
    free(t);
    return dimension_make(w, h);
}

static void label_paint(JComponent *component, Graphics *g) {
    JLabel *l = (JLabel *)component;
    Insets insets = jcontainer_get_insets(component);
    int aw = component->bounds.width - insets.left - insets.right;
    int ah = component->bounds.height - insets.top - insets.bottom;
    Dimension pref = label_pref(component);
    int y = insets.top;
    if (l->valign == SwingConstants_CENTER) {
        y += (ah - pref.height) / 2;
    } else if (l->valign == SwingConstants_BOTTOM) {
        y += ah - pref.height;
    }
    const char *p = l->text;
    bool first = true;
    while (p) {
        const char *nl = strchr(p, '\n');
        size_t len;
        if (nl) {
            len = (size_t)(nl - p);
        } else {
            len = strlen(p);
        }
        char *line = malloc(len + 1);
        if (!line) {
            nsw_fatal("out of memory");
        }
        memcpy(line, p, len);
        line[len] = 0;
        int lw = nsw_string_width(line);
        int x = insets.left;
        if (l->halign == SwingConstants_CENTER) {
            x += (aw - lw) / 2;
        } else if (l->halign == SwingConstants_RIGHT || l->halign == SwingConstants_TRAILING) {
            x += aw - lw;
        }
        if (x < insets.left) {
            x = insets.left;
        }
        int mnemonic = 0; /* only the first line shows the mnemonic */
        if (first) {
            mnemonic = component->mnemonic;
        }
        nsw_draw_mnemonic_string(g, line, x, y, mnemonic);
        free(line);
        first = false;
        y++;
        if (nl) {
            p = nl + 1;
        } else {
            p = NULL;
        }
    }
}

static void label_mnemonic(JComponent *component) {
    JLabel *l = (JLabel *)component;
    if (l->label_for && l->label_for->magic == NSW_MAGIC) {
        jcomponent_request_focus(l->label_for);
    }
}

static void label_destroy(JComponent *component) {
    free(((JLabel *)component)->text);
}

static const ComponentClass jlabel_class = {
    .name = "JLabel",
    .super = &nsw_jcomponent_class,
    .paint = label_paint,
    .preferred_size = label_pref,
    .mnemonic_activate = label_mnemonic,
    .destroy = label_destroy,
};

static JLabel *as_label(JLabel *label) {
    return nsw_cast(label, &jlabel_class);
}

JLabel *jlabel_new_align(const char *text, int halign) {
    JLabel *l = nsw_new_component(sizeof(JLabel), &jlabel_class);
    l->text = nsw_strdup(text);
    l->halign = halign;
    l->valign = SwingConstants_CENTER;
    return l;
}
JLabel *jlabel_new(const char *text) {
    return jlabel_new_align(text, SwingConstants_LEADING);
}

void jlabel_set_text(JLabel *label, const char *text) {
    as_label(label);
    char *old = label->text;
    label->text = nsw_strdup(text);
    nsw_invalidate();
    nsw_fire_property_change(&label->base, "text", old, label->text, NULL, NULL);
    free(old);
}
const char *jlabel_get_text(JLabel *label) {
    return as_label(label)->text;
}
void jlabel_set_horizontal_alignment(JLabel *label, int a) {
    as_label(label)->halign = a;
    nsw_request_repaint();
}
void jlabel_set_vertical_alignment(JLabel *label, int a) {
    as_label(label)->valign = a;
    nsw_request_repaint();
}
void jlabel_set_label_for(JLabel *label, void *c) {
    if (c) {
        as_label(label)->label_for = nsw_c(c);
    } else {
        as_label(label)->label_for = NULL;
    }
}
void jlabel_set_displayed_mnemonic(JLabel *label, wchar_t k) {
    as_label(label)->base.mnemonic = k;
    nsw_request_repaint();
}

/* ======================= JSeparator ======================= */
struct JSeparator {
    JComponent base;
    int orientation;
};

static Dimension sep_pref(JComponent *component) {
    (void)component;
    return dimension_make(1, 1);
}
static Dimension sep_max(JComponent *component) {
    JSeparator *s = (JSeparator *)component;
    if (s->orientation == SwingConstants_VERTICAL) {
        return dimension_make(1, NSW_INFINITE);
    } else {
        return dimension_make(NSW_INFINITE, 1);
    }
}
static void sep_paint(JComponent *component, Graphics *g) {
    JSeparator *s = (JSeparator *)component;
    if (s->orientation == SwingConstants_VERTICAL) {
        graphics_draw_vline(g, component->bounds.width / 2, 0, component->bounds.height);
    } else {
        graphics_draw_hline(g, 0, component->bounds.height / 2, component->bounds.width);
    }
}
static const ComponentClass jseparator_class = {
    .name = "JSeparator",
    .super = &nsw_jcomponent_class,
    .paint = sep_paint,
    .preferred_size = sep_pref,
    .maximum_size = sep_max,
};

JSeparator *jseparator_new_orientation(int orientation) {
    JSeparator *s = nsw_new_component(sizeof(JSeparator), &jseparator_class);
    s->orientation = orientation;
    return s;
}
JSeparator *jseparator_new(void) {
    return jseparator_new_orientation(SwingConstants_HORIZONTAL);
}

/* ======================= Box ======================= */
static const ComponentClass box_class = {
    .name = "Box",
    .super = &nsw_jcomponent_class,
};
static const ComponentClass filler_class = {
    .name = "Box.Filler",
    .super = &nsw_jcomponent_class,
};

Box *box_new(int axis) {
    JComponent *component = nsw_new_component(sizeof(JComponent), &box_class);
    component->layout = boxlayout_new(component, axis);
    nsw_layout_retain(component->layout);
    return component;
}
Box *box_create_horizontal_box(void) {
    return box_new(BoxLayout_X_AXIS);
}
Box *box_create_vertical_box(void) {
    return box_new(BoxLayout_Y_AXIS);
}

static JComponent *filler(Dimension min, Dimension pref, Dimension max) {
    JComponent *component = nsw_new_component(sizeof(JComponent), &filler_class);
    component->min = min;
    component->min_set = true;
    component->pref = pref;
    component->pref_set = true;
    component->max = max;
    component->max_set = true;
    return component;
}
JComponent *box_create_horizontal_glue(void) {
    return filler(dimension_make(0, 0), dimension_make(0, 0), dimension_make(NSW_INFINITE, 0));
}
JComponent *box_create_vertical_glue(void) {
    return filler(dimension_make(0, 0), dimension_make(0, 0), dimension_make(0, NSW_INFINITE));
}
JComponent *box_create_glue(void) {
    return filler(dimension_make(0, 0),
                  dimension_make(0, 0),
                  dimension_make(NSW_INFINITE, NSW_INFINITE));
}
JComponent *box_create_horizontal_strut(int w) {
    return filler(dimension_make(w, 0), dimension_make(w, 0), dimension_make(w, NSW_INFINITE));
}
JComponent *box_create_vertical_strut(int h) {
    return filler(dimension_make(0, h), dimension_make(0, h), dimension_make(NSW_INFINITE, h));
}
JComponent *box_create_rigid_area(int w, int h) {
    return filler(dimension_make(w, h), dimension_make(w, h), dimension_make(w, h));
}
