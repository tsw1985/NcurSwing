/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* AbstractButton and subclasses: JButton, JToggleButton, JCheckBox, JRadioButton. ButtonGroup.
 * Menus. */
#include "nsw_internal.h"

typedef enum {
    KIND_PUSH,
    KIND_TOGGLE,
    KIND_CHECK,
    KIND_RADIO,
    KIND_MI,
    KIND_CHECK_MI,
    KIND_RADIO_MI,
    KIND_MENU
} ButtonKind;
#define IS_MENU_KIND(k) ((k) >= KIND_MI)

struct AbstractButton {
    JComponent base;
    ButtonKind kind;
    char *text;
    char *action_command;
    bool selected;
    bool armed;
    int halign;
    ButtonGroup *group;
    NswList action_l;
    NswList item_l;
    NswList change_l;
    KeyStroke accel;
    Action *action;
    NswWindow *popup; /* JMenu */
};

struct ButtonGroup {
    NswList buttons;
};

static const ComponentClass abstractbutton_class;
static bool in_menubar(AbstractButton *b);

bool nsw_is_button(const void *p) {
    return nsw_instance_of(p, &abstractbutton_class);
}
static AbstractButton *as_button(AbstractButton *button) {
    return nsw_cast(button, &abstractbutton_class);
}

/* ---------------- events ---------------- */
static void fire_action(AbstractButton *button) {
    ActionEvent e = {
        .source = button,
        .action_command = abstractbutton_get_action_command(button),
        .when = nsw_now_ms(),
    };
    if (button->action) {
        Action *action = button->action;
        if (action->enabled && action->fn) {
            action->fn(&e, action->data);
        }
        if (button->base.magic != NSW_MAGIC) {
            return;
        }
    }
    for (int i = 0; i < button->action_l.n; i++) {
        NswRec *r = NSW_REC(&button->action_l, i);
        ((ActionListener)r->fn)(&e, r->data);
        if (button->base.magic != NSW_MAGIC) {
            return; /* destroyed by the listener */
        }
    }
}
/* true while the button exists (a listener may have destroyed it: see jcomponent_destroy) */
static bool button_alive(AbstractButton *button) {
    return button->base.magic == NSW_MAGIC;
}

static void fire_item(AbstractButton *button) {
    nsw_fire_property_bool(&button->base, "selected", !button->selected, button->selected);
    if (!button_alive(button)) {
        return;
    }
    ItemEvent e;
    e.source = button;
    e.item = button;
    if (button->selected) {
        e.state_change = ItemEvent_SELECTED;
    } else {
        e.state_change = ItemEvent_DESELECTED;
    }
    for (int i = 0; i < button->item_l.n; i++) {
        NswRec *r = NSW_REC(&button->item_l, i);
        ((ItemListener)r->fn)(&e, r->data);
        if (!button_alive(button)) {
            return; /* destroyed by the listener */
        }
    }
}
static void fire_change(AbstractButton *button) {
    ChangeEvent e = {
        .source = button,
    };
    for (int i = 0; i < button->change_l.n; i++) {
        NswRec *r = NSW_REC(&button->change_l, i);
        ((ChangeListener)r->fn)(&e, r->data);
        if (!button_alive(button)) {
            return; /* destroyed by the listener */
        }
    }
}

/* ---------------- painting ---------------- */
static Dimension button_pref(JComponent *component) {
    AbstractButton *button = (AbstractButton *)component;
    int tw = nsw_string_width(button->text);
    if (IS_MENU_KIND(button->kind)) {
        if (button->kind == KIND_MENU && in_menubar(button)) {
            return dimension_make(tw + 2, 1);
        }
        int aw;
        if (button->accel.key_code) {
            aw = nsw_string_width(keystroke_to_string(button->accel)) + 3;
        } else {
            aw = 0;
        }
        return dimension_make(3 + tw + aw + 3, 1);
    }
    switch (button->kind) {
        case KIND_CHECK:
        case KIND_RADIO:
            if (tw == 0) {
                return dimension_make(3, 1); /* only the box: "[x]" */
            }
            return dimension_make(tw + 4, 1); /* "[x] text" */
        default:
            return dimension_make(tw + 4, 1);
    }
}

static bool button_focused(JComponent *component) {
    return jcomponent_has_focus(component);
}

