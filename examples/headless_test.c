/* How to test your own application without a terminal (new in 0.4.0).
 * Run it with ./build/headless_test : it needs no terminal (it works in CI, in a
 * pipe, over ssh...). The application is built by the same function it would use
 * in main(); the test drives it with keys and clicks and reads the screen.
 * See include/nswing_test.h for every function. */
#include <stdio.h>
#include <string.h>
#include <nswing.h>
#include <nswing_test.h>

/* ---------------- the "application": a shopping list ---------------- */
typedef struct {
    JTextField *item;
    DefaultListModel *items;
    JList *list;
    JLabel *count;
    JButton *add;
    JButton *remove;
} ShopApp;

static void update_count(ShopApp *a) {
    char buf[32];
    snprintf(buf, sizeof buf, "%d item(s)", listmodel_get_size(a->items));
    jlabel_set_text(a->count, buf);
}
static void on_add(ActionEvent *e, void *d) {
    ShopApp *a = d;
    const char *t = jtextfield_get_text(a->item);
    if (!*t) {
        return;
    }
    defaultlistmodel_add_element(a->items, t);
    jtextfield_set_text(a->item, "");
    update_count(a);
}
static void on_remove(ActionEvent *e, void *d) {
    ShopApp *a = d;
    int i = jlist_get_selected_index(a->list);
    if (i >= 0) {
        defaultlistmodel_remove_element_at(a->items, i);
    }
    update_count(a);
}

static JFrame *build_app(ShopApp *a) {
    a->item = jtextfield_new(20);
    a->items = defaultlistmodel_new();
    a->list = jlist_new(a->items);
    a->count = jlabel_new("0 item(s)");
    a->add = jbutton_new("Add");
    a->remove = jbutton_new("Remove");
    jbutton_add_action_listener(a->add, on_add, a);
    jtextfield_add_action_listener(a->item, on_add, a);
    jbutton_add_action_listener(a->remove, on_remove, a);
    JPanel *top = jpanel_new();
    jcontainer_add(top, a->item);
    jcontainer_add(top, a->add);
    jcontainer_add(top, a->remove);
    JFrame *f = jframe_new("Shopping list");
    jframe_add_with_constraints(f, top, BorderLayout_NORTH);
    jframe_add_with_constraints(f, jscrollpane_new(a->list), BorderLayout_CENTER);
    jframe_add_with_constraints(f, a->count, BorderLayout_SOUTH);
    jframe_set_size(f, 50, 12);
    jframe_set_location(f, 0, 0);
    return f;
}

/* ---------------- the test ---------------- */
static int failures;
#define EXPECT(cond)                                         \
    do {                                                     \
        if (!(cond)) {                                       \
            failures++;                                      \
            printf("FAILED line %d: %s\n", __LINE__, #cond); \
        }                                                    \
    } while (0)

int main(void) {
    nswtest_init(60, 16); /* a virtual 60x16 terminal */
    ShopApp a;
    JFrame *f = build_app(&a);
    jframe_set_visible(f, true);
    nswtest_flush();

    EXPECT(nswtest_screen_contains("Shopping list"));
    EXPECT(nswtest_focus_owner() == (JComponent *)a.item);

    nswtest_type("milk");
    nswtest_press("ENTER"); /* the text field's ActionListener */
    nswtest_type("bread");
    nswtest_click_component(a.add, 1, 0, 1); /* a click on the button */
    EXPECT(listmodel_get_size(a.items) == 2);
    EXPECT(nswtest_screen_contains("2 item(s)"));
    EXPECT(nswtest_screen_contains("bread"));

    int x;
    int y;
    EXPECT(nswtest_find_text("milk", &x, &y));
    nswtest_click(x, y, 1, 1); /* select "milk" in the list */
    nswtest_click_component(a.remove, 1, 0, 1);
    EXPECT(!nswtest_screen_contains("milk"));
    EXPECT(strcmp(jlabel_get_text(a.count), "1 item(s)") == 0);

    printf("The screen at the end of the test:\n");
    nswtest_dump(stdout);
    nswtest_shutdown();
    if (failures) {
        printf("TEST FAILED\n");
    } else {
        printf("TEST PASSED\n");
    }
    if (failures) {
        return 1;
    } else {
        return 0;
    }
}
