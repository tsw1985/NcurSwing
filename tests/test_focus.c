/* Focus traversal, InputVerifier and mnemonics. */
#include "check.h"
#include <stdlib.h>

static JTextField *g_age;
static JTextField *g_name;
static JButton *g_ok;
static JButton *g_cancel;
static int g_verify_calls;
static int g_cancel_clicks;

static bool age_ok(JComponent *c, void *d) {
    (void)d;
    g_verify_calls++;
    const char *t = jtextfield_get_text((JTextField *)c);
    int v = atoi(t);
    bool ok = *t && v >= 18 && v <= 99;
    if (ok) {
        jcomponent_set_background(c, Color_INHERIT);
    } else {
        jcomponent_set_background(c, Color_RED);
    }
    return ok;
}
static void on_cancel(ActionEvent *e, void *d) {
    (void)e;
    (void)d;
    g_cancel_clicks++;
}

static void make_form(void) {
    g_verify_calls = 0;
    g_cancel_clicks = 0;
    JPanel *p = jpanel_new_layout(gridlayout_new(2, 2));
    g_name = jtextfield_new(10);
    g_age = jtextfield_new(10);
    g_ok = jbutton_new("OK");
    g_cancel = jbutton_new("Cancel");
    jbutton_add_action_listener(g_cancel, on_cancel, NULL);
    jcontainer_add(p, g_name);
    jcontainer_add(p, g_age);
    jcontainer_add(p, g_ok);
    jcontainer_add(p, g_cancel);
    test_frame(p, 40, 8);
    jcomponent_request_focus(g_name);
    nswtest_flush();
}

static void test_tab_traversal(void) {
    make_form();
    CHECK(nswtest_focus_owner() == (JComponent *)g_name);
    nswtest_press("TAB");
    CHECK(nswtest_focus_owner() == (JComponent *)g_age);
    nswtest_press("TAB");
    CHECK(nswtest_focus_owner() == (JComponent *)g_ok);
    nswtest_press("shift TAB");
    CHECK(nswtest_focus_owner() == (JComponent *)g_age);
    jcomponent_set_enabled(g_ok, false);
    nswtest_press("TAB");
    CHECK(nswtest_focus_owner() == (JComponent *)g_cancel); /* disabled components are skipped */
}

static void test_input_verifier(void) {
    make_form();
    jcomponent_set_input_verifier(g_age, age_ok, NULL);
    nswtest_press("TAB");
    CHECK(nswtest_focus_owner() == (JComponent *)g_age);
    nswtest_type("12");
    nswtest_press("TAB"); /* invalid: the focus stays */
    CHECK(nswtest_focus_owner() == (JComponent *)g_age);
    CHECK(g_verify_calls >= 1);
    CHECK_INT(jcomponent_get_background(g_age), Color_RED);
    /* clicking another component does not move the focus either, and the click is ignored */
    nswtest_click_component(g_ok, 1, 0, 1);
    CHECK(nswtest_focus_owner() == (JComponent *)g_age);
    jcomponent_request_focus(g_name);
    nswtest_flush();
    CHECK(nswtest_focus_owner() == (JComponent *)g_age);
    CHECK(!jcomponent_verify_input(g_age));
    nswtest_press("ctrl A");
    nswtest_type("30");
    nswtest_press("TAB");
    CHECK(nswtest_focus_owner() == (JComponent *)g_ok);
    CHECK(jcomponent_verify_input(g_age));
}

static void test_verifier_cancel_button(void) {
    make_form();
    jcomponent_set_input_verifier(g_age, age_ok, NULL);
    jcomponent_set_verify_input_when_focus_target(g_cancel, false);
    jcomponent_request_focus(g_age);
    nswtest_type("5");
    /* "Cancel" does not run the verifier: the click works */
    nswtest_click_component(g_cancel, 1, 0, 1);
    CHECK_INT(g_cancel_clicks, 1);
    CHECK(nswtest_focus_owner() == (JComponent *)g_cancel);
    jcomponent_set_input_verifier(g_age, NULL, NULL);
    jcomponent_request_focus(g_age);
    nswtest_press("TAB");
    CHECK(nswtest_focus_owner() == (JComponent *)g_ok);
}

