/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* Advanced containers: JTabbedPane, JSplitPane, JToolBar, JDesktopPane and JInternalFrame. */
#include "nsw_internal.h"
#include <wctype.h>

static void fire_changes(NswList *list, void *src) {
    ChangeEvent e = {
        .source = src,
    };
    for (int i = 0; i < list->n; i++) {
        NswRec *r = NSW_REC(list, i);
        ((ChangeListener)r->fn)(&e, r->data);
    }
}

static int str_width(const char *s) {
    int n;
    wchar_t *w = nsw_utf8_to_wcs(nsw_str_or(s, ""), &n);
    int r = nsw_wcs_width(w, n);
    free(w);
    return r;
}

/* is the focus inside c? */
static bool focus_inside(JComponent *component) {
    NswWindow *window = nsw_window_of(component);
    return window && window->focus_owner && nsw_is_ancestor(component, window->focus_owner);
}

/* ======================================================================
 *  JTabbedPane
 * ====================================================================== */
typedef struct Tab {
    char *title;
    char *tip;
    JComponent *comp;
    bool enabled;
    wchar_t mnemonic;
    int x;
    int w;
} Tab;
struct JTabbedPane {
    JComponent base;
    int placement;
    NswList tabs;
    int selected;
    int first_visible;
    NswList change_l;
};
static const ComponentClass jtabbedpane_class;
static JTabbedPane *as_tp(JTabbedPane *tabs) {
    return nsw_cast(tabs, &jtabbedpane_class);
}
static Tab *tab_at(JTabbedPane *tabs, int i) {
    if (i >= 0 && i < tabs->tabs.n) {
        return tabs->tabs.items[i];
    } else {
        return NULL;
    }
}

static Dimension tp_pref(JComponent *component) {
    JTabbedPane *t = (JTabbedPane *)component;
    int w = 0;
    int h = 0;
    int tw = 1;
    for (int i = 0; i < t->tabs.n; i++) {
        Tab *tab = tab_at(t, i);
        Dimension size = jcomponent_get_preferred_size(tab->comp);
        w = nsw_max(w, size.width);
        h = nsw_max(h, size.height);
        tw += str_width(tab->title) + 3;
    }
    return dimension_make(nsw_max(w + 2, tw), h + 3);
}
static Dimension tp_max(JComponent *component) {
    (void)component;
    return dimension_make(NSW_INFINITE, NSW_INFINITE);
}

/* computes x/width of each tab, scrolling so the selected one is visible */
static void tp_compute_tabs(JTabbedPane *tabs) {
    int avail = tabs->base.bounds.width - 2;
    if (tabs->selected < tabs->first_visible) {
        tabs->first_visible = nsw_max(0, tabs->selected);
    }
    for (;;) {
        int x;
        if (tabs->first_visible > 0) {
            x = 2;
        } else {
            x = 1;
        }
        bool sel_fits = true;
        for (int i = 0; i < tabs->tabs.n; i++) {
            Tab *tab = tab_at(tabs, i);
            tab->w = str_width(tab->title) + 2;
            if (i < tabs->first_visible) {
                tab->x = -1000;
                continue;
            }
            tab->x = x;
            x += tab->w + 1;
            if (i == tabs->selected && x - 1 > avail) {
                sel_fits = false;
            }
        }
        if (sel_fits || tabs->first_visible >= tabs->selected) {
            break;
        }
        tabs->first_visible++;
    }
}

static int tp_strip_y(JTabbedPane *tabs) {
    if (tabs->placement == SwingConstants_BOTTOM) {
        return tabs->base.bounds.height - 1;
    } else {
        return 0;
    }
}

static void tp_layout(JComponent *component) {
    JTabbedPane *t = (JTabbedPane *)component;
    int w = component->bounds.width;
    int h = component->bounds.height;
    int y0;
    if (t->placement == SwingConstants_BOTTOM) {
        y0 = 1;
    } else {
        y0 = 2;
    }
    for (int i = 0; i < t->tabs.n; i++) {
        Tab *tab = tab_at(t, i);
        tab->comp->visible = (i == t->selected);
        tab->comp->bounds = rectangle_make(1, y0, nsw_max(0, w - 2), nsw_max(0, h - 3));
    }
    tp_compute_tabs(t);
}

static void tp_paint(JComponent *component, Graphics *g) {
    JTabbedPane *t = (JTabbedPane *)component;
    int w = component->bounds.width;
    int h = component->bounds.height;
    bool bottom = t->placement == SwingConstants_BOTTOM;
    const wchar_t *bx = nsw_box_chars(nsw_line_border_style());
    Graphics gb = *g;
    gb.fg = nsw_laf->border_fg;
    int box_y = 1; /* tabs on top: the box starts below them */
    if (bottom) {
        box_y = 0;
    }
    int box_height = h - 1;
    graphics_draw_box(&gb, 0, box_y, w, box_height, nsw_line_border_style());
    tp_compute_tabs(t);
    int sy = tp_strip_y(t);
    bool focus = jcomponent_has_focus(component);
    int edge; /* border line next to the tabs */
    if (bottom) {
        edge = box_y + box_height - 1;
    } else {
        edge = box_y;
    }
    for (int i = 0; i < t->tabs.n; i++) {
        Tab *tab = tab_at(t, i);
        if (tab->x < 0 || tab->x >= w - 1) {
            continue;
        }
        Graphics gt = *g;
        bool sel = i == t->selected;
        if (sel) {
            gt.bg = nsw_laf->tab_sel_bg;
        } else {
            gt.bg = nsw_laf->tab_bg;
        }
        if (!tab->enabled) {
            gt.fg = nsw_disabled_foreground(gt.bg);
        } else if (sel) {
            gt.fg = nsw_laf->tab_sel_fg;
        } else {
            gt.fg = nsw_laf->tab_fg;
        }
        if (sel) {
            gt.style |= Font_BOLD;
        }
        if (sel && focus) {
            gt.bg = nsw_laf->focus_bg;
            gt.fg = nsw_laf->focus_fg;
            gt.style |= nsw_laf->focus_style;
        }
        if (sel && nsw_laf->tab_sel_bg == Color_DEFAULT && !focus) {
            gt.style |= Font_REVERSE;
        }
        int clipw = nsw_min(tab->w, w - 1 - tab->x);
        Graphics gc = gt;
        gc.clip.width = nsw_max(0, nsw_min(gc.clip.width, g->ox + tab->x + clipw - gc.clip.x));
        graphics_fill_rect(&gc, tab->x, sy, clipw, 1);
        nsw_draw_mnemonic_string(&gc, tab->title, tab->x + 1, sy, tab->mnemonic);
        if (sel && nsw_laf->unicode) { /* opens the border under the selected tab */
            Graphics ge = gb;
            if (tab->x - 1 >= 0) {
                wchar_t corner;
                if (tab->x - 1 == 0) {
                    corner = bx[1];
                } else if (bottom) {
                    corner = L'┐';
                } else {
                    corner = L'┘';
                }
                graphics_draw_char(&ge, corner, tab->x - 1, edge);
            }
            for (int x = tab->x; x < tab->x + clipw; x++) {
                graphics_draw_char(&ge, L' ', x, edge);
            }
            if (tab->x + tab->w < w - 1) {
                wchar_t corner = L'└';
                if (bottom) {
                    corner = L'┌';
                }
                graphics_draw_char(&ge, corner, tab->x + tab->w, edge);
            } else if (tab->x + tab->w == w - 1) {
                graphics_draw_char(&ge, bx[1], w - 1, edge);
            }
        }
    }
    Graphics ga = *g;
    ga.fg = nsw_laf->border_fg;
    if (t->first_visible > 0) {
        graphics_draw_char(&ga, nsw_glyph(L'◂', '<'), 0, sy);
    }
    Tab *last = tab_at(t, t->tabs.n - 1);
    if (last && last->x + last->w > w - 1) {
        graphics_draw_char(&ga, nsw_glyph(L'▸', '>'), w - 1, sy);
    }
}

