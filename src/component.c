/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* JComponent and Container: hierarchy, sizes, colors, painting and layout. */
#include "nsw_internal.h"
#include <stdio.h>

const ComponentClass nsw_jcomponent_class = {
    .name = "JComponent",
};

void *nsw_new_component(size_t size, const ComponentClass *cls) {
    nsw_laf_init();
    JComponent *component = calloc(1, size);
    if (!component) {
        nsw_fatal("out of memory");
    }
    component->magic = NSW_MAGIC;
    component->cls = cls;
    component->visible = true;
    component->enabled = true;
    component->fg = Color_INHERIT;
    component->bg = Color_INHERIT;
    component->align_x = Component_LEFT_ALIGNMENT;
    component->align_y = Component_CENTER_ALIGNMENT;
    return component;
}

JComponent *nsw_c(void *p) {
    JComponent *component = p;
    if (!component) {
        nsw_fatal("expected a component but got NULL");
    }
    if (component->magic != NSW_MAGIC) {
        nsw_fatal("pointer %p is not a valid JComponent (already destroyed?)", p);
    }
    return component;
}

bool nsw_instance_of(const void *p, const ComponentClass *cls) {
    const JComponent *component = p;
    if (!component || component->magic != NSW_MAGIC) {
        return false;
    }
    for (const ComponentClass *k = component->cls; k; k = k->super) {
        if (k == cls) {
            return true;
        }
    }
    return false;
}

void *nsw_cast(void *p, const ComponentClass *cls) {
    JComponent *component = nsw_c(p);
    if (!nsw_instance_of(component, cls)) {
        nsw_fatal("expected %s but got %s", cls->name, component->cls->name);
    }
    return component;
}

const char *jcomponent_get_class_name(void *p) {
    return nsw_c(p)->cls->name;
}

/* ---------------- destruction ---------------- */
/* ---------------- deferred free ----------------
 * A listener may destroy the component that is calling it (a "Remove" button removes
 * itself). The calling code then checks "c->magic != NSW_MAGIC" to stop. For that check to
 * be valid C, the memory must still exist: jcomponent_destroy frees everything the component
 * owns and clears its magic number, but the struct itself waits here until the event is
 * completely finished (nsw_free_destroyed_components, called by the event loop). */
static NswList g_destroyed;

void nsw_free_destroyed_components(void) {
    for (int i = 0; i < g_destroyed.n; i++) {
        free(g_destroyed.items[i]);
    }
    nsw_list_clear(&g_destroyed); /* also frees the array of the list */
}

void jcomponent_destroy(void *p) {
    JComponent *component = nsw_c(p);
    if (nsw_is_window(component)) {
        nsw_window_stack_remove((NswWindow *)component);
    }
    if (component->parent) {
        jcontainer_remove(component->parent, component);
    }
    while (component->nchildren > 0) {
        jcomponent_destroy(component->children[component->nchildren - 1]);
    }
    nsw_forget_component(component);
    if (component->cls->destroy) {
        component->cls->destroy(component);
    }
    if (component->layout) {
        nsw_layout_release(component->layout);
    }
    if (component->border) {
        nsw_border_release(component->border);
    }
    nsw_list_free_all(&component->key_l);
    nsw_list_free_all(&component->mouse_l);
    nsw_list_free_all(&component->wheel_l);
    nsw_list_free_all(&component->focus_l);
    nsw_list_free_all(&component->motion_l);
    nsw_free_bindings(component);
    nsw_free_component_props(component);
    free(component->children);
    free(component->name);
    free(component->tooltip);
    component->magic = 0;
    nsw_list_add(&g_destroyed, component); /* freed when the current event is over */
    nsw_invalidate();
}

/* ---------------- simple properties ---------------- */
void jcomponent_set_visible(void *p, bool v) {
    JComponent *component = nsw_c(p);
    if (nsw_is_window(component)) {
        jframe_set_visible((JFrame *)component, v);
        return;
    }
    if (component->visible != v) {
        component->visible = v;
        nsw_invalidate();
        nsw_fire_property_bool(component, "visible", !v, v);
    }
}
bool jcomponent_is_visible(void *p) {
    return nsw_c(p)->visible;
}

