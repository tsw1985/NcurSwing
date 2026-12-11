/* Advanced containers: JTabbedPane, JSplitPane, JToolBar, JDesktopPane and JInternalFrame,
 * driven with the keyboard and the mouse (clicks, drags, wheel). */
#include "check.h"
#include <stdlib.h>
#include <string.h>

static int g_changes;

static void count_change(ChangeEvent *e, void *data) {
    (void)e;
    (void)data;
    g_changes++;
}

/* position of "text" on the screen (the test fails when it is not there) */
static void find(const char *text, int *x, int *y) {
    *x = -1;
    *y = -1;
    CHECK(nswtest_find_text(text, x, y));
}

/* ======================= JTabbedPane ======================= */

static void test_tabs_api(void) {
    JTabbedPane *tabs = jtabbedpane_new();
    jtabbedpane_add_change_listener(tabs, count_change, NULL);
    JTextField *first_field = jtextfield_new(10);
    jtabbedpane_add_tab(tabs, "First", first_field);
    jtabbedpane_add_tab_tip(tabs, "Second", jlabel_new("second page"), "the second tab");
    jtabbedpane_insert_tab(tabs, "Zero", jlabel_new("zero page"), NULL, 0); /* before */
    jtabbedpane_insert_tab(tabs, NULL, jlabel_new("no title"), NULL, 99);   /* at the end */
    test_frame(tabs, 60, 12);
    CHECK_INT(jtabbedpane_get_tab_count(tabs), 4);
    CHECK_INT(jtabbedpane_get_selected_index(tabs), 1); /* "First" moved to index 1 */
    CHECK(jtabbedpane_get_selected_component(tabs) == (JComponent *)first_field);
    CHECK_STR(jtabbedpane_get_title_at(tabs, 0), "Zero");
    CHECK_STR(jtabbedpane_get_title_at(tabs, 3), "");
    CHECK(jtabbedpane_get_title_at(tabs, 9) == NULL);
    CHECK(jtabbedpane_get_component_at(tabs, 9) == NULL);
    CHECK_INT(jtabbedpane_index_of_component(tabs, first_field), 1);
    CHECK_INT(jtabbedpane_index_of_component(tabs, tabs), -1);

    jtabbedpane_set_title_at(tabs, 3, "Third");
    jtabbedpane_set_title_at(tabs, 9, "nothing"); /* invalid index: ignored */
    jtabbedpane_set_enabled_at(tabs, 9, false);
    jtabbedpane_set_mnemonic_at(tabs, 9, 'x');
    jtabbedpane_set_selected_index(tabs, 9); /* ignored */
    jtabbedpane_set_selected_index(tabs, 2);
    nswtest_flush();
    CHECK_SCREEN("second page");

    /* removing: before the selected one, the selected one, the last one, invalid */
    g_changes = 0;
    jtabbedpane_remove_tab_at(tabs, 0);
    CHECK_INT(jtabbedpane_get_selected_index(tabs), 1);
    jtabbedpane_remove_tab_at(tabs, 1);
    CHECK_INT(jtabbedpane_get_tab_count(tabs), 2);
    jtabbedpane_remove_tab_at(tabs, 1);
    jtabbedpane_remove_tab_at(tabs, 5);
    CHECK_INT(jtabbedpane_get_tab_count(tabs), 1);
    CHECK(g_changes > 0);
    jtabbedpane_remove_tab_at(tabs, 0); /* now empty */
    CHECK_INT(jtabbedpane_get_selected_index(tabs), -1);
    CHECK(jtabbedpane_get_selected_component(tabs) == NULL);
    nswtest_flush();
    nswtest_press("RIGHT"); /* keys on an empty tabbed pane */
    nswtest_wheel(5, 1, 1);
}

