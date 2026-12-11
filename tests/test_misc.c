/* Everything else of the public API: components that destroy themselves from a listener,
 * shared borders and layouts, CardLayout / FlowLayout / Box, JComponent and JFrame APIs,
 * menus, button groups, Actions, timers, threads (invokeAndWait, SwingWorker), tooltips,
 * the clipboard and the text components (password, text area, mouse selection). */
#include "check.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* a short real pause (the other thread may be slow, e.g. under valgrind) */
static void pause_a_little(void) {
    struct timespec wait = {
        .tv_sec = 0,
        .tv_nsec = 2000000, /* 2 ms */
    };
    nanosleep(&wait, NULL);
}

static int g_calls;

static void count_action(ActionEvent *e, void *data) {
    (void)e;
    (void)data;
    g_calls++;
}

/* ======================= self-destruction from a listener ======================= */

static JPanel *g_panel;

static void remove_source(ActionEvent *e, void *data) {
    (void)data;
    jcontainer_remove(g_panel, e->source); /* a "Remove" button removes itself */
    jcomponent_destroy(e->source);
}

static void remove_check_box(ItemEvent *e, void *data) {
    (void)data;
    jcontainer_remove(g_panel, e->source); /* unchecked: the option disappears */
    jcomponent_destroy(e->source);
}

static void must_not_run(ActionEvent *e, void *data) {
    (void)e;
    (void)data;
    CHECK(false); /* the button was destroyed by the previous listener */
}

static void test_component_destroys_itself(void) {
    g_panel = jpanel_new();
    JButton *remove = jbutton_new("Remove");
    jbutton_add_action_listener(remove, remove_source, NULL);
    jbutton_add_action_listener(remove, must_not_run, NULL);
    JCheckBox *option = jcheckbox_new_selected("Option", true);
    jcheckbox_add_item_listener(option, remove_check_box, NULL);
    jcheckbox_add_action_listener(option, must_not_run, NULL);
    jcontainer_add(g_panel, remove);
    jcontainer_add(g_panel, option);
    test_frame(g_panel, 40, 6);
    jcomponent_request_focus(remove);
    nswtest_flush();
    nswtest_press("SPACE"); /* before: the button read its freed memory */
    CHECK(!nswtest_screen_contains("Remove"));
    jcomponent_request_focus(option);
    nswtest_flush();
    nswtest_press("SPACE");
    CHECK(!nswtest_screen_contains("Option"));
    CHECK_INT(jcontainer_get_component_count(g_panel), 0);
}

/* ======================= borders and layouts ======================= */

static void test_shared_borders_and_layouts(void) {
    Border *line = borderfactory_create_line_border(Color_RED);
    Border *empty = borderfactory_create_empty_border(1, 1, 1, 1);
    Border *compound = borderfactory_create_compound_border(line, empty);
    Border *titled = borderfactory_create_titled_border_around(line, "Shared");
    Border *etched = borderfactory_create_etched_border();
    JLabel *first = jlabel_new("first");
    JLabel *second = jlabel_new("second");
    JLabel *third = jlabel_new("third");
    jcomponent_set_border(first, compound); /* the same borders on several components */
    jcomponent_set_border(second, compound);
    jcomponent_set_border(third, titled);
    jcomponent_set_border(third, titled); /* the same one again: nothing changes */
    CHECK(jcomponent_get_border(third) == titled);

    FlowLayout *flow = flowlayout_new_align(FlowLayout_RIGHT);
    flowlayout_set_alignment(flow, FlowLayout_LEFT);
    flowlayout_set_hgap(flow, 2);
    flowlayout_set_vgap(flow, 1);
    JPanel *left = jpanel_new_layout(flow);
    JPanel *right = jpanel_new();
    jcontainer_set_layout(right, flow); /* one layout for two panels */
    jcontainer_add(left, first);
    jcontainer_add(right, second);
    jcontainer_add(right, third);
    CHECK(jcontainer_get_layout(right) == flow);
    JPanel *panel = jpanel_new_layout(gridlayout_new(2, 1));
    jcontainer_add(panel, left);
    jcontainer_add(panel, right);
    jcomponent_set_border(panel, etched);
    test_frame(panel, 50, 16);
    CHECK_SCREEN("┌ Shar"); /* the title of the shared titled border (cut: narrow label) */

    /* the first users go away: the shared objects must survive for the others */
    jcontainer_remove(panel, left);
    jcomponent_destroy(left);
    jcomponent_set_border(second, NULL);
    nswtest_flush();
    CHECK_SCREEN("third");

    /* unused objects are freed with their own functions */
    border_free(borderfactory_create_line_border(Color_BLUE));
    layoutmanager_free(gridlayout_new(1, 1));
    border_free(NULL);
    layoutmanager_free(NULL);
}