/* the mnemonic letter to underline: none when the component is disabled */
static int shown_mnemonic(JComponent *component) {
    if (component->enabled) {
        return component->mnemonic;
    }
    return 0;
}

static void paint_push(AbstractButton *button, Graphics *g) {
    JComponent *component = &button->base;
    Insets insets = jcontainer_get_insets(component);
    int x0 = insets.left;
    int y0 = insets.top;
    int w = component->bounds.width - insets.left - insets.right;
    int h = component->bounds.height - insets.top - insets.bottom;
    bool focus = button_focused(component);
    bool down = button->armed || (button->kind == KIND_TOGGLE && button->selected);
    if (focus) {
        g->bg = nsw_laf->button_focus_bg;
        g->fg = nsw_laf->button_focus_fg;
        g->style = nsw_laf->button_focus_style;
    } else {
        g->bg = nsw_laf->button_bg;
        g->fg = nsw_laf->button_fg;
        g->style = nsw_laf->button_style;
    }
    if (component->bg != Color_INHERIT) {
        g->bg = component->bg;
    }
    if (component->fg != Color_INHERIT && !focus) {
        g->fg = component->fg;
    }
    if (button->kind == KIND_TOGGLE && button->selected && !focus) {
        g->bg = nsw_laf->selection_bg;
        g->fg = nsw_laf->selection_fg;
        g->style |= nsw_laf->selection_style;
    }
    if (button->armed) {
        g->style ^= Font_REVERSE;
    }
    if (!component->enabled) {
        g->fg = nsw_disabled_foreground(g->bg);
    }
    graphics_fill_rect(g, x0, y0, w, h);
    int tw = nsw_string_width(button->text);
    int ty = y0 + (h - 1) / 2;
    int tx = x0 + (w - tw) / 2;
    if (button->halign == SwingConstants_LEFT || button->halign == SwingConstants_LEADING) {
        tx = x0 + 2;
    } else if (button->halign == SwingConstants_RIGHT ||
               button->halign == SwingConstants_TRAILING) {
        tx = x0 + w - tw - 2;
    }
    if (nsw_laf->button_brackets || down) {
        if (down && !nsw_laf->button_brackets && nsw_laf->unicode) {
            graphics_draw_char(g, L'▸', x0, ty);
            graphics_draw_char(g, L'◂', x0 + w - 1, ty);
        } else {
            if (down) {
                graphics_draw_char(g, L'>', x0, ty);
                graphics_draw_char(g, L'<', x0 + w - 1, ty);
            } else {
                graphics_draw_char(g, L'[', x0, ty);
                graphics_draw_char(g, L']', x0 + w - 1, ty);
            }
        }
    }
    nsw_draw_mnemonic_string(g, button->text, tx, ty, shown_mnemonic(component));
}

static void paint_check(AbstractButton *button, Graphics *g) {
    JComponent *component = &button->base;
    Insets insets = jcontainer_get_insets(component);
    int h = component->bounds.height - insets.top - insets.bottom;
    int y = insets.top + (h - 1) / 2;
    bool focus = button_focused(component);
    const char *box;
    if (button->kind == KIND_CHECK) {
        if (button->selected) {
            box = "[x]";
        } else {
            box = "[ ]";
        }
    } else {
        if (button->selected) {
            box = nsw_glyph_str("(•)", "(*)");
        } else {
            box = "( )";
        }
    }
    int tw = nsw_string_width(button->text);
    if (focus) {
        Graphics g2 = *g;
        g2.bg = nsw_laf->focus_bg;
        g2.fg = nsw_laf->focus_fg;
        g2.style = nsw_laf->focus_style;
        graphics_fill_rect(&g2,
                           insets.left,
                           y,
                           nsw_min(tw + 4, component->bounds.width - insets.left - insets.right),
                           1);
        *g = g2;
    }
    graphics_draw_string(g, box, insets.left, y);
    nsw_draw_mnemonic_string(g, button->text, insets.left + 4, y, shown_mnemonic(component));
}

static bool in_menubar(AbstractButton *button) {
    JComponent *component = button->base.parent;
    return component && !nsw_is_window(component) && component->parent &&
           nsw_is_window(component->parent) &&
           ((NswWindow *)component->parent)->menu_bar == component;
}