bool jcomponent_is_showing(void *p) {
    JComponent *component = nsw_c(p);
    for (; component; component = component->parent) {
        if (!component->visible) {
            return false;
        }
        if (nsw_is_window(component)) {
            return ((NswWindow *)component)->showing;
        }
    }
    return false;
}

void jcomponent_set_enabled(void *p, bool e) {
    JComponent *component = nsw_c(p);
    bool old = component->enabled;
    component->enabled = e;
    nsw_request_repaint();
    nsw_fire_property_bool(component, "enabled", old, e);
}
bool jcomponent_is_enabled(void *p) {
    return nsw_c(p)->enabled;
}
void jcomponent_set_focusable(void *p, bool f) {
    JComponent *component = nsw_c(p);
    bool old = component->focusable;
    component->focusable = f;
    nsw_fire_property_bool(component, "focusable", old, f);
}
bool jcomponent_is_focusable(void *p) {
    return nsw_c(p)->focusable;
}

void jcomponent_set_preferred_size(void *p, int w, int h) {
    JComponent *component = nsw_c(p);
    component->pref = dimension_make(w, h);
    component->pref_set = (w >= 0 && h >= 0);
    nsw_invalidate();
}
void jcomponent_set_minimum_size(void *p, int w, int h) {
    JComponent *component = nsw_c(p);
    component->min = dimension_make(w, h);
    component->min_set = (w >= 0 && h >= 0);
    nsw_invalidate();
}
void jcomponent_set_maximum_size(void *p, int w, int h) {
    JComponent *component = nsw_c(p);
    component->max = dimension_make(w, h);
    component->max_set = (w >= 0 && h >= 0);
    nsw_invalidate();
}

Insets jcontainer_get_insets(void *p) {
    JComponent *component = nsw_c(p);
    if (component->border) {
        return border_get_insets(component->border, component);
    }
    return insets_make(0, 0, 0, 0);
}

Dimension jcomponent_get_preferred_size(void *p) {
    JComponent *component = nsw_c(p);
    if (component->pref_set) {
        return component->pref;
    }
    if (component->cls->preferred_size) {
        Dimension size = component->cls->preferred_size(component);
        Insets insets = jcontainer_get_insets(component);
        size.width += insets.left + insets.right;
        size.height += insets.top + insets.bottom;
        return size;
    }
    if (component->layout && component->layout->cls->preferred) {
        return component->layout->cls->preferred(component->layout, component);
    }
    Insets insets = jcontainer_get_insets(component);
    return dimension_make(insets.left + insets.right, insets.top + insets.bottom);
}

Dimension jcomponent_get_minimum_size(void *p) {
    JComponent *component = nsw_c(p);
    if (component->min_set) {
        return component->min;
    }
    if (!component->cls->preferred_size && component->layout && component->layout->cls->minimum) {
        return component->layout->cls->minimum(component->layout, component);
    }
    return jcomponent_get_preferred_size(component);
}

Dimension jcomponent_get_maximum_size(void *p) {
    JComponent *component = nsw_c(p);
    if (component->max_set) {
        return component->max;
    }
    if (component->cls->maximum_size) {
        return component->cls->maximum_size(component);
    }
    if (component->layout) {
        return dimension_make(NSW_INFINITE, NSW_INFINITE);
    }
    return jcomponent_get_preferred_size(component);
}

void jcomponent_set_bounds(void *p, int x, int y, int w, int h) {
    JComponent *component = nsw_c(p);
    component->bounds = rectangle_make(x, y, nsw_max(0, w), nsw_max(0, h));
    nsw_invalidate();
}
Rectangle jcomponent_get_bounds(void *p) {
    return nsw_c(p)->bounds;
}
void jcomponent_set_location(void *p, int x, int y) {
    JComponent *component = nsw_c(p);
    jcomponent_set_bounds(component, x, y, component->bounds.width, component->bounds.height);
}
void jcomponent_set_size(void *p, int w, int h) {
    JComponent *component = nsw_c(p);
    if (nsw_is_window(component)) {
        jframe_set_size((JFrame *)component, w, h);
        return;
    }
    jcomponent_set_bounds(component, component->bounds.x, component->bounds.y, w, h);
}
int jcomponent_get_x(void *p) {
    return nsw_c(p)->bounds.x;
}
int jcomponent_get_y(void *p) {
    return nsw_c(p)->bounds.y;
}
int jcomponent_get_width(void *p) {
    return nsw_c(p)->bounds.width;
}
int jcomponent_get_height(void *p) {
    return nsw_c(p)->bounds.height;
}

