/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/*
 * NcurSwing - a TUI framework for C inspired by Java Swing.
 *
 * Naming conventions (Swing equivalents):
 *   new JButton("OK")               -> jbutton_new("OK")
 *   btn.addActionListener(l)        -> jbutton_add_action_listener(btn, fn, data)
 *   panel.add(c, BorderLayout.NORTH)-> jcontainer_add_with_constraints(panel, c,
 * BorderLayout_NORTH) comp.setVisible(true)           -> jcomponent_set_visible(comp, true)
 *   KeyEvent.VK_ENTER               -> VK_ENTER
 *   SwingConstants.CENTER           -> SwingConstants_CENTER
 *
 * Every widget "inherits" from JComponent: any jcomponent_* or jcontainer_*
 * function accepts any widget (the parameters are void* and are checked at
 * run time).
 */
#ifndef NSWING_H
#define NSWING_H

#include <stdbool.h>
#include <stddef.h>
#include <wchar.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NSWING_VERSION "1.0.0"

/* ======================================================================
 *  Basic types (java.awt)
 * ====================================================================== */
typedef struct Dimension {
    int width;
    int height;
} Dimension;

typedef struct Point {
    int x;
    int y;
} Point;

typedef struct Rectangle {
    int x;
    int y;
    int width;
    int height;
} Rectangle;

typedef struct Insets {
    int top;
    int left;
    int bottom;
    int right;
} Insets;

/* Constructors, like "new Dimension(w, h)" in Java:
 *     jcomponent_set_preferred_size(button, dimension_make(12, 1));                         */
static inline Dimension dimension_make(int width, int height) {
    Dimension d;
    d.width = width;
    d.height = height;
    return d;
}

static inline Point point_make(int x, int y) {
    Point p;
    p.x = x;
    p.y = y;
    return p;
}

static inline Rectangle rectangle_make(int x, int y, int width, int height) {
    Rectangle r;
    r.x = x;
    r.y = y;
    r.width = width;
    r.height = height;
    return r;
}

static inline Insets insets_make(int top, int left, int bottom, int right) {
    Insets i;
    i.top = top;
    i.left = left;
    i.bottom = bottom;
    i.right = right;
    return i;
}

/* "Infinite" size (Short.MAX_VALUE in Swing) */
#define NSW_INFINITE 32767

/* java.awt.Color -> terminal colors */
typedef int Color;
#define Color_INHERIT        (-2) /* inherit from the parent / the Look&Feel */
#define Color_DEFAULT        (-1) /* terminal default color           */
#define Color_BLACK          0
#define Color_RED            1
#define Color_GREEN          2
#define Color_YELLOW         3
#define Color_BLUE           4
#define Color_MAGENTA        5
#define Color_CYAN           6
#define Color_WHITE          7
#define Color_LIGHT_GRAY     7
#define Color_GRAY           8
#define Color_DARK_GRAY      8
#define Color_BRIGHT_RED     9
#define Color_BRIGHT_GREEN   10
#define Color_BRIGHT_YELLOW  11
#define Color_BRIGHT_BLUE    12
#define Color_BRIGHT_MAGENTA 13
#define Color_BRIGHT_CYAN    14
#define Color_BRIGHT_WHITE   15

/* java.awt.Font -> text styles */
#define Font_PLAIN     0
#define Font_BOLD      1
#define Font_ITALIC    2
#define Font_UNDERLINE 4
#define Font_REVERSE   8
#define Font_DIM       16
#define Font_BLINK     32

/* javax.swing.SwingConstants (same values as Swing) */
#define SwingConstants_CENTER     0
#define SwingConstants_TOP        1
#define SwingConstants_LEFT       2
#define SwingConstants_BOTTOM     3
#define SwingConstants_RIGHT      4
#define SwingConstants_HORIZONTAL 0
#define SwingConstants_VERTICAL   1
#define SwingConstants_LEADING    10
#define SwingConstants_TRAILING   11

/* java.awt.Component alignment */
#define Component_LEFT_ALIGNMENT   0.0f
#define Component_CENTER_ALIGNMENT 0.5f
#define Component_RIGHT_ALIGNMENT  1.0f
#define Component_TOP_ALIGNMENT    0.0f
#define Component_BOTTOM_ALIGNMENT 1.0f