static int tp_next_enabled(JTabbedPane *tabs, int from, int dir) {
    int n = tabs->tabs.n;
    for (int k = 1; k <= n; k++) {
        int i = ((from + dir * k) % n + n) % n;
        if (tab_at(tabs, i)->enabled) {
            return i;
        }
    }
    return from;
}

/* Alt+PgUp / Alt+PgDn anywhere inside a JTabbedPane: the previous / next tab. Called by the
 * event loop BEFORE the focused component sees the key (a table or a list would use PgUp/PgDn
 * themselves). It exists because the Linux console has no Ctrl+PgUp/PgDn. */
bool nsw_tabs_switch_key(JComponent *focused, KeyEvent *e) {
    bool alt = e->modifiers & InputEvent_ALT_DOWN_MASK;
    if (!alt || (e->key_code != VK_PAGE_UP && e->key_code != VK_PAGE_DOWN)) {
        return false;
    }
    for (JComponent *c = focused; c != NULL; c = c->parent) {
        if (nsw_instance_of(c, &jtabbedpane_class)) {
            JTabbedPane *tabs = (JTabbedPane *)c;
            if (tabs->tabs.n == 0) {
                return false;
            }
            int direction = 1;
            if (e->key_code == VK_PAGE_UP) {
                direction = -1;
            }
            bool focus_was_inside = focus_inside(c) && !jcomponent_has_focus(c);
            jtabbedpane_set_selected_index(tabs, tp_next_enabled(tabs, tabs->selected, direction));
            if (focus_was_inside) {
                jcomponent_request_focus(c);
            }
            e->consumed = true;
            return true;
        }
    }
    return false;
}

static void tp_key(JComponent *component, KeyEvent *e) {
    JTabbedPane *t = (JTabbedPane *)component;
    if (!t->tabs.n) {
        return;
    }
    bool ctrl = e->modifiers & InputEvent_CTRL_DOWN_MASK;
    /* Ctrl+PgUp/PgDn as in Swing (Alt+PgUp/PgDn: nsw_tabs_switch_key) */
    if (ctrl && (e->key_code == VK_PAGE_UP || e->key_code == VK_PAGE_DOWN)) {
        bool had = focus_inside(component) && !jcomponent_has_focus(component);
        int direction = 1;
        if (e->key_code == VK_PAGE_UP) {
            direction = -1;
        }
        jtabbedpane_set_selected_index(t, tp_next_enabled(t, t->selected, direction));
        if (had) {
            jcomponent_request_focus(component);
        }
        e->consumed = true;
        return;
    }
    if (!jcomponent_has_focus(component)) {
        return;
    }
    switch (e->key_code) {
        case VK_LEFT:
            jtabbedpane_set_selected_index(t, tp_next_enabled(t, t->selected, -1));
            break;
        case VK_RIGHT:
            jtabbedpane_set_selected_index(t, tp_next_enabled(t, t->selected, 1));
            break;
        case VK_HOME:
            jtabbedpane_set_selected_index(t, tp_next_enabled(t, -1, 1));
            break;
        case VK_END:
            jtabbedpane_set_selected_index(t, tp_next_enabled(t, t->tabs.n, -1));
            break;
        case VK_DOWN:
        case VK_UP: {
            if ((e->key_code == VK_DOWN) == (t->placement == SwingConstants_BOTTOM)) {
                return;
            }
            Tab *tab = tab_at(t, t->selected);
            JComponent *f;
            if (tab) {
                f = nsw_first_focusable(tab->comp);
            } else {
                f = NULL;
            }
            if (!f) {
                return;
            }
            nsw_set_focus(nsw_window_of(component), f);
            break;
        }
        default:
            return;
    }
    e->consumed = true;
}

