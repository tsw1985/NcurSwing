/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* JFrame: top-level window with content pane, title and close button. */
#include "nsw_internal.h"

/* Every window that exists (shown or hidden). The window stack in events.c only holds the
 * visible ones; this list lets nsw_windows_forget reach the hidden ones too. */
static NswList g_all_windows;

/* ---------------- FrameBorder (decoration) ---------------- */
static Insets frame_border_insets(Border *border, JComponent *component) {
    (void)border;
    (void)component;
    return insets_make(1, 1, 1, 1);
}

static void
frame_border_paint(Border *border, JComponent *component, Graphics *g, int x, int y, int w, int h) {
    (void)border;
    NswWindow *win = (NswWindow *)component;
    bool active = (nsw_top_window() == win);
    if (active) {
        g->fg = nsw_laf->title_fg;
    } else {
        g->fg = nsw_laf->border_fg;
    }
    if (active) {
        g->style = Font_BOLD;
    } else {
        g->style = 0;
    }
    if (active) {
        graphics_draw_box(g, x, y, w, h, BorderStyle_DOUBLE); /* the active window stands out */
    } else {
        graphics_draw_box(g, x, y, w, h, BorderStyle_SINGLE);
    }
    /* close button [x] */
    if (w >= 8) {
        g->style = 0;
        graphics_draw_string(g, "[", x + w - 5, y);
        if (active) {
            g->fg = Color_BRIGHT_RED;
        } else {
            g->fg = nsw_laf->border_fg;
        }
        if (nsw_laf->background == Color_DEFAULT) {
            g->fg = nsw_laf->title_fg;
        }
        graphics_draw_char(g, nsw_glyph(L'×', L'x'), x + w - 4, y);
        if (active) {
            g->fg = nsw_laf->title_fg;
        } else {
            g->fg = nsw_laf->border_fg;
        }
        graphics_draw_string(g, "]", x + w - 3, y);
    }
    if (win->title && *win->title) {
        int maxw = w - 10;
        if (maxw > 2) {
            int n;
            wchar_t *t = nsw_utf8_to_wcs(win->title, &n);
            while (n > 0 && nsw_wcs_width(t, n) > maxw - 2) {
                n--;
            }
            int tw = nsw_wcs_width(t, n);
            int tx = x + (w - tw - 2) / 2;
            g->fg = nsw_laf->title_fg;
            g->style = nsw_laf->title_style;
            if (!active) {
                g->style |= Font_DIM;
            }
            graphics_draw_char(g, L' ', tx, y);
            nsw_draw_wcs(g, t, n, tx + 1, y);
            graphics_draw_char(g, L' ', tx + 1 + tw, y);
            free(t);
        }
    }
}
static const BorderClass frame_border_class = {
    .insets = frame_border_insets,
    .paint = frame_border_paint,
};

static Border *new_frame_border(void) {
    Border *border = calloc(1, sizeof *border);
    if (!border) {
        nsw_fatal("out of memory");
    }
    border->cls = &frame_border_class;
    return border;
}

/* ---------------- class ---------------- */
static Dimension frame_pref(JComponent *component) {
    NswWindow *w = (NswWindow *)component;
    Dimension size = jcomponent_get_preferred_size(w->content_pane);
    if (w->menu_bar && w->menu_bar->visible) {
        Dimension m = jcomponent_get_preferred_size(w->menu_bar);
        size.width = nsw_max(size.width, m.width);
        size.height += m.height;
    }
    /* room for the title */
    if (w->decorated && w->title) {
        size.width = nsw_max(size.width, nsw_string_width(w->title) + 10);
    }
    return size;
}

static void frame_do_layout(JComponent *component) {
    NswWindow *w = (NswWindow *)component;
    Insets insets = jcontainer_get_insets(component);
    int top = insets.top;
    int iw = nsw_max(0, component->bounds.width - insets.left - insets.right);
    if (w->menu_bar && w->menu_bar->visible) {
        w->menu_bar->bounds = rectangle_make(insets.left, top, iw, 1);
        top++;
    }
    w->content_pane->bounds =
        rectangle_make(insets.left,
                       top,
                       iw,
                       nsw_max(0, component->bounds.height - top - insets.bottom));
}

static void frame_destroy(JComponent *component) {
    NswWindow *w = (NswWindow *)component;
    nsw_list_remove(&g_all_windows, w);
    if (g_all_windows.n == 0) {
        nsw_list_clear(&g_all_windows); /* frees the array of the list */
    }
    free(w->title);
    nsw_list_free_all(&w->window_l);
}

const ComponentClass nsw_jframe_class = {
    .name = "JFrame",
    .super = &nsw_jcomponent_class,
    .preferred_size = frame_pref,
    .do_layout = frame_do_layout,
    .destroy = frame_destroy,
};