Point nsw_abs_location(JComponent *component) {
    Point pt = {0, 0};
    for (; component; component = component->parent) {
        pt.x += component->bounds.x;
        pt.y += component->bounds.y;
    }
    return pt;
}
Point jcomponent_get_location_on_screen(void *p) {
    return nsw_abs_location(nsw_c(p));
}

void jcomponent_set_alignment_x(void *p, float a) {
    nsw_c(p)->align_x = a;
    nsw_invalidate();
}
void jcomponent_set_alignment_y(void *p, float a) {
    nsw_c(p)->align_y = a;
    nsw_invalidate();
}
float jcomponent_get_alignment_x(void *p) {
    return nsw_c(p)->align_x;
}
float jcomponent_get_alignment_y(void *p) {
    return nsw_c(p)->align_y;
}

void jcomponent_set_background(void *p, Color bg) {
    JComponent *component = nsw_c(p);
    Color old = component->bg;
    component->bg = bg;
    nsw_request_repaint();
    nsw_fire_property_int(component, "background", old, bg);
}
void jcomponent_set_foreground(void *p, Color fg) {
    JComponent *component = nsw_c(p);
    Color old = component->fg;
    component->fg = fg;
    nsw_request_repaint();
    nsw_fire_property_int(component, "foreground", old, fg);
}
Color jcomponent_get_background(void *p) {
    return nsw_effective_bg(nsw_c(p));
}
Color jcomponent_get_foreground(void *p) {
    return nsw_effective_fg(nsw_c(p));
}

Color nsw_effective_fg(JComponent *component) {
    for (; component; component = component->parent) {
        if (component->fg != Color_INHERIT) {
            return component->fg;
        }
    }
    return nsw_laf->foreground;
}
Color nsw_effective_bg(JComponent *component) {
    for (; component; component = component->parent) {
        if (component->bg != Color_INHERIT) {
            return component->bg;
        }
    }
    return nsw_laf->background;
}

void jcomponent_set_font_style(void *p, int s) {
    JComponent *component = nsw_c(p);
    int old = component->font_style;
    component->font_style = s;
    nsw_request_repaint();
    nsw_fire_property_int(component, "font", old, s);
}
int jcomponent_get_font_style(void *p) {
    return nsw_c(p)->font_style;
}
void jcomponent_set_opaque(void *p, bool o) {
    JComponent *component = nsw_c(p);
    bool old = component->opaque;
    component->opaque = o;
    nsw_request_repaint();
    nsw_fire_property_bool(component, "opaque", old, o);
}
bool jcomponent_is_opaque(void *p) {
    return nsw_c(p)->opaque;
}

void jcomponent_set_border(void *p, Border *border) {
    JComponent *component = nsw_c(p);
    Border *old = component->border;
    if (old == border) {
        return;
    }
    component->border = border;
    nsw_border_retain(border);
    nsw_invalidate();
    nsw_fire_property_change(component, "border", NULL, NULL, old, border);
    if (old) {
        nsw_border_release(old);
    }
}
Border *jcomponent_get_border(void *p) {
    return nsw_c(p)->border;
}