/* ======================================================================
 *  Opaque types
 * ====================================================================== */
typedef struct JComponent JComponent;
typedef JComponent JPanel;
typedef JComponent Box;
typedef struct NswWindow NswWindow;
typedef NswWindow JFrame;
typedef struct JLabel JLabel;
typedef struct AbstractButton AbstractButton;
typedef AbstractButton JButton;
typedef AbstractButton JToggleButton;
typedef AbstractButton JCheckBox;
typedef AbstractButton JRadioButton;
typedef struct ButtonGroup ButtonGroup;
typedef struct JTextField JTextField;
typedef JTextField JPasswordField;
typedef struct JSeparator JSeparator;
typedef struct Graphics Graphics;
typedef struct LayoutManager LayoutManager;
typedef LayoutManager FlowLayout;
typedef LayoutManager BorderLayout;
typedef LayoutManager GridLayout;
typedef LayoutManager BoxLayout;
typedef LayoutManager CardLayout;
typedef struct Border Border;
typedef struct Timer Timer;

/* ======================================================================
 *  Events and listeners (java.awt.event / javax.swing.event)
 * ====================================================================== */

/* Modifiers (InputEvent.*_DOWN_MASK) */
#define InputEvent_SHIFT_DOWN_MASK 64
#define InputEvent_CTRL_DOWN_MASK  128
#define InputEvent_ALT_DOWN_MASK   512

/* Virtual key codes (KeyEvent.VK_*), same values as Swing */
#define VK_UNDEFINED  0
#define VK_BACK_SPACE 8
#define VK_TAB        9
#define VK_ENTER      10
#define VK_ESCAPE     27
#define VK_SPACE      32
#define VK_PAGE_UP    33
#define VK_PAGE_DOWN  34
#define VK_END        35
#define VK_HOME       36
#define VK_LEFT       37
#define VK_UP         38
#define VK_RIGHT      39
#define VK_DOWN       40
#define VK_DELETE     127
#define VK_INSERT     155
#define VK_F1         112
#define VK_F2         113
#define VK_F3         114
#define VK_F4         115
#define VK_F5         116
#define VK_F6         117
#define VK_F7         118
#define VK_F8         119
#define VK_F9         120
#define VK_F10        121
#define VK_F11        122
#define VK_F12        123
/* VK_0..VK_9 = '0'..'9' and VK_A..VK_Z = 'A'..'Z', as in Swing */
#define KeyEvent_CHAR_UNDEFINED 0xFFFF

typedef struct ActionEvent {
    void *source;
    const char *action_command;
    int modifiers;
    long when; /* milliseconds */
} ActionEvent;
typedef void (*ActionListener)(ActionEvent *e, void *user_data);

typedef struct KeyEvent {
    JComponent *source;
    int key_code;     /* VK_* */
    wchar_t key_char; /* typed character or KeyEvent_CHAR_UNDEFINED */
    int modifiers;    /* InputEvent_*_DOWN_MASK */
    bool consumed;    /* set it to true so nobody else processes it */
} KeyEvent;
typedef struct KeyListener {
    void (*key_typed)(KeyEvent *e, void *user_data);
    void (*key_pressed)(KeyEvent *e, void *user_data);
    void (*key_released)(KeyEvent *e, void *user_data);
    void *user_data;
    void *reserved[4]; /* room for new fields in later 1.x versions: leave it zero */
} KeyListener;

