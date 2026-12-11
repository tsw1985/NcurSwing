/* AbstractTableModel: a table with 1,000,000 rows computed on the fly
 * (nothing is stored in memory) plus one editable column that is stored. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <nswing.h>

#define ROWS 1000000
typedef struct {
    char *notes[ROWS];
} Data; /* only edited rows are filled in */

static int row_count(void *d) {
    return ROWS;
}
static int col_count(void *d) {
    return 5;
}
static const char *col_name(void *d, int c) {
    static const char *n[] = {"#", "n²", "Binary", "Prime?", "Notes (editable)"};
    return n[c];
}
static bool is_prime(long n) {
    if (n < 2) {
        return false;
    }
    for (long k = 2; k * k <= n; k++) {
        if (n % k == 0) {
            return false;
        }
    }
    return true;
}
static const char *value_at(void *d, int r, int c, char *buf, size_t sz) {
    Data *dt = d;
    long n = r + 1;
    switch (c) {
        case 0:
            snprintf(buf, sz, "%ld", n);
            break;
        case 1:
            snprintf(buf, sz, "%ld", n * n);
            break;
        case 2: {
            char b[40];
            int i = 39;
            b[i] = 0;
            long x = n;
            do {
                i--;
                b[i] = (char)('0' + (x & 1));
                x >>= 1;
            } while (x);
            snprintf(buf, sz, "%s", b + i);
            break;
        }
        case 3:
            if (is_prime(n)) {
                return "true";
            }
            return "false";
        case 4:
            if (dt->notes[r] == NULL) {
                return "";
            }
            return dt->notes[r];
    }
    return buf;
}
static bool is_editable(void *d, int r, int c) {
    return c == 4;
}
static void set_value(void *d, const char *v, int r, int c) {
    Data *dt = d;
    free(dt->notes[r]);
    if (*v) {
        dt->notes[r] = strdup(v);
    } else {
        dt->notes[r] = NULL;
    }
}
static int col_class(void *d, int c) {
    if (c == 3) {
        return ColumnClass_BOOLEAN;
    } else if (c <= 1) {
        return ColumnClass_NUMBER;
    } else {
        return ColumnClass_STRING;
    }
}

static JTable *g_table;
static void on_goto(ActionEvent *e, void *d) {
    char *s = joptionpane_show_input_dialog(g_table, "Go to row (1..1000000):", "Go to", "500000");
    if (!s) {
        return;
    }
    int r = atoi(s) - 1;
    free(s);
    if (r < 0 || r >= ROWS) {
        return;
    }
    jtable_set_row_selection_interval(g_table, r, r);
    jcomponent_scroll_rect_to_visible(g_table, rectangle_make(0, r, 1, 1));
    jcomponent_request_focus(g_table);
}

int main(void) {
    static Data data;
    static const TableModelFns fns = {
        .get_row_count = row_count,
        .get_column_count = col_count,
        .get_column_name = col_name,
        .get_value_at = value_at,
        .is_cell_editable = is_editable,
        .set_value_at = set_value,
        .get_column_class = col_class,
    };
    TableModel *m = tablemodel_new_custom(&fns, &data);

    JFrame *f = jframe_new("AbstractTableModel: 1,000,000 rows");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);
    g_table = jtable_new(m);
    jtable_set_column_width(g_table, 0, 9);
    jtable_set_column_width(g_table, 1, 15);
    jtable_set_column_width(g_table, 2, 22);
    jtable_set_column_width(g_table, 3, 9);
    jframe_add_with_constraints(f, jscrollpane_new(g_table), BorderLayout_CENTER);

    JPanel *south = jpanel_new();
    JButton *go = jbutton_new("Go to row...");
    jbutton_set_mnemonic(go, 'G');
    jbutton_add_action_listener(go, on_goto, NULL);
    jcontainer_add(south, go);
    jcontainer_add(south, jlabel_new("Ctrl+Home / Ctrl+End · PgUp / PgDn · F2 edits the notes"));
    jframe_add_with_constraints(f, south, BorderLayout_SOUTH);

    jframe_set_size(f, 80, 24);
    jframe_set_extended_state(f, JFrame_MAXIMIZED_BOTH);
    jframe_set_visible(f, true);
    int r = nswing_main_loop();
    for (int i = 0; i < ROWS; i++) {
        free(data.notes[i]);
    }
    return r;
}
