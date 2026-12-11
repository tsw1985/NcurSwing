/* JTable: models, sorting, filtering and cell editors (text, combo, spinner, number,
 * validated, custom), renderers and CellEditorListener. */
#include "check.h"
#include <stdlib.h>

static const char *COLS[] = {"Name", "Dept", "Age", "Active"};
static const char *ROWS[] = {
    "Ana",
    "Sales",
    "34",
    "true",
    "Bruno",
    "IT",
    "28",
    "false",
    "Carla",
    "HR",
    "45",
    "true",
};

static JTable *g_table;
static DefaultTableModel *g_model;

static JTable *make_table(void) {
    g_model = defaulttablemodel_new(COLS, 4, 0);
    for (int r = 0; r < 3; r++) {
        defaulttablemodel_add_row(g_model, ROWS + r * 4);
    }
    defaulttablemodel_set_column_class(g_model, 2, ColumnClass_NUMBER);
    defaulttablemodel_set_column_class(g_model, 3, ColumnClass_BOOLEAN);
    g_table = jtable_new(g_model);
    test_frame(jscrollpane_new(g_table), 60, 12);
    jcomponent_request_focus(g_table);
    jtable_change_selection(g_table, 0, 0, false, false);
    nswtest_flush();
    return g_table;
}
static const char *cell(int r, int c) {
    return tablemodel_get_value_at(g_model, r, c);
}

static void test_model_sort_filter(void) {
    make_table();
    CHECK_INT(jtable_get_row_count(g_table), 3);
    CHECK_SCREEN("Carla");
    jtable_sort_by_column(g_table, 2, -1); /* age, descending */
    CHECK_STR(jtable_get_value_at(g_table, 0, 0), "Carla");
    CHECK_INT(jtable_convert_row_index_to_model(g_table, 0), 2);
    CHECK_INT(jtable_convert_row_index_to_view(g_table, 1), 2);
    jtable_sort_by_column(g_table, 0, 0);
    defaulttablemodel_remove_row(g_model, 1);
    CHECK_INT(jtable_get_row_count(g_table), 2);
    CHECK_STR(cell(1, 0), "Carla");
}

static bool only_active(TableModel *m, int row, void *d) {
    (void)d;
    return strcmp(tablemodel_get_value_at(m, row, 3), "true") == 0;
}
static void test_filter(void) {
    make_table();
    jtable_set_row_filter(g_table, only_active, NULL);
    CHECK_INT(jtable_get_row_count(g_table), 2);
    CHECK_STR(jtable_get_value_at(g_table, 1, 0), "Carla");
    jtable_set_row_filter(g_table, NULL, NULL);
    CHECK_INT(jtable_get_row_count(g_table), 3);
}

static void test_text_editor(void) {
    make_table();
    nswtest_press("F2");
    CHECK(jtable_is_editing(g_table));
    CHECK_INT(jtable_get_editing_row(g_table), 0);
    nswtest_press("ctrl A");
    nswtest_type("Anna");
    nswtest_press("ENTER");
    CHECK(!jtable_is_editing(g_table));
    CHECK_STR(cell(0, 0), "Anna");
    CHECK(nswtest_focus_owner() == (JComponent *)g_table);
    /* typing starts editing and replaces the value */
    nswtest_type("Z");
    CHECK(jtable_is_editing(g_table));
    nswtest_press("ESCAPE"); /* cancel */
    CHECK(!jtable_is_editing(g_table));
    CHECK_STR(cell(0, 0), "Anna");
    /* Tab commits and moves to the next cell */
    nswtest_press("F2");
    nswtest_press("ctrl A");
    nswtest_type("Ann");
    nswtest_press("TAB");
    CHECK_STR(cell(0, 0), "Ann");
    CHECK_INT(jtable_get_selected_column(g_table), 1);
    /* Down commits and moves down */
    nswtest_press("F2");
    nswtest_press("ctrl A");
    nswtest_type("Ops");
    nswtest_press("DOWN");
    CHECK_STR(cell(0, 1), "Ops");
    CHECK_INT(jtable_get_selected_row(g_table), 1);
}

