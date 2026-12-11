/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* JViewport, JScrollBar and JScrollPane. */
#include "nsw_internal.h"

/* ======================= JViewport ======================= */
struct JViewport {
    JComponent base;
    JComponent *view;
    Point pos;
    JViewport *header; /* column header synchronized in X */
    bool is_header;
};

static Dimension vp_pref(JComponent *component) {
    JViewport *viewport = (JViewport *)component;
    if (!viewport->view) {
        return dimension_make(0, 0);
    }
    if (viewport->view->cls->viewport_size && !viewport->view->pref_set) {
        return viewport->view->cls->viewport_size(viewport->view);
    }
    return jcomponent_get_preferred_size(viewport->view);
}

static Dimension view_size(JViewport *viewport) {
    Dimension size = jcomponent_get_preferred_size(viewport->view);
    int ew = viewport->base.bounds.width;
    int eh = viewport->base.bounds.height;
    if (viewport->view->cls->tracks_width && viewport->view->cls->tracks_width(viewport->view)) {
        size.width = ew;
    }
    if (viewport->view->cls->tracks_height && viewport->view->cls->tracks_height(viewport->view)) {
        size.height = eh;
    }
    /* like a normal JPanel: if there is spare room, the view takes it */
    if (size.width < ew) {
        size.width = ew;
    }
    if (size.height < eh && !viewport->is_header) {
        size.height = eh;
    }
    return size;
}

static void vp_clamp_apply(JViewport *viewport) {
    if (!viewport->view) {
        return;
    }
    Dimension size = view_size(viewport);
    int maxx = nsw_max(0, size.width - viewport->base.bounds.width);
    int maxy = nsw_max(0, size.height - viewport->base.bounds.height);
    viewport->pos.x = nsw_max(0, nsw_min(viewport->pos.x, maxx));
    viewport->pos.y = nsw_max(0, nsw_min(viewport->pos.y, maxy));
    viewport->view->bounds =
        rectangle_make(-viewport->pos.x, -viewport->pos.y, size.width, size.height);
    if (viewport->header && viewport->header->view) {
        viewport->header->pos.x = viewport->pos.x;
        vp_clamp_apply(viewport->header);
    }
}

static void vp_do_layout(JComponent *component) {
    vp_clamp_apply((JViewport *)component);
}

static const ComponentClass jviewport_class = {
    .name = "JViewport",
    .super = &nsw_jcomponent_class,
    .preferred_size = vp_pref,
    .do_layout = vp_do_layout,
};

bool nsw_is_viewport(const JComponent *component) {
    return component && component->cls == &jviewport_class;
}

static JViewport *viewport_new(void) {
    JViewport *viewport = nsw_new_component(sizeof(JViewport), &jviewport_class);
    return viewport;
}

static void vp_set_view(JViewport *viewport, void *view) {
    if (viewport->view) {
        JComponent *old = viewport->view;
        jcontainer_remove(viewport, old);
        jcomponent_destroy(old);
    }
    if (view) {
        viewport->view = nsw_c(view);
    } else {
        viewport->view = NULL;
    }
    viewport->pos = point_make(0, 0);
    if (viewport->view) {
        jcontainer_add(viewport, viewport->view);
    }
}

void nsw_viewport_scroll_to(JComponent *component, int x, int y) {
    JViewport *viewport = (JViewport *)component;
    viewport->pos = point_make(x, y);
    vp_clamp_apply(viewport);
}

JComponent *jviewport_get_view(JViewport *viewport) {
    return ((JViewport *)nsw_cast(viewport, &jviewport_class))->view;
}
Point jviewport_get_view_position(JViewport *viewport) {
    return ((JViewport *)nsw_cast(viewport, &jviewport_class))->pos;
}
void jviewport_set_view_position(JViewport *viewport, Point p) {
    nsw_cast(viewport, &jviewport_class);
    nsw_viewport_scroll_to(&viewport->base, p.x, p.y);
}
Dimension jviewport_get_extent_size(JViewport *viewport) {
    nsw_cast(viewport, &jviewport_class);
    return dimension_make(viewport->base.bounds.width, viewport->base.bounds.height);
}