void jcomponent_set_name(void *p, const char *name) {
    JComponent *component = nsw_c(p);
    char *old = component->name;
    if (name) {
        component->name = nsw_strdup(name);
    } else {
        component->name = NULL;
    }
    nsw_fire_property_change(component, "name", old, component->name, NULL, NULL);
    free(old);
}
const char *jcomponent_get_name(void *p) {
    return nsw_c(p)->name;
}
void jcomponent_set_tool_tip_text(void *p, const char *t) {
    JComponent *component = nsw_c(p);
    char *old = component->tooltip;
    if (t) {
        component->tooltip = nsw_strdup(t);
    } else {
        component->tooltip = NULL;
    }
    nsw_fire_property_change(component, "toolTipText", old, component->tooltip, NULL, NULL);
    free(old);
}
const char *jcomponent_get_tool_tip_text(void *p) {
    return nsw_c(p)->tooltip;
}
void jcomponent_set_user_data(void *p, void *data) {
    nsw_c(p)->user_data = data;
}
void *jcomponent_get_user_data(void *p) {
    return nsw_c(p)->user_data;
}
JComponent *jcomponent_get_parent(void *p) {
    return nsw_c(p)->parent;
}

NswWindow *nsw_window_of(JComponent *component) {
    for (; component; component = component->parent) {
        if (nsw_is_window(component)) {
            return (NswWindow *)component;
        }
    }
    return NULL;
}
JFrame *jcomponent_get_top_level_ancestor(void *p) {
    return nsw_window_of(nsw_c(p));
}

bool nsw_is_ancestor(JComponent *anc, JComponent *component) {
    for (; component; component = component->parent) {
        if (component == anc) {
            return true;
        }
    }
    return false;
}

void jcomponent_repaint(void *p) {
    (void)nsw_c(p);
    nsw_request_repaint();
}
void jcomponent_revalidate(void *p) {
    (void)nsw_c(p);
    nsw_invalidate();
}

void jcomponent_set_paint_callback(void *p, PaintCallback cb, void *data) {
    JComponent *component = nsw_c(p);
    component->paint_cb = cb;
    component->paint_data = data;
    nsw_request_repaint();
}

/* ---------------- listeners ---------------- */
int jcomponent_add_key_listener(void *p, const KeyListener *l) {
    NswRec r = {0};
    r.u.key = *l;
    return nsw_rec_add(&nsw_c(p)->key_l, &r);
}
void jcomponent_remove_key_listener(void *p, int id) {
    nsw_rec_remove_id(&nsw_c(p)->key_l, id);
}
int jcomponent_add_mouse_listener(void *p, const MouseListener *l) {
    NswRec r = {0};
    r.u.mouse = *l;
    return nsw_rec_add(&nsw_c(p)->mouse_l, &r);
}
void jcomponent_remove_mouse_listener(void *p, int id) {
    nsw_rec_remove_id(&nsw_c(p)->mouse_l, id);
}
int jcomponent_add_mouse_wheel_listener(void *p, MouseWheelListener l, void *data) {
    NswRec r = {0};
    r.fn = (NswFn)l;
    r.data = data;
    return nsw_rec_add(&nsw_c(p)->wheel_l, &r);
}
void jcomponent_remove_mouse_wheel_listener(void *p, int id) {
    nsw_rec_remove_id(&nsw_c(p)->wheel_l, id);
}
int jcomponent_add_focus_listener(void *p, const FocusListener *l) {
    NswRec r = {0};
    r.u.focus = *l;
    return nsw_rec_add(&nsw_c(p)->focus_l, &r);
}
void jcomponent_remove_focus_listener(void *p, int id) {
    nsw_rec_remove_id(&nsw_c(p)->focus_l, id);
}

/* ---------------- focus ---------------- */
void jcomponent_request_focus(void *p) {
    JComponent *component = nsw_c(p);
    NswWindow *window = nsw_window_of(component);
    if (window) {
        nsw_set_focus(window, component);
    }
}
bool jcomponent_request_focus_in_window(void *p) {
    JComponent *component = nsw_c(p);
    NswWindow *window = nsw_window_of(component);
    if (!window || !component->focusable || !component->enabled) {
        return false;
    }
    nsw_set_focus(window, component);
    return true;
}
bool jcomponent_has_focus(void *p) {
    JComponent *component = nsw_c(p);
    NswWindow *window = nsw_window_of(component);
    return window && window->focus_owner == component && window == nsw_top_window();
}
void jcomponent_transfer_focus(void *p) {
    JComponent *component = nsw_c(p);
    NswWindow *window = nsw_window_of(component);
    if (window) {
        nsw_focus_traverse(window, component, +1);
    }
}
void jcomponent_transfer_focus_backward(void *p) {
    JComponent *component = nsw_c(p);
    NswWindow *window = nsw_window_of(component);
    if (window) {
        nsw_focus_traverse(window, component, -1);
    }
}