static void test_combo_editor(void) {
    make_table();
    const char *depts[] = {"Sales", "IT", "HR", "Legal"};
    jtable_set_column_cell_editor(g_table, 1, defaultcelleditor_new_combo(depts, 4, false));
    jtable_change_selection(g_table, 0, 1, false, false);
    nswtest_press("F2");
    CHECK(jtable_is_editing(g_table));
    CHECK_STR(jcomponent_get_class_name(jtable_get_editor_component(g_table)), "JComboBox");
    nswtest_press("DOWN"); /* Up/Down belong to the combo: still editing */
    CHECK(jtable_is_editing(g_table));
    nswtest_press("DOWN");
    nswtest_press("ENTER");
    CHECK(!jtable_is_editing(g_table));
    CHECK_STR(cell(0, 1), "HR");
    /* typing a letter: type-ahead inside the combo */
    nswtest_type("L");
    CHECK(jtable_is_editing(g_table));
    nswtest_press("ENTER");
    CHECK_STR(cell(0, 1), "Legal");
    /* combo editors start with a single click */
    int x;
    int y;
    CHECK(nswtest_find_text("IT", &x, &y));
    nswtest_click(x, y, 1, 1);
    CHECK(jtable_is_editing(g_table));
    CHECK_INT(jtable_get_editing_row(g_table), 1);
    /* choosing an item from the popup commits */
    nswtest_press("alt DOWN");
    CHECK_SCREEN("Legal");
    nswtest_press("UP"); /* in the popup list: IT -> Sales */
    nswtest_press("ENTER");
    CHECK(!jtable_is_editing(g_table));
    CHECK_STR(cell(1, 1), "Sales");
}

static void test_spinner_editor_validation(void) {
    make_table();
    jtable_set_column_cell_editor(g_table, 2, defaultcelleditor_new_spinner(18, 99, 1, 0));
    jtable_change_selection(g_table, 0, 2, false, false);
    nswtest_press("F2");
    CHECK_STR(jcomponent_get_class_name(jtable_get_editor_component(g_table)), "JSpinner");
    nswtest_press("UP");
    nswtest_press("UP");
    nswtest_press("ENTER");
    CHECK_STR(cell(0, 2), "36");
    /* an invalid value is refused: the editor stays open */
    nswtest_press("F2");
    nswtest_press("ctrl A");
    nswtest_type("150");
    nswtest_press("ENTER");
    CHECK(jtable_is_editing(g_table));
    CHECK(!jtable_stop_cell_editing(g_table));
    nswtest_press("ctrl A");
    nswtest_type("40");
    CHECK(jtable_stop_cell_editing(g_table));
    CHECK_STR(cell(0, 2), "40");
}

static void test_number_and_validated_editors(void) {
    make_table();
    jtable_set_default_editor(g_table,
                              ColumnClass_NUMBER,
                              defaultcelleditor_new_number(FormattedTextField_INTEGER, 0, 120));
    jtable_change_selection(g_table, 1, 2, false, false);
    nswtest_press("F2");
    nswtest_press("ctrl A");
    nswtest_type("abc"); /* digits only in an integer field */
    CHECK_STR(jtextcomponent_get_text(jtable_get_editor_component(g_table)), "");
    nswtest_type("130");
    nswtest_press("ENTER"); /* out of range: refused */
    CHECK(jtable_is_editing(g_table));
    nswtest_press("ESCAPE");
    CHECK_STR(cell(1, 2), "28");
    CHECK(jtable_get_cell_editor(g_table, 0, 2) != NULL);
}

static bool no_spaces(const char *text, void *d) {
    (void)d;
    return *text && !strchr(text, ' ');
}
static void test_validated_editor(void) {
    make_table();
    jtable_set_column_cell_editor(g_table, 0, defaultcelleditor_new_validated(no_spaces, NULL));
    nswtest_press("F2");
    nswtest_press("ctrl A");
    nswtest_type("two words");
    nswtest_press("ENTER");
    CHECK(jtable_is_editing(g_table));
    nswtest_press("ctrl A");
    nswtest_type("oneword");
    nswtest_press("ENTER");
    CHECK(!jtable_is_editing(g_table));
    CHECK_STR(cell(0, 0), "oneword");
}

