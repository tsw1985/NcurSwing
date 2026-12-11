/* JProgressBar, JSlider, JSpinner (shared models, mouse, list/number APIs) and the model
 * free functions; JScrollBar and JScrollPane (keys, mouse, policies, viewport). */
#include "check.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static int g_changes;

static void count_change(ChangeEvent *e, void *data) {
    (void)e;
    (void)data;
    g_changes++;
}

static int g_adjustments;
static int g_last_adjustment;

static void on_adjustment(AdjustmentEvent *e, void *data) {
    (void)data;
    g_adjustments++;
    g_last_adjustment = e->value;
}

/* ======================= JProgressBar ======================= */

static void test_progress_bar(void) {
    JProgressBar *bar = jprogressbar_new(0, 200);
    JProgressBar *vertical = jprogressbar_new_orientation(SwingConstants_VERTICAL, 0, 10);
    jprogressbar_add_change_listener(bar, count_change, NULL);
    JPanel *panel = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(panel, bar, BorderLayout_NORTH);
    jcontainer_add_with_constraints(panel, vertical, BorderLayout_WEST);
    test_frame(panel, 40, 12);

    g_changes = 0;
    jprogressbar_set_value(bar, 50);
    jprogressbar_set_value(bar, 50);  /* the same value: no event */
    jprogressbar_set_value(bar, 999); /* clamped to the maximum */
    CHECK_INT(jprogressbar_get_value(bar), 200);
    CHECK_INT(g_changes, 2);
    jprogressbar_set_value(bar, 100);
    CHECK(jprogressbar_get_percent_complete(bar) > 0.49);
    jprogressbar_set_string_painted(bar, true);
    nswtest_flush();
    CHECK_SCREEN("50%");
    jprogressbar_set_string(bar, "Copying a very long file name that does not fit");
    nswtest_flush();
    jprogressbar_set_string(bar, NULL); /* back to the percentage */
    jprogressbar_set_value(vertical, 7);
    nswtest_flush();

    /* the range follows Swing: min <= value <= max always */
    jprogressbar_set_maximum(bar, 40);
    CHECK_INT(jprogressbar_get_value(bar), 40);
    jprogressbar_set_minimum(bar, 60); /* above the maximum: everything moves up */
    CHECK_INT(jprogressbar_get_value(bar), 60);
    CHECK(jprogressbar_get_percent_complete(bar) == 0); /* empty range */
    jprogressbar_set_maximum(bar, INT_MAX);
    jprogressbar_set_minimum(bar, INT_MIN); /* the widest range: no int overflow */
    jprogressbar_set_value(bar, 0);
    CHECK(jprogressbar_get_percent_complete(bar) > 0.49);
    nswtest_flush();

    /* indeterminate: a timer moves the block */
    jprogressbar_set_indeterminate(bar, true);
    for (int i = 0; i < 40; i++) {
        nswtest_run_timers();
    }
    nswtest_flush();
    jprogressbar_set_indeterminate(bar, false);
    jprogressbar_set_indeterminate(bar, true);
    /* the bar is destroyed with its running timer (nswtest_shutdown) */
}

/* ======================= JSlider ======================= */

static void test_slider_keyboard(void) {
    JSlider *slider = jslider_new(0, 100, 50);
    jslider_add_change_listener(slider, count_change, NULL);
    jslider_set_major_tick_spacing(slider, 25);
    jslider_set_minor_tick_spacing(slider, 5);
    jslider_set_paint_ticks(slider, true);
    jslider_set_paint_labels(slider, true);
    test_frame(slider, 40, 8);
    CHECK_SCREEN("100");
    jcomponent_request_focus(slider);
    nswtest_flush();
    nswtest_press("RIGHT");
    CHECK_INT(jslider_get_value(slider), 51);
    nswtest_press("PAGE_UP");
    CHECK_INT(jslider_get_value(slider), 76);
    nswtest_press("END");
    CHECK_INT(jslider_get_value(slider), 100);
    nswtest_press("UP"); /* already at the end */
    nswtest_press("HOME");
    CHECK_INT(jslider_get_value(slider), 0);
    nswtest_press("PAGE_DOWN");
    nswtest_press("DOWN");
    nswtest_press("LEFT");
    CHECK_INT(jslider_get_value(slider), 0);
    nswtest_press("x"); /* not a slider key */

    /* snapping moves by the minor spacing; inverted reverses the keys */
    jslider_set_snap_to_ticks(slider, true);
    nswtest_press("RIGHT");
    CHECK_INT(jslider_get_value(slider), 5);
    jslider_set_inverted(slider, true);
    nswtest_press("LEFT");
    CHECK_INT(jslider_get_value(slider), 10);
    nswtest_flush();

    /* the range follows Swing: min <= value <= max */
    jslider_set_maximum(slider, 8);
    CHECK_INT(jslider_get_value(slider), 8);
    jslider_set_minimum(slider, 20);
    CHECK_INT(jslider_get_value(slider), 20);
    jslider_set_value(slider, -5);
    CHECK_INT(jslider_get_value(slider), 20);
    nswtest_flush();
}