static void test_card_and_box_layouts(void) {
    CardLayout *cards = cardlayout_new_gaps(1, 1);
    JPanel *deck = jpanel_new_layout(cards);
    jcontainer_add_with_constraints(deck, jlabel_new("card one"), "one");
    jcontainer_add_with_constraints(deck, jlabel_new("card two"), "two");
    jcontainer_add_with_constraints(deck, jlabel_new("card three"), "three");
    Box *box = box_create_horizontal_box();
    jcontainer_add(box, jlabel_new("A"));
    jcontainer_add(box, box_create_horizontal_glue());
    jcontainer_add(box, box_create_rigid_area(2, 1));
    jcontainer_add(box, jlabel_new("B"));
    Box *column = box_new(BoxLayout_Y_AXIS);
    jcontainer_add(column, box_create_vertical_glue());
    jcontainer_add(column, box_create_glue());
    jcontainer_add(column, jseparator_new());
    JPanel *panel = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(panel, deck, BorderLayout_CENTER);
    jcontainer_add_with_constraints(panel, box, BorderLayout_NORTH);
    jcontainer_add_with_constraints(panel, column, BorderLayout_SOUTH);
    test_frame(panel, 40, 12);
    CHECK_SCREEN("card one");
    cardlayout_next(cards, deck);
    nswtest_flush();
    CHECK_SCREEN("card two");
    cardlayout_last(cards, deck);
    cardlayout_next(cards, deck); /* wraps around */
    nswtest_flush();
    CHECK_SCREEN("card one");
    cardlayout_previous(cards, deck);
    nswtest_flush();
    CHECK_SCREEN("card three");
    cardlayout_first(cards, deck);
    cardlayout_show(cards, deck, "two");
    cardlayout_show(cards, deck, "missing");
    nswtest_flush();
    CHECK_SCREEN("card two");
    jcontainer_remove_all(deck);  /* the cards are destroyed */
    cardlayout_next(cards, deck); /* no cards: nothing happens */
    nswtest_flush();
}

/* ======================= JComponent and JFrame ======================= */

static int g_listener_calls;

static void on_key(KeyEvent *e, void *data) {
    (void)e;
    (void)data;
    g_listener_calls++;
}
static void on_mouse(MouseEvent *e, void *data) {
    (void)e;
    (void)data;
    g_listener_calls++;
}
static void on_wheel(MouseWheelEvent *e, void *data) {
    (void)e;
    (void)data;
    g_listener_calls++;
}
static void on_focus(FocusEvent *e, void *data) {
    (void)e;
    (void)data;
    g_listener_calls++;
}
static void on_paint(JComponent *c, Graphics *g, void *data) {
    (void)c;
    (void)data;
    graphics_draw_string(g, "painted", 0, 0);
}
static void on_window(WindowEvent *e, void *data) {
    (void)e;
    (void)data;
    g_listener_calls++;
}