/* custom editor: a check box for the "Active" column */
static JComponent *check_comp(void *d, JComponent *owner, const char *v, int r, int c) {
    (void)d;
    (void)owner;
    (void)r;
    (void)c;
    return (JComponent *)jcheckbox_new_selected("active", strcmp(v, "true") == 0);
}
static const char *check_value(void *d, JComponent *ed) {
    (void)d;
    if (jcheckbox_is_selected((JCheckBox *)ed)) {
        return "true";
    } else {
        return "false";
    }
}
static int g_stopped;
static int g_canceled;
static int g_freed;
static void check_free(void *d) {
    (void)d;
    g_freed++;
}
static void on_stopped(ChangeEvent *e, void *d) {
    (void)e;
    (void)d;
    g_stopped++;
}
static void on_canceled(ChangeEvent *e, void *d) {
    (void)e;
    (void)d;
    g_canceled++;
}

static void test_custom_editor_and_listener(void) {
    g_stopped = 0;
    g_canceled = 0;
    g_freed = 0;
    make_table();
    static const CellEditorFns fns = {
        .get_component = check_comp,
        .get_value = check_value,
        .free_data = check_free,
    };
    CellEditor *ed = celleditor_new_custom(&fns, NULL);
    CellEditorListener editor_listener = {
        .editing_stopped = on_stopped,
        .editing_canceled = on_canceled,
    };
    celleditor_add_cell_editor_listener(ed, &editor_listener);
    jtable_set_column_cell_editor(g_table, 3, ed);
    jtable_set_column_cell_editor(g_table, 0, ed); /* shared by two columns */
    jtable_change_selection(g_table, 1, 3, false, false);
    nswtest_press("SPACE"); /* with a custom editor, Space does not toggle */
    CHECK_STR(cell(1, 3), "false");
    nswtest_press("F2");
    CHECK(jtable_is_editing(g_table));
    nswtest_press("SPACE"); /* toggles the check box */
    nswtest_press("ENTER");
    CHECK_STR(cell(1, 3), "true");
    CHECK_INT(g_stopped, 1);
    nswtest_press("F2");
    nswtest_press("ESCAPE");
    CHECK_INT(g_canceled, 1);
    jtable_set_column_cell_editor(g_table, 0, NULL); /* still used by column 3 */
    CHECK_INT(g_freed, 0);
}
static void test_editor_freed_with_table(void) {
    /* runs after the previous test: its table (and the shared editor) were destroyed */
    CHECK_INT(g_freed, 1);
}

static void stars(Graphics *g,
                  JTable *t,
                  const char *v,
                  bool sel,
                  bool focus,
                  int row,
                  int col,
                  int w,
                  void *d) {
    (void)t;
    (void)sel;
    (void)focus;
    (void)row;
    (void)col;
    (void)d;
    graphics_fill_rect(g, 0, 0, w, 1);
    int n = atoi(v) / 10;
    for (int i = 0; i < n && i < w; i++) {
        graphics_draw_char(g, L'*', i, 0);
    }
}
static void test_column_renderer(void) {
    make_table();
    jtable_set_column_cell_renderer(g_table, 2, stars, NULL);
    nswtest_flush();
    CHECK_SCREEN("****"); /* Carla, 45 */
    CHECK(!nswtest_screen_contains("45"));
    CHECK_SCREEN("Sales"); /* the other columns keep the default */
}

static void test_mouse_double_click_edit(void) {
    make_table();
    int x;
    int y;
    CHECK(nswtest_find_text("Bruno", &x, &y));
    nswtest_click(x, y, 1, 1);
    CHECK(!jtable_is_editing(g_table)); /* text editors need two clicks */
    CHECK_INT(jtable_get_selected_row(g_table), 1);
    nswtest_click(x, y, 1, 2);
    CHECK(jtable_is_editing(g_table));
    nswtest_press("ESCAPE");
}