#define MouseEvent_MOUSE_PRESSED  501
#define MouseEvent_MOUSE_RELEASED 502
#define MouseEvent_MOUSE_CLICKED  500
#define MouseEvent_MOUSE_WHEEL    507
#define MouseEvent_NOBUTTON       0
#define MouseEvent_BUTTON1        1
#define MouseEvent_BUTTON2        2
#define MouseEvent_BUTTON3        3
typedef struct MouseEvent {
    JComponent *source;
    int id; /* MouseEvent_MOUSE_* */
    int x;
    int y; /* relative to the component */
    int x_on_screen;
    int y_on_screen;
    int button;
    int click_count;
    int modifiers;
    int wheel_rotation; /* -1 up, +1 down (MOUSE_WHEEL only) */
    bool consumed;
} MouseEvent;
typedef MouseEvent MouseWheelEvent;
typedef struct MouseListener {
    void (*mouse_clicked)(MouseEvent *e, void *user_data);
    void (*mouse_pressed)(MouseEvent *e, void *user_data);
    void (*mouse_released)(MouseEvent *e, void *user_data);
    void (*mouse_entered)(MouseEvent *e, void *user_data); /* reserved */
    void (*mouse_exited)(MouseEvent *e, void *user_data);  /* reserved */
    void *user_data;
    void *reserved[4]; /* room for new fields in later 1.x versions: leave it zero */
} MouseListener;
typedef void (*MouseWheelListener)(MouseWheelEvent *e, void *user_data);

typedef struct FocusEvent {
    JComponent *source;
    JComponent *opposite;
    bool temporary;
} FocusEvent;
typedef struct FocusListener {
    void (*focus_gained)(FocusEvent *e, void *user_data);
    void (*focus_lost)(FocusEvent *e, void *user_data);
    void *user_data;
    void *reserved[4]; /* room for new fields in later 1.x versions: leave it zero */
} FocusListener;

#define ItemEvent_SELECTED   1
#define ItemEvent_DESELECTED 2
typedef struct ItemEvent {
    void *source;
    void *item;
    int state_change; /* ItemEvent_SELECTED / DESELECTED */
} ItemEvent;
typedef void (*ItemListener)(ItemEvent *e, void *user_data);

typedef struct ChangeEvent {
    void *source;
} ChangeEvent;
typedef void (*ChangeListener)(ChangeEvent *e, void *user_data);

typedef struct DocumentEvent {
    void *source; /* the text component */
    int offset;
    int length;
} DocumentEvent;
typedef struct DocumentListener {
    void (*insert_update)(DocumentEvent *e, void *user_data);
    void (*remove_update)(DocumentEvent *e, void *user_data);
    void (*changed_update)(DocumentEvent *e, void *user_data);
    void *user_data;
    void *reserved[4]; /* room for new fields in later 1.x versions: leave it zero */
} DocumentListener;

#define WindowEvent_WINDOW_OPENED  200
#define WindowEvent_WINDOW_CLOSING 201
#define WindowEvent_WINDOW_CLOSED  202
typedef struct WindowEvent {
    JFrame *window;
    int id;
} WindowEvent;
typedef struct WindowListener {
    void (*window_opened)(WindowEvent *e, void *user_data);
    void (*window_closing)(WindowEvent *e, void *user_data);
    void (*window_closed)(WindowEvent *e, void *user_data);
    void (*window_activated)(WindowEvent *e, void *user_data);
    void (*window_deactivated)(WindowEvent *e, void *user_data);
    void *user_data;
    void *reserved[4]; /* room for new fields in later 1.x versions: leave it zero */
} WindowListener;

/* ======================================================================
 *  Event loop (Event Dispatch Thread) and utilities
 * ====================================================================== */
void nswing_init(void);     /* optional: called automatically */
int nswing_main_loop(void); /* EDT loop; returns when the last window is closed */
void nswing_exit(int code); /* System.exit(): ends the loop */
void nswing_shutdown(void); /* restores the terminal (automatic) */

void swingutilities_invoke_later(void (*fn)(void *data), void *data);

/* javax.swing.Timer */
Timer *timer_new(int delay_ms, ActionListener listener, void *user_data);
void timer_start(Timer *timer);
void timer_stop(Timer *timer);
void timer_restart(Timer *timer);
bool timer_is_running(Timer *timer);
void timer_set_delay(Timer *timer, int delay_ms);
void timer_set_initial_delay(Timer *timer, int delay_ms);
void timer_set_repeats(Timer *timer, bool repeats);
void timer_set_action_command(Timer *timer, const char *cmd);
void timer_free(Timer *timer);

/* ======================================================================
 *  Look & Feel (UIManager)
 * ====================================================================== */