static void test_component_api(void) {
    JPanel *panel = jpanel_new_layout(NULL); /* absolute positions */
    JTextField *field = jtextfield_new(8);
    JLabel *canvas = jlabel_new("");
    jcontainer_add(panel, field);
    jcontainer_add(panel, canvas);
    jcomponent_set_location(field, 1, 1);
    jcomponent_set_size(field, 10, 1);
    jcomponent_set_location(canvas, 1, 3);
    jcomponent_set_size(canvas, 10, 1);
    jcomponent_set_minimum_size(canvas, 5, 1);
    jcomponent_set_maximum_size(canvas, 20, 2);
    jcomponent_set_alignment_x(canvas, 0.5f);
    jcomponent_set_alignment_y(canvas, 0.5f);
    jcomponent_set_paint_callback(canvas, on_paint, NULL);
    jcomponent_set_user_data(canvas, panel);
    jcomponent_set_name(canvas, "canvas");
    jcomponent_set_name(canvas, jcomponent_get_name(canvas)); /* own text */
    jcomponent_set_tool_tip_text(canvas, "a tip");
    jcomponent_set_tool_tip_text(canvas, jcomponent_get_tool_tip_text(canvas));
    test_frame(panel, 40, 8);
    CHECK_SCREEN("painted");
    CHECK_INT(jcomponent_get_x(field), 1);
    CHECK_INT(jcomponent_get_y(field), 1);
    CHECK(jcomponent_get_alignment_x(canvas) == 0.5f);
    CHECK(jcomponent_get_alignment_y(canvas) == 0.5f);
    CHECK(jcomponent_get_user_data(canvas) == panel);
    CHECK(jcomponent_get_parent(canvas) == panel);
    CHECK(jcomponent_is_showing(canvas));
    CHECK(jcomponent_is_visible(canvas));
    CHECK(!jcomponent_is_opaque(canvas));
    CHECK(jcomponent_is_focusable(field));
    (void)jcomponent_get_foreground(canvas);
    (void)jcomponent_get_font_style(canvas);
    CHECK(jcontainer_get_component(panel, 1) == (JComponent *)canvas);
    CHECK(jcontainer_get_component(panel, 7) == NULL);
    CHECK(jcontainer_get_component_at(panel, 2, 1) == (JComponent *)field);
    jcomponent_repaint(canvas);

    /* listeners: added, used, removed */
    KeyListener key_listener = {
        .key_pressed = on_key,
    };
    MouseListener mouse_listener = {
        .mouse_clicked = on_mouse,
        .mouse_pressed = on_mouse,
    };
    FocusListener focus_listener = {
        .focus_gained = on_focus,
    };
    MouseMotionListener motion_listener = {
        .mouse_moved = on_mouse,
    };
    int key_id = jcomponent_add_key_listener(field, &key_listener);
    int mouse_id = jcomponent_add_mouse_listener(field, &mouse_listener);
    int wheel_id = jcomponent_add_mouse_wheel_listener(field, on_wheel, NULL);
    int focus_id = jcomponent_add_focus_listener(field, &focus_listener);
    int motion_id = jcomponent_add_mouse_motion_listener(field, &motion_listener);
    jcomponent_set_focusable(canvas, true);
    jcomponent_request_focus(canvas);
    CHECK(jcomponent_request_focus_in_window(field));
    nswtest_press("a");
    Point at = jcomponent_get_location_on_screen(field);
    nswtest_click(at.x, at.y, 1, 1);
    nswtest_wheel(at.x, at.y, 1);
    nswtest_mouse_move(at.x + 1, at.y);
    CHECK(g_listener_calls >= 5);
    jcomponent_remove_key_listener(field, key_id);
    jcomponent_remove_mouse_listener(field, mouse_id);
    jcomponent_remove_mouse_wheel_listener(field, wheel_id);
    jcomponent_remove_focus_listener(field, focus_id);
    jcomponent_remove_mouse_motion_listener(field, motion_id);
    g_listener_calls = 0;
    nswtest_press("b");
    nswtest_click(at.x, at.y, 1, 1);
    CHECK_INT(g_listener_calls, 0);
    jcomponent_transfer_focus(field);
    CHECK(nswtest_focus_owner() == (JComponent *)canvas);
    jcomponent_transfer_focus_backward(canvas);
    CHECK(nswtest_focus_owner() == (JComponent *)field);
    jcomponent_set_focusable(field, false);
    CHECK(!jcomponent_request_focus_in_window(field));
}