static JTabbedPane *make_tabs(int placement, JTextField **field) {
    JTabbedPane *tabs = jtabbedpane_new_placement(placement);
    *field = jtextfield_new(10);
    jtabbedpane_add_tab(tabs, "Alpha", jlabel_new("alpha page"));
    jtabbedpane_add_tab(tabs, "Beta", *field);
    jtabbedpane_add_tab(tabs, "Gamma", jlabel_new("gamma page"));
    jtabbedpane_add_tab(tabs, "Delta", jlabel_new("delta page"));
    jtabbedpane_set_mnemonic_at(tabs, 2, 'G');
    return tabs;
}

static void test_tabs_keyboard(void) {
    JTextField *field;
    JTabbedPane *tabs = make_tabs(SwingConstants_TOP, &field);
    jtabbedpane_set_enabled_at(tabs, 3, false); /* Delta is skipped */
    test_frame(tabs, 60, 12);
    jcomponent_request_focus(tabs);
    nswtest_flush();
    nswtest_press("RIGHT");
    CHECK_INT(jtabbedpane_get_selected_index(tabs), 1);
    nswtest_press("END");
    CHECK_INT(jtabbedpane_get_selected_index(tabs), 2);
    nswtest_press("RIGHT"); /* wraps around, skipping the disabled tab */
    CHECK_INT(jtabbedpane_get_selected_index(tabs), 0);
    nswtest_press("LEFT");
    CHECK_INT(jtabbedpane_get_selected_index(tabs), 2);
    nswtest_press("HOME");
    CHECK_INT(jtabbedpane_get_selected_index(tabs), 0);
    nswtest_press("UP");    /* tabs on top: UP does nothing */
    nswtest_press("alt G"); /* mnemonic */
    CHECK_INT(jtabbedpane_get_selected_index(tabs), 2);
    nswtest_press("ctrl PAGE_UP");
    CHECK_INT(jtabbedpane_get_selected_index(tabs), 1);
    nswtest_press("DOWN"); /* into the page: the text field */
    CHECK(nswtest_focus_owner() == (JComponent *)field);
    nswtest_press("ctrl PAGE_DOWN"); /* from inside the page */
    CHECK_INT(jtabbedpane_get_selected_index(tabs), 2);
    CHECK(nswtest_focus_owner() == (JComponent *)tabs);
    nswtest_press("DOWN"); /* the Gamma page has nothing focusable */
    nswtest_press("x");    /* not a tab key */
}

static void test_tabs_mouse_and_bottom(void) {
    JTextField *field;
    JTabbedPane *tabs = make_tabs(SwingConstants_BOTTOM, &field);
    test_frame(tabs, 60, 12);
    nswtest_flush();
    int x;
    int y;
    find("Gamma", &x, &y);
    nswtest_click(x, y, 1, 1);
    CHECK_INT(jtabbedpane_get_selected_index(tabs), 2);
    CHECK_SCREEN("gamma page");
    nswtest_click(x, y - 3, 1, 1); /* not on the tab strip */
    nswtest_wheel(x, y, -1);
    CHECK_INT(jtabbedpane_get_selected_index(tabs), 1);
    nswtest_mouse_move(x, y);
    jcomponent_request_focus(tabs);
    nswtest_press("UP"); /* tabs at the bottom: UP goes into the page */
    CHECK(nswtest_focus_owner() == (JComponent *)field);
}

static void test_tabs_overflow(void) {
    JTabbedPane *tabs = jtabbedpane_new();
    char title[32];
    for (int i = 0; i < 12; i++) {
        snprintf(title, sizeof title, "Tab number %d", i);
        jtabbedpane_add_tab_tip(tabs, title, jlabel_new(title), "tip");
    }
    test_frame(tabs, 30, 8); /* too narrow: arrows at the edges */
    jcomponent_request_focus(tabs);
    nswtest_flush();
    nswtest_press("END"); /* the strip scrolls to the last tab */
    CHECK_INT(jtabbedpane_get_selected_index(tabs), 11);
    CHECK_SCREEN("Tab number 11");
    int x;
    int y;
    find("Tab number 11", &x, &y);
    nswtest_click(1, y, 1, 1);  /* the left arrow scrolls the strip */
    nswtest_click(28, y, 1, 1); /* the right edge: next tab */
    nswtest_press("HOME");
    CHECK_INT(jtabbedpane_get_selected_index(tabs), 0);
    nswtest_click(28, y, 1, 1);
    CHECK_INT(jtabbedpane_get_selected_index(tabs), 1);
}

