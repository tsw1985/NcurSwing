/* JTable with DefaultTableModel: sorting (click a header), filtering, cell
 * editing (Enter/F2/double click), a boolean column (Space), adding and
 * deleting rows, and resizing columns by dragging the header. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <nswing.h>

typedef struct {
    DefaultTableModel *model;
    JTable *table;
    JTextField *filter;
    JLabel *status;
    int next;
} App;

static void update(App *a) {
    char buf[200];
    int r = jtable_get_selected_row(a->table);
    double total = 0;
    for (int i = 0; i < tablemodel_get_row_count(a->model); i++) {
        total += atof(tablemodel_get_value_at(a->model, i, 3));
    }
    if (r >= 0) {
        snprintf(buf,
                 sizeof buf,
                 "Row %d (model %d): %s · %d visible of %d · Total salaries: $%.0f",
                 r,
                 jtable_convert_row_index_to_model(a->table, r),
                 jtable_get_value_at(a->table, r, 0),
                 jtable_get_row_count(a->table),
                 tablemodel_get_row_count(a->model),
                 total);
    } else {
        snprintf(buf,
                 sizeof buf,
                 "%d visible of %d · Total salaries: $%.0f",
                 jtable_get_row_count(a->table),
                 tablemodel_get_row_count(a->model),
                 total);
    }
    jlabel_set_text(a->status, buf);
}
static bool filter_row(TableModel *m, int row, void *d) {
    App *a = d;
    const char *q = jtextfield_get_text(a->filter);
    if (!*q) {
        return true;
    }
    for (int c = 0; c < tablemodel_get_column_count(m); c++) {
        if (strcasestr(tablemodel_get_value_at(m, row, c), q)) {
            return true;
        }
    }
    return false;
}
static void on_filter(DocumentEvent *e, void *d) {
    App *a = d;
    jtable_set_row_filter(a->table, filter_row, a);
    update(a);
}

static void on_select(ListSelectionEvent *e, void *d) {
    update(d);
}
static void on_model(TableModelEvent *e, void *d) {
    update(d);
}

static void on_add(ActionEvent *e, void *d) {
    App *a = d;
    char name[32];
    a->next++;
    snprintf(name, sizeof name, "New %d", a->next);
    const char *row[] = {name, "Unassigned", "30", "20000", "false"};
    defaulttablemodel_add_row(a->model, row);
    int v = jtable_convert_row_index_to_view(a->table, tablemodel_get_row_count(a->model) - 1);
    if (v >= 0) {
        jtable_set_row_selection_interval(a->table, v, v);
        jtable_edit_cell_at(a->table, v, 0);
    }
}
static void on_delete(ActionEvent *e, void *d) {
    App *a = d;
    int rows[512];
    int n = jtable_get_selected_rows(a->table, rows, 512);
    if (!n) {
        return;
    }
    char msg[64];
    if (n == 1) {
        snprintf(msg, sizeof msg, "Delete 1 row?");
    } else {
        snprintf(msg, sizeof msg, "Delete %d rows?", n);
    }
    if (joptionpane_show_confirm_dialog(a->table, msg, "Delete", JOptionPane_YES_NO_OPTION) !=
        JOptionPane_YES_OPTION) {
        return;
    }
    int mrows[512];
    for (int i = 0; i < n; i++) {
        mrows[i] = jtable_convert_row_index_to_model(a->table, rows[i]);
    }
    /* delete from the highest model index to the lowest */
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            if (mrows[j] > mrows[i]) {
                int t = mrows[i];
                mrows[i] = mrows[j];
                mrows[j] = t;
            }
        }
    }
    for (int i = 0; i < n; i++) {
        defaulttablemodel_remove_row(a->model, mrows[i]);
    }
}
static void on_double(ActionEvent *e, void *d) {
    App *a = d;
    int r = jtable_get_selected_row(a->table);
    if (r < 0) {
        return;
    }
    char buf[300];
    const char *remote = "no";
    if (strcmp(jtable_get_value_at(a->table, r, 4), "true") == 0) {
        remote = "yes";
    }
    snprintf(buf,
             sizeof buf,
             "%s\nDepartment: %s\nAge: %s\nSalary: $%s\nRemote: %s",
             jtable_get_value_at(a->table, r, 0),
             jtable_get_value_at(a->table, r, 1),
             jtable_get_value_at(a->table, r, 2),
             jtable_get_value_at(a->table, r, 3),
             remote);
    joptionpane_show_message_dialog(a->table, buf, "Employee", JOptionPane_INFORMATION_MESSAGE);
}

/* renderer: high salaries in green, low ones in red; the rest as default */
static void renderer(Graphics *g,
                     JTable *t,
                     const char *v,
                     bool sel,
                     bool focus,
                     int row,
                     int col,
                     int w,
                     void *d) {
    if (col == 3 && !sel) {
        double salary = atof(v);
        if (salary >= 40000) {
            graphics_set_color(g, Color_BRIGHT_GREEN); /* high salaries in green */
        } else if (salary < 25000) {
            graphics_set_color(g, Color_BRIGHT_RED); /* low salaries in red */
        }
    }
    graphics_fill_rect(g, 0, 0, w, 1);
    char buf[64];
    if (col == 3) {
        snprintf(buf, sizeof buf, "$%*s", w - 2, v);
        graphics_draw_string(g, buf, 0, 0);
    } else if (col == 4) {
        if (strcmp(v, "true") == 0) {
            graphics_draw_string(g, " [x]", 0, 0);
        } else {
            graphics_draw_string(g, " [ ]", 0, 0);
        }
    } else if (col == 2) {
        snprintf(buf, sizeof buf, "%*s", w - 1, v);
        graphics_draw_string(g, buf, 0, 0);
    } else {
        graphics_draw_string(g, v, 0, 0);
    }
}