static void test_frame_api(void) {
    JFrame *frame = jframe_new("First title");
    jframe_set_title(frame, jframe_get_title(frame)); /* own text */
    CHECK_STR(jframe_get_title(frame), "First title");
    WindowListener window_listener = {
        .window_opened = on_window,
        .window_closing = on_window,
    };
    int listener_id = jframe_add_window_listener(frame, &window_listener);
    JTextField *field = jtextfield_new(10);
    jframe_add(frame, field);
    jframe_set_layout(frame, flowlayout_new());
    jframe_set_size(frame, 40, 8);
    jframe_set_location_relative_to(frame, NULL);
    jframe_set_default_close_operation(frame, JFrame_HIDE_ON_CLOSE);
    CHECK_INT(jframe_get_default_close_operation(frame), JFrame_HIDE_ON_CLOSE);
    g_listener_calls = 0;
    jframe_set_visible(frame, true);
    jcomponent_request_focus(field);
    nswtest_flush();
    CHECK(jframe_is_visible(frame));
    CHECK(jframe_get_focus_owner(frame) == (JComponent *)field);
    CHECK(jframe_get_jmenu_bar(frame) == NULL);

    /* a new content pane: the old one (with the focus owner inside) is destroyed */
    JPanel *pane = jpanel_new();
    jcontainer_add(pane, jlabel_new("new pane"));
    jframe_set_content_pane(frame, pane);
    CHECK(jframe_get_content_pane(frame) == pane);
    nswtest_press("x"); /* the window must not use the destroyed focus owner */
    nswtest_flush();
    CHECK_SCREEN("new pane");

    jframe_set_undecorated(frame, true);
    nswtest_flush();
    jframe_set_undecorated(frame, false);
    jframe_set_extended_state(frame, JFrame_MAXIMIZED_BOTH);
    nswtest_flush();
    jframe_set_extended_state(frame, JFrame_NORMAL);
    nswtest_press("ctrl Q"); /* closing: hidden */
    CHECK(!jframe_is_visible(frame));
    CHECK(g_listener_calls >= 2);
    jframe_remove_window_listener(frame, listener_id);

    JDialog *dialog = jdialog_new(frame, "Dialog", true);
    jdialog_set_modal(dialog, false); /* not modal: set_visible returns at once */
    jframe_add(dialog, jlabel_new("inside the dialog"));
    jframe_pack(dialog);
    jdialog_set_visible(dialog, true);
    jframe_set_location_relative_to(dialog, field);
    nswtest_flush();
    CHECK_SCREEN("inside the dialog");
    jdialog_set_visible(dialog, false);
    jframe_dispose(dialog);
    jframe_dispose(frame);
}

/* ======================= menus, buttons, actions ======================= */