void jcomponent_scroll_rect_to_visible(void *p, Rectangle r) {
    JComponent *cur = nsw_c(p);
    while (cur->parent) {
        JComponent *par = cur->parent;
        if (nsw_is_viewport(par) && ((JViewport *)par)->view == cur &&
            !((JViewport *)par)->is_header) {
            JViewport *viewport = (JViewport *)par;
            int ew = par->bounds.width;
            int eh = par->bounds.height;
            Point np = viewport->pos;
            if (r.x + r.width > np.x + ew) {
                np.x = r.x + r.width - ew;
            }
            if (r.x < np.x) {
                np.x = r.x;
            }
            if (r.y + r.height > np.y + eh) {
                np.y = r.y + r.height - eh;
            }
            if (r.y < np.y) {
                np.y = r.y;
            }
            nsw_viewport_scroll_to(par, np.x, np.y);
            r.x -= viewport->pos.x;
            r.y -= viewport->pos.y;
        } else {
            r.x += cur->bounds.x;
            r.y += cur->bounds.y;
        }
        cur = par;
    }
}

/* ======================= JScrollBar ======================= */
struct JScrollBar {
    JComponent base;
    int orientation;
    int value;
    int extent;
    int min;
    int max;
    int unit;
    int block;
    JViewport *vp; /* if it belongs to a JScrollPane */
    int drag_off;
    bool dragging;
    NswList adj_l;
};

static void sb_model(JScrollBar *bar, int *value, int *extent, int *min, int *max) {
    if (bar->vp && bar->vp->view) {
        bool v = bar->orientation == SwingConstants_VERTICAL;
        Dimension size;
        if (bar->vp->view->bounds.width) {
            size = dimension_make(bar->vp->view->bounds.width, bar->vp->view->bounds.height);
        } else {
            size = jcomponent_get_preferred_size(bar->vp->view);
        }
        *min = 0;
        if (v) {
            *max = size.height;
        } else {
            *max = size.width;
        }
        if (v) {
            *extent = bar->vp->base.bounds.height;
        } else {
            *extent = bar->vp->base.bounds.width;
        }
        if (v) {
            *value = bar->vp->pos.y;
        } else {
            *value = bar->vp->pos.x;
        }
    } else {
        *value = bar->value;
        *extent = bar->extent;
        *min = bar->min;
        *max = bar->max;
    }
}

static void sb_fire(JScrollBar *bar, int value) {
    AdjustmentEvent e = {
        .source = bar,
        .value = value,
    };
    for (int i = 0; i < bar->adj_l.n; i++) {
        NswRec *r = NSW_REC(&bar->adj_l, i);
        ((AdjustmentListener)r->fn)(&e, r->data);
    }
}

static void sb_set(JScrollBar *bar, int value) {
    int v;
    int ext;
    int mn;
    int mx;
    sb_model(bar, &v, &ext, &mn, &mx);
    value = nsw_max(mn, nsw_min(value, mx - ext));
    if (value == v) {
        return;
    }
    if (bar->vp) {
        if (bar->orientation == SwingConstants_VERTICAL) {
            nsw_viewport_scroll_to(&bar->vp->base, bar->vp->pos.x, value);
        } else {
            nsw_viewport_scroll_to(&bar->vp->base, value, bar->vp->pos.y);
        }
    } else {
        bar->value = value;
    }
    sb_fire(bar, value);
}

static void
sb_geometry(JScrollBar *bar, int *track_start, int *track_len, int *thumb_pos, int *thumb_len) {
    bool vert = bar->orientation == SwingConstants_VERTICAL;
    int len;
    if (vert) {
        len = bar->base.bounds.height;
    } else {
        len = bar->base.bounds.width;
    }
    int v;
    int ext;
    int mn;
    int mx;
    sb_model(bar, &v, &ext, &mn, &mx);
    *track_start = 1;
    *track_len = nsw_max(0, len - 2);
    int range = nsw_max(1, mx - mn);
    *thumb_len = nsw_max(1, nsw_min(*track_len, (int)((long)*track_len * ext / range)));
    int free_len = *track_len - *thumb_len;
    int span = nsw_max(1, range - ext);
    *thumb_pos = *track_start + (int)((long)free_len * (v - mn) / span);
    if (*thumb_pos > *track_start + free_len) {
        *thumb_pos = *track_start + free_len;
    }
}