static void tp_mouse(JComponent *component, MouseEvent *e) {
    JTabbedPane *t = (JTabbedPane *)component;
    if (e->y != tp_strip_y(t)) {
        return;
    }
    if (e->id == MouseEvent_MOUSE_PRESSED && e->button == 1) {
        if (e->x == 0 && t->first_visible > 0) {
            t->first_visible--; /* the left arrow */
            e->consumed = true;
            return;
        }
        Tab *last = tab_at(t, t->tabs.n - 1);
        bool right_arrow_shown = last != NULL && last->x + last->w > component->bounds.width - 1;
        if (e->x == component->bounds.width - 1 && right_arrow_shown) {
            /* the right arrow: only the next tab (not also the tab drawn under the arrow) */
            jtabbedpane_set_selected_index(t, tp_next_enabled(t, t->selected, 1));
            e->consumed = true;
            return;
        }
        for (int i = 0; i < t->tabs.n; i++) {
            Tab *tab = tab_at(t, i);
            if (tab->x >= 0 && e->x >= tab->x && e->x < tab->x + tab->w && tab->enabled) {
                jtabbedpane_set_selected_index(t, i);
                jcomponent_request_focus(component);
                break;
            }
        }
        e->consumed = true;
    } else if (e->id == MouseEvent_MOUSE_WHEEL) {
        jtabbedpane_set_selected_index(t, tp_next_enabled(t, t->selected, e->wheel_rotation));
        e->consumed = true;
    } else if (e->id == MouseEvent_MOUSE_MOVED) {
        for (int i = 0; i < t->tabs.n; i++) {
            Tab *tab = tab_at(t, i);
            if (tab->x >= 0 && e->x >= tab->x && e->x < tab->x + tab->w && tab->tip) {
                free(component->tooltip);
                component->tooltip = nsw_strdup(tab->tip);
                return;
            }
        }
    }
}

static bool tp_mnemonic(JComponent *component, wchar_t ch) {
    JTabbedPane *t = (JTabbedPane *)component;
    for (int i = 0; i < t->tabs.n; i++) {
        Tab *tab = tab_at(t, i);
        if (tab->mnemonic && tab->enabled && towupper(tab->mnemonic) == towupper(ch)) {
            jtabbedpane_set_selected_index(t, i);
            jcomponent_request_focus(component);
            return true;
        }
    }
    return false;
}

static void tab_free(Tab *tab) {
    free(tab->title);
    free(tab->tip);
    free(tab);
}
static void tp_destroy(JComponent *component) {
    JTabbedPane *t = (JTabbedPane *)component;
    for (int i = 0; i < t->tabs.n; i++) {
        tab_free(tab_at(t, i));
    }
    nsw_list_clear(&t->tabs);
    free(t->tabs.items);
    nsw_list_free_all(&t->change_l);
}

static const ComponentClass jtabbedpane_class = {
    .name = "JTabbedPane",
    .super = &nsw_jcomponent_class,
    .paint = tp_paint,
    .preferred_size = tp_pref,
    .maximum_size = tp_max,
    .process_key = tp_key,
    .process_mouse = tp_mouse,
    .do_layout = tp_layout,
    .destroy = tp_destroy,
    .mnemonic_match = tp_mnemonic,
};

JTabbedPane *jtabbedpane_new_placement(int placement) {
    JTabbedPane *tabs = nsw_new_component(sizeof(JTabbedPane), &jtabbedpane_class);
    tabs->base.focusable = true;
    if (placement == SwingConstants_BOTTOM) {
        tabs->placement = SwingConstants_BOTTOM;
    } else {
        tabs->placement = SwingConstants_TOP;
    }
    tabs->selected = -1;
    return tabs;
}
JTabbedPane *jtabbedpane_new(void) {
    return jtabbedpane_new_placement(SwingConstants_TOP);
}

void jtabbedpane_insert_tab(JTabbedPane *t,
                            const char *title,
                            void *comp,
                            const char *tip,
                            int index) {
    as_tp(t);
    JComponent *component = nsw_c(comp);
    Tab *tab = calloc(1, sizeof *tab);
    if (!tab) {
        nsw_fatal("out of memory");
    }
    tab->title = nsw_strdup(nsw_str_or(title, ""));
    if (tip) {
        tab->tip = nsw_strdup(tip);
    } else {
        tab->tip = NULL;
    }
    tab->comp = component;
    tab->enabled = true;
    if (index < 0 || index > t->tabs.n) {
        index = t->tabs.n;
    }
    nsw_list_insert(&t->tabs, index, tab);
    jcontainer_add(t, component);
    if (t->selected < 0) {
        t->selected = 0;
        fire_changes(&t->change_l, t);
    } else if (index <= t->selected) {
        t->selected++;
    }
    jcomponent_revalidate(t);
}
void jtabbedpane_add_tab(JTabbedPane *tabs, const char *title, void *comp) {
    jtabbedpane_insert_tab(tabs, title, comp, NULL, -1);
}
void jtabbedpane_add_tab_tip(JTabbedPane *tabs, const char *title, void *comp, const char *tip) {
    jtabbedpane_insert_tab(tabs, title, comp, tip, -1);
}