static void paint_menu_item(AbstractButton *button, Graphics *g) {
    JComponent *component = &button->base;
    bool focus = jcomponent_has_focus(component);
    bool open = button->kind == KIND_MENU && button->popup && button->popup->showing;
    g->bg = nsw_laf->menu_bg;
    g->fg = nsw_laf->menu_fg;
    g->style = 0;
    if (focus || open) {
        g->bg = nsw_laf->menu_sel_bg;
        g->fg = nsw_laf->menu_sel_fg;
        if (nsw_laf->menu_sel_bg == Color_DEFAULT) {
            g->style = Font_REVERSE;
        }
    }
    if (!component->enabled) {
        g->fg = nsw_disabled_foreground(g->bg);
    }
    int w = component->bounds.width;
    graphics_fill_rect(g, 0, 0, w, 1);
    if (in_menubar(button)) {
        nsw_draw_mnemonic_string(g, button->text, 1, 0, component->mnemonic);
        return;
    }
    if (button->kind == KIND_CHECK_MI && button->selected) {
        graphics_draw_char(g, nsw_glyph(L'✓', L'x'), 1, 0);
    }
    if (button->kind == KIND_RADIO_MI && button->selected) {
        graphics_draw_char(g, nsw_glyph(L'•', L'*'), 1, 0);
    }
    nsw_draw_mnemonic_string(g, button->text, 3, 0, shown_mnemonic(component));
    if (button->kind == KIND_MENU) {
        graphics_draw_char(g, nsw_glyph(L'▶', L'>'), w - 2, 0);
    } else if (button->accel.key_code) {
        const char *a = keystroke_to_string(button->accel);
        graphics_draw_string(g, a, w - 2 - nsw_string_width(a), 0);
    }
}

static void button_paint(JComponent *component, Graphics *g) {
    AbstractButton *button = (AbstractButton *)component;
    if (IS_MENU_KIND(button->kind)) {
        paint_menu_item(button, g);
    } else if (button->kind == KIND_CHECK || button->kind == KIND_RADIO) {
        paint_check(button, g);
    } else {
        paint_push(button, g);
    }
}

/* ---------------- input ---------------- */
static void button_key(JComponent *component, KeyEvent *e) {
    if (e->modifiers & (InputEvent_CTRL_DOWN_MASK | InputEvent_ALT_DOWN_MASK)) {
        return;
    }
    AbstractButton *button = (AbstractButton *)component;
    if (IS_MENU_KIND(button->kind)) {
        NswWindow *w = nsw_window_of(component);
        bool sub = w && w->popup_parent;
        if (e->key_code == VK_RIGHT) {
            if (button->kind == KIND_MENU && !in_menubar(button)) {
                nsw_menu_open(component, true);
            } else if (w && w->invoker && nsw_is_menu(w->invoker)) {
                /* from a submenu: go to the next menu in the bar */
                NswWindow *root = w;
                while (root->popup_parent) {
                    root = root->popup_parent;
                }
                if (root->invoker) {
                    nsw_menubar_open_adjacent(root->invoker, +1);
                }
            }
            e->consumed = true;
            return;
        }
        if (e->key_code == VK_LEFT) {
            if (sub) {
                jframe_set_visible(w, false);
            } else if (w && w->invoker) {
                nsw_menubar_open_adjacent(w->invoker, -1);
            }
            e->consumed = true;
            return;
        }
        if (e->key_code == VK_ENTER || e->key_code == VK_SPACE) {
            e->consumed = true;
            abstractbutton_do_click(button);
        }
        return;
    }
    /* Enter only presses push buttons; on check boxes it goes to the default button, as in Swing */
    bool enter_ok = (button->kind == KIND_PUSH || button->kind == KIND_TOGGLE);
    if (e->key_code == VK_SPACE || (enter_ok && e->key_code == VK_ENTER)) {
        e->consumed = true;
        abstractbutton_do_click((AbstractButton *)component);
    }
}

static JComponent *g_menu_just_closed = NULL;

