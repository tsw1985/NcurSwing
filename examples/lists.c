/* JList + DefaultListModel: add, delete, move, multiple selection and a custom
 * renderer. Also a list with its own model (AbstractListModel). */
#include <stdio.h>
#include <string.h>
#include <nswing.h>

typedef struct {
    DefaultListModel *model;
    JList *list;
    JList *numbers;
    JTextField *input;
    JLabel *status;
} App;

static void update_status(App *a) {
    int sel[256];
    int n = jlist_get_selected_indices(a->list, sel, 256);
    char buf[256];
    if (n == 0) {
        snprintf(buf, sizeof buf, "%d items, none selected", listmodel_get_size(a->model));
    } else if (n == 1) {
        snprintf(buf,
                 sizeof buf,
                 "Selected: %s (index %d)",
                 jlist_get_selected_value(a->list),
                 sel[0]);
    } else {
        snprintf(buf, sizeof buf, "%d items selected", n);
    }
    jlabel_set_text(a->status, buf);
}
static void on_select(ListSelectionEvent *e, void *d) {
    if (!e->value_is_adjusting) {
        update_status(d);
    }
}

static void on_add(ActionEvent *e, void *d) {
    App *a = d;
    const char *t = jtextfield_get_text(a->input);
    if (!*t) {
        return;
    }
    defaultlistmodel_add_element(a->model, t);
    jtextfield_set_text(a->input, "");
    int last = listmodel_get_size(a->model) - 1;
    jlist_set_selected_index(a->list, last);
    jlist_ensure_index_is_visible(a->list, last);
    jcomponent_request_focus(a->input);
}
static void on_delete(ActionEvent *e, void *d) {
    App *a = d;
    int sel[256];
    int n = jlist_get_selected_indices(a->list, sel, 256);
    for (int i = n - 1; i >= 0; i--) {
        defaultlistmodel_remove_element_at(a->model, sel[i]);
    }
    int size = listmodel_get_size(a->model);
    if (n > 0 && size > 0) {
        /* select the element that took the place of the first deleted one */
        int index = sel[0];
        if (index > size - 1) {
            index = size - 1;
        }
        jlist_set_selected_index(a->list, index);
    }
    update_status(a);
}
static void move(App *a, int dir) {
    int i = jlist_get_selected_index(a->list);
    int j = i + dir;
    if (i < 0 || j < 0 || j >= listmodel_get_size(a->model)) {
        return;
    }
    char tmp[256];
    snprintf(tmp, sizeof tmp, "%s", listmodel_get_element_at(a->model, i));
    defaultlistmodel_set_element_at(a->model, listmodel_get_element_at(a->model, j), i);
    defaultlistmodel_set_element_at(a->model, tmp, j);
    jlist_set_selected_index(a->list, j);
}
static void on_up(ActionEvent *e, void *d) {
    move(d, -1);
}
static void on_down(ActionEvent *e, void *d) {
    move(d, 1);
}
static void on_double(ActionEvent *e, void *d) {
    App *a = d;
    char buf[300];
    snprintf(buf, sizeof buf, "You opened \"%s\"", jlist_get_selected_value(a->list));
    joptionpane_show_message_dialog(a->list,
                                    buf,
                                    "Action (Enter / double click)",
                                    JOptionPane_INFORMATION_MESSAGE);
}

/* custom model: the squares from 1 to 10000, nothing stored in memory */
static int sq_size(void *d) {
    return 10000;
}
static const char *sq_get(void *d, int i) {
    static char buf[64];
    snprintf(buf, sizeof buf, "%5d² = %d", i + 1, (i + 1) * (i + 1));
    return buf;
}