const ComponentClass nsw_jdialog_class = {
    .name = "JDialog",
    .super = &nsw_jframe_class,
    .preferred_size = frame_pref,
    .do_layout = frame_do_layout,
    .destroy = frame_destroy,
};
const ComponentClass nsw_popup_class = {
    .name = "JPopupMenu",
    .super = &nsw_jframe_class,
    .preferred_size = frame_pref,
    .do_layout = frame_do_layout,
    .destroy = frame_destroy,
};

bool nsw_is_window(const JComponent *component) {
    return component && nsw_instance_of(component, &nsw_jframe_class);
}
bool nsw_is_popup(const JComponent *component) {
    return component && component->cls == &nsw_popup_class;
}

static NswWindow *as_frame(JFrame *f) {
    return nsw_cast(f, &nsw_jframe_class);
}

/* A component is being destroyed: no window may keep a pointer to it. */
void nsw_windows_forget(JComponent *component) {
    for (int i = 0; i < g_all_windows.n; i++) {
        NswWindow *window = g_all_windows.items[i];
        if (window->focus_owner == component) {
            window->focus_owner = NULL;
        }
        if ((JComponent *)window->default_button == component) {
            window->default_button = NULL;
        }
        if ((JComponent *)window->owner == component) {
            window->owner = NULL; /* a dialog whose owner frame is destroyed */
        }
        if (window->invoker == component) {
            window->invoker = NULL; /* a popup menu whose component is destroyed */
        }
    }
}

static NswWindow *window_new(const ComponentClass *cls, const char *title) {
    NswWindow *w = nsw_new_component(sizeof(NswWindow), cls);
    nsw_list_add(&g_all_windows, w);
    w->base.opaque = true;
    w->title = nsw_strdup(title);
    w->decorated = true;
    w->base.border = new_frame_border();
    nsw_border_retain(w->base.border);
    w->maximized = true; /* without set_size or pack it fills the whole screen */
    w->close_op = WindowConstants_HIDE_ON_CLOSE;
    JComponent *component = jpanel_new_layout(borderlayout_new());
    component->opaque = false;
    component->parent = &w->base;
    w->base.children = malloc(sizeof(JComponent *) * 4);
    if (!w->base.children) {
        nsw_fatal("out of memory");
    }
    w->base.cap = 4;
    w->base.children[0] = component;
    w->base.nchildren = 1;
    w->content_pane = component;
    return w;
}

JFrame *jframe_new(const char *title) {
    return window_new(&nsw_jframe_class, title);
}

JDialog *jdialog_new(JFrame *owner, const char *title, bool modal) {
    NswWindow *window = window_new(&nsw_jdialog_class, title);
    window->kind = NSW_WIN_DIALOG;
    window->owner = owner;
    window->modal = modal;
    window->shadow = true;
    window->maximized = false;
    window->centered = true;
    window->loc_set = true;
    window->base.bounds.width = 40;
    window->base.bounds.height = 10;
    return window;
}
void jdialog_set_modal(JDialog *d, bool m) {
    ((NswWindow *)nsw_cast(d, &nsw_jdialog_class))->modal = m;
}
void jdialog_set_visible(JDialog *d, bool v) {
    jframe_set_visible(d, v);
}

/* ---------------- popups ---------------- */
NswWindow *nsw_popup_new(void) {
    NswWindow *window = window_new(&nsw_popup_class, "");
    window->kind = NSW_WIN_POPUP;
    window->shadow = true;
    window->decorated = false;
    nsw_border_release(window->base.border);
    window->base.border = NULL;
    window->maximized = false;
    window->loc_set = true;
    window->base.bg = Color_INHERIT;
    return window;
}

void nsw_popup_show(NswWindow *window, JComponent *invoker, int ax, int ay) {
    nswing_init();
    window->invoker = invoker;
    Dimension size = jcomponent_get_preferred_size(window);
    if (window->size_set) {
        size.width = nsw_max(size.width, window->base.bounds.width);
    }
    int w = nsw_min(size.width, COLS);
    int h = nsw_min(size.height, LINES);
    if (ax + w > COLS) {
        ax = COLS - w;
    }
    if (ay + h > LINES) {
        bool fits_above = ay - h - 1 >= 0;
        if (invoker != NULL && fits_above) {
            ay = ay - h - 1; /* open above the component instead of below */
        } else {
            ay = nsw_max(0, LINES - h);
        }
    }
    if (ax < 0) {
        ax = 0;
    }
    if (ay < 0) {
        ay = 0;
    }
    window->base.bounds = rectangle_make(ax, ay, w, h);
    window->size_set = true;
    window->centered = false;
    jframe_set_visible(window, true);
}