static void button_mouse(JComponent *component, MouseEvent *e) {
    AbstractButton *button = (AbstractButton *)component;
    if (IS_MENU_KIND(button->kind)) {
        if (e->id == MouseEvent_MOUSE_MOVED) {
            NswWindow *window = nsw_window_of(component);
            if (window && nsw_is_popup(&window->base) && nsw_can_focus(component)) {
                nsw_set_focus(window, component);
            }
            return;
        }
        if (e->button != 1) {
            return;
        }
        if (button->kind == KIND_MENU && e->id == MouseEvent_MOUSE_PRESSED) {
            e->consumed = true;
            if (g_menu_just_closed == component) {
                g_menu_just_closed = NULL;
                return;
            }
            if (button->popup && button->popup->showing) {
                jframe_set_visible(button->popup, false);
            } else {
                bool focus_first_item = !in_menubar(button);
                nsw_menu_open(component, focus_first_item);
            }
        } else if (button->kind != KIND_MENU && e->id == MouseEvent_MOUSE_RELEASED) {
            e->consumed = true;
            abstractbutton_do_click(button);
        }
        return;
    }
    if (e->button != MouseEvent_BUTTON1) {
        return;
    }
    if (e->id == MouseEvent_MOUSE_PRESSED) {
        button->armed = (button->kind == KIND_PUSH);
    } else if (e->id == MouseEvent_MOUSE_RELEASED) {
        button->armed = false;
    } else if (e->id == MouseEvent_MOUSE_CLICKED) {
        e->consumed = true;
        abstractbutton_do_click(button);
    }
}

static void button_mnemonic(JComponent *component) {
    AbstractButton *button = (AbstractButton *)component;
    if (button->kind == KIND_MENU) {
        nsw_menu_open(component, true);
        return;
    }
    if (IS_MENU_KIND(button->kind)) {
        abstractbutton_do_click(button);
        return;
    }
    jcomponent_request_focus(component);
    abstractbutton_do_click((AbstractButton *)component);
}

static void button_destroy(JComponent *component) {
    AbstractButton *button = (AbstractButton *)component;
    if (button->group) {
        nsw_list_remove(&button->group->buttons, button);
    }
    if (button->action) {
        nsw_action_unlink(button->action, button);
    }
    if (button->popup) {
        button->popup->on_close = NULL;
        jframe_set_visible(button->popup, false);
        jcomponent_destroy(button->popup);
    }
    if (g_menu_just_closed == component) {
        g_menu_just_closed = NULL;
    }
    free(button->text);
    free(button->action_command);
    nsw_list_free_all(&button->action_l);
    nsw_list_free_all(&button->item_l);
    nsw_list_free_all(&button->change_l);
}

static const ComponentClass abstractbutton_class = {
    .name = "AbstractButton",
    .super = &nsw_jcomponent_class,
    .paint = button_paint,
    .preferred_size = button_pref,
    .process_key = button_key,
    .process_mouse = button_mouse,
    .mnemonic_activate = button_mnemonic,
    .destroy = button_destroy,
};
#define SUBCLASS(var, nm)                     \
    static const ComponentClass var = {       \
        .name = nm,                           \
        .super = &abstractbutton_class,       \
        .paint = button_paint,                \
        .preferred_size = button_pref,        \
        .process_key = button_key,            \
        .process_mouse = button_mouse,        \
        .mnemonic_activate = button_mnemonic, \
        .destroy = button_destroy,            \
    }
SUBCLASS(jbutton_class, "JButton");
SUBCLASS(jtogglebutton_class, "JToggleButton");
SUBCLASS(jcheckbox_class, "JCheckBox");
SUBCLASS(jradiobutton_class, "JRadioButton");
SUBCLASS(jmenuitem_class, "JMenuItem");
SUBCLASS(jcheckboxmenuitem_class, "JCheckBoxMenuItem");
SUBCLASS(jradiobuttonmenuitem_class, "JRadioButtonMenuItem");
SUBCLASS(jmenu_class, "JMenu");

static AbstractButton *
new_button(const ComponentClass *cls, ButtonKind kind, const char *text, bool sel) {
    AbstractButton *button = nsw_new_component(sizeof(AbstractButton), cls);
    button->kind = kind;
    button->text = nsw_strdup(text);
    button->selected = sel;
    button->halign = SwingConstants_CENTER;
    button->base.focusable = true;
    return button;
}

