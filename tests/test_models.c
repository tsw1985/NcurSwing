/* Data models and their views: DefaultListModel / JList / JComboBox, DefaultTableModel /
 * custom TableModel / JTable, DefaultTreeModel / JTree. Also the regressions of the memory
 * review: setters given their own getter's text, model events with wrong indices, nodes
 * removed and freed behind the model's back. */
#include "check.h"
#include <stdlib.h>
#include <string.h>

static int g_events;

static void count_list_data(ListDataEvent *e, void *data) {
    (void)e;
    (void)data;
    g_events++;
}

static void count_selection(ListSelectionEvent *e, void *data) {
    (void)e;
    (void)data;
    g_events++;
}

static void count_action(ActionEvent *e, void *data) {
    (void)e;
    (void)data;
    g_events++;
}

static void count_item(ItemEvent *e, void *data) {
    (void)e;
    (void)data;
    g_events++;
}

/* ======================= lists ======================= */

static void test_list_model_and_view(void) {
    DefaultListModel *model = defaultlistmodel_new();
    listmodel_add_list_data_listener(model, count_list_data, NULL);
    defaultlistmodel_add_element(model, "Banana");
    defaultlistmodel_insert_element_at(model, "Apple", 0);
    defaultlistmodel_insert_element_at(model, "Cherry", 99); /* clamped: at the end */
    defaultlistmodel_set_element_at(model, "Blueberry", 1);
    defaultlistmodel_set_element_at(model, "nothing", 9); /* invalid: ignored */
    CHECK_INT(defaultlistmodel_index_of(model, "Cherry"), 2);
    CHECK_INT(defaultlistmodel_index_of(model, "Kiwi"), -1);
    CHECK(!defaultlistmodel_remove_element(model, "Kiwi"));
    CHECK_INT(g_events, 4);

    /* a setter given its own text (the pointer the model returned) */
    defaultlistmodel_set_element_at(model, listmodel_get_element_at(model, 1), 1);
    CHECK_STR(listmodel_get_element_at(model, 1), "Blueberry");
    CHECK_STR(listmodel_get_element_at(model, 9), "");

    JList *list = jlist_new(model);
    jlist_set_selection_mode(list, ListSelectionModel_MULTIPLE_INTERVAL_SELECTION);
    jlist_add_list_selection_listener(list, count_selection, NULL);
    jlist_add_action_listener(list, count_action, NULL);
    test_frame(jscrollpane_new(list), 30, 10);
    CHECK(jlist_get_model(list) == model);
    CHECK(jlist_is_selection_empty(list));
    jlist_set_selection_interval(list, 0, 1);
    jlist_add_selection_interval(list, 2, 2);
    CHECK(jlist_is_selected_index(list, 2));
    CHECK(!jlist_is_selected_index(list, 7));
    int selected[8];
    CHECK_INT(jlist_get_selected_indices(list, selected, 8), 3);
    jlist_clear_selection(list);
    CHECK(jlist_is_selection_empty(list));

    /* the view follows the model: rows added before the selection move it */
    jlist_set_selected_index(list, 1);
    defaultlistmodel_insert_element_at(model, "Avocado", 0);
    CHECK_INT(jlist_get_selected_index(list), 2);
    defaultlistmodel_remove_element_at(model, 0);
    CHECK_INT(jlist_get_selected_index(list), 1);
    CHECK(defaultlistmodel_remove_element(model, "Blueberry"));

    Point at = jcomponent_get_location_on_screen(list);
    CHECK_INT(jlist_location_to_index(list, point_make(1, 0)), 0);
    CHECK_INT(jlist_location_to_index(list, point_make(1, 50)), -1);
    nswtest_click(at.x + 1, at.y, 1, 2); /* double click: action */
    CHECK(g_events > 0);
    jcomponent_request_focus(list);
    nswtest_press("PAGE_DOWN");
    nswtest_press("PAGE_UP");
    nswtest_type("c"); /* type-ahead */

    /* events with wrong indices (from a buggy custom model) must not touch memory
     * outside the selection array: the view just forgets its selection */
    listmodel_fire_interval_added(model, 50, 60);
    listmodel_fire_interval_added(model, -5, -1);
    listmodel_fire_interval_removed(model, 3, 900);
    listmodel_fire_interval_removed(model, -2, 0);
    listmodel_fire_interval_removed(model, 2, 1);
    listmodel_fire_contents_changed(model, 0, 0);
    nswtest_flush();
    defaultlistmodel_clear(model);
    defaultlistmodel_clear(model); /* already empty */

    /* a new model for the same view: the old one is freed with its listener gone */
    jlist_set_model(list, defaultlistmodel_new());
    defaultlistmodel_add_element(jlist_get_model(list), "fresh");
    nswtest_flush();
    CHECK_SCREEN("fresh");
}

