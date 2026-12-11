/* JSplitPane: an explorer with three areas (list | text / table).
 * Drag the divider with the mouse, or press F8 and use the arrows (Shift = 5). */
#include <stdio.h>
#include <nswing.h>

typedef struct {
    JList *list;
    JTextArea *text;
    JSplitPane *h;
    JSplitPane *v;
    JLabel *status;
} App;

static const char *notes[] = {
    "Buy bread, milk and coffee.\nCall the plumber.",
    "Project ideas:\n- Table with filters\n- Export to CSV\n- Color themes",
    "Monday meeting at 10:00.\nBring the quarterly report.",
    "Recipe: pancakes.\n2 eggs, 1 cup of flour, 1 cup of milk, butter and salt.",
    "Books to read:\nThe Name of the Wind\nOne Hundred Years of Solitude",
};
static void on_select(ListSelectionEvent *e, void *d) {
    App *a = d;
    int i = jlist_get_selected_index(a->list);
    if (i >= 0) {
        jtextarea_set_text(a->text, notes[i]);
    }
}
static void on_divider(ChangeEvent *e, void *d) {
    App *a = d;
    char buf[100];
    snprintf(buf,
             sizeof buf,
             "Horizontal divider: %d · vertical: %d   (F8 = move with keyboard)",
             jsplitpane_get_divider_location(a->h),
             jsplitpane_get_divider_location(a->v));
    jlabel_set_text(a->status, buf);
}

int main(void) {
    static App a;
    JFrame *f = jframe_new("JSplitPane");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);

    const char *titles[] = {"Shopping", "Project", "Meeting", "Recipe", "Books"};
    a.list = jlist_new_items(titles, 5);
    jlist_add_list_selection_listener(a.list, on_select, &a);
    a.text = jtextarea_new(6, 30);
    jtextarea_set_line_wrap(a.text, true);
    jtextarea_set_wrap_style_word(a.text, true);
    const char *cols[] = {"Property", "Value"};
    const char *rows[] =
        {"Created", "2024-05-01", "Modified", "today", "Tags", "personal", "Size", "1 KB"};
    JTable *props = jtable_new_data(cols, 2, rows, 4);

    a.v =
        jsplitpane_new(JSplitPane_VERTICAL_SPLIT, jscrollpane_new(a.text), jscrollpane_new(props));
    jsplitpane_set_resize_weight(a.v, 0.7);
    jsplitpane_set_divider_location_proportional(a.v, 0.6);
    a.h = jsplitpane_new(JSplitPane_HORIZONTAL_SPLIT, jscrollpane_new(a.list), a.v);
    jsplitpane_set_divider_location(a.h, 20);
    jsplitpane_add_change_listener(a.h, on_divider, &a);
    jsplitpane_add_change_listener(a.v, on_divider, &a);
    jframe_add_with_constraints(f, a.h, BorderLayout_CENTER);

    a.status = jlabel_new(" ");
    jframe_add_with_constraints(f, a.status, BorderLayout_SOUTH);
    jlist_set_selected_index(a.list, 0);
    on_divider(NULL, &a);

    jframe_set_size(f, 78, 22);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    return nswing_main_loop();
}