static void test_menus(void) {
    Action *save = action_new("Save", count_action, NULL);
    action_set_name(save, action_get_name(save)); /* own text */
    action_set_mnemonic(save, 'S');
    action_set_accelerator(save, keystroke_parse("ctrl S"));
    action_set_action_command(save, "save-command");
    action_set_short_description(save, "Saves");
    CHECK(action_is_enabled(save));
    CHECK_STR(action_get_name(save), "Save");

    JMenuBar *bar = jmenubar_new();
    JMenu *file = jmenu_new("File");
    JMenu *view = jmenu_new("View");
    JMenu *zoom = jmenu_new("Zoom"); /* a submenu */
    jmenubar_add(bar, file);
    jmenubar_add(bar, view);
    abstractbutton_set_mnemonic(file, 'F');
    abstractbutton_set_mnemonic(view, 'V');
    jmenu_add_action(file, save);
    jmenu_add_separator(file);
    JMenuItem *quit = jmenu_add(file, jmenuitem_new_mnemonic("Quit", 'Q'));
    jmenuitem_set_accelerator(quit, keystroke_parse("ctrl Q"));
    CHECK(jmenuitem_get_accelerator(quit).key_code != 0);
    JMenuItem *loose = jmenuitem_new_action(save); /* never added to a menu */
    JCheckBoxMenuItem *grid = jcheckboxmenuitem_new("Grid", false);
    JRadioButtonMenuItem *small = jradiobuttonmenuitem_new("Small", true);
    JRadioButtonMenuItem *large = jradiobuttonmenuitem_new("Large", false);
    ButtonGroup *sizes = buttongroup_new();
    buttongroup_add(sizes, small);
    buttongroup_add(sizes, large);
    jmenu_add(view, grid);
    jmenu_add(view, zoom);
    jmenu_add(zoom, small);
    jmenu_add(zoom, large);
    CHECK_INT(jmenu_get_item_count(file), 3);
    CHECK(jmenu_get_popup_menu(file) != NULL);

    JFrame *frame = jframe_new("Menus");
    jframe_set_jmenu_bar(frame, bar);
    JTextField *field = jtextfield_new(10);
    jframe_add(frame, field);
    jframe_set_size(frame, 50, 14);
    jframe_set_location(frame, 0, 0);
    jframe_set_visible(frame, true);
    nswtest_flush();
    g_calls = 0;
    nswtest_press("ctrl S"); /* the accelerator of the Action */
    CHECK_INT(g_calls, 1);
    nswtest_press("F10"); /* opens the first menu: File */
    CHECK_SCREEN("Quit");
    nswtest_press("RIGHT"); /* the next menu: View */
    CHECK_SCREEN("Grid");
    nswtest_press("LEFT"); /* back to File */
    nswtest_press("ESCAPE");
    nswtest_press("ESCAPE");
    nswtest_press("alt V"); /* the mnemonic of View */
    nswtest_press("ENTER"); /* Grid: checked */
    CHECK(abstractbutton_is_selected(grid));
    nswtest_press("alt V");
    nswtest_press("DOWN");
    nswtest_press("RIGHT"); /* opens the submenu Zoom */
    CHECK_SCREEN("Large");
    nswtest_press("DOWN");
    nswtest_press("ENTER"); /* Large */
    CHECK(abstractbutton_is_selected(large));
    CHECK(!abstractbutton_is_selected(small));

    /* a popup menu with an Action, shown and hidden */
    JPopupMenu *popup = jpopupmenu_new();
    jpopupmenu_add_action(popup, save);
    jpopupmenu_add_separator(popup);
    jpopupmenu_add(popup, jmenuitem_new("Other"));
    jcomponent_set_component_popup_menu(field, popup);
    Point at = jcomponent_get_location_on_screen(field);
    nswtest_click(at.x + 2, at.y, 3, 1); /* right click */
    CHECK(jpopupmenu_is_visible(popup));
    jpopupmenu_set_visible(popup, false);
    CHECK(!jpopupmenu_is_visible(popup));

    /* button group API */
    CHECK_INT(buttongroup_get_button_count(sizes), 2);
    buttongroup_clear_selection(sizes);
    CHECK(buttongroup_get_selection(sizes) == NULL);
    buttongroup_remove(sizes, small);
    CHECK_INT(buttongroup_get_button_count(sizes), 1);
    buttongroup_free(sizes);

    jframe_dispose(frame);
    jcomponent_destroy(popup);
    jcomponent_destroy(loose);
    nswtest_flush();
    action_free(save); /* after every component that uses it */
}

static void count_item(ItemEvent *e, void *data) {
    (void)e;
    (void)data;
    g_calls++;
}
static void count_change(ChangeEvent *e, void *data) {
    (void)e;
    (void)data;
    g_calls++;
}

static void test_button_api(void) {
    JToggleButton *toggle = jtogglebutton_new_selected("Bold", true);
    abstractbutton_set_horizontal_alignment(toggle, SwingConstants_LEFT);
    abstractbutton_set_tool_tip_text(toggle, "Bold text");
    abstractbutton_set_action_command(toggle, "bold");
    abstractbutton_set_action_command(toggle, abstractbutton_get_action_command(toggle));
    abstractbutton_add_action_listener(toggle, count_action, NULL);
    abstractbutton_add_item_listener(toggle, count_item, NULL);
    abstractbutton_add_change_listener(toggle, count_change, NULL);
    test_frame(toggle, 30, 5);
    g_calls = 0;
    abstractbutton_do_click(toggle);
    CHECK_INT(g_calls, 3); /* item, change and action */
    abstractbutton_remove_action_listener(toggle, count_action, NULL);
    abstractbutton_remove_item_listener(toggle, count_item, NULL);
    abstractbutton_remove_change_listener(toggle, count_change, NULL);
    g_calls = 0;
    abstractbutton_do_click(toggle);
    CHECK_INT(g_calls, 0);
    CHECK_STR(abstractbutton_get_text(toggle), "Bold");
    CHECK(keystroke_get_key_stroke(VK_F1, 0).key_code == VK_F1);
}