static void sb_paint(JComponent *component, Graphics *g) {
    JScrollBar *s = (JScrollBar *)component;
    bool vert = s->orientation == SwingConstants_VERTICAL;
    int ts;
    int tl;
    int tp;
    int th;
    sb_geometry(s, &ts, &tl, &tp, &th);
    g->fg = nsw_laf->scrollbar_fg;
    g->bg = nsw_laf->scrollbar_bg;
    bool u = nsw_laf->unicode;
    int len;
    if (vert) {
        len = component->bounds.height;
    } else {
        len = component->bounds.width;
    }
    for (int i = 0; i < len; i++) {
        wchar_t ch;
        if (i == 0) {
            if (vert) {
                if (u) {
                    ch = L'▲';
                } else {
                    ch = L'^';
                }
            } else if (u) {
                ch = L'◀';
            } else {
                ch = L'<';
            }
        } else if (i == len - 1) {
            if (vert) {
                if (u) {
                    ch = L'▼';
                } else {
                    ch = L'v';
                }
            } else if (u) {
                ch = L'▶';
            } else {
                ch = L'>';
            }
        } else if (i >= tp && i < tp + th) {
            if (u) {
                ch = L'█';
            } else {
                ch = L'#';
            }
        } else {
            if (u) {
                ch = L'░';
            } else {
                ch = L'.';
            }
        }
        if (vert) {
            graphics_draw_char(g, ch, 0, i);
        } else {
            graphics_draw_char(g, ch, i, 0);
        }
    }
}

static Dimension sb_pref(JComponent *component) {
    JScrollBar *bar = (JScrollBar *)component;
    if (bar->orientation == SwingConstants_VERTICAL) {
        return dimension_make(1, 5);
    } else {
        return dimension_make(10, 1);
    }
}
static Dimension sb_max(JComponent *component) {
    JScrollBar *bar = (JScrollBar *)component;
    if (bar->orientation == SwingConstants_VERTICAL) {
        return dimension_make(1, NSW_INFINITE);
    } else {
        return dimension_make(NSW_INFINITE, 1);
    }
}

static void sb_mouse(JComponent *component, MouseEvent *e) {
    JScrollBar *bar = (JScrollBar *)component;
    bool vert = bar->orientation == SwingConstants_VERTICAL;
    int p;
    if (vert) {
        p = e->y;
    } else {
        p = e->x;
    }
    int len;
    if (vert) {
        len = component->bounds.height;
    } else {
        len = component->bounds.width;
    }
    int v;
    int ext;
    int mn;
    int mx;
    int ts;
    int tl;
    int tp;
    int th;
    sb_model(bar, &v, &ext, &mn, &mx);
    sb_geometry(bar, &ts, &tl, &tp, &th);
    int block;
    if (bar->vp) {
        block = nsw_max(1, ext - 1);
    } else {
        block = nsw_max(1, bar->block);
    }
    if (e->id == MouseEvent_MOUSE_PRESSED && e->button == 1) {
        e->consumed = true;
        if (p == 0) {
            sb_set(bar, v - bar->unit);
        } else if (p == len - 1) {
            sb_set(bar, v + bar->unit);
        } else if (p < tp) {
            sb_set(bar, v - block);
        } else if (p >= tp + th) {
            sb_set(bar, v + block);
        } else {
            bar->dragging = true;
            bar->drag_off = p - tp;
            nsw_mouse_capture = component;
        }
    } else if (e->id == MouseEvent_MOUSE_DRAGGED && bar->dragging) {
        int free_len = nsw_max(1, tl - th);
        int np = p - bar->drag_off - ts;
        sb_set(bar, mn + (int)((long)np * nsw_max(1, mx - mn - ext) / free_len));
        e->consumed = true;
    } else if (e->id == MouseEvent_MOUSE_RELEASED) {
        bar->dragging = false;
    } else if (e->id == MouseEvent_MOUSE_WHEEL) {
        sb_set(bar, v + e->wheel_rotation * 3 * bar->unit);
        e->consumed = true;
    }
}