/* ======================= Container ======================= */
void jcontainer_insert(void *pp, void *cp, const void *cons, int index) {
    JComponent *component = nsw_c(pp);
    JComponent *c = nsw_c(cp);
    if (nsw_is_window(component)) {
        component = ((NswWindow *)component)->content_pane; /* like Swing >= 1.5 */
    }
    if (nsw_is_window(c)) {
        nsw_fatal("cannot add a window to a container");
    }
    if (nsw_is_ancestor(c, component)) {
        nsw_fatal("cannot add a component to itself");
    }
    if (c->parent) {
        jcontainer_remove(c->parent, c);
    }
    if (component->nchildren == component->cap) {
        if (component->cap) {
            component->cap = component->cap * 2;
        } else {
            component->cap = 4;
        }
        component->children =
            realloc(component->children, sizeof(JComponent *) * (size_t)component->cap);
        if (!component->children) {
            nsw_fatal("out of memory");
        }
    }
    if (index < 0 || index > component->nchildren) {
        index = component->nchildren;
    }
    memmove(&component->children[index + 1],
            &component->children[index],
            sizeof(JComponent *) * (size_t)(component->nchildren - index));
    component->children[index] = c;
    component->nchildren++;
    c->parent = component;
    if (component->layout && component->layout->cls->add) {
        component->layout->cls->add(component->layout, c, cons);
    }
    nsw_invalidate();
}

void jcontainer_add(void *p, void *c) {
    jcontainer_insert(p, c, NULL, -1);
}
void jcontainer_add_with_constraints(void *p, void *c, const void *cons) {
    jcontainer_insert(p, c, cons, -1);
}

/* "window" forgets its focus owner and default button when they are inside "removed" */
static void window_forget_inside(NswWindow *window, JComponent *removed) {
    if (window->focus_owner != NULL && nsw_is_ancestor(removed, window->focus_owner)) {
        window->focus_owner = NULL;
    }
    JComponent *default_button = (JComponent *)window->default_button;
    if (default_button != NULL && nsw_is_ancestor(removed, default_button)) {
        window->default_button = NULL;
    }
}

void jcontainer_remove(void *pp, void *cp) {
    JComponent *component = nsw_c(pp);
    JComponent *c = nsw_c(cp);
    if (nsw_is_window(component) && c->parent != component) {
        component = ((NswWindow *)component)->content_pane;
    }
    int i;
    for (i = 0; i < component->nchildren; i++) {
        if (component->children[i] == c) {
            break;
        }
    }
    if (i == component->nchildren) {
        return;
    }
    memmove(&component->children[i],
            &component->children[i + 1],
            sizeof(JComponent *) * (size_t)(component->nchildren - i - 1));
    component->nchildren--;
    if (component->layout && component->layout->cls->remove) {
        component->layout->cls->remove(component->layout, c);
    }
    /* if the focus or the default button was inside, it is lost: in the window that
     * contains the parent (even when that window is hidden) and in the visible ones */
    NswWindow *owner = nsw_window_of(component);
    if (owner != NULL) {
        window_forget_inside(owner, c);
    }
    for (int k = 0; k < nsw_window_count(); k++) {
        window_forget_inside(nsw_window_at(k), c);
    }
    c->parent = NULL;
    nsw_invalidate();
}

void jcontainer_remove_all(void *pp) {
    JComponent *component = nsw_c(pp);
    if (nsw_is_window(component)) {
        component = ((NswWindow *)component)->content_pane;
    }
    while (component->nchildren > 0) {
        jcomponent_destroy(component->children[component->nchildren - 1]);
    }
}

int jcontainer_get_component_count(void *p) {
    JComponent *component = nsw_c(p);
    if (nsw_is_window(component)) {
        component = ((NswWindow *)component)->content_pane;
    }
    return component->nchildren;
}
JComponent *jcontainer_get_component(void *p, int i) {
    JComponent *component = nsw_c(p);
    if (nsw_is_window(component)) {
        component = ((NswWindow *)component)->content_pane;
    }
    if (i >= 0 && i < component->nchildren) {
        return component->children[i];
    } else {
        return NULL;
    }
}