static int squares_size(void *data) {
    (void)data;
    return 50;
}

static const char *squares_get(void *data, int index) {
    static char buffer[32];
    (void)data;
    snprintf(buffer, sizeof buffer, "%d squared", index);
    return buffer;
}

static void render_cell(Graphics *g,
                        JList *list,
                        const char *value,
                        int index,
                        bool selected,
                        bool focused,
                        int width,
                        void *data) {
    (void)list;
    (void)index;
    (void)focused;
    (void)data;
    if (selected) {
        graphics_set_color(g, Color_BRIGHT_WHITE);
        graphics_set_background(g, Color_BLUE);
    }
    graphics_set_font_style(g, Font_BOLD);
    graphics_draw_string(g, value, 0, 0);
    graphics_draw_rect(g, width - 2, 0, 2, 1); /* at the end: the text stays readable */
    CHECK(graphics_get_font_style(g) == Font_BOLD);
    (void)graphics_get_color(g);
    (void)graphics_get_background(g);
}

static void test_custom_list_model(void) {
    ListModelFns fns = {
        .get_size = squares_size,
        .get_element_at = squares_get,
    };
    ListModel *model = listmodel_new_custom(&fns, NULL);
    JList *list = jlist_new(model);
    jlist_set_cell_renderer(list, render_cell, NULL);
    jlist_set_visible_row_count(list, 5);
    JList *second_view = jlist_new(model); /* two views share the model */
    JPanel *panel = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(panel, jscrollpane_new(list), BorderLayout_CENTER);
    jcontainer_add_with_constraints(panel, second_view, BorderLayout_EAST);
    test_frame(panel, 50, 12);
    nswtest_flush(); /* laid out first: then it can scroll */
    jlist_set_selected_index(list, 40);
    jlist_ensure_index_is_visible(list, 40);
    nswtest_flush();
    CHECK_SCREEN("40 squared");
    listmodel_fire_interval_added(model, 49, 49); /* the size did not really change */
    listmodel_fire_contents_changed(model, 0, 49);
    jcontainer_remove(panel, second_view); /* the first view still uses the model */
    jcomponent_destroy(second_view);
    nswtest_flush();
}

static void test_combo_box_api(void) {
    JComboBox *combo = jcombobox_new(NULL);
    jcombobox_add_action_listener(combo, count_action, NULL);
    jcombobox_add_item_listener(combo, count_item, NULL);
    jcombobox_add_item(combo, "Red");
    jcombobox_add_item(combo, "Green");
    jcombobox_insert_item_at(combo, "Blue", 0);
    CHECK_INT(jcombobox_get_item_count(combo), 3);
    CHECK_STR(jcombobox_get_item_at(combo, 0), "Blue");
    CHECK(jcombobox_get_model(combo) != NULL);
    jcombobox_set_maximum_row_count(combo, 2);
    test_frame(combo, 30, 10);
    jcombobox_set_selected_index(combo, 2);
    jcombobox_remove_item_at(combo, 2); /* the selected one */
    CHECK_INT(jcombobox_get_selected_index(combo), 1);
    jcombobox_remove_item_at(combo, 0);
    CHECK_INT(jcombobox_get_selected_index(combo), 0);
    jcombobox_set_selected_item(combo, jcombobox_get_selected_item(combo)); /* own text */
    jcombobox_show_popup(combo);
    nswtest_flush();
    jcombobox_hide_popup(combo);
    jcombobox_remove_all_items(combo);
    CHECK_INT(jcombobox_get_item_count(combo), 0);
    CHECK(jcombobox_get_selected_item(combo) == NULL);

    /* editable: typing, ENTER, the own-text setter */
    jcombobox_add_item(combo, "One");
    jcombobox_add_item(combo, "Two");
    jcombobox_set_editable(combo, true);
    nswtest_flush();
    jcomponent_request_focus(combo);
    nswtest_flush();
    nswtest_press("ctrl A");
    nswtest_type("Three");
    nswtest_press("ENTER");
    CHECK_STR(jcombobox_get_selected_item(combo), "Three");
    jcombobox_set_selected_item(combo, jcombobox_get_selected_item(combo));
    CHECK_STR(jcombobox_get_selected_item(combo), "Three");
    jcombobox_set_editable(combo, false);
    nswtest_flush();
}