int main(void) {
    static App a;
    JFrame *f = jframe_new("JTable + DefaultTableModel");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);

    const char *cols[] = {"Name", "Department", "Age", "Salary", "Remote"};
    a.model = defaulttablemodel_new(cols, 5, 0);
    defaulttablemodel_set_column_class(a.model, 2, ColumnClass_NUMBER);
    defaulttablemodel_set_column_class(a.model, 3, ColumnClass_NUMBER);
    defaulttablemodel_set_column_class(a.model, 4, ColumnClass_BOOLEAN);
    const char *data[][5] = {
        {"Ann Garcia", "Engineering", "34", "42000", "true"},
        {"Louis Perez", "Sales", "45", "38000", "false"},
        {"Martha Lopez", "Marketing", "29", "31000", "true"},
        {"George Ruiz", "Engineering", "51", "56000", "false"},
        {"Lucy Gomez", "HR", "38", "29500", "false"},
        {"Paul Diaz", "Support", "24", "21000", "true"},
        {"Helen Torres", "Engineering", "31", "47000", "true"},
        {"Ray Moreno", "Sales", "40", "36000", "false"},
        {"Sarah Navarro", "Design", "27", "33000", "true"},
        {"Diego Romero", "Support", "36", "24000", "false"},
        {"Carmen Gil", "Management", "55", "90000", "false"},
        {"Ivan Serrano", "Engineering", "26", "35000", "true"},
        {"Noelle Ramos", "Marketing", "33", "34000", "false"},
        {"Hugo Molina", "Design", "30", "32000", "true"},
        {"Alba Ortega", "Sales", "28", "27000", "false"},
        {"Oscar Castro", "Support", "47", "26000", "false"},
        {"Irene Rubio", "Engineering", "39", "51000", "true"},
        {"Alvaro Sanz", "HR", "42", "30500", "false"},
        {"Julia Iglesias", "Management", "49", "75000", "true"},
        {"Adrian Vidal", "Engineering", "23", "28000", "true"},
    };
    for (int i = 0; i < 20; i++) {
        defaulttablemodel_add_row(a.model, data[i]);
    }

    a.table = jtable_new(a.model);
    jtable_set_auto_create_row_sorter(a.table, true);
    jtable_set_selection_mode(a.table, ListSelectionModel_MULTIPLE_INTERVAL_SELECTION);
    jtable_set_column_width(a.table, 0, 18);
    jtable_set_column_width(a.table, 1, 14);
    jtable_set_column_width(a.table, 2, 6);
    jtable_set_column_width(a.table, 3, 12);
    jtable_set_column_width(a.table, 4, 8);
    jtable_set_default_renderer(a.table, renderer, NULL);
    jtable_add_list_selection_listener(a.table, on_select, &a);
    jtable_add_action_listener(a.table, on_double, &a);
    tablemodel_add_table_model_listener(a.model, on_model, &a);
    jframe_add_with_constraints(f, jscrollpane_new(a.table), BorderLayout_CENTER);

    JPanel *north = jpanel_new_layout(flowlayout_new_full(FlowLayout_LEFT, 1, 0));
    JLabel *lf = jlabel_new("Filter:");
    a.filter = jtextfield_new(20);
    jlabel_set_displayed_mnemonic(lf, 'F');
    jlabel_set_label_for(lf, a.filter);
    DocumentListener dl = {
        .insert_update = on_filter,
        .remove_update = on_filter,
        .user_data = &a,
    };
    jtextfield_add_document_listener(a.filter, &dl);
    jcontainer_add(north, lf);
    jcontainer_add(north, a.filter);
    JButton *b = jbutton_new("Add");
    jbutton_set_mnemonic(b, 'A');
    jbutton_add_action_listener(b, on_add, &a);
    jcontainer_add(north, b);
    b = jbutton_new("Delete");
    jbutton_set_mnemonic(b, 'D');
    jbutton_add_action_listener(b, on_delete, &a);
    jcontainer_add(north, b);
    jframe_add_with_constraints(f, north, BorderLayout_NORTH);

    a.status = jlabel_new(" ");
    JPanel *south = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(south, a.status, BorderLayout_NORTH);
    JLabel *help = jlabel_new("Click header: sort · Drag edge: width · Enter/F2: edit · Space: "
                              "check box · Shift/Ctrl: multi-select");
    jcomponent_set_foreground(help, Color_GRAY);
    jcontainer_add_with_constraints(south, help, BorderLayout_SOUTH);
    jframe_add_with_constraints(f, south, BorderLayout_SOUTH);
    update(&a);

    jframe_set_size(f, 80, 24);
    jframe_set_extended_state(f, JFrame_MAXIMIZED_BOTH);
    jframe_set_visible(f, true);
    jcomponent_request_focus(a.table);
    return nswing_main_loop();
}