static void test_slider_mouse_and_huge_range(void) {
    JSlider *slider = jslider_new(0, 10, 0);
    JSlider *vertical = jslider_new_orientation(SwingConstants_VERTICAL, 0, 10, 10);
    jslider_set_paint_ticks(vertical, true);
    jslider_set_paint_labels(vertical, true);
    jslider_set_major_tick_spacing(vertical, 5);
    jslider_add_change_listener(slider, count_change, NULL);
    JPanel *panel = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(panel, slider, BorderLayout_NORTH);
    jcontainer_add_with_constraints(panel, vertical, BorderLayout_WEST);
    test_frame(panel, 30, 14);
    Point at = jcomponent_get_location_on_screen(slider);
    int width = jcomponent_get_width(slider);
    nswtest_click(at.x + width - 1, at.y, 1, 1); /* the right end */
    CHECK_INT(jslider_get_value(slider), 10);
    g_changes = 0;
    nswtest_drag(at.x + width - 1, at.y, at.x, at.y); /* dragged to the left end */
    CHECK_INT(jslider_get_value(slider), 0);
    CHECK(!jslider_get_value_is_adjusting(slider));
    CHECK(g_changes >= 2); /* while dragging, and once more when released */
    nswtest_wheel(at.x + 2, at.y, -1);
    CHECK_INT(jslider_get_value(slider), 1);
    Point top = jcomponent_get_location_on_screen(vertical);
    nswtest_click(top.x, top.y + jcomponent_get_height(vertical) - 1, 1, 1); /* bottom = min */
    CHECK_INT(jslider_get_value(vertical), 0);

    /* a huge range with ticks: painting goes tick by tick, without int overflow */
    JSlider *huge = jslider_new(INT_MIN + 1, INT_MAX - 1, 0);
    jslider_set_major_tick_spacing(huge, 1000000000);
    jslider_set_minor_tick_spacing(huge, 250000000);
    jslider_set_paint_ticks(huge, true);
    jslider_set_paint_labels(huge, true);
    jslider_set_snap_to_ticks(huge, true);
    jcontainer_add_with_constraints(panel, huge, BorderLayout_SOUTH);
    nswtest_flush();
    jcomponent_request_focus(huge);
    nswtest_press("PAGE_UP");
    nswtest_press("RIGHT");
    Point bottom = jcomponent_get_location_on_screen(huge);
    nswtest_click(bottom.x + 3, bottom.y, 1, 1);
    jslider_set_maximum(huge, INT_MAX);
    nswtest_flush();
}

/* ======================= JSpinner ======================= */

static void test_spinner_shared_model_and_mouse(void) {
    /* one model, two spinners: freed once, by the last one */
    SpinnerModel *shared = spinnernumbermodel_new(5, 0, 10, 1);
    JSpinner *first = jspinner_new(shared);
    JSpinner *second = jspinner_new(shared);
    jspinner_add_change_listener(first, count_change, NULL);
    jspinner_set_columns(first, 6);
    JPanel *panel = jpanel_new();
    jcontainer_add(panel, first);
    jcontainer_add(panel, second);
    test_frame(panel, 40, 6);
    jspinner_set_value(first, 7);
    CHECK(jspinner_get_value(first) == 7);

    /* the arrows: ▲ (width - 2) goes up, ▼ (width - 1) goes down */
    Point at = jcomponent_get_location_on_screen(first);
    int width = jcomponent_get_width(first);
    nswtest_click(at.x + width - 2, at.y, 1, 1);
    CHECK(jspinner_get_value(first) == 8);
    nswtest_click(at.x + width - 1, at.y, 1, 1);
    nswtest_click(at.x + width - 1, at.y, 1, 1);
    CHECK(jspinner_get_value(first) == 6);
    nswtest_click(at.x, at.y, 1, 1); /* the text: not an arrow */
    nswtest_wheel(at.x, at.y, -1);
    CHECK(jspinner_get_value(first) == 7);

    /* the text typed in the editor is committed when the focus leaves (TAB) */
    nswtest_click(at.x, at.y, 1, 1);
    nswtest_press("ctrl A");
    nswtest_type("3");
    nswtest_press("TAB");
    CHECK(jspinner_get_value(first) == 3);

    /* the second spinner goes first: the model must survive for the first one */
    jcontainer_remove(panel, second);
    jcomponent_destroy(second);
    jspinner_set_value(first, 4);
    CHECK(jspinner_get_value(first) == 4);
}

