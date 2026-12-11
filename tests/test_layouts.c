/* Layout managers: the bounds computed for each child. */
#include "check.h"

static Rectangle b(void *c) {
    return jcomponent_get_bounds(c);
}

static void test_border_layout(void) {
    JPanel *p = jpanel_new_layout(borderlayout_new());
    JLabel *n = jlabel_new("north");
    JLabel *s = jlabel_new("south");
    JLabel *w = jlabel_new("W");
    JLabel *e = jlabel_new("E");
    JPanel *c = jpanel_new();
    jcontainer_add_with_constraints(p, n, BorderLayout_NORTH);
    jcontainer_add_with_constraints(p, s, BorderLayout_SOUTH);
    jcontainer_add_with_constraints(p, w, BorderLayout_WEST);
    jcontainer_add_with_constraints(p, e, BorderLayout_EAST);
    jcontainer_add_with_constraints(p, c, BorderLayout_CENTER);
    jcomponent_set_bounds(p, 0, 0, 30, 10);
    jcontainer_validate(p);
    CHECK_INT(b(n).y, 0);
    CHECK_INT(b(n).width, 30);
    CHECK_INT(b(s).y, 9);
    CHECK_INT(b(w).x, 0);
    CHECK_INT(b(e).x + b(e).width, 30);
    CHECK_INT(b(c).y, 1);
    CHECK_INT(b(c).height, 8);
    CHECK_INT(b(c).x, b(w).width);
    jcomponent_destroy(p);
}

static void test_grid_and_flow(void) {
    JPanel *g = jpanel_new_layout(gridlayout_new(2, 3));
    JLabel *cells[6];
    for (int i = 0; i < 6; i++) {
        cells[i] = jlabel_new("x");
        jcontainer_add(g, cells[i]);
    }
    jcomponent_set_bounds(g, 0, 0, 30, 4);
    jcontainer_validate(g);
    CHECK_INT(b(cells[0]).width, 10);
    CHECK_INT(b(cells[4]).x, 10);
    CHECK_INT(b(cells[4]).y, 2);
    jcomponent_destroy(g);

    JPanel *f = jpanel_new(); /* FlowLayout, centered, hgap 1 */
    JButton *a = jbutton_new("AA");
    JButton *c = jbutton_new("BB");
    jcontainer_add(f, a);
    jcontainer_add(f, c);
    jcomponent_set_bounds(f, 0, 0, 40, 3);
    jcontainer_validate(f);
    CHECK_INT(b(a).y, b(c).y);
    CHECK(b(c).x > b(a).x + b(a).width - 1);
    int left = b(a).x;
    int right = 40 - (b(c).x + b(c).width);
    CHECK(left - right <= 1 && right - left <= 1); /* centered */
    jcomponent_destroy(f);
}

static void test_box_layout(void) {
    Box *box = box_create_vertical_box();
    JLabel *a = jlabel_new("a");
    jcontainer_add(box, a);
    jcontainer_add(box, box_create_vertical_strut(2));
    JLabel *c = jlabel_new("c");
    jcontainer_add(box, c);
    jcomponent_set_bounds(box, 0, 0, 10, 10);
    jcontainer_validate(box);
    CHECK_INT(b(c).y - b(a).y, 3);
    jcomponent_destroy(box);
}

static void test_gridbag(void) {
    JPanel *p = jpanel_new_layout(gridbaglayout_new());
    GridBagConstraints g = gridbagconstraints_default();
    JLabel *l = jlabel_new("Name:");
    JTextField *t = jtextfield_new(10);
    g.gridx = 0;
    g.gridy = 0;
    g.anchor = GridBagConstraints_WEST;
    jcontainer_add_with_constraints(p, l, &g);
    g.gridx = 1;
    g.weightx = 1;
    g.fill = GridBagConstraints_HORIZONTAL;
    jcontainer_add_with_constraints(p, t, &g);
    jcomponent_set_bounds(p, 0, 0, 40, 3);
    jcontainer_validate(p);
    CHECK_INT(b(l).x, 0);
    CHECK_INT(b(t).x, b(l).width);
    CHECK_INT(b(t).x + b(t).width, 40); /* fills the extra space */
    jcomponent_destroy(p);
}

static void test_card_layout(void) {
    CardLayout *cl = cardlayout_new();
    JPanel *p = jpanel_new_layout(cl);
    JLabel *one = jlabel_new("one");
    JLabel *two = jlabel_new("two");
    jcontainer_add_with_constraints(p, one, "1");
    jcontainer_add_with_constraints(p, two, "2");
    test_frame(p, 20, 5);
    CHECK_SCREEN("one");
    cardlayout_show(cl, p, "2");
    nswtest_flush();
    CHECK_SCREEN("two");
    CHECK(!nswtest_screen_contains("one"));
}

int main(void) {
    RUN(test_border_layout);
    RUN(test_grid_and_flow);
    RUN(test_box_layout);
    RUN(test_gridbag);
    RUN(test_card_layout);
    return TEST_REPORT();
}