typedef struct LookAndFeel {
    const char *name;
    bool unicode;               /* use Unicode drawing characters */
    bool button_brackets;       /* draw buttons as [ OK ] */
    bool arrow_focus_traversal; /* unconsumed arrow keys move the focus */
    Color desktop_bg;
    Color desktop_fg;
    wchar_t desktop_char;
    Color background;
    Color foreground;
    Color button_bg;
    Color button_fg;
    int button_style;
    Color button_focus_bg;
    Color button_focus_fg;
    int button_focus_style;
    Color field_bg;
    Color field_fg;
    int field_style;
    Color field_focus_bg;
    Color field_focus_fg;
    int field_focus_style;
    Color selection_bg;
    Color selection_fg;
    int selection_style;
    Color focus_bg;
    Color focus_fg;
    int focus_style;
    Color disabled_fg;
    Color title_fg;
    int title_style;
    Color border_fg;
    Color menu_bg;
    Color menu_fg;
    Color menu_sel_bg;
    Color menu_sel_fg;
    Color header_bg;
    Color header_fg;
    int header_style;
    Color tooltip_bg;
    Color tooltip_fg;
    Color scrollbar_fg;
    Color scrollbar_bg;
    Color tab_bg;
    Color tab_fg;
    Color tab_sel_bg;
    Color tab_sel_fg;
    Color progress_fg;
    Color desktop_pane_bg;
    bool shadows;
} LookAndFeel;

LookAndFeel *uimanager_get_look_and_feel(void);
/* "Metal" (default), "Dark" or "Plain" (terminal colors) */
bool uimanager_set_look_and_feel(const char *name);

/* ======================================================================
 *  Graphics (for painting custom components)
 * ====================================================================== */
#define BorderStyle_SINGLE  0
#define BorderStyle_DOUBLE  1
#define BorderStyle_ROUNDED 2
#define BorderStyle_HEAVY   3
#define BorderStyle_ASCII   4

void graphics_set_color(Graphics *g, Color fg);
void graphics_set_background(Graphics *g, Color bg);
Color graphics_get_color(Graphics *g);
Color graphics_get_background(Graphics *g);
void graphics_set_font_style(Graphics *g, int font_style);
int graphics_get_font_style(Graphics *g);
int graphics_draw_string(Graphics *g, const char *utf8, int x, int y);
void graphics_draw_char(Graphics *g, wchar_t ch, int x, int y);
void graphics_fill_rect(Graphics *g, int x, int y, int w, int h);
void graphics_draw_rect(Graphics *g, int x, int y, int w, int h);
void graphics_draw_box(Graphics *g, int x, int y, int w, int h, int border_style);
void graphics_draw_hline(Graphics *g, int x, int y, int len);
void graphics_draw_vline(Graphics *g, int x, int y, int len);
int nswing_string_width(const char *utf8); /* width in cells (East Asian letters count 2) */

/* ======================================================================
 *  JComponent / Container (common to all widgets)
 * ====================================================================== */
const char *jcomponent_get_class_name(void *component);
void jcomponent_destroy(void *component); /* frees the component and its children */

void jcomponent_set_visible(void *component, bool visible);
bool jcomponent_is_visible(void *component);
bool jcomponent_is_showing(void *component);
void jcomponent_set_enabled(void *component, bool enabled);
bool jcomponent_is_enabled(void *component);
void jcomponent_set_focusable(void *component, bool focusable);
bool jcomponent_is_focusable(void *component);
void jcomponent_request_focus(void *component);
bool jcomponent_request_focus_in_window(void *component);
bool jcomponent_has_focus(void *component);
void jcomponent_transfer_focus(void *component);
void jcomponent_transfer_focus_backward(void *component);