static void test_focus_lost_commits(void) {
    JPanel *p = jpanel_new_layout(borderlayout_new());
    g_model = defaulttablemodel_new(COLS, 4, 0);
    for (int r = 0; r < 3; r++) {
        defaulttablemodel_add_row(g_model, ROWS + r * 4);
    }
    g_table = jtable_new(g_model);
    JTextField *other = jtextfield_new(10);
    jcontainer_add_with_constraints(p, jscrollpane_new(g_table), BorderLayout_CENTER);
    jcontainer_add_with_constraints(p, other, BorderLayout_SOUTH);
    test_frame(p, 60, 12);
    jcomponent_request_focus(g_table);
    jtable_change_selection(g_table, 2, 0, false, false);
    nswtest_press("F2");
    nswtest_press("ctrl A");
    nswtest_type("Carol");
    jcomponent_request_focus(other); /* the focus goes elsewhere */
    nswtest_flush();
    CHECK(!jtable_is_editing(g_table));
    CHECK_STR(cell(2, 0), "Carol");
    CHECK(nswtest_focus_owner() == (JComponent *)other); /* and stays there */
}

/* Selecting a row before the table is painted for the first time (as an application does
 * at start-up). The column widths did not exist yet and were read uninitialized: only
 * "make valgrind" sees that bug. */
static void test_select_before_first_paint(void) {
    g_model = defaulttablemodel_new(COLS, 4, 0);
    for (int r = 0; r < 3; r++) {
        defaulttablemodel_add_row(g_model, ROWS + r * 4);
    }
    g_table = jtable_new(g_model);
    JScrollPane *scroll = jscrollpane_new(g_table);
    jtable_change_selection(g_table, 2, 0, false, false); /* nothing painted yet */
    test_frame(scroll, 60, 12);
    CHECK_INT(jtable_get_selected_row(g_table), 2);
    CHECK_SCREEN("Carla");
    CHECK_SCREEN("Name"); /* the header is still visible: no strange scrolling */
}

/* Sorting by several columns: the API, the keyboard (F3 / Ctrl+F3 on the current column)
 * and the header (a click makes that column the first key). */
static const char *SALES_COLUMNS[] = {"Product", "Shop", "Units"};
static const char *SALES[] = {
    "Hammer",
    "North",
    "5",
    "Saw",
    "South",
    "2",
    "Nails",
    "North",
    "40",
    "Drill",
    "South",
    "2",
    "Glue",
    "North",
    "5",
};

/* the products in view order, joined: "Hammer,Glue,..." */
static const char *view_order(JTable *table) {
    static char text[128];
    text[0] = '\0';
    for (int row = 0; row < jtable_get_row_count(table); row++) {
        if (row > 0) {
            strcat(text, ",");
        }
        strcat(text, jtable_get_value_at(table, row, 0));
    }
    return text;
}