static void test_spinner_lists_and_model_free(void) {
    const char *sizes[] = {"Small", "Medium", "Large"};
    JSpinner *list = jspinner_new(spinnerlistmodel_new(sizes, 3));
    JSpinner *empty = jspinner_new(spinnerlistmodel_new(NULL, 0));
    JPanel *panel = jpanel_new();
    jcontainer_add(panel, list);
    jcontainer_add(panel, empty);
    test_frame(panel, 40, 6);
    jspinner_set_list_index(list, 2);
    CHECK_STR(jspinner_get_text(list), "Large");
    jspinner_set_list_index(list, 7); /* invalid: ignored */
    jspinner_set_value(list, 1);      /* for a list, the value is the index */
    CHECK_INT(jspinner_get_list_index(list), 1);
    jcomponent_request_focus(empty);
    nswtest_press("UP"); /* an empty list does nothing */
    nswtest_press("DOWN");
    nswtest_flush();

    /* models never given to a view are freed with their own function */
    spinnermodel_free(spinnernumbermodel_new(1, 0, 2, 1));
    spinnermodel_free(spinnerlistmodel_new(sizes, 3));
    spinnermodel_free(NULL);
    listmodel_free(defaultlistmodel_new());
    tablemodel_free(defaulttablemodel_new(sizes, 3, 2));
    DefaultMutableTreeNode *root = defaultmutabletreenode_new("root");
    defaultmutabletreenode_add(root, defaultmutabletreenode_new("child"));
    treemodel_free(defaulttreemodel_new(root)); /* also frees the nodes */
    treemodel_free(NULL);
}

/* ======================= JScrollBar / JScrollPane ======================= */

static void test_scroll_bar(void) {
    JScrollBar *bar = jscrollbar_new(SwingConstants_HORIZONTAL, 500, 10, 0, 100); /* clamped */
    CHECK_INT(jscrollbar_get_value(bar), 90);
    jscrollbar_add_adjustment_listener(bar, on_adjustment, NULL);
    jscrollbar_set_unit_increment(bar, 2);
    jscrollbar_set_block_increment(bar, 20);
    JScrollBar *vertical = jscrollbar_new(SwingConstants_VERTICAL, 0, 5, 0, 50);
    JPanel *panel = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(panel, bar, BorderLayout_SOUTH);
    jcontainer_add_with_constraints(panel, vertical, BorderLayout_EAST);
    test_frame(panel, 40, 10);
    CHECK_INT(jscrollbar_get_maximum(bar), 100);
    CHECK_INT(jscrollbar_get_visible_amount(bar), 10);

    jcomponent_request_focus(bar);
    nswtest_flush();
    nswtest_press("HOME");
    CHECK_INT(jscrollbar_get_value(bar), 0);
    nswtest_press("RIGHT");
    CHECK_INT(jscrollbar_get_value(bar), 2);
    nswtest_press("PAGE_DOWN");
    CHECK_INT(jscrollbar_get_value(bar), 22);
    nswtest_press("PAGE_UP");
    nswtest_press("LEFT");
    CHECK_INT(jscrollbar_get_value(bar), 0);
    nswtest_press("END");
    CHECK_INT(jscrollbar_get_value(bar), 90);
    CHECK_INT(g_last_adjustment, 90);
    nswtest_press("x");

    /* mouse: the arrows, the track on both sides of the thumb, the thumb, the wheel */
    Point at = jcomponent_get_location_on_screen(bar);
    int width = jcomponent_get_width(bar);
    nswtest_click(at.x, at.y, 1, 1);
    CHECK_INT(jscrollbar_get_value(bar), 88);
    nswtest_click(at.x + 2, at.y, 1, 1); /* the track before the thumb: a block up */
    CHECK_INT(jscrollbar_get_value(bar), 68);
    nswtest_click(at.x + width - 1, at.y, 1, 1);
    jscrollbar_set_value(bar, 0);
    nswtest_click(at.x + width - 3, at.y, 1, 1); /* the track after the thumb */
    CHECK_INT(jscrollbar_get_value(bar), 20);
    jscrollbar_set_value(bar, 0);
    nswtest_drag(at.x + 1, at.y, at.x + width - 2, at.y); /* drag the thumb to the end */
    CHECK_INT(jscrollbar_get_value(bar), 90);
    nswtest_wheel(at.x + 5, at.y, -1);
    CHECK_INT(jscrollbar_get_value(bar), 84);
    jscrollbar_set_values(bar, 10, -3, 50, 20); /* max below min, negative extent */
    nswtest_flush();
    jcomponent_request_focus(vertical);
    nswtest_press("DOWN");
    nswtest_press("UP");
}

