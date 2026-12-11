/* Cell editors in a JTable (new in 0.4.0): every column is edited with a different
 * component, like TableColumn.setCellEditor in Swing.
 *   Name     text field that refuses empty names (defaultcelleditor_new_validated)
 *   Dept     combo box (one click opens the editor, Alt+Down/F4 the list)
 *   Level    list spinner (Junior / Senior / Lead)
 *   Age      number spinner 18..70 (Up/Down while editing)
 *   Salary   integer field with a range, refused if out of range
 *   Phone    MaskFormatter "(###) ###-####"
 *   Remote   custom editor written from scratch (CellEditorFns): a JCheckBox
 *   Rating   custom renderer (stars) + number editor 0..5
 * F2, Enter, typing or double click start editing; Enter commits, Esc cancels,
 * Tab / Up / Down commit and move. An invalid value keeps the editor open. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <nswing.h>

typedef struct {
    JTable *table;
    JLabel *status;
    DefaultTableModel *model;
    int stopped;
    int canceled;
} App;

/* ---- the "Remote" editor, written by hand ---- */
static JComponent *
remote_component(void *data, JComponent *owner, const char *value, int row, int col) {
    JCheckBox *c = jcheckbox_new_selected("remote", strcmp(value, "yes") == 0);
    jcomponent_set_tool_tip_text(c, "Space toggles, Enter saves");
    return (JComponent *)c;
}
static const char *remote_value(void *data, JComponent *editor) {
    if (jcheckbox_is_selected((JCheckBox *)editor)) {
        return "yes";
    } else {
        return "no";
    }
}

/* ---- stars for the "Rating" column ---- */
static void stars(Graphics *g,
                  JTable *t,
                  const char *value,
                  bool sel,
                  bool focus,
                  int row,
                  int col,
                  int w,
                  void *d) {
    LookAndFeel *laf = uimanager_get_look_and_feel();
    if (sel) {
        graphics_set_background(g, laf->selection_bg);
        graphics_set_color(g, laf->selection_fg);
    }
    if (focus) {
        graphics_set_font_style(g, Font_UNDERLINE);
    }
    graphics_fill_rect(g, 0, 0, w, 1);
    int n = atoi(value);
    if (!sel) {
        graphics_set_color(g, Color_BRIGHT_YELLOW);
    }
    for (int i = 0; i < 5 && i + 1 < w; i++) {
        if (i < n) {
            graphics_draw_char(g, L'★', 1 + i, 0);
        } else {
            graphics_draw_char(g, L'☆', 1 + i, 0);
        }
    }
}

static bool not_empty(const char *text, void *d) {
    while (*text == ' ') {
        text++;
    }
    return *text != 0;
}

static void show_status(App *a, const char *what) {
    char buf[160];
    int r = jtable_get_selected_row(a->table);
    const char *row_name = "-";
    if (r >= 0) {
        row_name = jtable_get_value_at(a->table, r, 0);
    }
    snprintf(buf,
             sizeof buf,
             "%s · saved %d · cancelled %d · row: %s",
             what,
             a->stopped,
             a->canceled,
             row_name);
    jlabel_set_text(a->status, buf);
}
static void on_stopped(ChangeEvent *e, void *d) {
    App *a = d;
    a->stopped++;
    show_status(a, "Saved");
}
static void on_canceled(ChangeEvent *e, void *d) {
    App *a = d;
    a->canceled++;
    show_status(a, "Cancelled");
}
static void on_select(ListSelectionEvent *e, void *d) {
    show_status(d, "Ready");
}

int main(void) {
    static App a;
    const char *cols[] = {"Name", "Dept", "Level", "Age", "Salary", "Phone", "Remote", "Rating"};
    const char *rows[][8] = {
        {"Ana García", "Sales", "Senior", "34", "42000", "(555) 123-4567", "yes", "4"},
        {"Bruno Díaz", "IT", "Junior", "28", "31000", "(555) 987-6543", "no", "3"},
        {"Carla Ruiz", "HR", "Lead", "45", "56000", "(555) 222-3333", "yes", "5"},
        {"David Moreno", "Marketing", "Senior", "39", "47000", "(555) 444-5555", "no", "2"},
        {"Elena Sanz", "IT", "Lead", "51", "61000", "(555) 777-8888", "yes", "4"},
    };
    a.model = defaulttablemodel_new(cols, 8, 0);
    for (int i = 0; i < 5; i++) {
        defaulttablemodel_add_row(a.model, rows[i]);
    }
    defaulttablemodel_set_column_class(a.model, 3, ColumnClass_NUMBER);
    defaulttablemodel_set_column_class(a.model, 4, ColumnClass_NUMBER);
    a.table = jtable_new(a.model);
    jtable_set_auto_create_row_sorter(a.table, true);

    const char *depts[] = {"Sales", "IT", "HR", "Marketing", "Legal", "Finance"};
    const char *levels[] = {"Junior", "Senior", "Lead"};
    CellEditor *name_ed = defaultcelleditor_new_validated(not_empty, NULL);
    CellEditor *dept_ed = defaultcelleditor_new_combo(depts, 6, false);
    static const CellEditorFns remote_fns = {
        .get_component = remote_component,
        .get_value = remote_value,
    };
    CellEditor *remote_ed = celleditor_new_custom(&remote_fns, NULL);
    CellEditor *eds[] = {
        name_ed,
        dept_ed,
        defaultcelleditor_new_list_spinner(levels, 3),
        defaultcelleditor_new_spinner(18, 70, 1, 0),
        defaultcelleditor_new_number(FormattedTextField_INTEGER, 10000, 200000),
        defaultcelleditor_new_mask("(###) ###-####"),
        remote_ed,
        defaultcelleditor_new_number(FormattedTextField_INTEGER, 0, 5),
    };
    CellEditorListener editor_listener = {
        .editing_stopped = on_stopped,
        .editing_canceled = on_canceled,
        .user_data = &a,
    };
    for (int c = 0; c < 8; c++) {
        celleditor_add_cell_editor_listener(eds[c], &editor_listener);
        jtable_set_column_cell_editor(a.table, c, eds[c]); /* the table keeps them */
    }
    jtable_set_column_cell_renderer(a.table, 7, stars, NULL);
    jtable_add_list_selection_listener(a.table, on_select, &a);

    JFrame *f = jframe_new("Cell editors — JTable (0.4.0)");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);
    JLabel *help = jlabel_new(" F2/Enter/typing/double click: edit · Enter: save · Esc: cancel · "
                              "Tab/↑/↓: save and move\n"
                              " Dept: one click edits, Alt+↓ opens the list · Age: ↑/↓ while "
                              "editing · bad values are refused");
    a.status = jlabel_new(" Ready");
    jframe_add_with_constraints(f, help, BorderLayout_NORTH);
    jframe_add_with_constraints(f, jscrollpane_new(a.table), BorderLayout_CENTER);
    jframe_add_with_constraints(f, a.status, BorderLayout_SOUTH);
    jframe_set_size(f, 100, 16);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    jtable_change_selection(a.table, 0, 0, false, false);
    return nswing_main_loop();
}