void jtabbedpane_remove_tab_at(JTabbedPane *t, int index) {
    Tab *tab = tab_at(as_tp(t), index);
    if (!tab) {
        return;
    }
    nsw_list_remove(&t->tabs, tab);
    JComponent *component = tab->comp;
    tab_free(tab);
    jcontainer_remove(t, component);
    jcomponent_destroy(component);
    int old = t->selected;
    if (t->selected >= t->tabs.n) {
        t->selected = t->tabs.n - 1;
    } else if (index < t->selected) {
        t->selected--;
    }
    if (old != t->selected || index == old) {
        fire_changes(&t->change_l, t);
    }
    jcomponent_revalidate(t);
}
int jtabbedpane_get_tab_count(JTabbedPane *tabs) {
    return as_tp(tabs)->tabs.n;
}
int jtabbedpane_get_selected_index(JTabbedPane *tabs) {
    return as_tp(tabs)->selected;
}
void jtabbedpane_set_selected_index(JTabbedPane *tabs, int index) {
    as_tp(tabs);
    if (index < 0 || index >= tabs->tabs.n || index == tabs->selected) {
        return;
    }
    Tab *old = tab_at(tabs, tabs->selected);
    if (old && focus_inside(old->comp)) {
        jcomponent_request_focus(tabs);
    }
    tabs->selected = index;
    tp_layout(&tabs->base);
    fire_changes(&tabs->change_l, tabs);
    nsw_invalidate();
}
JComponent *jtabbedpane_get_selected_component(JTabbedPane *tabs) {
    Tab *tab = tab_at(as_tp(tabs), tabs->selected);
    if (tab) {
        return tab->comp;
    } else {
        return NULL;
    }
}
JComponent *jtabbedpane_get_component_at(JTabbedPane *tabs, int i) {
    Tab *tab = tab_at(as_tp(tabs), i);
    if (tab) {
        return tab->comp;
    } else {
        return NULL;
    }
}
int jtabbedpane_index_of_component(JTabbedPane *tabs, void *comp) {
    as_tp(tabs);
    for (int i = 0; i < tabs->tabs.n; i++) {
        if (tab_at(tabs, i)->comp == comp) {
            return i;
        }
    }
    return -1;
}
void jtabbedpane_set_title_at(JTabbedPane *tabs, int i, const char *title) {
    Tab *tab = tab_at(as_tp(tabs), i);
    if (!tab) {
        return;
    }
    nsw_set_string(&tab->title, nsw_str_or(title, ""));
    jcomponent_revalidate(tabs);
}
const char *jtabbedpane_get_title_at(JTabbedPane *tabs, int i) {
    Tab *tab = tab_at(as_tp(tabs), i);
    if (tab) {
        return tab->title;
    } else {
        return NULL;
    }
}
void jtabbedpane_set_enabled_at(JTabbedPane *tabs, int i, bool en) {
    Tab *tab = tab_at(as_tp(tabs), i);
    if (tab) {
        tab->enabled = en;
    }
    nsw_request_repaint();
}
void jtabbedpane_set_mnemonic_at(JTabbedPane *tabs, int i, wchar_t key) {
    Tab *tab = tab_at(as_tp(tabs), i);
    if (tab) {
        tab->mnemonic = key;
    }
    nsw_request_repaint();
}
void jtabbedpane_add_change_listener(JTabbedPane *tabs, ChangeListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&as_tp(tabs)->change_l, &r);
}

/* ======================================================================
 *  JSplitPane
 * ====================================================================== */
struct JSplitPane {
    JComponent base;
    int orientation;
    JComponent *left;
    JComponent *right;
    int loc;
    int last_size;
    double prop;
    double weight;
    bool keyboard_mode;
    bool dragging;
    NswList change_l;
};
static const ComponentClass jsplitpane_class;
static JSplitPane *as_sp(JSplitPane *split) {
    return nsw_cast(split, &jsplitpane_class);
}
static bool sp_horiz(JSplitPane *split) {
    return split->orientation == JSplitPane_HORIZONTAL_SPLIT;
}
static int sp_size(JSplitPane *split) {
    if (sp_horiz(split)) {
        return split->base.bounds.width;
    } else {
        return split->base.bounds.height;
    }
}

static Dimension sp_pref(JComponent *component) {
    JSplitPane *split = (JSplitPane *)component;
    Dimension size;
    if (split->left) {
        size = jcomponent_get_preferred_size(split->left);
    } else {
        size = dimension_make(0, 0);
    }
    Dimension b;
    if (split->right) {
        b = jcomponent_get_preferred_size(split->right);
    } else {
        b = dimension_make(0, 0);
    }
    if (sp_horiz(split)) {
        return dimension_make(size.width + b.width + 1, nsw_max(size.height, b.height));
    }
    return dimension_make(nsw_max(size.width, b.width), size.height + b.height + 1);
}
static Dimension sp_max(JComponent *component) {
    (void)component;
    return dimension_make(NSW_INFINITE, NSW_INFINITE);
}

static void sp_clamp(JSplitPane *split) {
    int size = sp_size(split);
    split->loc = nsw_max(0, nsw_min(split->loc, size - 1));
}

static void sp_layout(JComponent *component) {
    JSplitPane *s = (JSplitPane *)component;
    Insets insets = jcontainer_get_insets(component);
    int size = sp_size(s);
    if (size <= 0) {
        return;
    }
    if (s->loc < 0) {
        if (s->prop >= 0) {
            s->loc = (int)(s->prop * (size - 1) + 0.5);
        } else if (s->left) {
            Dimension d = jcomponent_get_preferred_size(s->left);
            if (sp_horiz(s)) {
                s->loc = d.width + insets.left;
            } else {
                s->loc = d.height + insets.top;
            }
        } else {
            s->loc = size / 2;
        }
        s->last_size = size;
    } else if (s->last_size && size != s->last_size) {
        if (s->prop >= 0) {
            s->loc = (int)(s->prop * (size - 1) + 0.5);
        } else {
            double rounding = -0.5;
            if (size > s->last_size) {
                rounding = 0.5;
            }
            s->loc += (int)((size - s->last_size) * s->weight + rounding);
        }
        s->last_size = size;
    }
    if (!s->last_size) {
        s->last_size = size;
    }
    sp_clamp(s);
    int w = component->bounds.width;
    int h = component->bounds.height;
    if (sp_horiz(s)) {
        if (s->left) {
            s->left->bounds = rectangle_make(insets.left,
                                             insets.top,
                                             nsw_max(0, s->loc - insets.left),
                                             h - insets.top - insets.bottom);
        }
        if (s->right) {
            s->right->bounds = rectangle_make(s->loc + 1,
                                              insets.top,
                                              nsw_max(0, w - insets.right - s->loc - 1),
                                              h - insets.top - insets.bottom);
        }
    } else {
        if (s->left) {
            s->left->bounds = rectangle_make(insets.left,
                                             insets.top,
                                             w - insets.left - insets.right,
                                             nsw_max(0, s->loc - insets.top));
        }
        if (s->right) {
            s->right->bounds = rectangle_make(insets.left,
                                              s->loc + 1,
                                              w - insets.left - insets.right,
                                              nsw_max(0, h - insets.bottom - s->loc - 1));
        }
    }
}