/* ======================= timers, threads, tooltips, clipboard ======================= */

static int g_ticks;

static void on_tick(ActionEvent *e, void *data) {
    (void)data;
    g_ticks++;
    CHECK_STR(e->action_command, "tick");
}

static void test_timers(void) {
    Timer *timer = timer_new(1000, on_tick, NULL);
    timer_set_action_command(timer, "tick");
    timer_set_action_command(timer, "tick"); /* replaced */
    timer_set_initial_delay(timer, 10);
    timer_set_delay(timer, 20);
    timer_set_repeats(timer, false);
    CHECK(!timer_is_running(timer));
    timer_start(timer);
    CHECK(timer_is_running(timer));
    nswtest_run_timers();
    CHECK_INT(g_ticks, 1);
    CHECK(!timer_is_running(timer)); /* it did not repeat */
    timer_restart(timer);
    timer_set_repeats(timer, true);
    nswtest_run_timers();
    nswtest_run_timers();
    CHECK(timer_is_running(timer));
    timer_free(timer); /* freed while running: it leaves the list of timers */
    nswtest_run_timers();
}

static int g_invoked;

static void set_invoked(void *data) {
    (void)data;
    CHECK(swingutilities_is_event_dispatch_thread());
    g_invoked++;
}

static void *call_invoke_and_wait(void *data) {
    (void)data;
    swingutilities_invoke_and_wait(set_invoked, NULL); /* blocks until the EDT runs it */
    return NULL;
}

static void *slow_work(SwingWorker *worker, void *data) {
    (void)data;
    for (int i = 0; i <= 100; i += 25) {
        swingworker_set_progress(worker, i);
        if (swingworker_is_cancelled(worker)) {
            return NULL;
        }
    }
    return NULL;
}

static int g_progress;
static int g_done_calls;

static void mark_done(SwingWorker *worker, void *result, void *data) {
    (void)worker;
    (void)result;
    (void)data;
    g_done_calls++;
}

static void on_progress(SwingWorker *worker, int progress, void *data) {
    (void)worker;
    (void)data;
    g_progress = progress;
}

static void wait_for(SwingWorker *worker) {
    for (int i = 0; i < 10000 && !swingworker_is_done(worker); i++) { /* up to ~20 seconds */
        nswtest_flush();
        pause_a_little();
    }
    nswtest_flush();
}

static void test_threads(void) {
    pthread_t thread;
    pthread_create(&thread, NULL, call_invoke_and_wait, NULL);
    for (int i = 0; i < 10000 && g_invoked == 0; i++) { /* up to ~20 seconds */
        nswtest_flush(); /* the EDT: runs the request of the other thread */
        pause_a_little();
    }
    pthread_join(thread, NULL);
    CHECK_INT(g_invoked, 1);
    swingutilities_invoke_and_wait(set_invoked, NULL); /* on the EDT: runs at once */
    CHECK_INT(g_invoked, 2);

    SwingWorker *worker = swingworker_new(slow_work, NULL, NULL, NULL);
    swingworker_set_progress_listener(worker, on_progress);
    swingworker_execute(worker);
    wait_for(worker);
    CHECK_INT(g_progress, 100);
    swingworker_free(worker);

    worker = swingworker_new(slow_work, NULL, NULL, NULL);
    swingworker_cancel(worker); /* cancelled before it starts */
    CHECK(swingworker_is_cancelled(worker));
    swingworker_execute(worker);
    wait_for(worker);
    swingworker_free(worker);
    swingworker_free(swingworker_new(slow_work, NULL, NULL, NULL)); /* never started */

    /* freed while it is still running: it frees itself when it finishes */
    g_done_calls = 0;
    worker = swingworker_new(slow_work, NULL, mark_done, NULL);
    swingworker_execute(worker);
    swingworker_free(worker);
    for (int i = 0; i < 10000 && g_done_calls == 0; i++) {
        nswtest_flush(); /* delivers done(), after which the worker frees itself */
        pause_a_little();
    }
    CHECK_INT(g_done_calls, 1);
}