/* ======================= JSplitPane ======================= */

static void test_split_keyboard(void) {
    JTextField *left_field = jtextfield_new(5);
    JSplitPane *split =
        jsplitpane_new(JSplitPane_HORIZONTAL_SPLIT, left_field, jlabel_new("right side"));
    jsplitpane_add_change_listener(split, count_change, NULL);
    test_frame(split, 60, 10);
    jcomponent_request_focus(left_field);
    nswtest_flush();
    int start = jsplitpane_get_divider_location(split);
    CHECK(start > 0);
    g_changes = 0;
    nswtest_press("F8"); /* keyboard mode: the divider moves with the arrows */
    nswtest_press("RIGHT");
    CHECK_INT(jsplitpane_get_divider_location(split), start + 1);
    nswtest_press("shift LEFT");
    CHECK_INT(jsplitpane_get_divider_location(split), start - 4);
    nswtest_press("HOME");
    CHECK_INT(jsplitpane_get_divider_location(split), 0);
    nswtest_press("END");
    CHECK(jsplitpane_get_divider_location(split) > 50);
    nswtest_press("x");     /* other keys are not used */
    nswtest_press("ENTER"); /* back to the components */
    CHECK(nswtest_focus_owner() == (JComponent *)left_field);
    CHECK(g_changes >= 4);
    nswtest_press("F8");
    nswtest_press("F8"); /* F8 again also leaves */
    nswtest_press("F8");
    nswtest_press("ESCAPE");
    nswtest_press("F8");
    nswtest_press("TAB");
}

static void test_split_mouse_and_api(void) {
    JSplitPane *split = jsplitpane_new(JSplitPane_VERTICAL_SPLIT, NULL, NULL);
    jsplitpane_set_left_component(split, jlabel_new("top"));
    jsplitpane_set_right_component(split, jlabel_new("bottom"));
    jsplitpane_set_left_component(split, jlabel_new("new top"));     /* replaces: frees */
    jsplitpane_set_right_component(split, jlabel_new("new bottom")); /* the old ones */
    jsplitpane_set_divider_location_proportional(split, 0.5);
    JFrame *frame = test_frame(split, 40, 14);
    int location = jsplitpane_get_divider_location(split);
    CHECK(location >= 4 && location <= 7);
    CHECK_SCREEN("new top");
    CHECK_SCREEN("new bottom");
    /* drag the divider (screen row = frame border + location) down 3 rows */
    Point origin = jcomponent_get_location_on_screen(split);
    nswtest_drag(origin.x + 5, origin.y + location, origin.x + 5, origin.y + location + 3);
    CHECK_INT(jsplitpane_get_divider_location(split), location + 3);
    nswtest_click(origin.x + 5, origin.y + 1, 1, 1); /* not on the divider */

    /* resizing the window keeps the proportion, or uses the resize weight */
    jsplitpane_set_divider_location_proportional(split, -1.0);
    jsplitpane_set_divider_location_proportional(split, 2.0);
    jsplitpane_set_divider_location_proportional(split, 0.25);
    jframe_set_size(frame, 40, 20);
    nswtest_flush();
    jsplitpane_set_divider_location(split, 5);
    jsplitpane_set_resize_weight(split, -3);
    jsplitpane_set_resize_weight(split, 3);
    jsplitpane_set_resize_weight(split, 0.5);
    jframe_set_size(frame, 40, 12);
    nswtest_flush();
    jframe_set_size(frame, 40, 22);
    nswtest_flush();
    jsplitpane_set_divider_location(split, 500); /* clamped */
    nswtest_flush();
    CHECK(jsplitpane_get_divider_location(split) < 22);
    jsplitpane_set_orientation(split, JSplitPane_HORIZONTAL_SPLIT);
    nswtest_flush();
    jsplitpane_set_left_component(split, NULL);
    jsplitpane_set_right_component(split, NULL);
    nswtest_flush();

    /* a split pane that is not laid out yet, without components */
    JSplitPane *empty = jsplitpane_new(JSplitPane_HORIZONTAL_SPLIT, NULL, NULL);
    jsplitpane_set_divider_location(empty, 3);
    jcomponent_destroy(empty);
}

