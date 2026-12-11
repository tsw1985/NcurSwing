/* Regression tests of the 0.3.0 components: lists, combos, buttons, menus, tabs,
 * actions, timers and invokeLater. */
#include "check.h"
#include <stdlib.h>
#include <unistd.h>

static int g_actions;
static void count_action(ActionEvent *e, void *d) {
    (void)e;
    (void)d;
    g_actions++;
}

static void test_list(void) {
    DefaultListModel *m = defaultlistmodel_new();
    const char *fruits[] = {"apple", "banana", "cherry", "date"};
    for (int i = 0; i < 4; i++) {
        defaultlistmodel_add_element(m, fruits[i]);
    }
    JList *l = jlist_new(m);
    test_frame(jscrollpane_new(l), 30, 10);
    jcomponent_request_focus(l);
    nswtest_press("DOWN");
    CHECK_INT(jlist_get_selected_index(l), 0);
    nswtest_press("DOWN");
    nswtest_press("shift DOWN");
    int sel[4];
    CHECK_INT(jlist_get_selected_indices(l, sel, 4), 2);
    defaultlistmodel_remove_element_at(m, 0);
    CHECK_INT(listmodel_get_size(m), 3);
    nswtest_flush();
    CHECK(!nswtest_screen_contains("apple"));
    nswtest_type("d");
    CHECK_STR(jlist_get_selected_value(l), "date");
}

static void test_combo(void) {
    const char *items[] = {"red", "green", "blue"};
    JComboBox *c = jcombobox_new_items(items, 3);
    g_actions = 0;
    jcombobox_add_action_listener(c, count_action, NULL);
    test_frame(c, 30, 8);
    jcomponent_request_focus(c);
    nswtest_press("DOWN");
    CHECK_STR(jcombobox_get_selected_item(c), "green");
    CHECK_INT(g_actions, 1);
    nswtest_press("alt DOWN"); /* opens the popup */
    CHECK_SCREEN("blue");
    nswtest_press("DOWN");
    nswtest_press("ENTER");
    CHECK_STR(jcombobox_get_selected_item(c), "blue");
    CHECK(nswtest_focus_owner() == (JComponent *)c);
}

static void test_buttons_and_groups(void) {
    JRadioButton *a = jradiobutton_new_selected("A", true);
    JRadioButton *b = jradiobutton_new("B");
    ButtonGroup *g = buttongroup_new();
    buttongroup_add(g, a);
    buttongroup_add(g, b);
    JPanel *p = jpanel_new();
    jcontainer_add(p, a);
    jcontainer_add(p, b);
    test_frame(p, 30, 5);
    jcomponent_request_focus(b);
    nswtest_press("SPACE");
    CHECK(jradiobutton_is_selected(b));
    CHECK(!jradiobutton_is_selected(a));
    CHECK(buttongroup_get_selection(g) == b);
    buttongroup_free(g);
}

static void test_menus_and_accelerators(void) {
    JMenuBar *bar = jmenubar_new();
    JMenu *file = jmenu_new("File");
    abstractbutton_set_mnemonic(file, 'F');
    JMenuItem *save = jmenuitem_new("Save");
    jmenuitem_set_accelerator(save, keystroke_parse("ctrl S"));
    g_actions = 0;
    jmenuitem_add_action_listener(save, count_action, NULL);
    jmenu_add(file, save);
    jmenubar_add(bar, file);
    JFrame *f = jframe_new("Menus");
    jframe_set_jmenu_bar(f, bar);
    jframe_add(f, jtextfield_new(10));
    jframe_set_size(f, 40, 10);
    jframe_set_visible(f, true);
    nswtest_flush();
    CHECK_SCREEN("File");
    nswtest_press("ctrl S");
    CHECK_INT(g_actions, 1);
    nswtest_press("F10"); /* opens the menu */
    CHECK_SCREEN("Save");
    CHECK_SCREEN("Ctrl+S");
    nswtest_press("ENTER");
    CHECK_INT(g_actions, 2);
    CHECK(!nswtest_screen_contains("Ctrl+S")); /* closed */
}

static void test_tabs(void) {
    JTabbedPane *t = jtabbedpane_new();
    jtabbedpane_add_tab(t, "First", jlabel_new("page one"));
    jtabbedpane_add_tab(t, "Second", jlabel_new("page two"));
    test_frame(t, 40, 8);
    CHECK_SCREEN("page one");
    jtabbedpane_set_selected_index(t, 1);
    nswtest_flush();
    CHECK_SCREEN("page two");
    CHECK(!nswtest_screen_contains("page one"));
    int x;
    int y;
    CHECK(nswtest_find_text("First", &x, &y));
    nswtest_click(x, y, 1, 1);
    CHECK_INT(jtabbedpane_get_selected_index(t), 0);
}