/* renderer: even rows in one color, odd rows in another, with a bullet */
static void
renderer(Graphics *g, JList *l, const char *v, int i, bool sel, bool focus, int w, void *d) {
    if (sel) {
        graphics_set_background(g, Color_BLUE);
        graphics_set_color(g, Color_BRIGHT_WHITE);
        graphics_set_font_style(g, Font_BOLD);
    } else {
        if (i % 2 == 1) {
            graphics_set_color(g, Color_CYAN); /* odd rows */
        } else {
            graphics_set_color(g, Color_YELLOW); /* even rows */
        }
    }
    graphics_fill_rect(g, 0, 0, w, 1);
    char buf[128];
    if (sel) {
        snprintf(buf, sizeof buf, "▶ %s", v);
    } else {
        snprintf(buf, sizeof buf, "• %s", v);
    }
    graphics_draw_string(g, buf, 0, 0);
}

int main(void) {
    static App a;
    JFrame *f = jframe_new("JList and DefaultListModel");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);

    a.model = defaultlistmodel_new();
    const char *fruits[] = {"Apple",
                            "Pear",
                            "Banana",
                            "Orange",
                            "Kiwi",
                            "Strawberry",
                            "Mango",
                            "Pineapple",
                            "Grape",
                            "Melon",
                            "Watermelon",
                            "Cherry",
                            "Lemon",
                            "Fig"};
    for (int i = 0; i < 14; i++) {
        defaultlistmodel_add_element(a.model, fruits[i]);
    }
    a.list = jlist_new(a.model);
    jlist_set_selection_mode(a.list, ListSelectionModel_MULTIPLE_INTERVAL_SELECTION);
    jlist_set_visible_row_count(a.list, 10);
    jlist_add_list_selection_listener(a.list, on_select, &a);
    jlist_add_action_listener(a.list, on_double, &a);
    JScrollPane *sp1 = jscrollpane_new(a.list);
    jcomponent_set_border(sp1,
                          borderfactory_create_titled_border("Fruits (Ctrl/Shift = multi-select)"));

    ListModelFns squares = {
        .get_size = sq_size,
        .get_element_at = sq_get,
    };
    a.numbers = jlist_new(listmodel_new_custom(&squares, NULL));
    jlist_set_cell_renderer(a.numbers, renderer, NULL);
    jlist_set_visible_row_count(a.numbers, 10);
    JScrollPane *sp2 = jscrollpane_new(a.numbers);
    jcomponent_set_border(sp2, borderfactory_create_titled_border("Custom model: 10000 rows"));

    JPanel *lists = jpanel_new_layout(gridlayout_new_gaps(1, 2, 1, 0));
    jcontainer_add(lists, sp1);
    jcontainer_add(lists, sp2);
    jframe_add_with_constraints(f, lists, BorderLayout_CENTER);

    JPanel *ctrl = jpanel_new();
    a.input = jtextfield_new(16);
    jtextfield_add_action_listener(a.input, on_add, &a);
    JButton *b;
    jcontainer_add(ctrl, a.input);
    b = jbutton_new("Add");
    jbutton_set_mnemonic(b, 'A');
    jbutton_add_action_listener(b, on_add, &a);
    jcontainer_add(ctrl, b);
    b = jbutton_new("Delete");
    jbutton_set_mnemonic(b, 'D');
    jbutton_add_action_listener(b, on_delete, &a);
    jcontainer_add(ctrl, b);
    b = jbutton_new("Up");
    jbutton_set_mnemonic(b, 'U');
    jbutton_add_action_listener(b, on_up, &a);
    jcontainer_add(ctrl, b);
    b = jbutton_new("Down");
    jbutton_set_mnemonic(b, 'w');
    jbutton_add_action_listener(b, on_down, &a);
    jcontainer_add(ctrl, b);
    a.status = jlabel_new(" ");
    JPanel *south = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(south, ctrl, BorderLayout_CENTER);
    jcontainer_add_with_constraints(south, a.status, BorderLayout_SOUTH);
    jframe_add_with_constraints(f, south, BorderLayout_SOUTH);

    update_status(&a);
    jframe_set_size(f, 76, 22);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    return nswing_main_loop();
}