static void test_tooltips_and_clipboard(void) {
    tooltipmanager_set_initial_delay(10);
    tooltipmanager_set_enabled(true);
    JButton *button = jbutton_new("Hover me");
    jcomponent_set_tool_tip_text(button, "This is a tooltip");
    test_frame(button, 40, 8);
    jcomponent_request_focus(button);
    nswtest_flush();
    nswtest_press("F1"); /* shows the tooltip of the focused component */
    CHECK_SCREEN("This is a tooltip");
    nswtest_press("ESCAPE");
    tooltipmanager_set_enabled(false);

    clipboard_set_system_enabled(false);
    CHECK(!clipboard_is_system_enabled());
    clipboard_set_contents("copied text");
    clipboard_set_contents(clipboard_get_contents()); /* own text */
    CHECK_STR(clipboard_get_contents(), "copied text");
    clipboard_set_system_enabled(true);
}

/* ======================= text components ======================= */

static int g_caret_events;

static void on_caret(CaretEvent *e, void *data) {
    (void)e;
    (void)data;
    g_caret_events++;
}

static void on_document(DocumentEvent *e, void *data) {
    (void)e;
    (void)data;
    g_calls++;
}

static void test_text_components(void) {
    JPasswordField *password = jpasswordfield_new(10);
    jpasswordfield_set_echo_char(password, '#');
    CHECK(jpasswordfield_get_echo_char(password) == '#');
    JTextArea *area = jtextarea_new_text("first line\nsecond line", 4, 20);
    jtextarea_set_tab_size(area, 4);
    jtextarea_set_rows(area, 5);
    jtextarea_set_columns(area, 24);
    jtextarea_set_line_wrap(area, true);
    jtextarea_set_wrap_style_word(area, true);
    jtextarea_set_tab_inserts(area, true);
    jtextcomponent_add_caret_listener(area, on_caret, NULL);
    JTextField *field = jtextfield_new_text("plain", 10);
    jtextfield_set_columns(field, 12);
    CHECK_INT(jtextfield_get_columns(field), 12);
    jtextfield_set_action_command(field, "go");
    jtextfield_set_action_command(field, NULL);
    jtextfield_add_action_listener(field, count_action, NULL);
    DocumentListener document_listener = {
        .insert_update = on_document,
        .remove_update = on_document,
    };
    int document_id = jtextfield_add_document_listener(field, &document_listener);
    JPanel *panel = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(panel, password, BorderLayout_NORTH);
    jcontainer_add_with_constraints(panel, jscrollpane_new(area), BorderLayout_CENTER);
    jcontainer_add_with_constraints(panel, field, BorderLayout_SOUTH);
    test_frame(panel, 40, 12);

    jcomponent_request_focus(password);
    nswtest_flush();
    nswtest_type("secret");
    CHECK_STR(jpasswordfield_get_password(password), "secret");
    CHECK(!nswtest_screen_contains("secret"));
    CHECK_SCREEN("######");

    /* the text area: positions, lines, edits (also with its own text) */
    CHECK_INT(jtextarea_get_line_count(area), 2);
    CHECK_INT(jtextarea_get_line_of_offset(area, 12), 1);
    CHECK_INT(jtextarea_get_line_start_offset(area, 1), 11);
    jtextarea_insert(area, ">> ", 0);
    jtextarea_replace_range(area, "FIRST", 3, 8);
    CHECK_STR(jtextarea_get_text(area), ">> FIRST line\nsecond line");
    jtextarea_replace_range(area, jtextarea_get_text(area), 0, 0); /* its own text */
    jtextarea_insert(area, jtextarea_get_text(area), 2);
    jtextarea_append(area, jtextarea_get_text(area));
    jtextcomponent_set_text(area, jtextcomponent_get_text(area));
    jtextcomponent_set_text(area, "one two three four five six seven eight nine ten eleven");
    jcomponent_request_focus(area);
    nswtest_flush();
    nswtest_press("TAB"); /* inserts a tab: tab_inserts */
    CHECK(strchr(jtextarea_get_text(area), '\t') != NULL);
    nswtest_press("PAGE_DOWN");
    nswtest_press("PAGE_UP");
    nswtest_press("ctrl DELETE");
    CHECK(jtextcomponent_can_undo(area));

    /* the mouse: click, drag to select, double click selects a word */
    g_caret_events = 0;
    Point at = jcomponent_get_location_on_screen(area);
    nswtest_click(at.x + 2, at.y, 1, 1);
    nswtest_drag(at.x, at.y, at.x + 6, at.y);
    CHECK(jtextcomponent_get_selection_end(area) > jtextcomponent_get_selection_start(area));
    nswtest_click(at.x + 9, at.y, 1, 2);
    nswtest_wheel(at.x + 1, at.y + 1, 1);
    CHECK(g_caret_events > 0);
    jtextcomponent_select(area, 4, 2);
    jtextcomponent_select(area, -9, 999);

    /* read-only: typing changes nothing */
    jtextfield_set_editable(field, false);
    CHECK(!jtextfield_is_editable(field));
    jcomponent_request_focus(field);
    nswtest_flush();
    nswtest_type("zzz");
    CHECK_STR(jtextfield_get_text(field), "plain");
    jtextcomponent_set_editable(field, true);
    g_calls = 0;
    nswtest_press("END");
    nswtest_type("!");
    nswtest_press("ENTER"); /* action */
    CHECK(g_calls >= 2);
    jtextfield_remove_document_listener(field, document_id);
    jtextfield_remove_action_listener(field, count_action, NULL);
    g_calls = 0;
    nswtest_type("?");
    nswtest_press("ENTER");
    CHECK_INT(g_calls, 0);

    /* a mask: BACKSPACE clears a slot */
    JFormattedTextField *date = jformattedtextfield_new_mask("##/##");
    jcontainer_add_with_constraints(panel, date, BorderLayout_EAST);
    nswtest_flush();
    jcomponent_request_focus(date);
    nswtest_flush();
    nswtest_type("1225");
    nswtest_press("BACK_SPACE");
    nswtest_press("DELETE");
    CHECK(strchr(jtextcomponent_get_text(date), '_') != NULL);
}