static int g_ok_clicks;
static void on_ok(ActionEvent *e, void *d) {
    (void)e;
    (void)d;
    g_ok_clicks++;
}
static void test_mnemonics_and_default_button(void) {
    make_form();
    g_ok_clicks = 0;
    jbutton_add_action_listener(g_ok, on_ok, NULL);
    jbutton_set_mnemonic(g_ok, 'O');
    nswtest_press("alt O");
    CHECK_INT(g_ok_clicks, 1);
    jframe_set_default_button(jcomponent_get_top_level_ancestor(g_ok), g_ok);
    jcomponent_request_focus(g_name);
    nswtest_press("ENTER");
    CHECK_INT(g_ok_clicks, 2);
}

/* A hidden window remembers its focus owner and its default button. If they are removed
 * or destroyed while the window is hidden, the window must forget them: showing it again
 * and pressing keys used freed memory before (found by the 0.4 memory review). */
static void test_hidden_window_forgets_destroyed_components(void) {
    JFrame *main_frame = test_frame(jlabel_new("main"), 60, 20);
    JDialog *dialog = jdialog_new(main_frame, "Hidden", false);
    jframe_set_default_close_operation(dialog, JFrame_HIDE_ON_CLOSE);
    JPanel *panel = jpanel_new();
    JTextField *field = jtextfield_new(10);
    JButton *button = jbutton_new("OK");
    jcontainer_add(panel, field);
    jcontainer_add(panel, button);
    jframe_add_with_constraints(dialog, panel, BorderLayout_CENTER);
    jframe_set_default_button(dialog, button);
    jframe_pack(dialog);
    jframe_set_visible(dialog, true);
    jcomponent_request_focus(field);
    nswtest_flush();
    CHECK(nswtest_focus_owner() == (JComponent *)field);

    jframe_set_visible(dialog, false); /* hidden: it is not in the window stack */
    nswtest_flush();
    jcontainer_remove(dialog, panel); /* focus owner and default button go away */
    jcomponent_destroy(panel);

    jframe_set_visible(dialog, true); /* shown again: no dangling pointer may be used */
    nswtest_press("ENTER");
    nswtest_type("abc");
    nswtest_flush();
    CHECK(nswtest_focus_owner() != (JComponent *)field);
    jframe_dispose(dialog);
}

/* A dialog whose owner frame is destroyed, and a popup menu whose invoker is destroyed
 * while it is open: keys must not reach the freed owner / invoker. */
static void test_destroyed_owner_and_invoker(void) {
    JFrame *owner = test_frame(jlabel_new("owner"), 40, 10);
    JDialog *dialog = jdialog_new(owner, "Child", false);
    jframe_add_with_constraints(dialog, jtextfield_new(10), BorderLayout_CENTER);
    jframe_pack(dialog);
    jframe_set_visible(dialog, true);
    jframe_dispose(owner); /* the owner goes away first */
    nswtest_flush();
    nswtest_press("ctrl S"); /* accelerators look through the owner chain */
    nswtest_type("x");
    jframe_dispose(dialog);
    nswtest_flush();

    JPanel *panel = jpanel_new();
    JLabel *label = jlabel_new("right click me");
    jcontainer_add(panel, label);
    test_frame(panel, 40, 10);
    JPopupMenu *popup = jpopupmenu_new();
    jpopupmenu_add(popup, jmenuitem_new("One"));
    jpopupmenu_add(popup, jmenuitem_new("Two"));
    jpopupmenu_show(popup, label, 0, 1);
    nswtest_flush();
    CHECK_SCREEN("One");
    jcontainer_remove(panel, label); /* the invoker is destroyed while the menu is open */
    jcomponent_destroy(label);
    nswtest_press("RIGHT"); /* menu navigation looks at the invoker */
    nswtest_press("LEFT");
    nswtest_press("ESCAPE");
    jcomponent_destroy(popup);
}

int main(void) {
    RUN(test_tab_traversal);
    RUN(test_input_verifier);
    RUN(test_verifier_cancel_button);
    RUN(test_mnemonics_and_default_button);
    RUN(test_hidden_window_forgets_destroyed_components);
    RUN(test_destroyed_owner_and_invoker);
    return TEST_REPORT();
}