JButton *jbutton_new(const char *t) {
    return new_button(&jbutton_class, KIND_PUSH, t, false);
}
JToggleButton *jtogglebutton_new(const char *t) {
    return new_button(&jtogglebutton_class, KIND_TOGGLE, t, false);
}
JToggleButton *jtogglebutton_new_selected(const char *t, bool s) {
    return new_button(&jtogglebutton_class, KIND_TOGGLE, t, s);
}
JCheckBox *jcheckbox_new(const char *t) {
    return new_button(&jcheckbox_class, KIND_CHECK, t, false);
}
JCheckBox *jcheckbox_new_selected(const char *t, bool s) {
    return new_button(&jcheckbox_class, KIND_CHECK, t, s);
}
JRadioButton *jradiobutton_new(const char *t) {
    return new_button(&jradiobutton_class, KIND_RADIO, t, false);
}
JRadioButton *jradiobutton_new_selected(const char *t, bool s) {
    return new_button(&jradiobutton_class, KIND_RADIO, t, s);
}

/* ---------------- API ---------------- */
void abstractbutton_set_text(AbstractButton *button, const char *t) {
    as_button(button);
    char *old = button->text;
    button->text = nsw_strdup(t);
    nsw_invalidate();
    nsw_fire_property_change(&button->base, "text", old, button->text, NULL, NULL);
    free(old);
}
const char *abstractbutton_get_text(AbstractButton *button) {
    return as_button(button)->text;
}
void abstractbutton_set_mnemonic(AbstractButton *button, wchar_t k) {
    as_button(button)->base.mnemonic = k;
}
void abstractbutton_set_action_command(AbstractButton *button, const char *cmd) {
    as_button(button);
    nsw_set_string(&button->action_command, cmd);
}
const char *abstractbutton_get_action_command(AbstractButton *button) {
    as_button(button);
    if (button->action_command) {
        return button->action_command;
    } else {
        return button->text;
    }
}
void abstractbutton_set_horizontal_alignment(AbstractButton *button, int a) {
    as_button(button)->halign = a;
}
bool abstractbutton_is_selected(AbstractButton *button) {
    return as_button(button)->selected;
}

void abstractbutton_set_selected(AbstractButton *button, bool s) {
    as_button(button);
    if (button->selected == s) {
        return;
    }
    if (s && button->group) {
        for (int i = 0; i < button->group->buttons.n; i++) {
            AbstractButton *o = button->group->buttons.items[i];
            if (o != button && o->selected) {
                o->selected = false;
                fire_item(o);
                if (button_alive(o)) {
                    fire_change(o);
                }
                if (!button_alive(button) || button->group == NULL) {
                    return; /* a listener destroyed this button or its group changed */
                }
            }
        }
    }
    button->selected = s;
    fire_item(button);
    if (button_alive(button)) {
        fire_change(button);
    }
}

void abstractbutton_do_click(AbstractButton *button) {
    as_button(button);
    if (!button->base.enabled) {
        return;
    }
    if (button->kind == KIND_MENU) {
        nsw_menu_open(&button->base, true);
        return;
    }
    if (IS_MENU_KIND(button->kind)) {
        nsw_close_all_popups();
        if (button->kind == KIND_CHECK_MI) {
            abstractbutton_set_selected(button, !button->selected);
        } else if (button->kind == KIND_RADIO_MI && !button->selected) {
            abstractbutton_set_selected(button, true);
        }
        if (button_alive(button)) {
            fire_action(button);
        }
        return;
    }
    if (button->kind == KIND_RADIO || (button->kind == KIND_TOGGLE && button->group) ||
        (button->kind == KIND_CHECK && button->group)) {
        if (!button->selected) {
            abstractbutton_set_selected(button, true);
        }
    } else if (button->kind != KIND_PUSH) {
        abstractbutton_set_selected(button, !button->selected);
    }
    if (button_alive(button)) { /* an item listener may have destroyed it */
        fire_action(button);
    }
}