void jcomponent_set_preferred_size(void *component, int width, int height);
Dimension jcomponent_get_preferred_size(void *component);
void jcomponent_set_minimum_size(void *component, int width, int height);
Dimension jcomponent_get_minimum_size(void *component);
void jcomponent_set_maximum_size(void *component, int width, int height);
Dimension jcomponent_get_maximum_size(void *component);
void jcomponent_set_bounds(void *component, int x, int y, int width, int height);
Rectangle jcomponent_get_bounds(void *component);
void jcomponent_set_location(void *component, int x, int y);
void jcomponent_set_size(void *component, int width, int height);
int jcomponent_get_x(void *component);
int jcomponent_get_y(void *component);
int jcomponent_get_width(void *component);
int jcomponent_get_height(void *component);
Point jcomponent_get_location_on_screen(void *component);
void jcomponent_set_alignment_x(void *component, float a);
void jcomponent_set_alignment_y(void *component, float a);
float jcomponent_get_alignment_x(void *component);
float jcomponent_get_alignment_y(void *component);

void jcomponent_set_background(void *component, Color bg);
Color jcomponent_get_background(void *component);
void jcomponent_set_foreground(void *component, Color fg);
Color jcomponent_get_foreground(void *component);
void jcomponent_set_font_style(void *component, int font_style);
int jcomponent_get_font_style(void *component);
void jcomponent_set_opaque(void *component, bool opaque);
bool jcomponent_is_opaque(void *component);
void jcomponent_set_border(void *component, Border *border); /* shared: freed by its last user */
Border *jcomponent_get_border(void *component);
void jcomponent_set_name(void *component, const char *name);
const char *jcomponent_get_name(void *component);
void jcomponent_set_tool_tip_text(void *component, const char *text);
const char *jcomponent_get_tool_tip_text(void *component);
void jcomponent_set_user_data(void *component, void *data); /* ~ putClientProperty */
void *jcomponent_get_user_data(void *component);
JComponent *jcomponent_get_parent(void *component);
JFrame *jcomponent_get_top_level_ancestor(void *component);

void jcomponent_repaint(void *component);
void jcomponent_revalidate(void *component);

/* "Override" paintComponent(Graphics g) */
typedef void (*PaintCallback)(JComponent *c, Graphics *g, void *user_data);
void jcomponent_set_paint_callback(void *component, PaintCallback cb, void *user_data);

/* Listeners: return an id so they can be removed later */
int jcomponent_add_key_listener(void *component, const KeyListener *l);
void jcomponent_remove_key_listener(void *component, int id);
int jcomponent_add_mouse_listener(void *component, const MouseListener *l);
void jcomponent_remove_mouse_listener(void *component, int id);
int jcomponent_add_mouse_wheel_listener(void *component, MouseWheelListener l, void *user_data);
void jcomponent_remove_mouse_wheel_listener(void *component, int id);
int jcomponent_add_focus_listener(void *component, const FocusListener *l);
void jcomponent_remove_focus_listener(void *component, int id);

/* Container */
void jcontainer_add(void *parent, void *child);
void jcontainer_add_with_constraints(void *parent, void *child, const void *constraints);
void jcontainer_insert(void *parent, void *child, const void *constraints, int index);
void jcontainer_remove(void *parent, void *child); /* does NOT free the child */
void jcontainer_remove_all(void *parent);          /* frees the children */
int jcontainer_get_component_count(void *parent);
JComponent *jcontainer_get_component(void *parent, int index);
void jcontainer_set_layout(void *parent,
                           LayoutManager *layout); /* shared: freed by its last user */
LayoutManager *jcontainer_get_layout(void *parent);
Insets jcontainer_get_insets(void *parent);
void jcontainer_validate(void *parent);
JComponent *jcontainer_get_component_at(void *parent, int x, int y);

/* ======================================================================
 *  Layout managers
 * ====================================================================== */
/* FlowLayout (gaps in cells; default CENTER, hgap=1, vgap=0) */
#define FlowLayout_LEFT     0
#define FlowLayout_CENTER   1
#define FlowLayout_RIGHT    2
#define FlowLayout_LEADING  3
#define FlowLayout_TRAILING 4
FlowLayout *flowlayout_new(void);
FlowLayout *flowlayout_new_align(int align);
FlowLayout *flowlayout_new_full(int align, int hgap, int vgap);
void flowlayout_set_alignment(FlowLayout *layout, int align);
void flowlayout_set_hgap(FlowLayout *layout, int hgap);
void flowlayout_set_vgap(FlowLayout *layout, int vgap);