static void sp_paint(JComponent *component, Graphics *g) {
    JSplitPane *s = (JSplitPane *)component;
    Graphics gd = *g;
    gd.fg = nsw_laf->border_fg;
    if (s->keyboard_mode || s->dragging) {
        gd.bg = nsw_laf->focus_bg;
        gd.fg = nsw_laf->focus_fg;
        gd.style |= nsw_laf->focus_style | Font_BOLD;
    }
    if (sp_horiz(s)) {
        int h = component->bounds.height;
        for (int y = 0; y < h; y++) {
            graphics_draw_char(&gd, nsw_glyph(L'│', '|'), s->loc, y);
        }
        if (h > 2) {
            graphics_draw_char(&gd, nsw_glyph(L'┃', '#'), s->loc, h / 2);
        }
    } else {
        int w = component->bounds.width;
        for (int x = 0; x < w; x++) {
            graphics_draw_char(&gd, nsw_glyph(L'─', '-'), x, s->loc);
        }
        if (w > 2) {
            graphics_draw_char(&gd, nsw_glyph(L'━', '#'), w / 2, s->loc);
        }
    }
}

static void sp_set_loc(JSplitPane *split, int loc) {
    split->loc = loc;
    split->prop = -1;
    sp_clamp(split);
    split->last_size = sp_size(split);
    fire_changes(&split->change_l, split);
    nsw_invalidate();
}

static void sp_exit_keyboard(JSplitPane *split) {
    if (!split->keyboard_mode) {
        return;
    }
    split->keyboard_mode = false;
    split->base.focusable = false;
    JComponent *component;
    if (split->left) {
        component = nsw_first_focusable(split->left);
    } else {
        component = NULL;
    }
    if (!component && split->right) {
        component = nsw_first_focusable(split->right);
    }
    if (component) {
        nsw_set_focus(nsw_window_of(&split->base), component);
    }
    nsw_request_repaint();
}

static void sp_key(JComponent *component, KeyEvent *e) {
    JSplitPane *split = (JSplitPane *)component;
    if (e->key_code == VK_F8 && !e->modifiers) {
        if (split->keyboard_mode) {
            sp_exit_keyboard(split);
            e->consumed = true;
            return;
        }
        /* only the innermost split pane containing the focus reacts */
        split->keyboard_mode = true;
        component->focusable = true;
        nsw_set_focus(nsw_window_of(component), component);
        e->consumed = true;
        return;
    }
    if (!split->keyboard_mode) {
        return;
    }
    int step;
    if (e->modifiers & InputEvent_SHIFT_DOWN_MASK) {
        step = 5;
    } else {
        step = 1;
    }
    switch (e->key_code) {
        case VK_LEFT:
        case VK_UP:
            sp_set_loc(split, split->loc - step);
            break;
        case VK_RIGHT:
        case VK_DOWN:
            sp_set_loc(split, split->loc + step);
            break;
        case VK_HOME:
            sp_set_loc(split, 0);
            break;
        case VK_END:
            sp_set_loc(split, sp_size(split) - 1);
            break;
        case VK_ENTER:
        case VK_ESCAPE:
        case VK_TAB:
            sp_exit_keyboard(split);
            break;
        default:
            return;
    }
    e->consumed = true;
}

static void sp_focus(JComponent *component, bool gained) {
    JSplitPane *split = (JSplitPane *)component;
    if (!gained && split->keyboard_mode) {
        split->keyboard_mode = false;
        component->focusable = false;
    }
}

static void sp_mouse(JComponent *component, MouseEvent *e) {
    JSplitPane *split = (JSplitPane *)component;
    int p;
    if (sp_horiz(split)) {
        p = e->x;
    } else {
        p = e->y;
    }
    if (e->id == MouseEvent_MOUSE_PRESSED && e->button == 1 && p == split->loc) {
        split->dragging = true;
        nsw_mouse_capture = component;
        e->consumed = true;
    } else if (e->id == MouseEvent_MOUSE_DRAGGED && split->dragging) {
        sp_set_loc(split, p);
        e->consumed = true;
    } else if (e->id == MouseEvent_MOUSE_RELEASED && split->dragging) {
        split->dragging = false;
        e->consumed = true;
        nsw_request_repaint();
    }
}

static void sp_destroy(JComponent *component) {
    nsw_list_free_all(&((JSplitPane *)component)->change_l);
}

static const ComponentClass jsplitpane_class = {
    .name = "JSplitPane",
    .super = &nsw_jcomponent_class,
    .paint = sp_paint,
    .preferred_size = sp_pref,
    .maximum_size = sp_max,
    .process_key = sp_key,
    .process_mouse = sp_mouse,
    .focus_changed = sp_focus,
    .do_layout = sp_layout,
    .destroy = sp_destroy,
};

JSplitPane *jsplitpane_new(int orientation, void *a, void *b) {
    JSplitPane *split = nsw_new_component(sizeof(JSplitPane), &jsplitpane_class);
    split->orientation = orientation;
    split->loc = -1;
    split->prop = -1;
    if (a) {
        jsplitpane_set_left_component(split, a);
    }
    if (b) {
        jsplitpane_set_right_component(split, b);
    }
    return split;
}
void jsplitpane_set_left_component(JSplitPane *split, void *c) {
    as_sp(split);
    if (split->left) {
        jcontainer_remove(split, split->left);
        jcomponent_destroy(split->left);
    }
    if (c) {
        split->left = nsw_c(c);
    } else {
        split->left = NULL;
    }
    if (split->left) {
        jcontainer_add(split, split->left);
    }
    jcomponent_revalidate(split);
}
void jsplitpane_set_right_component(JSplitPane *split, void *c) {
    as_sp(split);
    if (split->right) {
        jcontainer_remove(split, split->right);
        jcomponent_destroy(split->right);
    }
    if (c) {
        split->right = nsw_c(c);
    } else {
        split->right = NULL;
    }
    if (split->right) {
        jcontainer_add(split, split->right);
    }
    jcomponent_revalidate(split);
}
void jsplitpane_set_divider_location(JSplitPane *split, int loc) {
    as_sp(split);
    split->prop = -1;
    split->loc = loc;
    split->last_size = 0;
    if (sp_size(split) > 0) {
        sp_clamp(split);
        split->last_size = sp_size(split);
    }
    fire_changes(&split->change_l, split);
    nsw_invalidate();
}
void jsplitpane_set_divider_location_proportional(JSplitPane *split, double p) {
    as_sp(split);
    if (p < 0) {
        split->prop = 0;
    } else if (p > 1) {
        split->prop = 1;
    } else {
        split->prop = p;
    }
    split->loc = -1;
    nsw_invalidate();
}
int jsplitpane_get_divider_location(JSplitPane *split) {
    return as_sp(split)->loc;
}
void jsplitpane_set_resize_weight(JSplitPane *split, double w) {
    if (w < 0) {
        as_sp(split)->weight = 0;
    } else if (w > 1) {
        as_sp(split)->weight = 1;
    } else {
        as_sp(split)->weight = w;
    }
}
void jsplitpane_set_orientation(JSplitPane *split, int o) {
    as_sp(split)->orientation = o;
    split->loc = -1;
    jcomponent_revalidate(split);
}
void jsplitpane_add_change_listener(JSplitPane *split, ChangeListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&as_sp(split)->change_l, &r);
}