void jcontainer_set_layout(void *pp, LayoutManager *layout) {
    JComponent *component = nsw_c(pp);
    if (nsw_is_window(component)) {
        component = ((NswWindow *)component)->content_pane;
    }
    if (component->layout == layout) {
        return;
    }
    if (component->layout) {
        nsw_layout_release(component->layout);
    }
    component->layout = layout;
    nsw_layout_retain(layout);
    /* register existing children with the new layout */
    if (layout && layout->cls->add) {
        for (int i = 0; i < component->nchildren; i++) {
            layout->cls->add(layout, component->children[i], NULL);
        }
    }
    nsw_invalidate();
}
LayoutManager *jcontainer_get_layout(void *pp) {
    JComponent *component = nsw_c(pp);
    if (nsw_is_window(component)) {
        component = ((NswWindow *)component)->content_pane;
    }
    return component->layout;
}

void jcontainer_validate(void *p) {
    nsw_layout_component(nsw_c(p));
}

JComponent *nsw_deepest_at(JComponent *component, int ax, int ay) {
    if (!component->visible) {
        return NULL;
    }
    Point o = nsw_abs_location(component);
    if (ax < o.x || ay < o.y || ax >= o.x + component->bounds.width ||
        ay >= o.y + component->bounds.height) {
        return NULL;
    }
    for (int i = component->nchildren - 1; i >= 0; i--) { /* the last one painted is on top */
        JComponent *hit = nsw_deepest_at(component->children[i], ax, ay);
        if (hit) {
            return hit;
        }
    }
    return component;
}

JComponent *jcontainer_get_component_at(void *pp, int x, int y) {
    JComponent *component = nsw_c(pp);
    for (int i = component->nchildren - 1; i >= 0; i--) {
        JComponent *ch = component->children[i];
        Rectangle b = ch->bounds;
        if (ch->visible && x >= b.x && y >= b.y && x < b.x + b.width && y < b.y + b.height) {
            return ch;
        }
    }
    return NULL;
}

/* ---------------- tree layout and painting ---------------- */
void nsw_layout_component(JComponent *component) {
    if (component->cls->do_layout) {
        component->cls->do_layout(component);
    } else if (component->layout && component->layout->cls->layout) {
        component->layout->cls->layout(component->layout, component);
    }
    for (int i = 0; i < component->nchildren; i++) {
        nsw_layout_component(component->children[i]);
    }
}

static Rectangle rect_intersect(Rectangle a, Rectangle b) {
    int x1 = nsw_max(a.x, b.x);
    int y1 = nsw_max(a.y, b.y);
    int x2 = nsw_min(a.x + a.width, b.x + b.width);
    int y2 = nsw_min(a.y + a.height, b.y + b.height);
    return rectangle_make(x1, y1, nsw_max(0, x2 - x1), nsw_max(0, y2 - y1));
}

void nsw_paint_component(JComponent *component, const Graphics *pg) {
    if (!component->visible || component->bounds.width <= 0 || component->bounds.height <= 0) {
        return;
    }
    Graphics g = *pg;
    g.ox = pg->ox + component->bounds.x;
    g.oy = pg->oy + component->bounds.y;
    g.clip = rect_intersect(
        pg->clip,
        rectangle_make(g.ox, g.oy, component->bounds.width, component->bounds.height));
    if (g.clip.width <= 0 || g.clip.height <= 0) {
        return;
    }
    if (component->enabled) {
        g.fg = nsw_effective_fg(component);
    } else {
        g.fg = nsw_disabled_foreground(g.bg);
    }
    g.bg = nsw_effective_bg(component);
    g.style = component->font_style;

    if (component->opaque) {
        graphics_fill_rect(&g, 0, 0, component->bounds.width, component->bounds.height);
    }
    if (component->cls->paint) {
        Graphics g2 = g;
        component->cls->paint(component, &g2);
    }
    if (component->paint_cb) {
        Graphics g2 = g;
        component->paint_cb(component, &g2, component->paint_data);
    }
    if (component->border && component->border->cls->paint) {
        Graphics g2 = g;
        g2.style = 0;
        component->border->cls->paint(component->border,
                                      component,
                                      &g2,
                                      0,
                                      0,
                                      component->bounds.width,
                                      component->bounds.height);
    }
    /* children are clipped to the inner area (inside the border) */
    Insets insets = jcontainer_get_insets(component);
    Graphics gc = g;
    gc.clip = rect_intersect(g.clip,
                             rectangle_make(g.ox + insets.left,
                                            g.oy + insets.top,
                                            component->bounds.width - insets.left - insets.right,
                                            component->bounds.height - insets.top - insets.bottom));
    if (gc.clip.width <= 0 || gc.clip.height <= 0) {
        return;
    }
    for (int i = 0; i < component->nchildren; i++) {
        nsw_paint_component(component->children[i], &gc);
    }
}