/* BorderLayout */
extern const char BorderLayout_NORTH[];
extern const char BorderLayout_SOUTH[];
extern const char BorderLayout_EAST[];
extern const char BorderLayout_WEST[];
extern const char BorderLayout_CENTER[];
#define BorderLayout_PAGE_START BorderLayout_NORTH
#define BorderLayout_PAGE_END   BorderLayout_SOUTH
#define BorderLayout_LINE_START BorderLayout_WEST
#define BorderLayout_LINE_END   BorderLayout_EAST
BorderLayout *borderlayout_new(void);
BorderLayout *borderlayout_new_gaps(int hgap, int vgap);

/* GridLayout */
GridLayout *gridlayout_new(int rows, int cols);
GridLayout *gridlayout_new_gaps(int rows, int cols, int hgap, int vgap);

/* BoxLayout */
#define BoxLayout_X_AXIS    0
#define BoxLayout_Y_AXIS    1
#define BoxLayout_LINE_AXIS 2
#define BoxLayout_PAGE_AXIS 3
BoxLayout *boxlayout_new(void *target, int axis);

/* CardLayout (constraints = card name) */
CardLayout *cardlayout_new(void);
CardLayout *cardlayout_new_gaps(int hgap, int vgap);
void cardlayout_show(CardLayout *layout, void *parent, const char *name);
void cardlayout_first(CardLayout *layout, void *parent);
void cardlayout_last(CardLayout *layout, void *parent);
void cardlayout_next(CardLayout *layout, void *parent);
void cardlayout_previous(CardLayout *layout, void *parent);

void layoutmanager_free(LayoutManager *layout); /* only for a layout no container uses */

/* ======================================================================
 *  Borders (BorderFactory)
 * ====================================================================== */
Border *borderfactory_create_line_border(Color color);
Border *borderfactory_create_styled_border(Color color, int border_style);
Border *borderfactory_create_etched_border(void);
Border *borderfactory_create_empty_border(int top, int left, int bottom, int right);
Border *borderfactory_create_titled_border(const char *title);
Border *borderfactory_create_titled_border_around(Border *border, const char *title);
Border *borderfactory_create_compound_border(Border *outside, Border *inside);
Insets border_get_insets(Border *border, void *component);
void border_free(Border *border); /* only for a border no component uses */

/* ======================================================================
 *  JPanel / Box / JSeparator
 * ====================================================================== */
JPanel *jpanel_new(void); /* FlowLayout by default */
JPanel *jpanel_new_layout(LayoutManager *layout);

Box *box_new(int axis);
Box *box_create_horizontal_box(void);
Box *box_create_vertical_box(void);
JComponent *box_create_horizontal_glue(void);
JComponent *box_create_vertical_glue(void);
JComponent *box_create_glue(void);
JComponent *box_create_horizontal_strut(int width);
JComponent *box_create_vertical_strut(int height);
JComponent *box_create_rigid_area(int width, int height);

JSeparator *jseparator_new(void); /* horizontal */
JSeparator *jseparator_new_orientation(int orientation);

/* ======================================================================
 *  JFrame
 * ====================================================================== */
#define WindowConstants_DO_NOTHING_ON_CLOSE 0
#define WindowConstants_HIDE_ON_CLOSE       1
#define WindowConstants_DISPOSE_ON_CLOSE    2
#define WindowConstants_EXIT_ON_CLOSE       3
#define JFrame_EXIT_ON_CLOSE                WindowConstants_EXIT_ON_CLOSE
#define JFrame_DISPOSE_ON_CLOSE             WindowConstants_DISPOSE_ON_CLOSE
#define JFrame_HIDE_ON_CLOSE                WindowConstants_HIDE_ON_CLOSE
#define JFrame_DO_NOTHING_ON_CLOSE          WindowConstants_DO_NOTHING_ON_CLOSE
#define JFrame_NORMAL                       0
#define JFrame_MAXIMIZED_BOTH               6