static void test_sort_by_several_columns(void) {
    DefaultTableModel *model = defaulttablemodel_new(SALES_COLUMNS, 3, 0);
    for (int r = 0; r < 5; r++) {
        defaulttablemodel_add_row(model, SALES + r * 3);
    }
    defaulttablemodel_set_column_class(model, 2, ColumnClass_NUMBER);
    JTable *table = jtable_new(model);
    jtable_set_auto_create_row_sorter(table, true);
    test_frame(jscrollpane_new(table), 60, 12);

    /* by shop, then units descending, then product */
    SortKey keys[] = {
        {.column = 1, .order = 1},
        {.column = 2, .order = -1},
        {.column = 0, .order = 1},
        {.column = 0, .order = 1}, /* repeated and over the maximum: ignored */
    };
    jtable_set_sort_keys(table, keys, 4);
    CHECK_STR(view_order(table), "Nails,Glue,Hammer,Drill,Saw");
    SortKey out[4];
    CHECK_INT(jtable_get_sort_keys(table, out, 4), 3);
    CHECK_INT(out[1].column, 2);
    CHECK_INT(out[1].order, -1);
    nswtest_flush();
    CHECK_SCREEN("▲"); /* the first key */
    CHECK_SCREEN("▽"); /* a key that breaks ties, descending */

    /* the keyboard: Right moves to "Units", F3 makes it the first key (ascending) */
    jcomponent_request_focus(table);
    jtable_change_selection(table, 0, 0, false, false);
    nswtest_press("RIGHT");
    nswtest_press("RIGHT");
    nswtest_press("F3");
    CHECK_INT(jtable_get_sort_keys(table, out, 4), 3);
    CHECK_INT(out[0].column, 2);
    CHECK_INT(out[0].order, 1);
    CHECK_INT(out[1].column, 1); /* the old keys move down */
    CHECK_STR(view_order(table), "Drill,Saw,Glue,Hammer,Nails");
    nswtest_press("F3"); /* the same column again: descending */
    jtable_get_sort_keys(table, out, 4);
    CHECK_INT(out[0].order, -1);
    nswtest_press("F3"); /* and again: this column leaves the sort */
    CHECK_INT(jtable_get_sort_keys(table, out, 4), 2);
    CHECK(out[0].column != 2);
    nswtest_press("ctrl F3"); /* back to the model order */
    CHECK_INT(jtable_get_sort_keys(table, out, 4), 0);
    CHECK_STR(view_order(table), "Hammer,Saw,Nails,Drill,Glue");

    /* the header: a click on "Shop" */
    int x;
    int y;
    CHECK(nswtest_find_text("Shop", &x, &y));
    nswtest_click(x, y, 1, 1);
    CHECK_INT(jtable_get_sort_keys(table, out, 4), 1);
    CHECK_INT(out[0].column, 1);

    /* without the auto row sorter, F3 does nothing */
    jtable_set_auto_create_row_sorter(table, false);
    nswtest_press("F3");
    CHECK_INT(jtable_get_sort_keys(table, out, 4), 1);
    jtable_sort_by_column(table, 2, 0); /* order 0: unsorted */
    CHECK_INT(jtable_get_sort_keys(table, out, 4), 0);
    jtable_toggle_sort_order(table, 99); /* no such column: ignored */
}

/* Comparators per column: prices with a decimal comma, dates "dd/mm/yyyy", natural codes */
static const char *STOCK_COLUMNS[] = {"Code", "Price", "Arrived"};
static const char *STOCK[] = {
    "B10",
    "1.234,50 €",
    "03/02/2026",
    "B2",
    "12,50 €",
    "15/01/2026",
    "A7",
    "-",
    "",
    "b1",
    "9,99 €",
    "01/12/2025",
};

/* the view row that shows "code" in column 0, or -1 */
static int row_of_code(JTable *table, const char *code) {
    for (int row = 0; row < jtable_get_row_count(table); row++) {
        if (strcmp(jtable_get_value_at(table, row, 0), code) == 0) {
            return row;
        }
    }
    return -1;
}