/* ======================================================================
 *  JToolBar
 * ====================================================================== */
typedef struct ToolBarImpl {
    JComponent base;
    int orientation;
} ToolBarImpl;
static const ComponentClass jtoolbar_class = {
    .name = "JToolBar",
    .super = &nsw_jpanel_class,
};

JToolBar *jtoolbar_new_orientation(int orientation) {
    ToolBarImpl *toolbar = nsw_new_component(sizeof(ToolBarImpl), &jtoolbar_class);
    toolbar->orientation = orientation;
    toolbar->base.opaque = true;
    toolbar->base.bg = nsw_laf->menu_bg;
    toolbar->base.fg = nsw_laf->menu_fg;
    int axis = BoxLayout_X_AXIS;
    if (orientation == SwingConstants_VERTICAL) {
        axis = BoxLayout_Y_AXIS;
    }
    jcontainer_set_layout(toolbar, boxlayout_new(toolbar, axis));
    toolbar->base.align_x = 0;
    return &toolbar->base;
}
JToolBar *jtoolbar_new(void) {
    return jtoolbar_new_orientation(SwingConstants_HORIZONTAL);
}
JButton *jtoolbar_add_action(JToolBar *t, Action *action) {
    nsw_cast(t, &jtoolbar_class);
    JButton *b = jbutton_new_action(action);
    JComponent *component = nsw_c(b);
    if (action && action->tooltip && !component->tooltip) {
        component->tooltip = nsw_strdup(action->tooltip);
    }
    jcontainer_add(t, b);
    return b;
}
void jtoolbar_add_separator(JToolBar *t) {
    ToolBarImpl *toolbar = nsw_cast(t, &jtoolbar_class);
    if (toolbar->orientation == SwingConstants_VERTICAL) {
        jcontainer_add(t, box_create_vertical_strut(0));
        jcontainer_add(t, jseparator_new_orientation(SwingConstants_HORIZONTAL));
        jcontainer_add(t, box_create_vertical_strut(0));
    } else {
        jcontainer_add(t, box_create_horizontal_strut(1));
        jcontainer_add(t, jseparator_new_orientation(SwingConstants_VERTICAL));
        jcontainer_add(t, box_create_horizontal_strut(1));
    }
}

/* ======================================================================
 *  JDesktopPane / JInternalFrame
 * ====================================================================== */
struct JInternalFrame {
    JComponent base;
    char *title;
    JComponent *content;
    bool resizable;
    bool closable;
    bool maximizable;
    bool maximized;
    bool packed;
    Rectangle normal;
    int drag_mode; /* 0 none, 1 move, 2 resize */
    int dx;
    int dy;
    long last_click;
};
static const ComponentClass jinternalframe_class;
static const ComponentClass jdesktoppane_class;
static JInternalFrame *as_if(JInternalFrame *frame) {
    return nsw_cast(frame, &jinternalframe_class);
}

static JInternalFrame *top_frame(JComponent *component) {
    for (int i = component->nchildren - 1; i >= 0; i--) {
        if (nsw_instance_of(component->children[i], &jinternalframe_class) &&
            component->children[i]->visible) {
            return (JInternalFrame *)component->children[i];
        }
    }
    return NULL;
}

static void raise_frame(JInternalFrame *frame) {
    JComponent *component = frame->base.parent;
    if (!component) {
        return;
    }
    int i;
    for (i = 0; i < component->nchildren && component->children[i] != &frame->base; i++) {
    }
    if (i >= component->nchildren - 1) {
        return;
    }
    memmove(&component->children[i],
            &component->children[i + 1],
            (size_t)(component->nchildren - 1 - i) * sizeof(JComponent *));
    component->children[component->nchildren - 1] = &frame->base;
    nsw_request_repaint();
}

static void if_select(JInternalFrame *frame) {
    raise_frame(frame);
    if (!focus_inside(&frame->base)) {
        JComponent *component = nsw_first_focusable(frame->content);
        if (component) {
            nsw_set_focus(nsw_window_of(&frame->base), component);
        }
    }
}

static Dimension if_pref(JComponent *component) {
    JInternalFrame *frame = (JInternalFrame *)component;
    Dimension size = jcomponent_get_preferred_size(frame->content);
    int tw = str_width(frame->title) + 12;
    return dimension_make(nsw_max(size.width + 2, tw), size.height + 2);
}
static void if_layout(JComponent *component) {
    JInternalFrame *frame = (JInternalFrame *)component;
    frame->content->bounds = rectangle_make(1,
                                            1,
                                            nsw_max(0, component->bounds.width - 2),
                                            nsw_max(0, component->bounds.height - 2));
}

static int if_close_x(JInternalFrame *frame) {
    if (frame->closable) {
        return frame->base.bounds.width - 5;
    } else {
        return -10;
    }
}
static int if_max_x(JInternalFrame *frame) {
    if (frame->maximizable) {
        if (frame->closable) {
            return frame->base.bounds.width - 9; /* room for "[□][×]" */
        }
        return frame->base.bounds.width - 5; /* room for "[□]" */
    } else {
        return -10;
    }
}