/* ======================= JToolBar ======================= */

static int g_action_calls;

static void on_action(ActionEvent *e, void *data) {
    (void)e;
    (void)data;
    g_action_calls++;
}

static void test_toolbars(void) {
    Action *save = action_new("Save", on_action, NULL);
    action_set_short_description(save, "Save the file");
    Action *open = action_new("Open", on_action, NULL);
    JToolBar *bar = jtoolbar_new();
    JButton *save_button = jtoolbar_add_action(bar, save);
    jtoolbar_add_separator(bar);
    jtoolbar_add_action(bar, open);
    JToolBar *side = jtoolbar_new_orientation(SwingConstants_VERTICAL);
    jtoolbar_add_action(side, open);
    jtoolbar_add_separator(side);
    jtoolbar_add_action(side, save);
    JPanel *panel = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(panel, bar, BorderLayout_NORTH);
    jcontainer_add_with_constraints(panel, side, BorderLayout_WEST);
    test_frame(panel, 50, 12);
    CHECK_SCREEN("Save");
    CHECK_STR(jcomponent_get_tool_tip_text(save_button), "Save the file");
    abstractbutton_do_click(save_button);
    CHECK_INT(g_action_calls, 1);
    nswtest_shutdown(); /* the buttons go before the actions they use */
    nswtest_init(80, 24);
    action_free(save);
    action_free(open);
}

/* ======================= JDesktopPane / JInternalFrame ======================= */

static JInternalFrame *add_frame(JDesktopPane *desktop, const char *title, bool all_buttons) {
    JInternalFrame *frame = jinternalframe_new(title, all_buttons, all_buttons, all_buttons);
    jinternalframe_add(frame, jtextfield_new(12));
    jinternalframe_add_with_constraints(frame, jlabel_new(title), BorderLayout_SOUTH);
    jinternalframe_pack(frame);
    jcontainer_add(desktop, frame);
    return frame;
}

static void test_desktop_keyboard(void) {
    JDesktopPane *desktop = jdesktoppane_new();
    JInternalFrame *one = add_frame(desktop, "One", true);
    JInternalFrame *two = add_frame(desktop, "Two", true);
    JInternalFrame *plain = add_frame(desktop, "Plain", false);
    CHECK(jinternalframe_get_content_pane(one) != NULL);
    test_frame(desktop, 70, 20);
    CHECK_INT(jdesktoppane_get_frame_count(desktop), 3);
    CHECK(jdesktoppane_get_selected_frame(desktop) == plain);
    jinternalframe_set_selected(one, true);
    jinternalframe_set_selected(one, false); /* does nothing */
    nswtest_flush();
    CHECK(jdesktoppane_get_selected_frame(desktop) == one);
    nswtest_press("ctrl F6"); /* the next frame comes to the front */
    CHECK(jdesktoppane_get_selected_frame(desktop) != one);
    jinternalframe_set_selected(two, true);
    nswtest_flush();
    nswtest_press("ctrl F10"); /* maximize */
    nswtest_press("ctrl F10"); /* restore */
    nswtest_press("ctrl F4");  /* close */
    CHECK_INT(jdesktoppane_get_frame_count(desktop), 2);
    nswtest_press("F4"); /* without Ctrl: nothing */
    jinternalframe_set_selected(plain, true);
    nswtest_flush();
    nswtest_press("ctrl F4");  /* not closable */
    nswtest_press("ctrl F10"); /* not maximizable */
    jinternalframe_set_maximum(plain, true);
    CHECK_INT(jdesktoppane_get_frame_count(desktop), 2);
    jinternalframe_set_title(plain, "Renamed");
    nswtest_flush();
    CHECK_SCREEN("Renamed");
    jinternalframe_dispose(plain);
    jinternalframe_dispose(one); /* the last frame: the focus goes elsewhere */
    nswtest_flush();
    CHECK_INT(jdesktoppane_get_frame_count(desktop), 0);
    CHECK(jdesktoppane_get_selected_frame(desktop) == NULL);
    nswtest_press("ctrl F6"); /* no frames */

    JInternalFrame *loose = jinternalframe_new(NULL, false, false, false);
    jinternalframe_dispose(loose); /* never added to a desktop */
}