static void test_scroll_pane(void) {
    JTextArea *area = jtextarea_new(30, 60);
    for (int i = 0; i < 40; i++) {
        jtextarea_append(area, "a line of text that is longer than the viewport is wide\n");
    }
    JScrollPane *scroll = jscrollpane_new(NULL);
    jscrollpane_set_viewport_view(scroll, area);
    jscrollpane_set_column_header_view(scroll, jlabel_new("header"));
    test_frame(scroll, 40, 12);
    JViewport *viewport = jscrollpane_get_viewport(scroll);
    CHECK(jviewport_get_view(viewport) == (JComponent *)area);
    JScrollBar *vertical = jscrollpane_get_vertical_scroll_bar(scroll);
    JScrollBar *horizontal = jscrollpane_get_horizontal_scroll_bar(scroll);
    CHECK(vertical != NULL && horizontal != NULL);
    Dimension extent = jviewport_get_extent_size(viewport);
    CHECK(extent.height > 0);

    jviewport_set_view_position(viewport, point_make(3, 10));
    nswtest_flush();
    Point position = jviewport_get_view_position(viewport);
    CHECK_INT(position.y, 10);
    CHECK_INT(jscrollbar_get_value(vertical), 10);
    jscrollbar_set_value(vertical, 0); /* the bar moves the viewport */
    CHECK_INT(jviewport_get_view_position(viewport).y, 0);
    jscrollbar_set_value(horizontal, 4);

    /* the wheel over the view and a click on the vertical bar's down arrow */
    Point at = jcomponent_get_location_on_screen(scroll);
    nswtest_wheel(at.x + 5, at.y + 4, 1);
    CHECK(jviewport_get_view_position(viewport).y > 0);
    Point bar_at = jcomponent_get_location_on_screen(vertical);
    nswtest_click(bar_at.x, bar_at.y + jcomponent_get_height(vertical) - 1, 1, 1);
    nswtest_drag(bar_at.x, bar_at.y + 1, bar_at.x, bar_at.y + 5);

    /* policies */
    jscrollpane_set_vertical_scroll_bar_policy(scroll,
                                               ScrollPaneConstants_VERTICAL_SCROLLBAR_NEVER);
    jscrollpane_set_horizontal_scroll_bar_policy(scroll,
                                                 ScrollPaneConstants_HORIZONTAL_SCROLLBAR_ALWAYS);
    nswtest_flush();
    jscrollpane_set_vertical_scroll_bar_policy(scroll,
                                               ScrollPaneConstants_VERTICAL_SCROLLBAR_ALWAYS);
    jscrollpane_set_horizontal_scroll_bar_policy(scroll,
                                                 ScrollPaneConstants_HORIZONTAL_SCROLLBAR_NEVER);
    nswtest_flush();
    /* replacing the view destroys the old one */
    jscrollpane_set_viewport_view(scroll, jlabel_new("small view"));
    nswtest_flush();
    CHECK_SCREEN("small view");
}

int main(void) {
    RUN(test_progress_bar);
    RUN(test_slider_keyboard);
    RUN(test_slider_mouse_and_huge_range);
    RUN(test_spinner_shared_model_and_mouse);
    RUN(test_spinner_lists_and_model_free);
    RUN(test_scroll_bar);
    RUN(test_scroll_pane);
    return TEST_REPORT();
}