/* ======================= tables ======================= */

static const char *COLUMNS[] = {"Name", "Age"};

static void count_table_selection(ListSelectionEvent *e, void *data) {
    (void)e;
    (void)data;
    g_events++;
}

static void test_default_table_model(void) {
    DefaultTableModel *model = defaulttablemodel_new(COLUMNS, 2, 2); /* 2 empty rows */
    const char *ana[] = {"Ana", "34"};
    const char *bruno[] = {"Bruno", "28"};
    defaulttablemodel_insert_row(model, 0, ana);
    defaulttablemodel_insert_row(model, 99, bruno); /* clamped */
    defaulttablemodel_add_column(model, "City");
    defaulttablemodel_set_column_editable(model, 0, false);
    defaulttablemodel_set_column_editable(model, 9, false); /* invalid: ignored */
    defaulttablemodel_set_column_class(model, 1, ColumnClass_NUMBER);
    CHECK_INT(tablemodel_get_column_count(model), 3);
    CHECK_INT(tablemodel_get_row_count(model), 4);
    CHECK_STR(tablemodel_get_value_at(model, 0, 2), "");
    CHECK_STR(tablemodel_get_value_at(model, 50, 50), "");
    CHECK_STR(tablemodel_get_column_name(model, 2), "City");

    /* a setter given its own text: the cell must survive */
    tablemodel_set_value_at(model, tablemodel_get_value_at(model, 0, 0), 0, 0);
    CHECK_STR(tablemodel_get_value_at(model, 0, 0), "Ana");
    tablemodel_set_value_at(model, "x", 70, 0); /* invalid: ignored */

    JTable *table = jtable_new(model);
    jtable_add_list_selection_listener(table, count_table_selection, NULL);
    jtable_add_action_listener(table, count_action, NULL);
    test_frame(jscrollpane_new(table), 50, 12);
    CHECK(jtable_get_model(table) == model);
    CHECK_INT(jtable_get_column_count(table), 3);
    jtable_set_row_selection_interval(table, 0, 1);
    CHECK_INT(jtable_get_selected_row_count(table), 2);
    int rows[4];
    CHECK_INT(jtable_get_selected_rows(table, rows, 4), 2);
    jtable_select_all(table);
    CHECK_INT(jtable_get_selected_row_count(table), 4);
    jtable_clear_selection(table);
    CHECK_INT(jtable_get_selected_row_count(table), 0);

    /* the table follows the model (a row needs one value per column: 3 now) */
    const char *carla[] = {"Carla", "45", "Madrid"};
    jtable_set_row_selection_interval(table, 1, 1);
    defaulttablemodel_insert_row(model, 0, carla);
    CHECK_INT(jtable_get_selected_row(table), 2);
    defaulttablemodel_remove_row(model, 0);
    defaulttablemodel_remove_row(model, 77); /* invalid: ignored */
    defaulttablemodel_set_row_count(model, 6);
    defaulttablemodel_set_row_count(model, 1);
    CHECK_INT(jtable_get_row_count(table), 1);
    jtable_set_value_at(table, "Anabel", 0, 0);
    jtable_set_value_at(table, "nobody", 5, 0); /* invalid view row: ignored */
    CHECK_STR(jtable_get_value_at(table, 0, 0), "Anabel");

    /* wrong rows in events (a buggy custom model): no write outside the selection */
    tablemodel_fire_table_rows_inserted(model, 40, 45);
    tablemodel_fire_table_rows_inserted(model, -3, -1);
    tablemodel_fire_table_rows_deleted(model, 0, 500);
    tablemodel_fire_table_rows_deleted(model, 3, 1);
    tablemodel_fire_table_rows_updated(model, 0, 0);
    tablemodel_fire_table_cell_updated(model, 0, 1);
    tablemodel_fire_table_data_changed(model);
    tablemodel_fire_table_structure_changed(model);
    nswtest_flush();
    CHECK_INT(jtable_get_row_count(table), 1);
}