/* ======================= JPanel ======================= */
const ComponentClass nsw_jpanel_class = {
    .name = "JPanel",
    .super = &nsw_jcomponent_class,
};

JPanel *jpanel_new_layout(LayoutManager *layout) {
    JComponent *component = nsw_new_component(sizeof(JComponent), &nsw_jpanel_class);
    component->opaque = true;
    component->layout = layout;
    nsw_layout_retain(layout);
    return component;
}
JPanel *jpanel_new(void) {
    return jpanel_new_layout(flowlayout_new());
}

/* ======================= client properties ======================= */
void jcomponent_put_client_property(void *p, const char *key, void *value) {
    JComponent *component = nsw_c(p);
    if (!key) {
        return;
    }
    void *old = NULL;
    int i;
    for (i = 0; i < component->client_props.n; i++) {
        NswClientProp *property = component->client_props.items[i];
        if (strcmp(property->key, key) == 0) {
            break;
        }
    }
    if (i < component->client_props.n) {
        NswClientProp *property = component->client_props.items[i];
        old = property->value;
        if (value) {
            property->value = value;
        } else {
            nsw_list_remove(&component->client_props, property);
            free(property->key);
            free(property);
        }
    } else if (value) {
        NswClientProp *property = malloc(sizeof *property);
        if (!property) {
            nsw_fatal("out of memory");
        }
        property->key = nsw_strdup(key);
        property->value = value;
        nsw_list_add(&component->client_props, property);
    }
    if (old != value) {
        nsw_fire_property_change(component, key, NULL, NULL, old, value);
    }
}

void *jcomponent_get_client_property(void *p, const char *key) {
    JComponent *component = nsw_c(p);
    if (!key) {
        return NULL;
    }
    for (int i = 0; i < component->client_props.n; i++) {
        NswClientProp *property = component->client_props.items[i];
        if (strcmp(property->key, key) == 0) {
            return property->value;
        }
    }
    return NULL;
}

/* ======================= PropertyChangeListener ======================= */
static int g_prop_next_id = 1;

static int add_prop_listener(void *p, const char *name, PropertyChangeListener l, void *data) {
    JComponent *c = nsw_c(p);
    NswPropRec *r = calloc(1, sizeof *r);
    if (!r) {
        nsw_fatal("out of memory");
    }
    r->id = g_prop_next_id;
    g_prop_next_id++;
    if (name) {
        r->name = nsw_strdup(name);
    } else {
        r->name = NULL;
    }
    r->fn = l;
    r->data = data;
    nsw_list_add(&c->prop_l, r);
    return r->id;
}
int jcomponent_add_property_change_listener(void *c, PropertyChangeListener l, void *data) {
    return add_prop_listener(c, NULL, l, data);
}
int jcomponent_add_property_change_listener_for(void *c,
                                                const char *name,
                                                PropertyChangeListener l,
                                                void *data) {
    return add_prop_listener(c, name, l, data);
}
void jcomponent_remove_property_change_listener(void *p, int id) {
    JComponent *c = nsw_c(p);
    for (int i = 0; i < c->prop_l.n; i++) {
        NswPropRec *record = c->prop_l.items[i];
        if (record->id == id) {
            nsw_list_remove(&c->prop_l, record);
            free(record->name);
            free(record);
            return;
        }
    }
}