static void if_paint(JComponent *component, Graphics *g) {
    JInternalFrame *frame = (JInternalFrame *)component;
    JComponent *d = component->parent;
    bool sel = d && top_frame(d) == frame;
    int w = component->bounds.width;
    int h = component->bounds.height;
    Graphics gb = *g;
    if (sel) {
        gb.fg = nsw_laf->title_fg;
    } else {
        gb.fg = nsw_laf->border_fg;
    }
    int border_style = BorderStyle_ASCII;
    if (nsw_laf->unicode && sel) {
        border_style = BorderStyle_DOUBLE; /* the selected frame stands out */
    } else if (nsw_laf->unicode) {
        border_style = BorderStyle_SINGLE;
    }
    graphics_draw_box(&gb, 0, 0, w, h, border_style);
    Graphics gt = gb;
    if (sel) {
        gt.style |= nsw_laf->title_style | Font_BOLD;
    }
    char buf[512];
    snprintf(buf, sizeof buf, " %s ", nsw_str_or(frame->title, ""));
    Graphics gc = gt;
    int limit; /* the title must not cover the buttons */
    if (frame->maximizable) {
        limit = if_max_x(frame) - 1;
    } else if (frame->closable) {
        limit = if_close_x(frame) - 1;
    } else {
        limit = w - 2;
    }
    gc.clip.width = nsw_max(0, nsw_min(gc.clip.width, g->ox + limit - gc.clip.x));
    graphics_draw_string(&gc, buf, 2, 0);
    Graphics gbtn = gb;
    if (frame->maximizable) {
        const char *button = nsw_glyph_str("[□]", "[^]"); /* maximize */
        if (frame->maximized) {
            button = nsw_glyph_str("[❐]", "[r]"); /* restore */
        }
        graphics_draw_string(&gbtn, button, if_max_x(frame), 0);
    }
    if (frame->closable) {
        graphics_draw_string(&gbtn, nsw_glyph_str("[×]", "[x]"), if_close_x(frame), 0);
    }
    if (frame->resizable && !frame->maximized) {
        graphics_draw_char(&gb, nsw_glyph(L'◢', '/'), w - 1, h - 1);
    }
}

/* Internal frames waiting to be closed. Closing is deferred (invokeLater) so that a frame is
 * not destroyed in the middle of its own event. A frame is queued only once (two clicks on
 * [x] in the same burst), and a frame destroyed in another way leaves the queue (see
 * if_destroy), so the deferred task never touches freed memory. */
static NswList g_frames_to_close;

static void close_pending_frames(void *unused) {
    (void)unused;
    while (g_frames_to_close.n > 0) {
        JInternalFrame *frame = g_frames_to_close.items[0];
        nsw_list_remove(&g_frames_to_close, frame);
        jinternalframe_dispose(frame);
    }
    nsw_list_clear(&g_frames_to_close); /* frees the array of the list */
}

static void request_close(JInternalFrame *frame) {
    if (nsw_list_index(&g_frames_to_close, frame) >= 0) {
        return; /* already waiting */
    }
    nsw_list_add(&g_frames_to_close, frame);
    swingutilities_invoke_later(close_pending_frames, NULL);
}

static void if_mouse(JComponent *component, MouseEvent *e) {
    JInternalFrame *frame = (JInternalFrame *)component;
    JComponent *d = component->parent;
    if (e->id == MouseEvent_MOUSE_PRESSED && e->button == 1) {
        if_select(frame);
        e->consumed = true;
        if (e->y == 0) {
            if (e->x >= if_close_x(frame) && e->x < if_close_x(frame) + 3) {
                request_close(frame);
                return;
            }
            if (e->x >= if_max_x(frame) && e->x < if_max_x(frame) + 3) {
                jinternalframe_set_maximum(frame, !frame->maximized);
                return;
            }
            long now = nsw_now_ms();
            if (frame->maximizable && now - frame->last_click < 400) {
                jinternalframe_set_maximum(frame, !frame->maximized);
                frame->last_click = 0;
                return;
            }
            frame->last_click = now;
            if (!frame->maximized) {
                frame->drag_mode = 1;
                frame->dx = e->x;
                frame->dy = e->y;
                nsw_mouse_capture = component;
            }
        } else if (frame->resizable && !frame->maximized && e->x >= component->bounds.width - 2 &&
                   e->y >= component->bounds.height - 1) {
            frame->drag_mode = 2;
            nsw_mouse_capture = component;
        }
    } else if (e->id == MouseEvent_MOUSE_DRAGGED && frame->drag_mode && d) {
        Point dp = nsw_abs_location(d);
        int ax = e->x_on_screen - dp.x;
        int ay = e->y_on_screen - dp.y;
        if (frame->drag_mode == 1) {
            int nx = ax - frame->dx;
            int ny = ay - frame->dy;
            nx = nsw_max(-component->bounds.width + 4, nsw_min(nx, d->bounds.width - 4));
            ny = nsw_max(0, nsw_min(ny, d->bounds.height - 1));
            component->bounds.x = nx;
            component->bounds.y = ny;
        } else {
            Dimension size = dimension_make(nsw_max(12, str_width(frame->title) / 2 + 10), 3);
            component->bounds.width = nsw_max(size.width, ax - component->bounds.x + 1);
            component->bounds.height = nsw_max(size.height, ay - component->bounds.y + 1);
        }
        e->consumed = true;
        nsw_invalidate();
    } else if (e->id == MouseEvent_MOUSE_RELEASED) {
        frame->drag_mode = 0;
    }
}

static void if_destroy(JComponent *component) {
    nsw_list_remove(&g_frames_to_close, component); /* destroyed before its deferred close */
    free(((JInternalFrame *)component)->title);
}

static const ComponentClass jinternalframe_class = {
    .name = "JInternalFrame",
    .super = &nsw_jcomponent_class,
    .paint = if_paint,
    .preferred_size = if_pref,
    .process_mouse = if_mouse,
    .do_layout = if_layout,
    .destroy = if_destroy,
};