static int numbers_rows(void *data) {
    (void)data;
    return 30;
}
static int numbers_columns(void *data) {
    (void)data;
    return 2;
}
static const char *numbers_value(void *data, int row, int column, char *buffer, size_t size) {
    (void)data;
    snprintf(buffer, size, "%d", row * (column + 1));
    return buffer;
}

static void test_table_view_api(void) {
    TableModelFns fns = {
        .get_row_count = numbers_rows,
        .get_column_count = numbers_columns,
        .get_value_at = numbers_value,
    };
    TableModel *model = tablemodel_new_custom(&fns, NULL);
    JTable *table = jtable_new(model);
    jtable_set_auto_create_row_sorter(table, true);
    jtable_set_show_grid(table, true);
    jtable_set_show_vertical_lines(table, false);
    jtable_set_show_horizontal_lines(table, true);
    jtable_set_column_width(table, 0, 12);
    jtable_set_column_width(table, 9, 12); /* invalid: ignored */
    jtable_set_column_alignment(table, 1, SwingConstants_CENTER);
    jtable_set_auto_resize_mode(table, 0);
    jtable_set_preferred_scrollable_viewport_size(table, 30, 8);
    jtable_set_fills_viewport_height(table, true);
    jtable_set_cell_selection_enabled(table, true);
    jtable_set_selection_mode(table, ListSelectionModel_SINGLE_SELECTION);
    CHECK(jtable_get_table_header(table) != NULL);
    test_frame(jscrollpane_new(table), 50, 14);
    CHECK_INT(jtable_get_column_width(table, 0), 12);
    CHECK_INT(jtable_get_column_width(table, 9), 0);

    /* a click on the column header sorts (auto row sorter); a second click reverses */
    int x;
    int y;
    CHECK(nswtest_find_text("B", &x, &y)); /* the default name of column 1 */
    nswtest_click(x, y, 1, 1);
    nswtest_click(x, y, 1, 1);
    CHECK_STR(jtable_get_value_at(table, 0, 1), "8"); /* text order, descending: "8" > "58" */
    jcomponent_request_focus(table);
    nswtest_flush();
    nswtest_press("PAGE_DOWN");
    nswtest_press("ctrl END");
    nswtest_press("ctrl HOME");
    nswtest_press("END");
    nswtest_press("HOME");
    nswtest_press("ENTER"); /* action */
    jtable_cancel_cell_editing(table);
    CHECK_INT(jtable_get_editing_column(table), -1);

    /* the model is replaced: the custom one is freed by the table */
    jtable_set_model(table, defaulttablemodel_new(COLUMNS, 2, 3));
    nswtest_flush();
    CHECK_INT(jtable_get_row_count(table), 3);

    JTable *made = jtable_new_data(COLUMNS, 2, NULL, 0);
    jcomponent_destroy(made);
}

/* ======================= trees ======================= */

static int g_tree_events;

static void count_tree_selection(TreeSelectionEvent *e, void *data) {
    (void)data;
    /* a node removed and freed behind the model's back is never passed to listeners */
    if (e->old_node != NULL) {
        (void)defaultmutabletreenode_to_string(e->old_node);
    }
    g_tree_events++;
}

static void count_tree_expansion(TreeExpansionEvent *e, void *data) {
    (void)e;
    (void)data;
    g_tree_events++;
}

