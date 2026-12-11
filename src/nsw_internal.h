/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* NcurSwing internal header: do NOT include it from your applications. */
#ifndef NSW_INTERNAL_H
#define NSW_INTERNAL_H

#ifndef NCURSES_WIDECHAR
#define NCURSES_WIDECHAR 1
#endif
#include <curses.h>
#include <stdlib.h>
#include <string.h>
#include "nswing.h"

/* Everything declared from here on is internal: it is not exported from libnswing.so, so no
 * program can use it by accident, and it may change in any version (only include/ is the
 * stable API, see "Compatibility" in README.md). */
#pragma GCC visibility push(hidden)

#define NSW_MAGIC 0x4E535743u

/* ---------------- dynamic lists ---------------- */
typedef struct NswList {
    void **items;
    int n;
    int cap;
} NswList;
void nsw_list_add(NswList *list, void *item);
void nsw_list_insert(NswList *list, int index, void *item);
bool nsw_list_remove(NswList *list, void *item);
int nsw_list_index(const NswList *list, const void *item);
void nsw_list_clear(NswList *list);    /* does not free the elements */
void nsw_list_free_all(NswList *list); /* free() on each element */

/* ---------------- listener records ---------------- */
typedef void (*NswFn)(void);
typedef struct NswRec {
    int id;
    NswFn fn;
    void *data;
    union {
        KeyListener key;
        MouseListener mouse;
        FocusListener focus;
        WindowListener window;
        DocumentListener doc;
        MouseMotionListener motion;
    } u;
} NswRec;
int nsw_rec_add(NswList *list, const NswRec *record);
void nsw_rec_remove_id(NswList *list, int id);
void nsw_rec_remove_fn(NswList *list, NswFn fn, void *data);
#define NSW_REC(l, i) ((NswRec *)(l)->items[i])

/* ---------------- component classes ("vtables") ---------------- */
typedef struct ComponentClass ComponentClass;
struct ComponentClass {
    const char *name;
    const ComponentClass *super;
    void (*paint)(JComponent *c, Graphics *g);  /* paintComponent */
    Dimension (*preferred_size)(JComponent *c); /* without insets */
    Dimension (*maximum_size)(JComponent *c);   /* optional */
    void (*process_key)(JComponent *c, KeyEvent *e);
    void (*process_mouse)(JComponent *c, MouseEvent *e);
    void (*focus_changed)(JComponent *c, bool gained);
    void (*mnemonic_activate)(JComponent *c);
    void (*do_layout)(JComponent *c);          /* replaces the layout */
    void (*destroy)(JComponent *c);            /* frees its own fields */
    Dimension (*viewport_size)(JComponent *c); /* Scrollable.getPreferredScrollableViewportSize */
    bool (*tracks_width)(JComponent *c);       /* Scrollable.getScrollableTracksViewportWidth */
    bool (*tracks_height)(JComponent *c);
    bool (*mnemonic_match)(JComponent *c, wchar_t ch); /* multiple mnemonics (tabs) */
};

struct JComponent {
    unsigned magic;
    const ComponentClass *cls;
    JComponent *parent;
    Rectangle bounds; /* relative to the parent */
    Dimension pref;
    Dimension min;
    Dimension max;
    bool pref_set;
    bool min_set;
    bool max_set;
    bool visible;
    bool enabled;
    bool focusable;
    bool opaque;
    float align_x;
    float align_y;
    Color fg;
    Color bg;
    int font_style;
    wchar_t mnemonic;
    char *name;
    char *tooltip;
    void *user_data;
    Border *border;
    LayoutManager *layout;
    JComponent **children;
    int nchildren;
    int cap;
    NswList key_l;
    NswList mouse_l;
    NswList wheel_l;
    NswList focus_l;
    NswList motion_l;
    NswList bindings;       /* KeyBinding* (InputMap + ActionMap) */
    JComponent *popup_menu; /* setComponentPopupMenu */
    PaintCallback paint_cb;
    void *paint_data;
    /* 0.4.0 */
    NswList client_props; /* NswClientProp* (putClientProperty) */
    NswList prop_l;       /* NswPropRec* (PropertyChangeListener) */
    InputVerifier verifier;
    void *verifier_data;
    bool no_verify_target; /* !verifyInputWhenFocusTarget */
};