void abstractbutton_add_action_listener(AbstractButton *button, ActionListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&as_button(button)->action_l, &r);
}
void abstractbutton_remove_action_listener(AbstractButton *button, ActionListener l, void *data) {
    nsw_rec_remove_fn(&as_button(button)->action_l, (NswFn)l, data);
}
void abstractbutton_add_item_listener(AbstractButton *button, ItemListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&as_button(button)->item_l, &r);
}
void abstractbutton_remove_item_listener(AbstractButton *button, ItemListener l, void *data) {
    nsw_rec_remove_fn(&as_button(button)->item_l, (NswFn)l, data);
}
void abstractbutton_add_change_listener(AbstractButton *button, ChangeListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&as_button(button)->change_l, &r);
}
void abstractbutton_remove_change_listener(AbstractButton *button, ChangeListener l, void *data) {
    nsw_rec_remove_fn(&as_button(button)->change_l, (NswFn)l, data);
}

/* ======================= ButtonGroup ======================= */
ButtonGroup *buttongroup_new(void) {
    ButtonGroup *group = calloc(1, sizeof *group);
    if (!group) {
        nsw_fatal("out of memory");
    }
    return group;
}

void buttongroup_add(ButtonGroup *group, AbstractButton *button) {
    as_button(button);
    if (button->group) {
        buttongroup_remove(button->group, button);
    }
    /* if one is already selected, the new one is deselected (as in Swing) */
    if (button->selected && buttongroup_get_selection(group)) {
        button->selected = false;
    }
    button->group = group;
    nsw_list_add(&group->buttons, button);
}

void buttongroup_remove(ButtonGroup *group, AbstractButton *button) {
    if (nsw_list_remove(&group->buttons, button)) {
        button->group = NULL;
    }
}

AbstractButton *buttongroup_get_selection(ButtonGroup *group) {
    for (int i = 0; i < group->buttons.n; i++) {
        AbstractButton *button = group->buttons.items[i];
        if (button->selected) {
            return button;
        }
    }
    return NULL;
}

void buttongroup_clear_selection(ButtonGroup *group) {
    for (int i = 0; i < group->buttons.n; i++) {
        AbstractButton *button = group->buttons.items[i];
        if (button->selected) {
            button->selected = false;
            fire_item(button);
            fire_change(button);
        }
    }
}

int buttongroup_get_button_count(ButtonGroup *group) {
    return group->buttons.n;
}

void buttongroup_free(ButtonGroup *group) {
    if (!group) {
        return;
    }
    for (int i = 0; i < group->buttons.n; i++) {
        ((AbstractButton *)group->buttons.items[i])->group = NULL;
    }
    nsw_list_clear(&group->buttons);
    free(group);
}

KeyStroke nsw_button_accelerator(const void *p) {
    if (nsw_is_button(p)) {
        return ((const AbstractButton *)p)->accel;
    } else {
        return KeyStroke_NONE;
    }
}

/* ======================= Actions on buttons ======================= */
void abstractbutton_set_tool_tip_text(AbstractButton *button, const char *t) {
    jcomponent_set_tool_tip_text(button, t);
}

void abstractbutton_set_action(AbstractButton *button, Action *action) {
    as_button(button);
    if (button->action) {
        nsw_action_unlink(button->action, button);
    }
    button->action = action;
    if (!action) {
        return;
    }
    nsw_list_add(&action->comps, button);
    abstractbutton_set_text(button, action->name);
    if (action->mnemonic) {
        button->base.mnemonic = action->mnemonic;
    }
    if (action->tooltip) {
        jcomponent_set_tool_tip_text(button, action->tooltip);
    }
    if (IS_MENU_KIND(button->kind) && action->accel.key_code) {
        button->accel = action->accel;
    }
    if (action->command) {
        abstractbutton_set_action_command(button, action->command);
    }
    button->base.enabled = action->enabled;
}
JButton *jbutton_new_action(Action *action) {
    JButton *b = jbutton_new(action->name);
    abstractbutton_set_action(b, action);
    return b;
}

/* ======================= Menus ======================= */
bool nsw_is_menu(const void *p) {
    return nsw_instance_of(p, &jmenu_class);
}
bool nsw_is_menu_item(const void *p) {
    return nsw_is_button(p) && IS_MENU_KIND(((const AbstractButton *)p)->kind);
}

static const ComponentClass jmenubar_class = {
    .name = "JMenuBar",
    .super = &nsw_jcomponent_class,
};