static Action *g_action; /* Actions belong to the application: freed after the windows */
static void test_actions(void) {
    g_actions = 0;
    Action *a = g_action = action_new("Run", count_action, NULL);
    JButton *b = jbutton_new_action(a);
    JPanel *p = jpanel_new();
    jcontainer_add(p, b);
    jcomponent_bind_key(p, JComponent_WHEN_IN_FOCUSED_WINDOW, keystroke_parse("F5"), a);
    test_frame(p, 30, 5);
    nswtest_press("F5");
    CHECK_INT(g_actions, 1);
    action_set_enabled(a, false);
    nswtest_press("F5");
    CHECK_INT(g_actions, 1);
    CHECK(!jcomponent_is_enabled(b));
    action_set_enabled(a, true);
    abstractbutton_do_click(b);
    CHECK_INT(g_actions, 2);
}

static void later(void *d) {
    (*(int *)d)++;
}
static void test_timer_and_invoke_later(void) {
    JLabel *l = jlabel_new("t");
    test_frame(l, 20, 5);
    g_actions = 0;
    Timer *t = timer_new(1000, count_action, NULL);
    timer_start(t);
    nswtest_run_timers();
    nswtest_run_timers();
    CHECK_INT(g_actions, 2);
    timer_stop(t);
    nswtest_run_timers();
    CHECK_INT(g_actions, 2);
    timer_free(t);
    int n = 0;
    swingutilities_invoke_later(later, &n);
    CHECK_INT(n, 0);
    nswtest_flush();
    CHECK_INT(n, 1);
}

/* a model shared by two views is freed when the LAST one is destroyed (ASan checks it) */
static void test_shared_models(void) {
    const char *cols[] = {"A"};
    DefaultTableModel *tm = defaulttablemodel_new(cols, 1, 2);
    JTable *t1 = jtable_new(tm);
    JTable *t2 = jtable_new(tm);
    DefaultListModel *lm = defaultlistmodel_new();
    defaultlistmodel_add_element(lm, "x");
    JList *l1 = jlist_new(lm);
    JComboBox *c1 = jcombobox_new(lm);
    JPanel *p = jpanel_new_layout(gridlayout_new(1, 4));
    jcontainer_add(p, t1);
    jcontainer_add(p, t2);
    jcontainer_add(p, l1);
    jcontainer_add(p, c1);
    test_frame(p, 60, 6);
    jcomponent_destroy(t1); /* the owner goes first: t2 takes the model */
    jcomponent_destroy(l1); /* the list owned lm: the combo takes it */
    nswtest_flush();
    defaulttablemodel_add_row(tm, NULL); /* still alive */
    CHECK_INT(jtable_get_row_count(t2), 3);
    defaultlistmodel_add_element(lm, "y");
    CHECK_INT(jcombobox_get_item_count(c1), 2);
    /* the frame destroys t2 and c1 at shutdown: both models must be freed then */
}

/* SwingWorker: isDone as soon as the work returns; done() on the EDT; freeing is safe
 * even while done() is still queued (0.3.0 could wait forever after the main loop) */
static int g_done_calls;
static int g_chunks;
static void *bg_work(SwingWorker *w, void *d) {
    (void)d;
    for (int i = 0; i < 3; i++) {
        swingworker_publish(w, NULL);
    }
    int *r = malloc(sizeof *r);
    *r = 42;
    return r;
}
static void bg_process(SwingWorker *w, void *chunk, void *d) {
    (void)w;
    (void)chunk;
    (void)d;
    g_chunks++;
}
static void bg_done(SwingWorker *w, void *res, void *d) {
    (void)w;
    (void)d;
    g_done_calls++;
    CHECK_INT(*(int *)res, 42);
    free(res);
}
static void wait_done(SwingWorker *w) {
    for (int i = 0; i < 500 && !swingworker_is_done(w); i++) {
        usleep(2000);
    }
}
static void test_swingworker(void) {
    JLabel *l = jlabel_new("w");
    test_frame(l, 20, 5);
    g_done_calls = 0;
    g_chunks = 0;
    SwingWorker *w = swingworker_new(bg_work, bg_process, bg_done, NULL);
    swingworker_execute(w);
    wait_done(w);
    CHECK(swingworker_is_done(w));
    nswtest_flush(); /* process() and done() run here */
    CHECK_INT(g_chunks, 3);
    CHECK_INT(g_done_calls, 1);
    swingworker_free(w);
    /* freed before done() was delivered: done() still runs, then it is freed */
    w = swingworker_new(bg_work, bg_process, bg_done, NULL);
    swingworker_execute(w);
    wait_done(w);
    swingworker_free(w);
    CHECK_INT(g_done_calls, 2);
}

int main(void) {
    RUN(test_list);
    RUN(test_combo);
    RUN(test_buttons_and_groups);
    RUN(test_menus_and_accelerators);
    RUN(test_tabs);
    RUN(test_actions);
    action_free(g_action);
    RUN(test_timer_and_invoke_later);
    RUN(test_shared_models);
    RUN(test_swingworker);
    return TEST_REPORT();
}