JInternalFrame *
jinternalframe_new(const char *title, bool resizable, bool closable, bool maximizable) {
    JInternalFrame *frame = nsw_new_component(sizeof(JInternalFrame), &jinternalframe_class);
    frame->base.opaque = true;
    frame->title = nsw_strdup(nsw_str_or(title, ""));
    frame->resizable = resizable;
    frame->closable = closable;
    frame->maximizable = maximizable;
    frame->content = jpanel_new_layout(borderlayout_new());
    jcontainer_add(frame, frame->content);
    return frame;
}
void jinternalframe_set_title(JInternalFrame *frame, const char *t) {
    as_if(frame);
    nsw_set_string(&frame->title, nsw_str_or(t, ""));
    nsw_request_repaint();
}
JPanel *jinternalframe_get_content_pane(JInternalFrame *frame) {
    return as_if(frame)->content;
}
void jinternalframe_add(JInternalFrame *frame, void *c) {
    jcontainer_add(as_if(frame)->content, c);
}
void jinternalframe_add_with_constraints(JInternalFrame *frame, void *c, const void *k) {
    jcontainer_add_with_constraints(as_if(frame)->content, c, k);
}
void jinternalframe_pack(JInternalFrame *frame) {
    as_if(frame);
    Dimension size = if_pref(&frame->base);
    frame->base.bounds.width = size.width;
    frame->base.bounds.height = size.height;
    frame->packed = true;
    nsw_invalidate();
}
void jinternalframe_set_selected(JInternalFrame *frame, bool s) {
    if (s) {
        if_select(as_if(frame));
    }
}
void jinternalframe_set_maximum(JInternalFrame *frame, bool m) {
    as_if(frame);
    if (m == frame->maximized || (m && !frame->maximizable)) {
        return;
    }
    if (m) {
        frame->normal = frame->base.bounds;
    } else {
        frame->base.bounds = frame->normal;
    }
    frame->maximized = m;
    nsw_invalidate();
}
void jinternalframe_dispose(JInternalFrame *frame) {
    as_if(frame);
    JComponent *component = frame->base.parent;
    if (component) {
        jcontainer_remove(component, frame);
    }
    jcomponent_destroy(frame);
    if (component) {
        JInternalFrame *t = top_frame(component);
        if (t) {
            if_select(t);
        } else {
            NswWindow *window = nsw_window_of(component);
            if (window) {
                nsw_focus_traverse(window, NULL, 1);
            }
        }
    }
    nsw_invalidate();
}

/* -------- JDesktopPane -------- */
static Dimension dp_pref(JComponent *component) {
    (void)component;
    return dimension_make(40, 12);
}
static Dimension dp_max(JComponent *component) {
    (void)component;
    return dimension_make(NSW_INFINITE, NSW_INFINITE);
}
static void dp_layout(JComponent *component) {
    int cascade = 0;
    for (int i = 0; i < component->nchildren; i++) {
        JComponent *ch = component->children[i];
        if (nsw_instance_of(ch, &jinternalframe_class)) {
            JInternalFrame *frame = (JInternalFrame *)ch;
            if (frame->maximized) {
                ch->bounds =
                    rectangle_make(0, 0, component->bounds.width, component->bounds.height);
                continue;
            }
            if (ch->bounds.width <= 0 || ch->bounds.height <= 0) {
                Dimension size = if_pref(ch);
                ch->bounds =
                    rectangle_make((cascade * 3) % nsw_max(1, component->bounds.width - 10),
                                   cascade % nsw_max(1, component->bounds.height - 4),
                                   size.width,
                                   size.height);
            }
            cascade++;
        } else if (ch->bounds.width <= 0) {
            Dimension size = jcomponent_get_preferred_size(ch);
            ch->bounds.width = size.width;
            ch->bounds.height = size.height;
        }
    }
    /* the frame containing the focus comes to the front (keyboard selection) */
    NswWindow *window = nsw_window_of(component);
    if (window && window->focus_owner && nsw_is_ancestor(component, window->focus_owner)) {
        JComponent *p = window->focus_owner;
        while (p && p->parent != component) {
            p = p->parent;
        }
        if (p && nsw_instance_of(p, &jinternalframe_class) &&
            component->children[component->nchildren - 1] != p) {
            raise_frame((JInternalFrame *)p);
        }
    }
}
static void dp_key(JComponent *component, KeyEvent *e) {
    bool ctrl = e->modifiers & InputEvent_CTRL_DOWN_MASK;
    if (!ctrl) {
        return;
    }
    JInternalFrame *t = top_frame(component);
    if (!t) {
        return;
    }
    if (e->key_code == VK_F6) { /* Ctrl+F6: next frame */
        JComponent *first = NULL;
        for (int i = 0; i < component->nchildren; i++) {
            if (nsw_instance_of(component->children[i], &jinternalframe_class) &&
                component->children[i]->visible) {
                first = component->children[i];
                break;
            }
        }
        if (first && first != &t->base) {
            JComponent *fc = nsw_first_focusable(((JInternalFrame *)first)->content);
            raise_frame((JInternalFrame *)first);
            if (fc) {
                nsw_set_focus(nsw_window_of(component), fc);
            }
        }
        e->consumed = true;
    } else if (e->key_code == VK_F4 && t->closable) { /* Ctrl+F4: close */
        request_close(t);
        e->consumed = true;
    } else if (e->key_code == VK_F10 && t->maximizable) { /* Ctrl+F10: maximize */
        jinternalframe_set_maximum(t, !t->maximized);
        e->consumed = true;
    }
}
static void dp_paint(JComponent *component, Graphics *g) {
    Graphics gb = *g;
    gb.bg = nsw_laf->desktop_pane_bg;
    graphics_fill_rect(&gb, 0, 0, component->bounds.width, component->bounds.height);
}
static const ComponentClass jdesktoppane_class = {
    .name = "JDesktopPane",
    .super = &nsw_jcomponent_class,
    .paint = dp_paint,
    .preferred_size = dp_pref,
    .maximum_size = dp_max,
    .process_key = dp_key,
    .do_layout = dp_layout,
};
JDesktopPane *jdesktoppane_new(void) {
    JComponent *component = nsw_new_component(sizeof(JComponent), &jdesktoppane_class);
    component->opaque = true;
    return component;
}
int jdesktoppane_get_frame_count(JDesktopPane *d) {
    JComponent *component = nsw_cast(d, &jdesktoppane_class);
    int n = 0;
    for (int i = 0; i < component->nchildren; i++) {
        if (nsw_instance_of(component->children[i], &jinternalframe_class)) {
            n++;
        }
    }
    return n;
}
JInternalFrame *jdesktoppane_get_selected_frame(JDesktopPane *d) {
    return top_frame(nsw_cast(d, &jdesktoppane_class));
}