/* The text of a disabled button must be visible in every Look & Feel (in Dark it was gray on
 * a gray button) */
static void test_disabled_text_is_visible(void) {
    const char *themes[3];
    themes[0] = "Metal";
    themes[1] = "Dark";
    themes[2] = "Plain";
    for (int i = 0; i < 3; i++) {
        CHECK(uimanager_set_look_and_feel(themes[i]));
        JFrame *frame = jframe_new("Disabled");
        JPanel *panel = jpanel_new();
        JButton *button = jbutton_new("Off");
        jcomponent_set_enabled(button, false);
        jcontainer_add(panel, button);
        jframe_add_with_constraints(frame, panel, BorderLayout_CENTER);
        jframe_set_size(frame, 30, 6);
        jframe_set_visible(frame, true);
        nswtest_flush();
        int x = 0;
        int y = 0;
        CHECK(nswtest_find_text("Off", &x, &y));
        wchar_t character = 0;
        Color foreground = 0;
        Color background = 0;
        int style = 0;
        CHECK(nswtest_cell(x, y, &character, &foreground, &background, &style));
        CHECK(character == L'O');
        /* Plain has no colors: the terminal's own text on its own background is visible */
        bool visible = foreground != background || foreground == Color_DEFAULT;
        if (!visible) {
            fprintf(stderr, "  invisible disabled text in %s\n", themes[i]);
        }
        CHECK(visible);
        jframe_dispose(frame);
        nswtest_flush();
    }
    uimanager_set_look_and_feel("Metal");
}

int main(void) {
    RUN(test_disabled_text_is_visible);
    RUN(test_component_destroys_itself);
    RUN(test_shared_borders_and_layouts);
    RUN(test_card_and_box_layouts);
    RUN(test_component_api);
    RUN(test_frame_api);
    RUN(test_menus);
    RUN(test_button_api);
    RUN(test_timers);
    RUN(test_threads);
    RUN(test_tooltips_and_clipboard);
    RUN(test_text_components);
    return TEST_REPORT();
}