static void test_column_comparators(void) {
    /* the ready-made comparators alone */
    CHECK(comparator_decimal_comma("12,50 €", "1.234,50 €", NULL) < 0);
    CHECK(comparator_decimal_comma("-3,5", "2", NULL) < 0);
    CHECK(comparator_decimal_comma("-", "0,01", NULL) < 0); /* not a number: first */
    CHECK(comparator_decimal_comma("7,00", "7", NULL) == 0);
    CHECK(comparator_decimal_point("1,234.50", "999.99", NULL) > 0);
    CHECK(comparator_date("31/12/2025", "01/01/2026", "%d/%m/%Y") < 0);
    CHECK(comparator_date("", "01/01/2026", "%d/%m/%Y") < 0);
    CHECK(comparator_date("2026-03-01", "2026-03-01", NULL) == 0);
    CHECK(comparator_natural("Screw 2", "screw 10", NULL) < 0);
    CHECK(comparator_natural("A007", "a7", NULL) == 0);
    CHECK(comparator_natural("A7", "A7b", NULL) < 0);

    DefaultTableModel *model = defaulttablemodel_new(STOCK_COLUMNS, 3, 0);
    for (int r = 0; r < 4; r++) {
        defaulttablemodel_add_row(model, STOCK + r * 3);
    }
    JTable *table = jtable_new(model);
    jtable_set_column_comparator(table, 0, comparator_natural, NULL);
    jtable_set_column_comparator(table, 1, comparator_decimal_comma, NULL);
    jtable_set_column_comparator(table, 2, comparator_date, "%d/%m/%Y");
    jtable_set_column_comparator(table, -1, comparator_natural, NULL); /* ignored */
    test_frame(jscrollpane_new(table), 60, 12);

    jtable_sort_by_column(table, 1, 1);                 /* price: as numbers, not as text */
    CHECK_STR(jtable_get_value_at(table, 0, 0), "A7");  /* "-" first */
    CHECK_STR(jtable_get_value_at(table, 1, 0), "b1");  /* 9,99 */
    CHECK_STR(jtable_get_value_at(table, 3, 0), "B10"); /* 1.234,50 */
    jtable_sort_by_column(table, 2, -1);                /* arrival date, the newest first */
    CHECK_STR(jtable_get_value_at(table, 0, 0), "B10");
    CHECK_STR(jtable_get_value_at(table, 2, 0), "b1"); /* 2025 */
    jtable_sort_by_column(table, 0, 1);                /* codes: b1 < B2 < B10 (natural, no case) */
    CHECK_STR(jtable_get_value_at(table, 0, 0), "A7");
    CHECK_STR(jtable_get_value_at(table, 1, 0), "b1");
    CHECK_STR(jtable_get_value_at(table, 2, 0), "B2");
    CHECK_STR(jtable_get_value_at(table, 3, 0), "B10");
    jtable_set_column_comparator(table, 0, NULL, NULL); /* back to text order: B10 < B2 */
    CHECK(row_of_code(table, "B10") < row_of_code(table, "B2"));
}

/* tablemodel_copy_value_at: the text stays the caller's, longer than 511 bytes and after
 * many other calls of tablemodel_get_value_at */
static void test_copy_value_at(void) {
    const char *columns[2];
    columns[0] = "Code";
    columns[1] = "Description";
    DefaultTableModel *model = defaulttablemodel_new(columns, 2, 0);
    char long_text[800];
    memset(long_text, 'x', sizeof long_text - 1);
    long_text[sizeof long_text - 1] = '\0';
    const char *row[2];
    row[0] = "A1";
    row[1] = long_text;
    defaulttablemodel_add_row(model, row);

    char code[16];
    CHECK_INT((int)tablemodel_copy_value_at(model, 0, 0, code, sizeof code), 2);
    for (int i = 0; i < 40; i++) {
        tablemodel_get_value_at(model, 0, 1); /* uses all the internal buffers */
    }
    CHECK_STR(code, "A1");

    char whole[1024];
    CHECK_INT((int)tablemodel_copy_value_at(model, 0, 1, whole, sizeof whole), 799);
    CHECK_STR(whole, long_text);

    char small[4];
    CHECK_INT((int)tablemodel_copy_value_at(model, 0, 0, small, sizeof small), 2);
    CHECK_INT((int)tablemodel_copy_value_at(model, 0, 1, small, sizeof small) >= 4, 1); /* cut */
    CHECK_INT((int)strlen(small), 3);
    tablemodel_free(model);
}

int main(void) {
    RUN(test_copy_value_at);
    RUN(test_model_sort_filter);
    RUN(test_filter);
    RUN(test_text_editor);
    RUN(test_combo_editor);
    RUN(test_spinner_editor_validation);
    RUN(test_number_and_validated_editors);
    RUN(test_validated_editor);
    RUN(test_custom_editor_and_listener);
    RUN(test_editor_freed_with_table);
    RUN(test_column_renderer);
    RUN(test_mouse_double_click_edit);
    RUN(test_focus_lost_commits);
    RUN(test_select_before_first_paint);
    RUN(test_sort_by_several_columns);
    RUN(test_column_comparators);
    return TEST_REPORT();
}