static void sb_key(JComponent *component, KeyEvent *e) {
    JScrollBar *bar = (JScrollBar *)component;
    int v;
    int ext;
    int mn;
    int mx;
    sb_model(bar, &v, &ext, &mn, &mx);
    bool vert = bar->orientation == SwingConstants_VERTICAL;
    int dec = VK_LEFT;
    int inc = VK_RIGHT;
    if (vert) {
        dec = VK_UP;
        inc = VK_DOWN;
    }
    if (e->key_code == dec) {
        sb_set(bar, v - bar->unit);
    } else if (e->key_code == inc) {
        sb_set(bar, v + bar->unit);
    } else if (e->key_code == VK_PAGE_UP) {
        sb_set(bar, v - nsw_max(1, bar->block));
    } else if (e->key_code == VK_PAGE_DOWN) {
        sb_set(bar, v + nsw_max(1, bar->block));
    } else if (e->key_code == VK_HOME) {
        sb_set(bar, mn);
    } else if (e->key_code == VK_END) {
        sb_set(bar, mx);
    } else {
        return;
    }
    e->consumed = true;
}

static void sb_destroy(JComponent *component) {
    nsw_list_free_all(&((JScrollBar *)component)->adj_l);
}

static const ComponentClass jscrollbar_class = {
    .name = "JScrollBar",
    .super = &nsw_jcomponent_class,
    .paint = sb_paint,
    .preferred_size = sb_pref,
    .maximum_size = sb_max,
    .process_mouse = sb_mouse,
    .process_key = sb_key,
    .destroy = sb_destroy,
};
static JScrollBar *as_sb(JScrollBar *bar) {
    return nsw_cast(bar, &jscrollbar_class);
}

JScrollBar *jscrollbar_new(int orientation, int value, int extent, int min, int max) {
    JScrollBar *bar = nsw_new_component(sizeof(JScrollBar), &jscrollbar_class);
    bar->orientation = orientation;
    bar->unit = 1;
    bar->block = nsw_max(1, extent);
    bar->base.focusable = true;
    jscrollbar_set_values(bar, value, extent, min, max); /* keeps the value inside the range */
    return bar;
}
void jscrollbar_set_values(JScrollBar *bar, int v, int e, int mn, int mx) {
    as_sb(bar);
    bar->min = mn;
    bar->max = nsw_max(mn, mx);
    bar->extent = nsw_max(0, e);
    bar->value = nsw_max(mn, nsw_min(v, bar->max - bar->extent));
}
void jscrollbar_set_value(JScrollBar *bar, int v) {
    sb_set(as_sb(bar), v);
}
int jscrollbar_get_value(JScrollBar *bar) {
    int v;
    int e;
    int a;
    int b;
    sb_model(as_sb(bar), &v, &e, &a, &b);
    return v;
}
int jscrollbar_get_maximum(JScrollBar *bar) {
    int v;
    int e;
    int a;
    int b;
    sb_model(as_sb(bar), &v, &e, &a, &b);
    return b;
}
int jscrollbar_get_visible_amount(JScrollBar *bar) {
    int v;
    int e;
    int a;
    int b;
    sb_model(as_sb(bar), &v, &e, &a, &b);
    return e;
}
void jscrollbar_set_unit_increment(JScrollBar *bar, int i) {
    as_sb(bar)->unit = nsw_max(1, i);
}
void jscrollbar_set_block_increment(JScrollBar *bar, int i) {
    as_sb(bar)->block = nsw_max(1, i);
}
void jscrollbar_add_adjustment_listener(JScrollBar *bar, AdjustmentListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&as_sb(bar)->adj_l, &r);
}

/* ======================= JScrollPane ======================= */
struct JScrollPane {
    JComponent base;
    JViewport *viewport;
    JViewport *header;
    JScrollBar *vsb;
    JScrollBar *hsb;
    int vpolicy;
    int hpolicy;
};

