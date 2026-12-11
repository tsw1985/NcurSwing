#include "check.h"

static void on_click(ActionEvent *e, void *d) {
    (void)e;
    jlabel_set_text(d, "clicked!");
}

static void test_hello(void) {
    JPanel *p = jpanel_new_layout(borderlayout_new());
    JLabel *l = jlabel_new("Press the button");
    JButton *b = jbutton_new("OK");
    jbutton_add_action_listener(b, on_click, l);
    jcontainer_add_with_constraints(p, l, BorderLayout_CENTER);
    jcontainer_add_with_constraints(p, b, BorderLayout_SOUTH);
    test_frame(p, 40, 8);
    CHECK_SCREEN("Test");
    CHECK_SCREEN("Press the button");
    CHECK_SCREEN("OK");
    CHECK(nswtest_focus_owner() == (JComponent *)b);
    nswtest_press("ENTER");
    CHECK_SCREEN("clicked!");
    CHECK_STR(jlabel_get_text(l), "clicked!");
}

int main(void) {
    RUN(test_hello);
    return TEST_REPORT();
}