void nsw_close_popups_above(NswWindow *keep) {
    for (;;) {
        NswWindow *window = nsw_top_window();
        if (!window || window == keep || !nsw_is_popup(&window->base)) {
            return;
        }
        jframe_set_visible(window, false);
    }
}
void nsw_close_all_popups(void) {
    nsw_close_popups_above(NULL);
}

void jframe_set_title(JFrame *f, const char *t) {
    NswWindow *window = as_frame(f);
    nsw_set_string(&window->title, nsw_str_or(t, ""));
}
const char *jframe_get_title(JFrame *f) {
    return as_frame(f)->title;
}

void jframe_set_size(JFrame *f, int width, int height) {
    NswWindow *window = as_frame(f);
    window->base.bounds.width = width;
    window->base.bounds.height = height;
    window->size_set = true;
    window->maximized = false;
    nsw_invalidate();
}

void jframe_set_location(JFrame *f, int x, int y) {
    NswWindow *window = as_frame(f);
    window->base.bounds.x = x;
    window->base.bounds.y = y;
    window->loc_set = true;
    window->centered = false;
    nsw_invalidate();
}

void jframe_set_location_relative_to(JFrame *f, void *c) {
    NswWindow *window = as_frame(f);
    (void)c; /* in a terminal it is always centered on screen */
    window->centered = true;
    window->loc_set = true;
    nsw_invalidate();
}

void jframe_set_extended_state(JFrame *f, int state) {
    NswWindow *window = as_frame(f);
    window->maximized = (state == JFrame_MAXIMIZED_BOTH);
    nsw_invalidate();
}

void jframe_pack(JFrame *f) {
    NswWindow *window = as_frame(f);
    Dimension size = jcomponent_get_preferred_size(window);
    jframe_set_size(f, size.width, size.height);
}

void nsw_window_fit(NswWindow *window) {
    Rectangle *b = &window->base.bounds;
    if (!nsw_initialized) {
        return;
    }
    if (window->maximized) {
        *b = rectangle_make(0, 0, COLS, LINES);
        return;
    }
    b->width = nsw_min(nsw_max(b->width, 1), COLS);
    b->height = nsw_min(nsw_max(b->height, 1), LINES);
    if (window->centered || !window->loc_set) {
        b->x = (COLS - b->width) / 2;
        b->y = (LINES - b->height) / 2;
    }
    if (b->x + b->width > COLS) {
        b->x = COLS - b->width;
    }
    if (b->y + b->height > LINES) {
        b->y = LINES - b->height;
    }
    if (b->x < 0) {
        b->x = 0;
    }
    if (b->y < 0) {
        b->y = 0;
    }
}

static void fire_window(NswWindow *window, int id) {
    WindowEvent e = {
        .window = window,
        .id = id,
    };
    for (int i = 0; i < window->window_l.n; i++) {
        WindowListener *l = &NSW_REC(&window->window_l, i)->u.window;
        if (id == WindowEvent_WINDOW_OPENED && l->window_opened) {
            l->window_opened(&e, l->user_data);
        }
        if (id == WindowEvent_WINDOW_CLOSING && l->window_closing) {
            l->window_closing(&e, l->user_data);
        }
        if (id == WindowEvent_WINDOW_CLOSED && l->window_closed) {
            l->window_closed(&e, l->user_data);
        }
    }
}

void jframe_set_visible(JFrame *f, bool v) {
    NswWindow *window = as_frame(f);
    if (v) {
        nswing_init();
        if (window->showing) {
            nsw_window_stack_push(window);
            return;
        }
        window->base.visible = true;
        window->showing = true;
        nsw_window_stack_push(window);
        if (!window->opened) {
            window->opened = true;
            fire_window(window, WindowEvent_WINDOW_OPENED);
        }
        nsw_invalidate();
        if (window->modal) {
            nsw_run_modal(window); /* blocks like setVisible(true) of a modal JDialog */
        }
    } else {
        if (!window->showing) {
            return;
        }
        window->showing = false;
        nsw_window_stack_remove(window);
        nsw_invalidate();
        if (window->on_close) {
            window->on_close(window, window->on_close_data);
        }
    }
}
bool jframe_is_visible(JFrame *f) {
    return as_frame(f)->showing;
}

void jframe_set_default_close_operation(JFrame *f, int op) {
    as_frame(f)->close_op = op;
}
int jframe_get_default_close_operation(JFrame *f) {
    return as_frame(f)->close_op;
}