static Dimension sp_pref(JComponent *component) {
    JScrollPane *scroll_pane = (JScrollPane *)component;
    Dimension size = jcomponent_get_preferred_size(scroll_pane->viewport);
    if (scroll_pane->header->view) {
        size.height += jcomponent_get_preferred_size(scroll_pane->header->view).height;
    }
    if (scroll_pane->vpolicy == ScrollPaneConstants_VERTICAL_SCROLLBAR_ALWAYS) {
        size.width += 1;
    }
    if (scroll_pane->hpolicy == ScrollPaneConstants_HORIZONTAL_SCROLLBAR_ALWAYS) {
        size.height += 1;
    }
    /* if the view does not fit its preferred "scrollable" size, reserve the bar */
    if (scroll_pane->viewport->view) {
        Dimension full = jcomponent_get_preferred_size(scroll_pane->viewport->view);
        if (full.height > size.height &&
            scroll_pane->vpolicy == ScrollPaneConstants_VERTICAL_SCROLLBAR_AS_NEEDED) {
            size.width += 1;
        }
    }
    return size;
}
static Dimension sp_max(JComponent *component) {
    (void)component;
    return dimension_make(NSW_INFINITE, NSW_INFINITE);
}

static void sp_do_layout(JComponent *component) {
    JScrollPane *s = (JScrollPane *)component;
    Insets insets = jcontainer_get_insets(component);
    int x = insets.left;
    int y = insets.top;
    int w = nsw_max(0, component->bounds.width - insets.left - insets.right);
    int h = nsw_max(0, component->bounds.height - insets.top - insets.bottom);
    int hh = 0;
    if (s->header->view && s->header->view->visible) {
        hh = jcomponent_get_preferred_size(s->header->view).height;
    }
    Dimension size;
    if (s->viewport->view) {
        size = jcomponent_get_preferred_size(s->viewport->view);
    } else {
        size = dimension_make(0, 0);
    }
    bool tw = s->viewport->view && s->viewport->view->cls->tracks_width &&
              s->viewport->view->cls->tracks_width(s->viewport->view);
    bool needv = s->vpolicy == ScrollPaneConstants_VERTICAL_SCROLLBAR_ALWAYS;
    bool needh = s->hpolicy == ScrollPaneConstants_HORIZONTAL_SCROLLBAR_ALWAYS;
    for (int pass = 0; pass < 2; pass++) {
        int aw = w;
        if (needv) {
            aw -= 1; /* the vertical bar takes one column */
        }
        int ah = h - hh;
        if (needh) {
            ah -= 1; /* the horizontal bar takes one row */
        }
        if (s->vpolicy == ScrollPaneConstants_VERTICAL_SCROLLBAR_AS_NEEDED && size.height > ah) {
            needv = true;
        }
        if (s->hpolicy == ScrollPaneConstants_HORIZONTAL_SCROLLBAR_AS_NEEDED && !tw &&
            size.width > aw) {
            needh = true;
        }
    }
    int vw = w;
    if (needv) {
        vw -= 1;
    }
    vw = nsw_max(0, vw);
    int vh = h - hh;
    if (needh) {
        vh -= 1;
    }
    vh = nsw_max(0, vh);
    s->header->base.visible = hh > 0;
    s->header->base.bounds = rectangle_make(x, y, vw, hh);
    s->viewport->base.bounds = rectangle_make(x, y + hh, vw, vh);
    s->vsb->base.visible = needv;
    s->vsb->base.bounds = rectangle_make(x + vw, y + hh, 1, vh);
    s->hsb->base.visible = needh;
    s->hsb->base.bounds = rectangle_make(x, y + hh + vh, vw, 1);
}

static void sp_mouse(JComponent *component, MouseEvent *e) {
    JScrollPane *scroll_pane = (JScrollPane *)component;
    if (e->id != MouseEvent_MOUSE_WHEEL) {
        return;
    }
    Point p = scroll_pane->viewport->pos;
    if (e->modifiers & InputEvent_SHIFT_DOWN_MASK) {
        p.x += e->wheel_rotation * 4;
    } else {
        p.y += e->wheel_rotation * 3;
    }
    nsw_viewport_scroll_to(&scroll_pane->viewport->base, p.x, p.y);
    e->consumed = true;
}

static void sp_key(JComponent *component, KeyEvent *e) {
    JScrollPane *scroll_pane = (JScrollPane *)component;
    Point p = scroll_pane->viewport->pos;
    int page = nsw_max(1, scroll_pane->viewport->base.bounds.height - 1);
    bool ctrl = e->modifiers & InputEvent_CTRL_DOWN_MASK;
    if (e->key_code == VK_PAGE_DOWN) {
        p.y += page;
    } else if (e->key_code == VK_PAGE_UP) {
        p.y -= page;
    } else if (ctrl && e->key_code == VK_HOME) {
        p.y = 0;
    } else if (ctrl && e->key_code == VK_END) {
        p.y = NSW_INFINITE;
    } else {
        return;
    }
    nsw_viewport_scroll_to(&scroll_pane->viewport->base, p.x, p.y);
    e->consumed = true;
}