/* clicks a frame's title bar at "offset" columns from its left edge */
static void click_title(JInternalFrame *frame, int offset, int count) {
    Point at = jcomponent_get_location_on_screen(frame);
    nswtest_click(at.x + offset, at.y, 1, count);
}

static void test_desktop_mouse(void) {
    JDesktopPane *desktop = jdesktoppane_new();
    jcontainer_add(desktop, jlabel_new("not a frame")); /* other components are allowed */
    JInternalFrame *frame = add_frame(desktop, "Mouse", true);
    test_frame(desktop, 70, 20);
    Point origin = jcomponent_get_location_on_screen(frame);
    int width = jcomponent_get_width(frame);
    int height = jcomponent_get_height(frame);

    /* drag the title bar: the frame moves */
    nswtest_drag(origin.x + 3, origin.y, origin.x + 13, origin.y + 4);
    Point moved = jcomponent_get_location_on_screen(frame);
    CHECK_INT(moved.x, origin.x + 10);
    CHECK_INT(moved.y, origin.y + 4);

    /* drag the bottom-right corner: the frame grows */
    nswtest_drag(moved.x + width - 1,
                 moved.y + height - 1,
                 moved.x + width + 5,
                 moved.y + height + 2);
    CHECK_INT(jcomponent_get_width(frame), width + 6);
    width = jcomponent_get_width(frame);
    CHECK_INT(jcomponent_get_height(frame), height + 3);

    /* the maximize button ([□] at 9 columns from the right), then the restore button */
    click_title(frame, width - 8, 1);
    CHECK_INT(jcomponent_get_width(frame), 68); /* the whole desktop */
    nswtest_drag(moved.x, 1, moved.x + 5, 3);   /* a maximized frame does not move */
    click_title(frame, 68 - 8, 1);
    CHECK_INT(jcomponent_get_width(frame), width);

    /* a double click on the title also maximizes and restores */
    click_title(frame, 3, 2);
    CHECK_INT(jcomponent_get_width(frame), 68);
    click_title(frame, 3, 2);
    CHECK_INT(jcomponent_get_width(frame), width);

    /* with a second frame: closing the first one selects the other */
    JInternalFrame *other = add_frame(desktop, "Other", true);
    nswtest_flush();
    jinternalframe_set_selected(frame, true);
    nswtest_flush();
    click_title(frame, width - 4, 1); /* [×] */
    CHECK_INT(jdesktoppane_get_frame_count(desktop), 1);
    CHECK(jdesktoppane_get_selected_frame(desktop) == other);
}

int main(void) {
    RUN(test_tabs_api);
    RUN(test_tabs_keyboard);
    RUN(test_tabs_mouse_and_bottom);
    RUN(test_tabs_overflow);
    RUN(test_split_keyboard);
    RUN(test_split_mouse_and_api);
    RUN(test_toolbars);
    RUN(test_desktop_keyboard);
    RUN(test_desktop_mouse);
    return TEST_REPORT();
}