JMenuBar *jmenubar_new(void) {
    JComponent *component = nsw_new_component(sizeof(JComponent), &jmenubar_class);
    component->layout = flowlayout_new_full(FlowLayout_LEFT, 0, 0);
    nsw_layout_retain(component->layout);
    component->opaque = true;
    component->bg = Color_INHERIT;
    return component;
}

static void menubar_colors(JComponent *bar) {
    bar->bg = nsw_laf->menu_bg;
    bar->fg = nsw_laf->menu_fg;
}

JMenu *jmenubar_add(JMenuBar *bar, JMenu *menu) {
    nsw_cast(bar, &jmenubar_class);
    menubar_colors(bar);
    jcontainer_add(bar, menu);
    return menu;
}

JPopupMenu *jpopupmenu_new(void) {
    NswWindow *window = nsw_popup_new();
    JComponent *component = window->content_pane;
    jcontainer_set_layout(component, boxlayout_new(component, BoxLayout_Y_AXIS));
    window->base.border = borderfactory_create_line_border(Color_INHERIT);
    nsw_border_retain(window->base.border);
    window->base.bg = nsw_laf->menu_bg;
    window->base.fg = nsw_laf->menu_fg;
    return window;
}

static void prep_item(AbstractButton *button) {
    button->base.max = dimension_make(NSW_INFINITE, 1);
    button->base.max_set = true;
}

JMenuItem *jpopupmenu_add(JPopupMenu *p, JMenuItem *item) {
    as_button(item);
    prep_item(item);
    jcontainer_add(((NswWindow *)p)->content_pane, item);
    return item;
}
JMenuItem *jpopupmenu_add_action(JPopupMenu *p, Action *action) {
    return jpopupmenu_add(p, jmenuitem_new_action(action));
}
void jpopupmenu_add_separator(JPopupMenu *p) {
    JSeparator *s = jseparator_new();
    jcontainer_add(((NswWindow *)p)->content_pane, s);
}
void jpopupmenu_show(JPopupMenu *p, void *invoker, int x, int y) {
    JComponent *inv;
    if (invoker) {
        inv = nsw_c(invoker);
    } else {
        inv = NULL;
    }
    Point o;
    if (inv) {
        o = nsw_abs_location(inv);
    } else {
        o = point_make(0, 0);
    }
    nsw_close_all_popups();
    p->popup_parent = NULL;
    p->size_set = false;
    nsw_popup_show(p, inv, o.x + x, o.y + y);
    JComponent *component = nsw_first_focusable(&p->base);
    if (component) {
        nsw_set_focus(p, component);
    }
}
void jpopupmenu_set_visible(JPopupMenu *p, bool v) {
    if (!v) {
        jframe_set_visible(p, false);
    } else {
        jpopupmenu_show(p, NULL, p->base.bounds.x, p->base.bounds.y);
    }
}
bool jpopupmenu_is_visible(JPopupMenu *p) {
    return p->showing;
}

static void menu_popup_closed(NswWindow *window, void *data) {
    (void)window;
    g_menu_just_closed = data;
}

JMenu *jmenu_new(const char *text) {
    AbstractButton *button = new_button(&jmenu_class, KIND_MENU, text, false);
    button->popup = jpopupmenu_new();
    button->popup->on_close = menu_popup_closed;
    button->popup->on_close_data = button;
    button->base.focusable = true;
    return button;
}
static AbstractButton *as_menu(JMenu *m) {
    return nsw_cast(m, &jmenu_class);
}
JMenuItem *jmenu_add(JMenu *m, JMenuItem *item) {
    return jpopupmenu_add(as_menu(m)->popup, item);
}
JMenuItem *jmenu_add_action(JMenu *m, Action *action) {
    return jmenu_add(m, jmenuitem_new_action(action));
}
void jmenu_add_separator(JMenu *m) {
    jpopupmenu_add_separator(as_menu(m)->popup);
}
int jmenu_get_item_count(JMenu *m) {
    return as_menu(m)->popup->content_pane->nchildren;
}
JPopupMenu *jmenu_get_popup_menu(JMenu *m) {
    return as_menu(m)->popup;
}