void jframe_set_undecorated(JFrame *f, bool u) {
    NswWindow *window = as_frame(f);
    window->decorated = !u;
    if (u && window->base.border && window->base.border->cls == &frame_border_class) {
        nsw_border_release(window->base.border);
        window->base.border = NULL;
    }
    if (!u && !window->base.border) {
        window->base.border = new_frame_border();
        nsw_border_retain(window->base.border);
    }
    nsw_invalidate();
}

JPanel *jframe_get_content_pane(JFrame *f) {
    return as_frame(f)->content_pane;
}

void jframe_set_content_pane(JFrame *f, void *pane) {
    NswWindow *window = as_frame(f);
    JComponent *component = nsw_c(pane);
    if (component == window->content_pane) {
        return;
    }
    if (component->parent) {
        jcontainer_remove(component->parent, component);
    }
    JComponent *old = window->content_pane;
    old->parent = NULL;
    jcomponent_destroy(old);
    window->base.children[0] = component;
    component->parent = &window->base;
    window->content_pane = component;
    nsw_invalidate();
}

void jframe_add(JFrame *f, void *c) {
    jcontainer_add(as_frame(f)->content_pane, c);
}
void jframe_add_with_constraints(JFrame *f, void *c, const void *k) {
    jcontainer_add_with_constraints(as_frame(f)->content_pane, c, k);
}
void jframe_set_layout(JFrame *f, LayoutManager *layout) {
    jcontainer_set_layout(as_frame(f)->content_pane, layout);
}

void jframe_set_default_button(JFrame *f, JButton *b) {
    as_frame(f)->default_button = b;
}
JComponent *jframe_get_focus_owner(JFrame *f) {
    return as_frame(f)->focus_owner;
}

int jframe_add_window_listener(JFrame *f, const WindowListener *l) {
    NswRec r = {0};
    r.u.window = *l;
    return nsw_rec_add(&as_frame(f)->window_l, &r);
}
void jframe_remove_window_listener(JFrame *f, int id) {
    nsw_rec_remove_id(&as_frame(f)->window_l, id);
}

static void destroy_later(void *p) {
    jcomponent_destroy(p);
}

void jframe_dispose(JFrame *f) {
    NswWindow *window = as_frame(f);
    if (window->disposed) {
        return;
    }
    window->disposed = true;
    jframe_set_visible(f, false);
    fire_window(window, WindowEvent_WINDOW_CLOSED);
    swingutilities_invoke_later(destroy_later, window); /* freed outside the current event */
}

void nsw_window_closing(NswWindow *window) {
    fire_window(window, WindowEvent_WINDOW_CLOSING);
    if (window->disposed || !window->showing) {
        return;
    }
    switch (window->close_op) {
        case WindowConstants_HIDE_ON_CLOSE:
            jframe_set_visible(window, false);
            break;
        case WindowConstants_DISPOSE_ON_CLOSE:
            jframe_dispose(window);
            break;
        case WindowConstants_EXIT_ON_CLOSE:
            nswing_exit(0);
            break;
        default:
            break;
    }
}

void nsw_window_handle_mouse_decoration(NswWindow *window, MouseEvent *e) {
    if (!window->decorated || e->id != MouseEvent_MOUSE_CLICKED || e->button != 1) {
        return;
    }
    int wd = window->base.bounds.width;
    if (e->y == 0 && wd >= 8 && e->x >= wd - 5 && e->x <= wd - 3) {
        e->consumed = true;
        nsw_window_closing(window);
    }
}

/* ---------------- menu bar ---------------- */
void jframe_set_jmenu_bar(JFrame *f, JMenuBar *bar) {
    NswWindow *window = as_frame(f);
    if (window->menu_bar == bar) {
        return;
    }
    if (window->menu_bar) { /* remove the previous one without destroying it */
        JComponent *old = window->menu_bar;
        JComponent *component = &window->base;
        for (int i = 0; i < component->nchildren; i++) {
            if (component->children[i] == old) {
                memmove(&component->children[i],
                        &component->children[i + 1],
                        sizeof(JComponent *) * (size_t)(component->nchildren - i - 1));
                component->nchildren--;
                break;
            }
        }
        old->parent = NULL;
    }
    window->menu_bar = bar;
    if (bar) {
        JComponent *component = &window->base;
        JComponent *m = nsw_c(bar);
        if (component->nchildren == component->cap) {
            component->cap *= 2;
            component->children =
                realloc(component->children, sizeof(JComponent *) * (size_t)component->cap);
            if (!component->children) {
                nsw_fatal("out of memory");
            }
        }
        component->children[component->nchildren] = m;
        component->nchildren++;
        m->parent = component;
    }
    nsw_invalidate();
}
JMenuBar *jframe_get_jmenu_bar(JFrame *f) {
    return as_frame(f)->menu_bar;
}