JFrame *jframe_new(const char *title);
void jframe_set_title(JFrame *frame, const char *title);
const char *jframe_get_title(JFrame *frame);
void jframe_set_size(JFrame *frame, int width, int height);
void jframe_set_location(JFrame *frame, int x, int y);
void jframe_set_location_relative_to(JFrame *frame, void *component); /* NULL = center */
void jframe_set_extended_state(JFrame *frame, int state);
void jframe_pack(JFrame *frame);
void jframe_set_visible(JFrame *frame, bool visible);
bool jframe_is_visible(JFrame *frame);
void jframe_set_default_close_operation(JFrame *frame, int op);
int jframe_get_default_close_operation(JFrame *frame);
void jframe_set_undecorated(JFrame *frame, bool undecorated);
JPanel *jframe_get_content_pane(JFrame *frame);
void jframe_set_content_pane(JFrame *frame, void *pane);
void jframe_add(JFrame *frame, void *component); /* to the content pane */
void jframe_add_with_constraints(JFrame *frame, void *component, const void *constraints);
void jframe_set_layout(JFrame *frame, LayoutManager *layout);   /* of the content pane */
void jframe_set_default_button(JFrame *frame, JButton *button); /* getRootPane().setDefaultButton */
JComponent *jframe_get_focus_owner(JFrame *frame);
int jframe_add_window_listener(JFrame *frame, const WindowListener *l);
void jframe_remove_window_listener(JFrame *frame, int id);
void jframe_dispose(JFrame *frame);

/* ======================================================================
 *  JLabel
 * ====================================================================== */
JLabel *jlabel_new(const char *text);
JLabel *jlabel_new_align(const char *text, int horizontal_alignment);
void jlabel_set_text(JLabel *label, const char *text);
const char *jlabel_get_text(JLabel *label);
void jlabel_set_horizontal_alignment(JLabel *label, int align);
void jlabel_set_vertical_alignment(JLabel *label, int align);
void jlabel_set_label_for(JLabel *label, void *component);
void jlabel_set_displayed_mnemonic(JLabel *label, wchar_t key);

/* ======================================================================
 *  Buttons: AbstractButton, JButton, JToggleButton, JCheckBox, JRadioButton
 * ====================================================================== */
JButton *jbutton_new(const char *text);
JToggleButton *jtogglebutton_new(const char *text);
JToggleButton *jtogglebutton_new_selected(const char *text, bool selected);
JCheckBox *jcheckbox_new(const char *text);
JCheckBox *jcheckbox_new_selected(const char *text, bool selected);
JRadioButton *jradiobutton_new(const char *text);
JRadioButton *jradiobutton_new_selected(const char *text, bool selected);

void abstractbutton_set_text(AbstractButton *button, const char *text);
const char *abstractbutton_get_text(AbstractButton *button);
void abstractbutton_set_mnemonic(AbstractButton *button, wchar_t key);
void abstractbutton_set_action_command(AbstractButton *button, const char *cmd);
const char *abstractbutton_get_action_command(AbstractButton *button);
void abstractbutton_set_selected(AbstractButton *button, bool selected);
bool abstractbutton_is_selected(AbstractButton *button);
void abstractbutton_set_horizontal_alignment(AbstractButton *button, int align);
void abstractbutton_do_click(AbstractButton *button);
void abstractbutton_add_action_listener(AbstractButton *button, ActionListener l, void *user_data);
void abstractbutton_remove_action_listener(AbstractButton *button,
                                           ActionListener l,
                                           void *user_data);
void abstractbutton_add_item_listener(AbstractButton *button, ItemListener l, void *user_data);
void abstractbutton_remove_item_listener(AbstractButton *button, ItemListener l, void *user_data);
void abstractbutton_add_change_listener(AbstractButton *button, ChangeListener l, void *user_data);
void abstractbutton_remove_change_listener(AbstractButton *button,
                                           ChangeListener l,
                                           void *user_data);