void nsw_menu_open(JComponent *component, bool focus_first) {
    AbstractButton *button = as_menu((JMenu *)component);
    if (!component->enabled) {
        return;
    }
    NswWindow *w = nsw_window_of(component);
    if (!w) {
        return;
    }
    Point o = nsw_abs_location(component);
    NswWindow *window = button->popup;
    g_menu_just_closed = NULL;
    if (nsw_is_popup(&w->base)) {
        nsw_close_popups_above(w);
        window->popup_parent = w;
        window->size_set = false;
        nsw_popup_show(window, component, w->base.bounds.x + w->base.bounds.width, o.y - 1);
    } else {
        nsw_close_all_popups();
        window->popup_parent = NULL;
        window->size_set = false;
        nsw_popup_show(window, component, o.x, o.y + 1);
    }
    JComponent *f = nsw_first_focusable(&window->base);
    if (f) {
        nsw_set_focus(window, f);
    }
    (void)focus_first;
}

void nsw_menubar_open_adjacent(JComponent *menu, int dir) {
    JComponent *bar = menu->parent;
    if (!bar || bar->cls != &jmenubar_class) {
        return;
    }
    int n = bar->nchildren;
    int idx = -1;
    for (int i = 0; i < n; i++) {
        if (bar->children[i] == menu) {
            idx = i;
        }
    }
    if (idx < 0) {
        return;
    }
    for (int k = 1; k <= n; k++) {
        JComponent *component = bar->children[((idx + dir * k) % n + n) % n];
        if (component->visible && component->enabled && nsw_is_menu(component)) {
            nsw_menu_open(component, true);
            return;
        }
    }
}

static bool accel_scan(JComponent *component, KeyEvent *e) {
    for (int i = 0; i < component->nchildren; i++) {
        JComponent *ch = component->children[i];
        if (nsw_is_button(ch)) {
            AbstractButton *button = (AbstractButton *)ch;
            if (button->kind == KIND_MENU) {
                if (accel_scan(button->popup->content_pane, e)) {
                    return true;
                }
                continue;
            }
            if (IS_MENU_KIND(button->kind) && nsw_keystroke_matches(button->accel, e) &&
                ch->enabled && ch->visible) {
                e->consumed = true;
                abstractbutton_do_click(button);
                return true;
            }
        }
    }
    return false;
}

bool nsw_menu_accelerator(NswWindow *w, KeyEvent *e) {
    for (NswWindow *window = w; window; window = window->owner) {
        if (window->menu_bar && accel_scan(window->menu_bar, e)) {
            return true;
        }
        if (window->kind == NSW_WIN_FRAME) {
            break;
        }
    }
    /* from a menu popup: use the menu bar of the window below */
    if (nsw_is_popup(&w->base)) {
        for (int i = nsw_window_count() - 1; i >= 0; i--) {
            NswWindow *window = nsw_window_at(i);
            if (!nsw_is_popup(&window->base)) {
                if (window->menu_bar) {
                    return accel_scan(window->menu_bar, e);
                } else {
                    return false;
                }
            }
        }
    }
    return false;
}

static AbstractButton *new_mi(const ComponentClass *cls, ButtonKind k, const char *t, bool sel) {
    AbstractButton *button = new_button(cls, k, t, sel);
    button->halign = SwingConstants_LEFT;
    return button;
}
JMenuItem *jmenuitem_new(const char *t) {
    return new_mi(&jmenuitem_class, KIND_MI, t, false);
}
JMenuItem *jmenuitem_new_mnemonic(const char *t, wchar_t m) {
    AbstractButton *button = jmenuitem_new(t);
    button->base.mnemonic = m;
    return button;
}
JMenuItem *jmenuitem_new_action(Action *action) {
    AbstractButton *button = jmenuitem_new(action->name);
    abstractbutton_set_action(button, action);
    return button;
}
JCheckBoxMenuItem *jcheckboxmenuitem_new(const char *t, bool s) {
    return new_mi(&jcheckboxmenuitem_class, KIND_CHECK_MI, t, s);
}
JRadioButtonMenuItem *jradiobuttonmenuitem_new(const char *t, bool s) {
    return new_mi(&jradiobuttonmenuitem_class, KIND_RADIO_MI, t, s);
}
void jmenuitem_set_accelerator(JMenuItem *i, KeyStroke ks) {
    as_button(i)->accel = ks;
    nsw_invalidate();
}
KeyStroke jmenuitem_get_accelerator(JMenuItem *i) {
    return as_button(i)->accel;
}