static bool same_str(const char *a, const char *b) {
    if (!a || !b) {
        return a == b;
    }
    return strcmp(a, b) == 0;
}

void nsw_fire_property_change(JComponent *c,
                              const char *name,
                              const char *old_v,
                              const char *new_v,
                              void *old_o,
                              void *new_o) {
    if (!c || c->magic != NSW_MAGIC || c->prop_l.n == 0) {
        return;
    }
    if (same_str(old_v, new_v) && old_o == new_o) {
        return;
    }
    PropertyChangeEvent e = {
        .source = c,
        .property_name = name,
        .old_value = old_v,
        .new_value = new_v,
        .old_object = old_o,
        .new_object = new_o,
    };
    /* a copy of the ids: a listener may remove itself or others */
    int n = c->prop_l.n;
    int *ids = malloc(sizeof(int) * (size_t)(n + 1));
    if (!ids) {
        nsw_fatal("out of memory");
    }
    for (int i = 0; i < n; i++) {
        ids[i] = ((NswPropRec *)c->prop_l.items[i])->id;
    }
    for (int k = 0; k < n; k++) {
        if (c->magic != NSW_MAGIC) {
            break;
        }
        NswPropRec *record = NULL;
        for (int i = 0; i < c->prop_l.n; i++) {
            if (((NswPropRec *)c->prop_l.items[i])->id == ids[k]) {
                record = c->prop_l.items[i];
                break;
            }
        }
        if (!record || (record->name && strcmp(record->name, name) != 0)) {
            continue;
        }
        record->fn(&e, record->data);
    }
    free(ids);
}
/* "true" or "false" */
static const char *bool_text(bool value) {
    if (value) {
        return "true";
    }
    return "false";
}

void nsw_fire_property_bool(JComponent *component, const char *name, bool o, bool n) {
    if (o != n) {
        nsw_fire_property_change(component, name, bool_text(o), bool_text(n), NULL, NULL);
    }
}
void nsw_fire_property_int(JComponent *component, const char *name, int o, int n) {
    if (o == n || !component || component->prop_l.n == 0) {
        return;
    }
    char a[24];
    char b[24];
    snprintf(a, sizeof a, "%d", o);
    snprintf(b, sizeof b, "%d", n);
    nsw_fire_property_change(component, name, a, b, NULL, NULL);
}
void jcomponent_fire_property_change(void *c, const char *name, const char *o, const char *n) {
    nsw_fire_property_change(nsw_c(c), name, o, n, NULL, NULL);
}

void nsw_free_component_props(JComponent *c) {
    for (int i = 0; i < c->client_props.n; i++) {
        NswClientProp *property = c->client_props.items[i];
        free(property->key);
        free(property);
    }
    nsw_list_clear(&c->client_props);
    for (int i = 0; i < c->prop_l.n; i++) {
        NswPropRec *record = c->prop_l.items[i];
        free(record->name);
        free(record);
    }
    nsw_list_clear(&c->prop_l);
}

/* ======================= InputVerifier ======================= */
void jcomponent_set_input_verifier(void *p, InputVerifier v, void *data) {
    JComponent *component = nsw_c(p);
    component->verifier = v;
    component->verifier_data = data;
}
bool jcomponent_verify_input(void *p) {
    JComponent *component = nsw_c(p);
    if (component->verifier) {
        return component->verifier(component, component->verifier_data);
    } else {
        return true;
    }
}
void jcomponent_set_verify_input_when_focus_target(void *p, bool b) {
    nsw_c(p)->no_verify_target = !b;
}

/* the focus wants to go from "from" to "to": true if it is allowed */
bool nsw_verify_focus_change(JComponent *from, JComponent *component) {
    if (!from || from == component || from->magic != NSW_MAGIC || !from->verifier) {
        return true;
    }
    if (component) {
        /* a target that does not want verification (Cancel button), or one inside "from" */
        for (JComponent *k = component; k; k = k->parent) {
            if (k->no_verify_target) {
                return true;
            }
        }
        if (nsw_is_ancestor(from, component)) {
            return true;
        }
    }
    return from->verifier(from, from->verifier_data);
}