/* Aliases with each class name (jbutton_set_text, jcheckbox_is_selected, ...) */
#define NSW_BUTTON_ALIASES(cls)                                                                  \
    static inline void cls##_set_text(AbstractButton *b, const char *t) {                        \
        abstractbutton_set_text(b, t);                                                           \
    }                                                                                            \
    static inline const char *cls##_get_text(AbstractButton *b) {                                \
        return abstractbutton_get_text(b);                                                       \
    }                                                                                            \
    static inline void cls##_set_mnemonic(AbstractButton *b, wchar_t k) {                        \
        abstractbutton_set_mnemonic(b, k);                                                       \
    }                                                                                            \
    static inline void cls##_set_action_command(AbstractButton *b, const char *c) {              \
        abstractbutton_set_action_command(b, c);                                                 \
    }                                                                                            \
    static inline const char *cls##_get_action_command(AbstractButton *b) {                      \
        return abstractbutton_get_action_command(b);                                             \
    }                                                                                            \
    static inline void cls##_set_selected(AbstractButton *b, bool s) {                           \
        abstractbutton_set_selected(b, s);                                                       \
    }                                                                                            \
    static inline bool cls##_is_selected(AbstractButton *b) {                                    \
        return abstractbutton_is_selected(b);                                                    \
    }                                                                                            \
    static inline void cls##_do_click(AbstractButton *b) {                                       \
        abstractbutton_do_click(b);                                                              \
    }                                                                                            \
    static inline void cls##_add_action_listener(AbstractButton *b, ActionListener l, void *d) { \
        abstractbutton_add_action_listener(b, l, d);                                             \
    }                                                                                            \
    static inline void cls##_remove_action_listener(AbstractButton *b,                           \
                                                    ActionListener l,                            \
                                                    void *d) {                                   \
        abstractbutton_remove_action_listener(b, l, d);                                          \
    }                                                                                            \
    static inline void cls##_add_item_listener(AbstractButton *b, ItemListener l, void *d) {     \
        abstractbutton_add_item_listener(b, l, d);                                               \
    }                                                                                            \
    static inline void cls##_add_change_listener(AbstractButton *b, ChangeListener l, void *d) { \
        abstractbutton_add_change_listener(b, l, d);                                             \
    }
NSW_BUTTON_ALIASES(jbutton)
NSW_BUTTON_ALIASES(jtogglebutton)
NSW_BUTTON_ALIASES(jcheckbox)
NSW_BUTTON_ALIASES(jradiobutton)

/* ButtonGroup */
ButtonGroup *buttongroup_new(void);
void buttongroup_add(ButtonGroup *g, AbstractButton *button);
void buttongroup_remove(ButtonGroup *g, AbstractButton *button);
AbstractButton *buttongroup_get_selection(ButtonGroup *g);
void buttongroup_clear_selection(ButtonGroup *g);
int buttongroup_get_button_count(ButtonGroup *g);
void buttongroup_free(ButtonGroup *g);

/* ======================================================================
 *  JTextField / JPasswordField
 * ====================================================================== */
JTextField *jtextfield_new(int columns);
JTextField *jtextfield_new_text(const char *text, int columns);
void jtextfield_set_text(JTextField *field, const char *text);
const char *jtextfield_get_text(JTextField *field); /* valid until the next modification */
void jtextfield_set_columns(JTextField *field, int columns);
int jtextfield_get_columns(JTextField *field);
void jtextfield_set_editable(JTextField *field, bool editable);
bool jtextfield_is_editable(JTextField *field);
void jtextfield_set_caret_position(JTextField *field, int pos);
int jtextfield_get_caret_position(JTextField *field);
void jtextfield_set_action_command(JTextField *field, const char *cmd);
void jtextfield_add_action_listener(JTextField *field, ActionListener l, void *user_data);
void jtextfield_remove_action_listener(JTextField *field, ActionListener l, void *user_data);
int jtextfield_add_document_listener(JTextField *field, const DocumentListener *l);
void jtextfield_remove_document_listener(JTextField *field, int id);

JPasswordField *jpasswordfield_new(int columns);
void jpasswordfield_set_echo_char(JPasswordField *field, wchar_t c);
wchar_t jpasswordfield_get_echo_char(JPasswordField *field);
const char *jpasswordfield_get_password(JPasswordField *field);

#include "nswing_ext.h"

#ifdef __cplusplus
}
#endif
#endif /* NSWING_H */