static void test_tree_model_and_view(void) {
    DefaultMutableTreeNode *root = defaultmutabletreenode_new("root");
    DefaultMutableTreeNode *fruits = defaultmutabletreenode_new("fruits");
    DefaultMutableTreeNode *apple = defaultmutabletreenode_new("apple");
    defaultmutabletreenode_add(root, fruits);
    defaultmutabletreenode_add(fruits, apple);
    defaultmutabletreenode_set_user_object(apple, root);
    CHECK(defaultmutabletreenode_get_user_object(apple) == root);
    CHECK(defaultmutabletreenode_get_parent(apple) == fruits);
    CHECK_INT(defaultmutabletreenode_get_index(root, fruits), 0);
    CHECK_INT(defaultmutabletreenode_get_level(apple), 2);
    CHECK(defaultmutabletreenode_is_leaf(apple));
    defaultmutabletreenode_set_allows_children(apple, false);
    /* a setter given its own text */
    defaultmutabletreenode_set_text(apple, defaultmutabletreenode_to_string(apple));
    CHECK_STR(defaultmutabletreenode_to_string(apple), "apple");

    DefaultTreeModel *model = defaulttreemodel_new(root);
    JTree *tree = jtree_new(model);
    jtree_add_tree_selection_listener(tree, count_tree_selection, NULL);
    jtree_add_tree_expansion_listener(tree, count_tree_expansion, NULL);
    jtree_add_action_listener(tree, count_action, NULL);
    jtree_set_root_visible(tree, true);
    jtree_set_shows_root_handles(tree, true);
    jtree_set_visible_row_count(tree, 6);
    test_frame(jscrollpane_new(tree), 40, 12);
    CHECK(jtree_get_model(tree) == model);
    CHECK(!jtree_is_editable(tree));
    jtree_expand_all(tree);
    CHECK_INT(jtree_get_row_count(tree), 3);

    /* through the model: insert, rename, remove (the tree forgets it) and free */
    DefaultMutableTreeNode *pear = defaultmutabletreenode_new("pear");
    defaulttreemodel_insert_node_into(model, pear, fruits, 1);
    defaultmutabletreenode_set_text(pear, "Pear");
    defaulttreemodel_node_changed(model, pear);
    nswtest_flush();
    CHECK_SCREEN("Pear");
    jtree_set_selected_node(tree, pear);
    defaulttreemodel_remove_node_from_parent(model, pear);
    CHECK(jtree_get_selected_node(tree) == fruits);
    defaultmutabletreenode_free(pear);

    /* behind the model's back: removed and freed, then reload. The tree must not read
     * the freed nodes (selected and expanded). */
    DefaultMutableTreeNode *box = defaultmutabletreenode_new("box");
    DefaultMutableTreeNode *inside = defaultmutabletreenode_new("inside");
    defaultmutabletreenode_add(box, inside);
    defaulttreemodel_insert_node_into(model, box, root, 0);
    jtree_expand_node(tree, box);
    jtree_set_selected_node(tree, inside);
    nswtest_flush();
    defaultmutabletreenode_remove_from_parent(box);
    defaultmutabletreenode_free(box);
    treemodel_reload(model);
    CHECK(jtree_get_selected_node(tree) == NULL);
    nswtest_flush();

    /* the mouse: a click selects, a click on the handle collapses, double click = action */
    int x;
    int y;
    CHECK(nswtest_find_text("fruits", &x, &y));
    nswtest_click(x, y, 1, 1);
    CHECK(jtree_get_selected_node(tree) == fruits);
    nswtest_click(x - 2, y, 1, 1);
    CHECK(!jtree_is_expanded(tree, fruits));
    nswtest_click(x, y, 1, 2);
    jcomponent_request_focus(tree);
    nswtest_press("PAGE_DOWN");
    nswtest_press("PAGE_UP");
    jtree_cancel_editing(tree);
    defaultmutabletreenode_remove(root, 0);
    defaultmutabletreenode_free(fruits); /* removed above, now freed by us */
    treemodel_reload(model);
    nswtest_flush();
}

int main(void) {
    RUN(test_list_model_and_view);
    RUN(test_custom_list_model);
    RUN(test_combo_box_api);
    RUN(test_default_table_model);
    RUN(test_table_view_api);
    RUN(test_tree_model_and_view);
    return TEST_REPORT();
}