static const ComponentClass jscrollpane_class = {
    .name = "JScrollPane",
    .super = &nsw_jcomponent_class,
    .preferred_size = sp_pref,
    .maximum_size = sp_max,
    .do_layout = sp_do_layout,
    .process_mouse = sp_mouse,
    .process_key = sp_key,
};
static JScrollPane *as_sp(JScrollPane *scroll_pane) {
    return nsw_cast(scroll_pane, &jscrollpane_class);
}

JScrollPane *jscrollpane_new(void *view) {
    JScrollPane *scroll_pane = nsw_new_component(sizeof(JScrollPane), &jscrollpane_class);
    scroll_pane->vpolicy = ScrollPaneConstants_VERTICAL_SCROLLBAR_AS_NEEDED;
    scroll_pane->hpolicy = ScrollPaneConstants_HORIZONTAL_SCROLLBAR_AS_NEEDED;
    scroll_pane->base.border = borderfactory_create_line_border(Color_INHERIT);
    nsw_border_retain(scroll_pane->base.border);
    scroll_pane->viewport = viewport_new();
    scroll_pane->header = viewport_new();
    scroll_pane->header->is_header = true;
    scroll_pane->viewport->header = scroll_pane->header;
    scroll_pane->vsb = jscrollbar_new(SwingConstants_VERTICAL, 0, 1, 0, 1);
    scroll_pane->hsb = jscrollbar_new(SwingConstants_HORIZONTAL, 0, 1, 0, 1);
    scroll_pane->hsb->vp = scroll_pane->viewport;
    scroll_pane->vsb->vp = scroll_pane->hsb->vp;
    scroll_pane->vsb->base.focusable = false;
    scroll_pane->hsb->base.focusable = false;
    scroll_pane->vsb->unit = 1;
    scroll_pane->hsb->unit = 4;
    jcontainer_add(scroll_pane, scroll_pane->viewport);
    jcontainer_add(scroll_pane, scroll_pane->header);
    jcontainer_add(scroll_pane, scroll_pane->vsb);
    jcontainer_add(scroll_pane, scroll_pane->hsb);
    if (view) {
        vp_set_view(scroll_pane->viewport, view);
    }
    return scroll_pane;
}
void jscrollpane_set_viewport_view(JScrollPane *scroll_pane, void *view) {
    vp_set_view(as_sp(scroll_pane)->viewport, view);
    nsw_invalidate();
}
JViewport *jscrollpane_get_viewport(JScrollPane *scroll_pane) {
    return as_sp(scroll_pane)->viewport;
}
void jscrollpane_set_column_header_view(JScrollPane *scroll_pane, void *view) {
    vp_set_view(as_sp(scroll_pane)->header, view);
    nsw_invalidate();
}
void jscrollpane_set_vertical_scroll_bar_policy(JScrollPane *scroll_pane, int p) {
    as_sp(scroll_pane)->vpolicy = p;
    nsw_invalidate();
}
void jscrollpane_set_horizontal_scroll_bar_policy(JScrollPane *scroll_pane, int p) {
    as_sp(scroll_pane)->hpolicy = p;
    nsw_invalidate();
}
JScrollBar *jscrollpane_get_vertical_scroll_bar(JScrollPane *scroll_pane) {
    return as_sp(scroll_pane)->vsb;
}
JScrollBar *jscrollpane_get_horizontal_scroll_bar(JScrollPane *scroll_pane) {
    return as_sp(scroll_pane)->hsb;
}

/* JTable uses this to place its header */
JScrollPane *nsw_enclosing_scrollpane(JComponent *component) {
    if (component && component->parent && nsw_is_viewport(component->parent) &&
        component->parent->parent && component->parent->parent->cls == &jscrollpane_class) {
        return (JScrollPane *)component->parent->parent;
    }
    return NULL;
}