/* ---------------- client properties and property change (component.c) ---------------- */
typedef struct NswClientProp {
    char *key;
    void *value;
} NswClientProp;
typedef struct NswPropRec {
    int id;
    char *name;
    PropertyChangeListener fn;
    void *data;
} NswPropRec;
void nsw_fire_property_change(JComponent *component,
                              const char *name,
                              const char *old_v,
                              const char *new_v,
                              void *old_o,
                              void *new_o);
void nsw_fire_property_bool(JComponent *component, const char *name, bool old_v, bool new_v);
void nsw_fire_property_int(JComponent *component, const char *name, int old_v, int new_v);
void nsw_free_component_props(JComponent *component);

extern const ComponentClass nsw_jcomponent_class;
extern const ComponentClass nsw_jpanel_class;

void *nsw_new_component(size_t size, const ComponentClass *cls);
JComponent *nsw_c(void *p); /* checks and converts */
bool nsw_instance_of(const void *p, const ComponentClass *cls);
void *nsw_cast(void *p, const ComponentClass *cls);
Color nsw_effective_fg(JComponent *component);
Color nsw_effective_bg(JComponent *component);
Point nsw_abs_location(JComponent *component);
NswWindow *nsw_window_of(JComponent *component);
bool nsw_is_ancestor(JComponent *anc, JComponent *component);
void nsw_paint_component(JComponent *component, const Graphics *parent_g);
void nsw_layout_component(JComponent *component);
JComponent *nsw_deepest_at(JComponent *component, int ax, int ay);
/* prints the message and stops the program: it never returns */
_Noreturn void nsw_fatal(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

/* ---------------- layouts and borders ---------------- */
typedef struct LayoutClass {
    void (*add)(LayoutManager *l, JComponent *comp, const void *constraints);
    void (*remove)(LayoutManager *l, JComponent *comp);
    Dimension (*preferred)(LayoutManager *l, JComponent *parent);
    Dimension (*minimum)(LayoutManager *l, JComponent *parent);
    void (*layout)(LayoutManager *l, JComponent *parent);
    void (*destroy)(LayoutManager *l);
    const char *name;
} LayoutClass;
struct LayoutManager {
    const LayoutClass *cls;
    int users; /* containers using it: the last one frees it */
};
void nsw_layout_retain(LayoutManager *layout);
void nsw_layout_release(LayoutManager *layout);

typedef struct BorderClass {
    Insets (*insets)(Border *b, JComponent *c);
    void (*paint)(Border *b, JComponent *c, Graphics *g, int x, int y, int w, int h);
    void (*destroy)(Border *b);
} BorderClass;
struct Border {
    const BorderClass *cls;
    int users; /* components (or compound/titled borders) using it: the last one frees it */
};
void nsw_border_retain(Border *border);
void nsw_border_release(Border *border);

/* ---------------- graphics ---------------- */
struct Graphics {
    WINDOW *win;
    int ox;
    int oy;         /* absolute origin */
    Rectangle clip; /* absolute clip */
    Color fg;
    Color bg;
    int style; /* Font_* */
};
void graphics_init_screen(Graphics *g);
Color nsw_disabled_foreground(Color bg); /* disabled_fg, but never invisible on bg */
void nsw_draw_mnemonic_string(Graphics *g, const char *text, int x, int y, wchar_t mnemonic);
void nsw_draw_wcs(Graphics *g, const wchar_t *s, int n, int x, int y);
const wchar_t *nsw_box_chars(int style); /* h v tl tr bl br */
void nsw_reset_color_pairs(void);
void nsw_draw_shadow(Rectangle r);

/* ---------------- text ---------------- */
void *nsw_malloc(size_t size);                    /* never returns NULL */
void *nsw_realloc(void *old_memory, size_t size); /* never returns NULL */
char *nsw_strdup(const char *s);
void nsw_set_string(char **slot, const char *value); /* copies first, then frees the old */
int nsw_string_width(const char *utf8);              /* width in cells (public: nswing_) */
wchar_t *nsw_utf8_to_wcs(const char *s, int *out_len);
char *nsw_wcs_to_utf8(const wchar_t *s, int len);
int nsw_wcs_width(const wchar_t *s, int n);
int nsw_wc_width(wchar_t c);

/* ---------------- windows ---------------- */
#define NSW_WIN_FRAME  0
#define NSW_WIN_DIALOG 1
#define NSW_WIN_POPUP  2
struct NswWindow {
    JComponent base;
    int kind;
    bool modal;
    bool shadow;
    bool resizable;
    NswWindow *owner;
    JComponent *menu_bar;
    NswWindow *popup_parent; /* menu chain */
    JComponent *invoker;
    void (*on_close)(NswWindow *w, void *data);
    void *on_close_data;
    char *title;
    JComponent *content_pane;
    int close_op;
    bool decorated;
    bool size_set;
    bool loc_set;
    bool centered;
    bool maximized;
    bool showing;
    bool opened;
    bool disposed;
    JComponent *focus_owner;
    AbstractButton *default_button;
    NswList window_l;
};
extern const ComponentClass nsw_jframe_class;
extern const ComponentClass nsw_jdialog_class;
extern const ComponentClass nsw_popup_class;
NswWindow *nsw_popup_new(void);
void nsw_popup_show(NswWindow *window, JComponent *invoker, int ax, int ay);
void nsw_windows_forget(JComponent *component); /* no window keeps a pointer to "c" (destroyed) */
void nsw_free_destroyed_components(void);       /* only between events: see jcomponent_destroy */
void nsw_close_popups_above(NswWindow *keep);   /* closes popups above keep */
void nsw_close_all_popups(void);
bool nsw_is_popup(const JComponent *component);
void nsw_run_modal(NswWindow *window);
bool nsw_is_window(const JComponent *component);
void nsw_window_fit(NswWindow *window);
void nsw_window_closing(NswWindow *window);
void nsw_window_handle_mouse_decoration(NswWindow *window, MouseEvent *e);

/* ---------------- EDT / global state (events.c) ---------------- */
extern bool nsw_initialized;
void nsw_ensure_init(void);
void nsw_invalidate(void); /* relayout + repaint */
void nsw_request_repaint(void);
void nsw_set_cursor(int ax, int ay); /* visible cursor (text field) */
long nsw_now_ms(void);
int nsw_window_count(void);
NswWindow *nsw_window_at(int i);
NswWindow *nsw_top_window(void);
void nsw_window_stack_push(NswWindow *window);
void nsw_window_stack_remove(NswWindow *window);
void nsw_forget_component(JComponent *component);
bool nsw_set_focus(NswWindow *window,
                   JComponent *component); /* false: refused by an InputVerifier */
bool nsw_verify_focus_change(JComponent *from, JComponent *component);
void nsw_focus_traverse(NswWindow *window, JComponent *from, int dir);
JComponent *nsw_first_focusable(JComponent *root);
bool nsw_can_focus(JComponent *component);
void nsw_show_tooltip(const char *text, int ax, int ay);
bool nsw_text_has_focus(void);
extern JComponent *nsw_mouse_capture; /* component receiving drags */
bool nsw_edt_running(void);           /* inside nswing_main_loop (or a modal loop) */
void nsw_run_pending_later(void);     /* runs the queued invokeLater tasks now */

/* ---------------- Actions / KeyStroke ---------------- */
struct Action {
    char *name;
    char *tooltip;
    char *command;
    ActionListener fn;
    void *data;
    bool enabled;
    bool selected;
    KeyStroke accel;
    wchar_t mnemonic;
    NswList comps; /* linked components */
    int bindings;  /* key bindings (InputMap/ActionMap) that use it */
};
typedef struct KeyBinding {
    int condition;
    KeyStroke ks;
    char *key;
    Action *action;
} KeyBinding;
bool nsw_process_bindings(JComponent *component, int condition, KeyEvent *e);
bool nsw_keystroke_matches(KeyStroke ks, const KeyEvent *e);
void nsw_action_unlink(Action *action, void *comp);
bool nsw_menu_accelerator(NswWindow *window, KeyEvent *e);
void nsw_free_bindings(JComponent *component);

/* ---------------- text (internal clipboard) ---------------- */
void nsw_clipboard_set(const wchar_t *s, int n);
void nsw_clipboard_free(void); /* at program exit */
const wchar_t *nsw_clipboard_get(int *n);
bool nsw_is_text_component(const void *p);
bool nsw_is_text_field(const void *p);        /* single-line JTextField (not area/password) */
void nsw_osc52_copy(const wchar_t *s, int n); /* system clipboard through the terminal */
extern bool nsw_test_mode;

/* ---------------- cell editors (celleditor.c) ---------------- */
typedef struct NswEditHost {
    JComponent *owner;
    CellEditor *editor; /* editor of the current session (set by nsw_celleditor_create) */
    /* the editor asks the owner (JTable/JTree) to end the session */
    bool (*stop)(JComponent *owner, bool commit, bool from_focus_loss);
    void (*navigate)(JComponent *owner, int key_code, int modifiers); /* after a commit */
} NswEditHost;
JComponent *
nsw_celleditor_create(CellEditor *e, NswEditHost *host, const char *value, int row, int col);
const char *nsw_celleditor_value(CellEditor *e, JComponent *comp);
bool nsw_celleditor_validate(CellEditor *e, JComponent *comp);
void nsw_celleditor_fire(CellEditor *e, JComponent *source, bool stopped);
void nsw_celleditor_typed(CellEditor *e, JComponent *comp, wchar_t ch);
JComponent *nsw_celleditor_focus_target(JComponent *comp);
int nsw_celleditor_clicks(CellEditor *e);
void nsw_celleditor_ref(CellEditor *e);
void nsw_celleditor_unref(CellEditor *e);
void nsw_combo_set_popup_hook(JComboBox *c, void (*fn)(void *), void *data);

/* ---------------- scroll ---------------- */
bool nsw_is_viewport(const JComponent *component);
void nsw_viewport_scroll_to(JComponent *component, int x, int y);
JScrollPane *nsw_enclosing_scrollpane(JComponent *component);

/* ---------------- menu buttons ---------------- */
bool nsw_is_menu(const void *p);
bool nsw_is_menu_item(const void *p);
void nsw_menu_open(JComponent *menu, bool focus_first);
void nsw_menubar_open_adjacent(JComponent *menu, int dir);

/* ---------------- buttons (for the default button) ---------------- */
bool nsw_is_button(const void *p);
KeyStroke nsw_button_accelerator(const void *p);
void nsw_draw_partial_bar(Graphics *g, int x, int y, int width, double fraction);

/* ---------------- Look & Feel ---------------- */
extern LookAndFeel *nsw_laf;
void nsw_laf_init(void);
bool nsw_console_glyphs(void); /* the Linux console: only CP437 symbols (graphics.c) */
bool nsw_tabs_switch_key(JComponent *focused, KeyEvent *e); /* Alt+PgUp/PgDn (containers.c) */

/* ---------------- small helpers (they replace the "?:" operator) ---------------- */

/* the smaller of two ints */
static inline int nsw_min(int a, int b) {
    if (a < b) {
        return a;
    }
    return b;
}

/* the larger of two ints */
static inline int nsw_max(int a, int b) {
    if (a > b) {
        return a;
    }
    return b;
}

/* "text" when it is not NULL, otherwise "fallback" */
static inline const char *nsw_str_or(const char *text, const char *fallback) {
    if (text != NULL) {
        return text;
    }
    return fallback;
}

/* the Unicode character, or its ASCII replacement when the Look & Feel has no Unicode */
static inline wchar_t nsw_glyph(wchar_t unicode, wchar_t ascii) {
    if (nsw_laf->unicode) {
        return unicode;
    }
    return ascii;
}

/* the same for strings: nsw_glyph_str("[×]", "[x]") */
static inline const char *nsw_glyph_str(const char *unicode, const char *ascii) {
    if (nsw_laf->unicode) {
        return unicode;
    }
    return ascii;
}

/* BorderStyle_SINGLE, or BorderStyle_ASCII when the Look & Feel has no Unicode */
static inline int nsw_line_border_style(void) {
    if (nsw_laf->unicode) {
        return BorderStyle_SINGLE;
    }
    return BorderStyle_ASCII;
}

#pragma GCC visibility pop

#endif
