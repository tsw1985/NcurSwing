/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* TableModel, DefaultTableModel, JTable and JTableHeader (sorting, filtering, editing, selection).
 */
#include "nsw_internal.h"
#include <stdio.h>
#include <strings.h>
#include <wctype.h>
#include <ctype.h>
#include <time.h>

/* ======================= TableModel ======================= */
struct TableModel {
    TableModelFns fns;
    void *data;
    NswList listeners;
    bool is_default;
    int ncols;
    NswList colnames; /* char* */
    NswList rows;     /* char** */
    int *colclass;
    bool *coledit;
    void *owner;
};

static int dtm_rows(void *data) {
    return ((TableModel *)data)->rows.n;
}
static int dtm_cols(void *data) {
    return ((TableModel *)data)->ncols;
}
static const char *dtm_name(void *data, int c) {
    TableModel *model = data;
    if (c >= 0 && c < model->colnames.n) {
        return model->colnames.items[c];
    } else {
        return NULL;
    }
}
static const char *dtm_get(void *data, int r, int c, char *buf, size_t n) {
    (void)buf;
    (void)n;
    TableModel *model = data;
    if (r < 0 || r >= model->rows.n || c < 0 || c >= model->ncols) {
        return "";
    }
    char **row = model->rows.items[r];
    if (row[c]) {
        return row[c];
    } else {
        return "";
    }
}
static bool dtm_editable(void *data, int r, int c) {
    (void)r;
    TableModel *model = data;
    return c >= 0 && c < model->ncols && model->coledit[c];
}
static void dtm_set(void *data, const char *v, int r, int c) {
    TableModel *model = data;
    if (r < 0 || r >= model->rows.n || c < 0 || c >= model->ncols) {
        return;
    }
    char **row = model->rows.items[r];
    nsw_set_string(&row[c], nsw_str_or(v, ""));
}
static int dtm_class(void *data, int c) {
    TableModel *model = data;
    if (c >= 0 && c < model->ncols) {
        return model->colclass[c];
    } else {
        return 0;
    }
}

TableModel *tablemodel_new_custom(const TableModelFns *fns, void *data) {
    TableModel *model = calloc(1, sizeof *model);
    if (!model) {
        nsw_fatal("out of memory");
    }
    model->fns = *fns;
    model->data = data;
    return model;
}

DefaultTableModel *defaulttablemodel_new(const char *columns[], int ncols, int nrows) {
    TableModel *model = calloc(1, sizeof *model);
    if (!model) {
        nsw_fatal("out of memory");
    }
    model->is_default = true;
    model->data = model;
    model->fns.get_row_count = dtm_rows;
    model->fns.get_column_count = dtm_cols;
    model->fns.get_column_name = dtm_name;
    model->fns.get_value_at = dtm_get;
    model->fns.is_cell_editable = dtm_editable;
    model->fns.set_value_at = dtm_set;
    model->fns.get_column_class = dtm_class;
    model->ncols = ncols;
    model->colclass = calloc((size_t)ncols + 1, sizeof(int));
    model->coledit = calloc((size_t)ncols + 1, sizeof(bool));
    if (!model->colclass || !model->coledit) {
        nsw_fatal("out of memory");
    }
    for (int c = 0; c < ncols; c++) {
        const char *name = "";
        if (columns != NULL) {
            name = columns[c];
        }
        nsw_list_add(&model->colnames, nsw_strdup(name));
        model->coledit[c] = true;
    }
    for (int r = 0; r < nrows; r++) {
        defaulttablemodel_add_row(model, NULL);
    }
    return model;
}

int tablemodel_get_row_count(TableModel *model) {
    if (model->fns.get_row_count) {
        return model->fns.get_row_count(model->data);
    } else {
        return 0;
    }
}
int tablemodel_get_column_count(TableModel *model) {
    if (model->fns.get_column_count) {
        return model->fns.get_column_count(model->data);
    } else {
        return 0;
    }
}
const char *tablemodel_get_column_name(TableModel *model, int c) {
    static char buf[8][16];
    static int slot;
    const char *n;
    if (model->fns.get_column_name) {
        n = model->fns.get_column_name(model->data, c);
    } else {
        n = NULL;
    }
    if (n) {
        return n;
    }
    char *b = buf[slot % 8]; /* 8 buffers used in turn */
    slot = (slot + 1) % 8;
    if (c < 26) {
        snprintf(b, 16, "%c", 'A' + c);
    } else {
        snprintf(b, 16, "%c%c", 'A' + c / 26 - 1, 'A' + c % 26);
    }
    return b;
}
const char *tablemodel_get_value_at(TableModel *model, int row, int column) {
    static char buffers[16][512];
    static int next_buffer;
    char *buffer = buffers[next_buffer]; /* 16 buffers used in turn */
    next_buffer = (next_buffer + 1) % 16;
    buffer[0] = '\0';
    const char *value = NULL;
    if (model->fns.get_value_at) {
        value = model->fns.get_value_at(model->data, row, column, buffer, sizeof buffers[0]);
    }
    if (value == NULL) {
        return "";
    }
    return value;
}

/* The safe form of tablemodel_get_value_at: the text goes into the caller's buffer, so it
 * stays valid as long as the caller wants and is not limited to 511 bytes. Returns the length
 * of the whole value (as snprintf): a result >= size means it was cut. */
size_t tablemodel_copy_value_at(TableModel *model, int row, int column, char *buffer, size_t size) {
    if (buffer == NULL || size == 0) {
        return 0;
    }
    buffer[0] = '\0';
    const char *value = NULL;
    if (model->fns.get_value_at) {
        value = model->fns.get_value_at(model->data, row, column, buffer, size);
    }
    if (value == NULL) {
        buffer[0] = '\0';
        return 0;
    }
    if (value == buffer) {
        buffer[size - 1] = '\0';
        return strlen(buffer);
    }
    int length = snprintf(buffer, size, "%s", value);
    if (length < 0) {
        return 0;
    }
    return (size_t)length;
}
static bool tm_editable(TableModel *model, int r, int c) {
    return model->fns.is_cell_editable && model->fns.is_cell_editable(model->data, r, c);
}
static int tm_class(TableModel *model, int c) {
    if (model->fns.get_column_class) {
        return model->fns.get_column_class(model->data, c);
    } else {
        return ColumnClass_STRING;
    }
}

static void tm_fire(TableModel *model, int type, int first, int last, int col) {
    TableModelEvent e = {
        .source = model,
        .type = type,
        .first_row = first,
        .last_row = last,
        .column = col,
    };
    for (int i = 0; i < model->listeners.n; i++) {
        NswRec *r = NSW_REC(&model->listeners, i);
        ((TableModelListener)r->fn)(&e, r->data);
    }
    nsw_invalidate();
}
void tablemodel_set_value_at(TableModel *model, const char *v, int r, int c) {
    if (!model->fns.set_value_at) {
        return;
    }
    model->fns.set_value_at(model->data, v, r, c);
    tm_fire(model, TableModelEvent_UPDATE, r, r, c);
}
void tablemodel_add_table_model_listener(TableModel *model, TableModelListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&model->listeners, &r);
}
static void tm_remove_listener(TableModel *model, TableModelListener l, void *data) {
    nsw_rec_remove_fn(&model->listeners, (NswFn)l, data);
}
void tablemodel_fire_table_data_changed(TableModel *model) {
    tm_fire(model, TableModelEvent_UPDATE, 0, NSW_INFINITE, -1);
}
void tablemodel_fire_table_structure_changed(TableModel *model) {
    tm_fire(model,
            TableModelEvent_UPDATE,
            TableModelEvent_HEADER_ROW,
            TableModelEvent_HEADER_ROW,
            -1);
}
void tablemodel_fire_table_rows_inserted(TableModel *model, int a, int b) {
    tm_fire(model, TableModelEvent_INSERT, a, b, -1);
}
void tablemodel_fire_table_rows_deleted(TableModel *model, int a, int b) {
    tm_fire(model, TableModelEvent_DELETE, a, b, -1);
}
void tablemodel_fire_table_rows_updated(TableModel *model, int a, int b) {
    tm_fire(model, TableModelEvent_UPDATE, a, b, -1);
}
void tablemodel_fire_table_cell_updated(TableModel *model, int r, int c) {
    tm_fire(model, TableModelEvent_UPDATE, r, r, c);
}

static void free_row(TableModel *model, char **row) {
    for (int c = 0; c < model->ncols; c++) {
        free(row[c]);
    }
    free(row);
}
static void model_changed(TableModelEvent *e, void *data);

void tablemodel_free(TableModel *model) {
    if (!model) {
        return;
    }
    /* a JTable that still shows the model would free it again later */
    for (int i = 0; i < model->listeners.n; i++) {
        NswRec *record = NSW_REC(&model->listeners, i);
        if (record->fn == (NswFn)model_changed) {
            nsw_fatal("tablemodel_free: a JTable still shows this model "
                      "(it is freed together with the table)");
        }
    }
    if (model->is_default) {
        for (int i = 0; i < model->rows.n; i++) {
            free_row(model, model->rows.items[i]);
        }
        nsw_list_clear(&model->rows);
        nsw_list_free_all(&model->colnames);
        free(model->colclass);
        free(model->coledit);
    }
    nsw_list_free_all(&model->listeners);
    free(model);
}

static TableModel *as_dtm(TableModel *model) {
    if (!model || !model->is_default) {
        nsw_fatal("expected a DefaultTableModel");
    }
    return model;
}
static char **new_row(TableModel *model, const char *values[]) {
    char **row = calloc((size_t)model->ncols + 1, sizeof(char *));
    if (!row) {
        nsw_fatal("out of memory");
    }
    for (int c = 0; c < model->ncols; c++) {
        const char *value = "";
        if (values != NULL && values[c] != NULL) {
            value = values[c];
        }
        row[c] = nsw_strdup(value);
    }
    return row;
}
void defaulttablemodel_add_row(DefaultTableModel *m, const char *values[]) {
    as_dtm(m);
    nsw_list_add(&m->rows, new_row(m, values));
    tm_fire(m, TableModelEvent_INSERT, m->rows.n - 1, m->rows.n - 1, -1);
}
void defaulttablemodel_insert_row(DefaultTableModel *m, int r, const char *values[]) {
    as_dtm(m);
    r = nsw_max(0, nsw_min(r, m->rows.n));
    nsw_list_insert(&m->rows, r, new_row(m, values));
    tm_fire(m, TableModelEvent_INSERT, r, r, -1);
}
void defaulttablemodel_remove_row(DefaultTableModel *m, int r) {
    as_dtm(m);
    if (r < 0 || r >= m->rows.n) {
        return;
    }
    char **row = m->rows.items[r];
    nsw_list_remove(&m->rows, row);
    free_row(m, row);
    tm_fire(m, TableModelEvent_DELETE, r, r, -1);
}
void defaulttablemodel_set_row_count(DefaultTableModel *m, int n) {
    as_dtm(m);
    while (m->rows.n > n) {
        defaulttablemodel_remove_row(m, m->rows.n - 1);
    }
    while (m->rows.n < n) {
        defaulttablemodel_add_row(m, NULL);
    }
}
void defaulttablemodel_add_column(DefaultTableModel *m, const char *name) {
    as_dtm(m);
    m->ncols++;
    nsw_list_add(&m->colnames, nsw_strdup(name));
    m->colclass = nsw_realloc(m->colclass, sizeof(int) * (size_t)(m->ncols + 1));
    m->coledit = nsw_realloc(m->coledit, sizeof(bool) * (size_t)(m->ncols + 1));
    m->colclass[m->ncols - 1] = 0;
    m->coledit[m->ncols - 1] = true;
    for (int i = 0; i < m->rows.n; i++) {
        char **row = nsw_realloc(m->rows.items[i], sizeof(char *) * (size_t)(m->ncols + 1));
        row[m->ncols - 1] = nsw_strdup("");
        m->rows.items[i] = row;
    }
    tablemodel_fire_table_structure_changed(m);
}
void defaulttablemodel_set_column_class(DefaultTableModel *m, int c, int k) {
    as_dtm(m);
    if (c >= 0 && c < m->ncols) {
        m->colclass[c] = k;
    }
}
void defaulttablemodel_set_column_editable(DefaultTableModel *m, int c, bool e) {
    as_dtm(m);
    if (c >= 0 && c < m->ncols) {
        m->coledit[c] = e;
    }
}

/* ======================= JTable ======================= */
struct JTable {
    JComponent base;
    TableModel *model;
    int ncols;
    int *pref_w;
    int *w;
    int *align;
    bool *user_w;
    int *v2m;
    int nview;
    int nmodel;
    bool *rowsel; /* per model row */
    int lead_row;
    int lead_col;
    int anchor_row;
    int sel_mode;
    bool cell_sel;
    bool show_v;
    bool autosort;
    bool fills_height;
    int auto_resize;
    SortKey sort_keys[JTable_MAX_SORT_KEYS]; /* first key decides, the next break ties */
    int nsort;
    RowFilter filter;
    void *fdata;
    TableCellRenderer renderer;
    void *rdata;
    JComponent *editor; /* editing component (child of the table) */
    CellEditor *cur_ed; /* editor of the current session */
    int edit_row;
    int edit_col;
    NswEditHost host;
    CellEditor **col_ed; /* TableColumn.setCellEditor */
    int ncol_ed;
    CellEditor *class_ed[3];  /* setDefaultEditor(ColumnClass_*) */
    CellEditor *text_ed;      /* built-in text field editor */
    TableCellRenderer *col_r; /* TableColumn.setCellRenderer */
    void **col_rd;
    int ncol_r;
    TableComparator *col_cmp; /* TableRowSorter.setComparator */
    void **col_cmp_data;
    int ncol_cmp;
    JTableHeader *header;
    Dimension vp_size;
    NswList sel_l;
    NswList action_l;
};

struct JTableHeader {
    JComponent base;
    JTable *table;
    int drag_col;
    int drag_start_x;
    int drag_start_w;
};

static const ComponentClass jtable_class;
static const ComponentClass jtableheader_class;
static JTable *as_table(JTable *table) {
    return nsw_cast(table, &jtable_class);
}

/* ---------------- columns ---------------- */
static void ensure_cols(JTable *table) {
    int n = tablemodel_get_column_count(table->model);
    if (n == table->ncols && table->w) {
        return;
    }
    table->ncols = n;
    table->pref_w = nsw_realloc(table->pref_w, sizeof(int) * (size_t)(n + 1));
    table->w = nsw_realloc(table->w, sizeof(int) * (size_t)(n + 1));
    table->align = nsw_realloc(table->align, sizeof(int) * (size_t)(n + 1));
    table->user_w = nsw_realloc(table->user_w, sizeof(bool) * (size_t)(n + 1));
    for (int c = 0; c < n; c++) {
        int k = tm_class(table->model, c);
        if (k == ColumnClass_NUMBER) {
            table->align[c] = SwingConstants_RIGHT;
        } else if (k == ColumnClass_BOOLEAN) {
            table->align[c] = SwingConstants_CENTER;
        } else {
            table->align[c] = SwingConstants_LEFT;
        }
        table->user_w[c] = false;
        table->pref_w[c] = 0;
        /* the real width is computed by the first layout; until then it must not be garbage
         * (selecting a row before the table is painted reads it) */
        table->w[c] = 0;
    }
    /* sort keys of columns that no longer exist are dropped */
    int kept = 0;
    for (int i = 0; i < table->nsort; i++) {
        if (table->sort_keys[i].column < n) {
            table->sort_keys[kept] = table->sort_keys[i];
            kept++;
        }
    }
    table->nsort = kept;
}

static void compute_pref_widths(JTable *table) {
    ensure_cols(table);
    int rows = nsw_min(tablemodel_get_row_count(table->model), 300);
    for (int c = 0; c < table->ncols; c++) {
        if (table->user_w[c]) {
            continue;
        }
        int w = nsw_string_width(tablemodel_get_column_name(table->model, c)) + 3;
        if (tm_class(table->model, c) == ColumnClass_BOOLEAN) {
            w = nsw_max(w, 5);
        } else {
            for (int r = 0; r < rows; r++) {
                w = nsw_max(w, nsw_string_width(tablemodel_get_value_at(table->model, r, c)) + 2);
            }
        }
        table->pref_w[c] = nsw_min(w, 40);
    }
}

static int total_pref(JTable *table) {
    int s = 0;
    for (int c = 0; c < table->ncols; c++) {
        s += table->pref_w[c];
    }
    if (table->show_v && table->ncols > 0) {
        s += table->ncols - 1; /* one vertical grid line between columns */
    }
    return s;
}

static void compute_widths(JTable *table, int avail) {
    for (int c = 0; c < table->ncols; c++) {
        table->w[c] = table->pref_w[c];
    }
    if (table->auto_resize == JTable_AUTO_RESIZE_OFF || table->ncols == 0) {
        return;
    }
    int sep;
    if (table->show_v) {
        sep = table->ncols - 1;
    } else {
        sep = 0;
    }
    int total = total_pref(table);
    int extra = avail - total;
    if (extra > 0) {
        if (table->auto_resize == JTable_AUTO_RESIZE_LAST_COLUMN) {
            table->w[table->ncols - 1] += extra;
        } else {
            for (int c = 0; c < table->ncols; c++) {
                table->w[c] += extra / table->ncols;
                if (c < extra % table->ncols) {
                    table->w[c] += 1; /* the remainder goes to the first columns */
                }
            }
        }
    } else if (extra < 0) {
        int deficit = -extra;
        int sum = total - sep;
        for (int c = 0; c < table->ncols && sum > 0; c++) {
            int sub = (int)((long)deficit * table->pref_w[c] / sum);
            table->w[c] = nsw_max(3, table->w[c] - sub);
        }
    }
}

/* 1 when a vertical grid line separates the columns, otherwise 0 */
static int grid_line_width(JTable *table) {
    if (table->show_v) {
        return 1;
    }
    return 0;
}

static int col_x(JTable *table, int col) {
    int x = 0;
    for (int c = 0; c < col; c++) {
        x += table->w[c] + grid_line_width(table);
    }
    return x;
}
static int col_at(JTable *table, int x) {
    int cx = 0;
    for (int c = 0; c < table->ncols; c++) {
        int e = cx + table->w[c] + grid_line_width(table);
        if (x < e) {
            return c;
        }
        cx = e;
    }
    return table->ncols - 1;
}

/* ---------------- view (sort + filter) ---------------- */
/* position of "column" in the sort keys, or -1 */
static int sort_key_index(JTable *table, int column) {
    for (int i = 0; i < table->nsort; i++) {
        if (table->sort_keys[i].column == column) {
            return i;
        }
    }
    return -1;
}

static JTable *g_sort_table;
/* compares model rows ra and rb by one column (ascending) */
static int compare_cells(JTable *table, int ra, int rb, int column) {
    const char *va = tablemodel_get_value_at(table->model, ra, column);
    const char *vb = tablemodel_get_value_at(table->model, rb, column);
    if (column < table->ncol_cmp && table->col_cmp[column] != NULL) {
        return table->col_cmp[column](va, vb, table->col_cmp_data[column]);
    }
    int column_class = tm_class(table->model, column);
    if (column_class == ColumnClass_NUMBER) {
        double da = strtod(va, NULL);
        double db = strtod(vb, NULL);
        return (da > db) - (da < db);
    }
    if (column_class == ColumnClass_BOOLEAN) {
        return (strcmp(va, "true") == 0) - (strcmp(vb, "true") == 0);
    }
    int result = strcoll(va, vb);
    if (result == 0) {
        result = strcasecmp(va, vb);
    }
    return result;
}

/* qsort comparator: every sort key in turn, then the model order (a stable sort) */
static int cmp_rows(const void *a, const void *b) {
    JTable *table = g_sort_table;
    int ra = *(const int *)a;
    int rb = *(const int *)b;
    for (int i = 0; i < table->nsort; i++) {
        int result = compare_cells(table, ra, rb, table->sort_keys[i].column);
        if (result != 0) {
            return result * table->sort_keys[i].order;
        }
    }
    return (ra > rb) - (ra < rb);
}

static void sync_rowsel(JTable *table) {
    int n = tablemodel_get_row_count(table->model);
    if (n == table->nmodel && table->rowsel) {
        return;
    }
    table->rowsel = nsw_realloc(table->rowsel, sizeof(bool) * (size_t)(n + 1));
    for (int i = table->nmodel; i < n; i++) {
        table->rowsel[i] = false;
    }
    table->nmodel = n;
}

static void rebuild_view(JTable *table) {
    sync_rowsel(table);
    int n = table->nmodel;
    table->v2m = nsw_realloc(table->v2m, sizeof(int) * (size_t)(n + 1));
    int k = 0;
    for (int r = 0; r < n; r++) {
        if (!table->filter || table->filter(table->model, r, table->fdata)) {
            table->v2m[k] = r;
            k++;
        }
    }
    table->nview = k;
    if (table->nsort > 0) {
        g_sort_table = table;
        qsort(table->v2m, (size_t)k, sizeof(int), cmp_rows);
    }
    if (table->lead_row >= table->nview) {
        table->lead_row = table->nview - 1;
    }
    nsw_invalidate();
}

static void fire_sel(JTable *t, int a, int b) {
    ListSelectionEvent e = {
        .source = t,
        .first_index = nsw_min(a, b),
        .last_index = nsw_max(a, b),
    };
    for (int i = 0; i < t->sel_l.n; i++) {
        NswRec *r = NSW_REC(&t->sel_l, i);
        ((ListSelectionListener)r->fn)(&e, r->data);
        if (t->base.magic != NSW_MAGIC) {
            return;
        }
    }
}

static void stop_editing(JTable *t, bool commit);

static void model_changed(TableModelEvent *e, void *data) {
    JTable *t = data;
    if (t->editor) {
        stop_editing(t, false);
    }
    if (e->first_row == TableModelEvent_HEADER_ROW) {
        t->ncols = -1;
        ensure_cols(t);
        compute_pref_widths(t);
    }
    int n0 = t->nmodel;
    /* The rows come from the model, maybe from the application (custom models). They are
     * checked before touching the selection array: a wrong event must never write outside
     * it. A wrong event forgets the selection instead. */
    bool insert_ok = e->first_row >= 0 && e->first_row <= n0 && e->last_row >= e->first_row;
    bool delete_ok = e->first_row >= 0 && e->first_row <= e->last_row && e->last_row < n0;
    if ((e->type == TableModelEvent_INSERT && !insert_ok) ||
        (e->type == TableModelEvent_DELETE && !delete_ok)) {
        free(t->rowsel);
        t->rowsel = NULL;
        t->nmodel = 0;
        t->lead_row = -1;
        t->anchor_row = -1;
    } else if (e->type == TableModelEvent_INSERT && t->rowsel) {
        int k = e->last_row - e->first_row + 1;
        sync_rowsel(t);
        if (t->nmodel == n0 + k) {
            memmove(&t->rowsel[e->first_row + k],
                    &t->rowsel[e->first_row],
                    sizeof(bool) * (size_t)(n0 - e->first_row));
            for (int i = e->first_row; i <= e->last_row; i++) {
                t->rowsel[i] = false;
            }
        }
    } else if (e->type == TableModelEvent_DELETE && t->rowsel) {
        int k = e->last_row - e->first_row + 1;
        memmove(&t->rowsel[e->first_row],
                &t->rowsel[e->last_row + 1],
                sizeof(bool) * (size_t)(n0 - e->last_row - 1));
        t->nmodel = nsw_max(0, n0 - k);
    }
    if (e->first_row == 0 && e->last_row == NSW_INFINITE) {
        compute_pref_widths(t);
    } else if (t->nmodel < 300 && e->type != TableModelEvent_DELETE) {
        compute_pref_widths(t);
    }
    rebuild_view(t);
}

/* ownership: see model_adopt in lists.c */
static bool shown_by_a_table(TableModel *model) {
    for (int i = 0; i < model->listeners.n; i++) {
        NswRec *record = NSW_REC(&model->listeners, i);
        if (record->fn == (NswFn)model_changed) {
            return true;
        }
    }
    return false;
}
static void model_changed(TableModelEvent *e, void *data);
static bool tm_release(TableModel *model, JTable *table) { /* true: nobody else shows it, free it */
    if (model->owner != table) {
        return false;
    }
    for (int i = 0; i < model->listeners.n; i++) {
        NswRec *record = NSW_REC(&model->listeners, i);
        if (record->fn == (NswFn)model_changed) {
            model->owner = record->data;
            return false;
        } /* another JTable */
    }
    return true;
}
static void attach_model(JTable *table, TableModel *model) {
    if (table->model) {
        tm_remove_listener(table->model, model_changed, table);
        if (tm_release(table->model, table)) {
            tablemodel_free(table->model);
        }
    }
    if (!model->owner && !shown_by_a_table(model)) {
        model->owner = table; /* the application's own listeners do not prevent the adoption */
    }
    table->model = model;
    tablemodel_add_table_model_listener(model, model_changed, table);
    free(table->rowsel);
    table->rowsel = NULL;
    table->nmodel = 0;
    table->ncols = -1;
    table->nsort = 0;
    table->lead_row = -1;
    table->lead_col = 0;
    table->anchor_row = -1;
    ensure_cols(table);
    compute_pref_widths(table);
    rebuild_view(table);
}

/* ---------------- sizes ---------------- */
static Dimension table_pref(JComponent *component) {
    JTable *t = (JTable *)component;
    ensure_cols(t);
    return dimension_make(total_pref(t), t->nview);
}
static Dimension table_vp(JComponent *component) {
    JTable *t = (JTable *)component;
    if (t->vp_size.width > 0) {
        return t->vp_size;
    }
    return dimension_make(nsw_min(total_pref(t), 70), 10);
}
static bool table_tracks_w(JComponent *component) {
    return ((JTable *)component)->auto_resize != JTable_AUTO_RESIZE_OFF;
}
static bool table_tracks_h(JComponent *component) {
    (void)component;
    return false;
}
static Dimension table_max(JComponent *component) {
    (void)component;
    return dimension_make(NSW_INFINITE, NSW_INFINITE);
}

static void table_layout(JComponent *component) {
    JTable *t = (JTable *)component;
    ensure_cols(t);
    compute_widths(t, component->bounds.width);
    JScrollPane *scroll_pane = nsw_enclosing_scrollpane(component);
    if (scroll_pane && ((JComponent *)t->header)->parent == NULL) {
        jscrollpane_set_column_header_view(scroll_pane, t->header);
    }
    if (t->editor) {
        int vr = t->edit_row;
        ((JComponent *)t->editor)->bounds =
            rectangle_make(col_x(t, t->edit_col), vr, t->w[t->edit_col], 1);
    }
}

/* ---------------- painting ---------------- */
static void default_cell(Graphics *g,
                         JTable *table,
                         const char *v,
                         bool sel,
                         bool focus,
                         int row,
                         int col,
                         int w,
                         void *data) {
    (void)row;
    (void)data;
    if (sel) {
        g->bg = nsw_laf->selection_bg;
        g->fg = nsw_laf->selection_fg;
        g->style |= nsw_laf->selection_style;
    }
    if (focus) {
        if (sel && nsw_laf->selection_bg != Color_DEFAULT) {
            g->style |= Font_BOLD;
        } else {
            g->style |= Font_UNDERLINE;
        }
    }
    graphics_fill_rect(g, 0, 0, w, 1);
    int k = tm_class(table->model, col);
    if (k == ColumnClass_BOOLEAN) {
        const char *box = "[ ]";
        if (strcmp(v, "true") == 0) {
            box = "[x]";
        }
        graphics_draw_string(g, box, (w - 3) / 2, 0);
        return;
    }
    int tw = nsw_string_width(v);
    int x = 1;
    if (table->align[col] == SwingConstants_RIGHT) {
        x = w - tw - 1;
    } else if (table->align[col] == SwingConstants_CENTER) {
        x = (w - tw) / 2;
    }
    if (x < 0) {
        x = 0;
    }
    graphics_draw_string(g, v, x, 0);
}

static void table_paint(JComponent *component, Graphics *g) {
    JTable *t = (JTable *)component;
    sync_rowsel(t);
    bool focus = jcomponent_has_focus(component);
    int first = nsw_max(0, g->clip.y - g->oy);
    int last = nsw_min(t->nview, g->clip.y + g->clip.height - g->oy);
    const wchar_t *box = nsw_box_chars(BorderStyle_SINGLE);
    for (int r = first; r < last; r++) {
        int m = t->v2m[r];
        bool rsel = t->rowsel[m];
        int x = 0;
        for (int col = 0; col < t->ncols; col++) {
            int w = t->w[col];
            Graphics cg = *g;
            cg.ox = g->ox + x;
            cg.oy = g->oy + r;
            Rectangle cl = rectangle_make(cg.ox, cg.oy, w, 1);
            int x1 = nsw_max(cl.x, g->clip.x);
            int x2 = nsw_min(cl.x + cl.width, g->clip.x + g->clip.width);
            int y1 = nsw_max(cl.y, g->clip.y);
            int y2 = nsw_min(cl.y + 1, g->clip.y + g->clip.height);
            if (x2 > x1 && y2 > y1) {
                cg.clip = rectangle_make(x1, y1, x2 - x1, y2 - y1);
                bool sel;
                if (t->cell_sel) {
                    sel = (rsel && col == t->lead_col);
                } else {
                    sel = rsel;
                }
                bool cf = focus && r == t->lead_row && col == t->lead_col;
                TableCellRenderer rf = default_cell;
                void *rd = NULL;
                if (col < t->ncol_r && t->col_r[col]) {
                    rf = t->col_r[col];
                    rd = t->col_rd[col];
                } else if (t->renderer) {
                    rf = t->renderer;
                    rd = t->rdata;
                }
                rf(&cg, t, tablemodel_get_value_at(t->model, m, col), sel, cf, r, col, w, rd);
            }
            x += w;
            if (t->show_v && col < t->ncols - 1) {
                Graphics sg = *g;
                sg.fg = nsw_laf->border_fg;
                if (rsel && !t->cell_sel) {
                    sg.bg = nsw_laf->selection_bg;
                    sg.fg = nsw_laf->selection_fg;
                }
                graphics_draw_char(&sg, box[1], x, r);
                x++;
            }
        }
    }
}

/* ---------------- selection ---------------- */
static void clear_sel(JTable *table) {
    for (int i = 0; i < table->nmodel; i++) {
        table->rowsel[i] = false;
    }
}

static void select_view_range(JTable *table, int a, int b) {
    if (table->nview == 0) {
        return;
    }
    a = nsw_max(0, nsw_min(a, table->nview - 1));
    b = nsw_max(0, nsw_min(b, table->nview - 1));
    if (table->sel_mode == ListSelectionModel_SINGLE_SELECTION) {
        a = b;
    }
    for (int i = nsw_min(a, b); i <= nsw_max(a, b); i++) {
        table->rowsel[table->v2m[i]] = true;
    }
}

void jtable_change_selection(JTable *table, int row, int col, bool toggle, bool extend) {
    as_table(table);
    sync_rowsel(table);
    if (table->nview == 0) {
        return;
    }
    row = nsw_max(0, nsw_min(row, table->nview - 1));
    col = nsw_max(0, nsw_min(col, table->ncols - 1));
    int old = table->lead_row;
    if (toggle && table->sel_mode == ListSelectionModel_MULTIPLE_INTERVAL_SELECTION) {
        table->rowsel[table->v2m[row]] = !table->rowsel[table->v2m[row]];
        table->anchor_row = row;
    } else if (extend && table->sel_mode != ListSelectionModel_SINGLE_SELECTION &&
               table->anchor_row >= 0) {
        clear_sel(table);
        select_view_range(table, table->anchor_row, row);
    } else {
        clear_sel(table);
        table->rowsel[table->v2m[row]] = true;
        table->anchor_row = row;
    }
    table->lead_row = row;
    table->lead_col = col;
    int width = 1;
    if (table->w != NULL) {
        width = table->w[col];
    }
    jcomponent_scroll_rect_to_visible(table, rectangle_make(col_x(table, col), row, width, 1));
    if (old < 0) {
        old = row;
    }
    fire_sel(table, old, row);
    nsw_invalidate();
}

/* ---------------- editing ---------------- */
static void fire_table_action(JTable *t) {
    ActionEvent e = {
        .source = t,
        .action_command = "tableAction",
        .when = nsw_now_ms(),
    };
    for (int i = 0; i < t->action_l.n; i++) {
        NswRec *r = NSW_REC(&t->action_l, i);
        ((ActionListener)r->fn)(&e, r->data);
        if (t->base.magic != NSW_MAGIC) {
            return;
        }
    }
}

static void destroy_later(void *p) {
    jcomponent_destroy(p);
}

/* editor used for a column: column editor > default editor of the class > built-in */
static CellEditor *editor_for(JTable *table, int col) {
    if (col >= 0 && col < table->ncol_ed && table->col_ed[col]) {
        return table->col_ed[col];
    }
    int k = tm_class(table->model, col);
    if (k >= 0 && k < 3 && table->class_ed[k]) {
        return table->class_ed[k];
    }
    if (k == ColumnClass_BOOLEAN) {
        return NULL; /* toggled in place */
    }
    if (!table->text_ed) {
        table->text_ed = defaultcelleditor_new_text();
        nsw_celleditor_ref(table->text_ed);
    }
    return table->text_ed;
}

static bool stop_editing_ex(JTable *t, bool commit, bool from_focus) {
    JComponent *component = t->editor;
    if (!component) {
        return true;
    }
    CellEditor *editor = t->cur_ed;
    if (commit && !nsw_celleditor_validate(editor, component)) {
        if (!from_focus) {
            if (!nsw_test_mode) {
                beep();
            }
            return false;
        }
        commit = false; /* the focus left with an invalid value: the edit is cancelled */
    }
    t->editor = NULL;
    t->cur_ed = NULL;
    if (commit && t->edit_row < t->nview) {
        int m = t->v2m[t->edit_row];
        char *v = nsw_strdup(nsw_celleditor_value(editor, component));
        tablemodel_set_value_at(t->model, v, m, t->edit_col);
        free(v);
    }
    NswWindow *window = nsw_window_of(component);
    bool had_focus =
        window && window->focus_owner && nsw_is_ancestor(component, window->focus_owner);
    jcontainer_remove(t, component);
    swingutilities_invoke_later(destroy_later, component);
    if (!from_focus && (had_focus || commit)) {
        jcomponent_request_focus(t);
    }
    nsw_celleditor_fire(editor, &t->base, commit);
    return true;
}
static void stop_editing(JTable *table, bool commit) {
    stop_editing_ex(table, commit, false);
}

static bool host_stop(JComponent *owner, bool commit, bool from_focus) {
    return stop_editing_ex((JTable *)owner, commit, from_focus);
}
static void host_navigate(JComponent *owner, int key, int mods) {
    JTable *t = (JTable *)owner;
    int r = t->edit_row;
    int c = t->edit_col;
    if (key == VK_UP) {
        r--;
    } else if (key == VK_DOWN) {
        r++;
    } else if (key == VK_TAB) {
        if (mods & InputEvent_SHIFT_DOWN_MASK) {
            c--;
        } else {
            c++;
        }
        if (c >= t->ncols) {
            c = 0;
            r++;
        }
        if (c < 0) {
            c = t->ncols - 1;
            r--;
        }
    }
    jtable_change_selection(t, r, c, false, false);
}

bool jtable_edit_cell_at(JTable *t, int row, int col) {
    as_table(t);
    if (row < 0 || row >= t->nview || col < 0 || col >= t->ncols) {
        return false;
    }
    int m = t->v2m[row];
    if (!tm_editable(t->model, m, col)) {
        return false;
    }
    CellEditor *editor = editor_for(t, col);
    if (!editor) {
        return false;
    }
    if (t->editor && !stop_editing_ex(t, true, false)) {
        return false;
    }
    t->edit_row = row;
    t->edit_col = col;
    char *value = nsw_strdup(tablemodel_get_value_at(t->model, m, col));
    t->host.owner = &t->base;
    t->host.stop = host_stop;
    t->host.navigate = host_navigate;
    JComponent *component = nsw_celleditor_create(editor, &t->host, value, row, col);
    free(value);
    if (!component) {
        return false;
    }
    t->editor = component;
    t->cur_ed = editor;
    jcontainer_add(t, component);
    component->bounds = rectangle_make(col_x(t, col), row, t->w[col], 1);
    JComponent *target = nsw_celleditor_focus_target(component);
    if (target == NULL) {
        target = component;
    }
    jcomponent_request_focus(target);
    return true;
}
bool jtable_is_editing(JTable *table) {
    return as_table(table)->editor != NULL;
}
bool jtable_stop_cell_editing(JTable *table) {
    return stop_editing_ex(as_table(table), true, false);
}
void jtable_cancel_cell_editing(JTable *table) {
    stop_editing_ex(as_table(table), false, false);
}
int jtable_get_editing_row(JTable *table) {
    if (as_table(table)->editor) {
        return table->edit_row;
    } else {
        return -1;
    }
}
int jtable_get_editing_column(JTable *table) {
    if (as_table(table)->editor) {
        return table->edit_col;
    } else {
        return -1;
    }
}
JComponent *jtable_get_editor_component(JTable *table) {
    return as_table(table)->editor;
}
CellEditor *jtable_get_cell_editor(JTable *table, int row, int col) {
    as_table(table);
    (void)row;
    if (col < 0 || col >= table->ncols) {
        return NULL;
    }
    return editor_for(table, col);
}
void jtable_set_column_cell_editor(JTable *table, int col, CellEditor *e) {
    as_table(table);
    if (col < 0) {
        return;
    }
    if (col >= table->ncol_ed) {
        table->col_ed = realloc(table->col_ed, sizeof(CellEditor *) * (size_t)(col + 1));
        if (!table->col_ed) {
            nsw_fatal("out of memory");
        }
        for (int i = table->ncol_ed; i <= col; i++) {
            table->col_ed[i] = NULL;
        }
        table->ncol_ed = col + 1;
    }
    if (table->col_ed[col] == e) {
        return;
    }
    if (table->editor && table->edit_col == col) {
        stop_editing(table, false);
    }
    nsw_celleditor_ref(e);
    nsw_celleditor_unref(table->col_ed[col]);
    table->col_ed[col] = e;
}
void jtable_set_default_editor(JTable *table, int k, CellEditor *e) {
    as_table(table);
    if (k < 0 || k >= 3 || table->class_ed[k] == e) {
        return;
    }
    if (table->editor) {
        stop_editing(table, false);
    }
    nsw_celleditor_ref(e);
    nsw_celleditor_unref(table->class_ed[k]);
    table->class_ed[k] = e;
}
void jtable_set_column_cell_renderer(JTable *table, int col, TableCellRenderer r, void *data) {
    as_table(table);
    if (col < 0) {
        return;
    }
    if (col >= table->ncol_r) {
        table->col_r = realloc(table->col_r, sizeof(TableCellRenderer) * (size_t)(col + 1));
        table->col_rd = realloc(table->col_rd, sizeof(void *) * (size_t)(col + 1));
        if (!table->col_r || !table->col_rd) {
            nsw_fatal("out of memory");
        }
        for (int i = table->ncol_r; i <= col; i++) {
            table->col_r[i] = NULL;
            table->col_rd[i] = NULL;
        }
        table->ncol_r = col + 1;
    }
    table->col_r[col] = r;
    table->col_rd[col] = data;
    nsw_request_repaint();
}

static void toggle_bool(JTable *table, int row, int col) {
    int m = table->v2m[row];
    if (!tm_editable(table->model, m, col)) {
        return;
    }
    const char *v = tablemodel_get_value_at(table->model, m, col);
    if (strcmp(v, "true") == 0) {
        tablemodel_set_value_at(table->model, "false", m, col);
    } else {
        tablemodel_set_value_at(table->model, "true", m, col);
    }
}

/* ---------------- input ---------------- */
static int page(JTable *t) {
    JComponent *component = t->base.parent;
    if (component && nsw_is_viewport(component)) {
        return nsw_max(1, component->bounds.height - 1);
    } else {
        return 10;
    }
}

static void table_key(JComponent *component, KeyEvent *e) {
    JTable *t = (JTable *)component;
    if (t->editor && e->source != component) {
        return; /* keys not used by the editor stay there */
    }
    bool shift = e->modifiers & InputEvent_SHIFT_DOWN_MASK;
    bool ctrl = e->modifiers & InputEvent_CTRL_DOWN_MASK;
    if (e->modifiers & InputEvent_ALT_DOWN_MASK) {
        return;
    }
    int r = t->lead_row;
    int col = t->lead_col;
    switch (e->key_code) {
        case VK_UP:
            jtable_change_selection(t, r - 1, col, false, shift);
            break;
        case VK_DOWN:
            jtable_change_selection(t, r + 1, col, false, shift);
            break;
        case VK_PAGE_UP:
            jtable_change_selection(t, r - page(t), col, false, shift);
            break;
        case VK_PAGE_DOWN:
            jtable_change_selection(t, r + page(t), col, false, shift);
            break;
        case VK_HOME:
            if (ctrl) {
                jtable_change_selection(t, 0, col, false, shift); /* first row */
            } else {
                jtable_change_selection(t, nsw_max(r, 0), 0, false, shift); /* first column */
            }
            break;
        case VK_END:
            if (ctrl) {
                jtable_change_selection(t, t->nview - 1, col, false, shift); /* last row */
            } else {
                jtable_change_selection(t,
                                        nsw_max(r, 0),
                                        t->ncols - 1,
                                        false,
                                        shift); /* last column */
            }
            break;
        case VK_LEFT:
            if (t->ncols <= 1) {
                return;
            }
            jtable_change_selection(t, nsw_max(r, 0), col - 1, false, false);
            break;
        case VK_RIGHT:
            if (t->ncols <= 1) {
                return;
            }
            jtable_change_selection(t, nsw_max(r, 0), col + 1, false, false);
            break;
        case VK_F2:
            if (r < 0 || !jtable_edit_cell_at(t, r, col)) {
                return;
            }
            break;
        case VK_F3: /* sorting without a mouse: F3 = a click on the current column's header */
            if (!t->autosort) {
                return;
            }
            if (ctrl) {
                jtable_set_sort_keys(t, NULL, 0); /* Ctrl+F3: back to the model order */
            } else {
                jtable_toggle_sort_order(t, col);
            }
            break;
        case VK_SPACE:
            if (r < 0) {
                return;
            }
            if (tm_class(t->model, col) == ColumnClass_BOOLEAN && !editor_for(t, col) && !ctrl) {
                toggle_bool(t, r, col);
            } else {
                jtable_change_selection(t, r, col, true, false);
            }
            break;
        case VK_ENTER:
            if (t->action_l.n) {
                fire_table_action(t);
            } else if (r >= 0) {
                if (shift) {
                    jtable_change_selection(t, r - 1, col, false, false);
                } else {
                    jtable_change_selection(t, r + 1, col, false, false);
                }
            } else {
                return;
            }
            break;
        default:
            if (ctrl && e->key_code == 'A') {
                jtable_select_all(t);
                break;
            }
            if (!ctrl && r >= 0 && e->key_char != KeyEvent_CHAR_UNDEFINED && e->key_char > 32) {
                if (jtable_edit_cell_at(t, r, col)) { /* start editing with the typed key */
                    nsw_celleditor_typed(t->cur_ed, t->editor, e->key_char);
                    break;
                }
            }
            return;
    }
    e->consumed = true;
}

static void table_mouse(JComponent *component, MouseEvent *e) {
    JTable *t = (JTable *)component;
    if (e->id == MouseEvent_MOUSE_WHEEL) {
        return;
    }
    int r = e->y;
    int col = col_at(t, e->x);
    if (r < 0 || r >= t->nview) {
        return;
    }
    bool shift = e->modifiers & InputEvent_SHIFT_DOWN_MASK;
    bool ctrl = e->modifiers & InputEvent_CTRL_DOWN_MASK;
    if (e->id == MouseEvent_MOUSE_PRESSED && (e->button == 1 || e->button == 3)) {
        if (t->editor) {
            stop_editing(t, true);
        }
        if (e->button == 3 && t->rowsel[t->v2m[r]]) {
            return;
        }
        jtable_change_selection(t, r, col, ctrl, shift);
        if (e->button == 1) {
            nsw_mouse_capture = component;
        }
        e->consumed = e->button == 1;
    } else if (e->id == MouseEvent_MOUSE_DRAGGED) {
        jtable_change_selection(t, r, col, false, true);
        e->consumed = true;
    } else if (e->id == MouseEvent_MOUSE_CLICKED && e->button == 1) {
        CellEditor *editor = editor_for(t, col);
        if (!editor && tm_class(t->model, col) == ColumnClass_BOOLEAN && e->click_count == 1) {
            toggle_bool(t, r, col);
            e->consumed = true;
        } else if (editor && e->click_count == nsw_celleditor_clicks(editor) &&
                   jtable_edit_cell_at(t, r, col)) {
            e->consumed = true;
        } else if (e->click_count == 2) {
            e->consumed = true;
            fire_table_action(t);
        }
    }
}

static void table_destroy(JComponent *component) {
    JTable *t = (JTable *)component;
    tm_remove_listener(t->model, model_changed, t);
    if (tm_release(t->model, t)) {
        tablemodel_free(t->model);
    }
    if (t->header && !((JComponent *)t->header)->parent) {
        jcomponent_destroy(t->header);
    } else if (t->header) {
        t->header->table = NULL;
    }
    for (int i = 0; i < t->ncol_ed; i++) {
        nsw_celleditor_unref(t->col_ed[i]);
    }
    for (int k = 0; k < 3; k++) {
        nsw_celleditor_unref(t->class_ed[k]);
    }
    nsw_celleditor_unref(t->text_ed);
    free(t->col_ed);
    free(t->col_r);
    free(t->col_rd);
    free(t->col_cmp);
    free(t->col_cmp_data);
    free(t->pref_w);
    free(t->w);
    free(t->align);
    free(t->user_w);
    free(t->v2m);
    free(t->rowsel);
    nsw_list_free_all(&t->sel_l);
    nsw_list_free_all(&t->action_l);
}

static const ComponentClass jtable_class = {
    .name = "JTable",
    .super = &nsw_jcomponent_class,
    .paint = table_paint,
    .preferred_size = table_pref,
    .maximum_size = table_max,
    .process_key = table_key,
    .process_mouse = table_mouse,
    .destroy = table_destroy,
    .do_layout = table_layout,
    .viewport_size = table_vp,
    .tracks_width = table_tracks_w,
    .tracks_height = table_tracks_h,
};

/* ---------------- JTableHeader ---------------- */
static Dimension header_pref(JComponent *component) {
    JTableHeader *header = (JTableHeader *)component;
    if (header->table == NULL) {
        return dimension_make(1, 1);
    }
    return dimension_make(total_pref(header->table), 1);
}
static void header_paint(JComponent *component, Graphics *g) {
    JTableHeader *header = (JTableHeader *)component;
    JTable *t = header->table;
    g->bg = nsw_laf->header_bg;
    g->fg = nsw_laf->header_fg;
    g->style = nsw_laf->header_style;
    graphics_fill_rect(g, 0, 0, component->bounds.width, 1);
    if (!t) {
        return;
    }
    const wchar_t *box = nsw_box_chars(BorderStyle_SINGLE);
    int x = 0;
    for (int col = 0; col < t->ncols; col++) {
        Graphics cg = *g;
        cg.clip.width = nsw_min(g->clip.x + g->clip.width, g->ox + x + t->w[col]) - cg.clip.x;
        if (col == t->lead_col && jcomponent_has_focus(t)) {
            /* the current column (Left/Right): the one F3 sorts and F2 edits */
            cg.style |= Font_REVERSE;
            graphics_fill_rect(&cg, x, 0, t->w[col], 1);
        }
        if (cg.clip.width > 0) {
            const char *name = tablemodel_get_column_name(t->model, col);
            int tw = nsw_string_width(name);
            int tx = x + 1;
            if (t->align[col] == SwingConstants_RIGHT) {
                tx = x + t->w[col] - tw - 2;
            } else if (t->align[col] == SwingConstants_CENTER) {
                tx = x + (t->w[col] - tw) / 2;
            }
            if (tx < x) {
                tx = x;
            }
            graphics_draw_string(&cg, name, tx, 0);
            int key = sort_key_index(t, col);
            if (key >= 0) {
                /* the first key: a full arrow; the ones that only break ties: a hollow one */
                bool ascending = t->sort_keys[key].order > 0;
                wchar_t arrow;
                if (key == 0 && ascending) {
                    arrow = nsw_glyph(L'▲', L'^');
                } else if (key == 0) {
                    arrow = nsw_glyph(L'▼', L'v');
                } else if (ascending) {
                    arrow = nsw_glyph(L'△', L'\'');
                } else {
                    arrow = nsw_glyph(L'▽', L',');
                }
                graphics_draw_char(&cg, arrow, x + t->w[col] - 1, 0);
            }
        }
        x += t->w[col];
        if (t->show_v && col < t->ncols - 1) {
            graphics_draw_char(g, box[1], x, 0);
            x++;
        }
    }
}
static void header_mouse(JComponent *component, MouseEvent *e) {
    JTableHeader *header = (JTableHeader *)component;
    JTable *t = header->table;
    if (!t || e->id == MouseEvent_MOUSE_WHEEL) {
        return;
    }
    if (e->id == MouseEvent_MOUSE_PRESSED && e->button == 1) {
        header->drag_col = -1;
        /* over a separator? => resize */
        for (int col = 0; col < t->ncols; col++) {
            int sx = col_x(t, col) + t->w[col];
            if (e->x == sx || (e->x == sx - 1 && !t->show_v)) {
                header->drag_col = col;
                header->drag_start_x = e->x;
                header->drag_start_w = t->w[col];
                break;
            }
        }
        nsw_mouse_capture = component;
        e->consumed = true;
    } else if (e->id == MouseEvent_MOUSE_DRAGGED && header->drag_col >= 0) {
        jtable_set_column_width(t,
                                header->drag_col,
                                nsw_max(2, header->drag_start_w + e->x - header->drag_start_x));
        e->consumed = true;
    } else if (e->id == MouseEvent_MOUSE_CLICKED && e->button == 1 && header->drag_col < 0 &&
               t->autosort) {
        jtable_toggle_sort_order(t, col_at(t, e->x));
        e->consumed = true;
    }
}
static void header_destroy(JComponent *component) {
    JTableHeader *header = (JTableHeader *)component;
    if (header->table && header->table->base.magic == NSW_MAGIC) {
        header->table->header = NULL;
    }
}
static const ComponentClass jtableheader_class = {
    .name = "JTableHeader",
    .super = &nsw_jcomponent_class,
    .paint = header_paint,
    .preferred_size = header_pref,
    .process_mouse = header_mouse,
    .destroy = header_destroy,
};

/* ---------------- API ---------------- */
JTable *jtable_new(TableModel *model) {
    JTable *table = nsw_new_component(sizeof(JTable), &jtable_class);
    table->base.focusable = true;
    table->base.opaque = true;
    table->show_v = true;
    table->sel_mode = ListSelectionModel_MULTIPLE_INTERVAL_SELECTION;
    table->auto_resize = JTable_AUTO_RESIZE_ALL_COLUMNS;
    table->nsort = 0;
    table->lead_row = -1;
    table->anchor_row = -1;
    table->header = nsw_new_component(sizeof(JTableHeader), &jtableheader_class);
    table->header->table = table;
    if (!model) {
        model = defaulttablemodel_new(NULL, 0, 0);
        model->owner = table;
    }
    attach_model(table, model);
    return table;
}
JTable *jtable_new_data(const char *columns[], int ncols, const char **rows, int nrows) {
    TableModel *model = defaulttablemodel_new(columns, ncols, 0);
    for (int r = 0; r < nrows; r++) {
        defaulttablemodel_add_row(model, rows + (size_t)r * (size_t)ncols);
    }
    JTable *table = jtable_new(model);
    model->owner = table;
    return table;
}
TableModel *jtable_get_model(JTable *table) {
    return as_table(table)->model;
}
void jtable_set_model(JTable *table, TableModel *model) {
    attach_model(as_table(table), model);
}
int jtable_get_row_count(JTable *table) {
    return as_table(table)->nview;
}
int jtable_get_column_count(JTable *table) {
    as_table(table);
    ensure_cols(table);
    return table->ncols;
}
void jtable_set_selection_mode(JTable *table, int m) {
    as_table(table)->sel_mode = m;
}
void jtable_set_cell_selection_enabled(JTable *table, bool b) {
    as_table(table)->cell_sel = b;
}
int jtable_get_selected_row(JTable *table) {
    as_table(table);
    sync_rowsel(table);
    if (table->lead_row >= 0 && table->lead_row < table->nview &&
        table->rowsel[table->v2m[table->lead_row]]) {
        return table->lead_row;
    }
    for (int i = 0; i < table->nview; i++) {
        if (table->rowsel[table->v2m[i]]) {
            return i;
        }
    }
    return -1;
}
int jtable_get_selected_column(JTable *table) {
    if (jtable_get_selected_row(table) >= 0) {
        return table->lead_col;
    } else {
        return -1;
    }
}
int jtable_get_selected_rows(JTable *table, int *out, int max) {
    as_table(table);
    sync_rowsel(table);
    int k = 0;
    for (int i = 0; i < table->nview; i++) {
        if (table->rowsel[table->v2m[i]]) {
            if (out && k < max) {
                out[k] = i;
            }
            k++;
        }
    }
    return k;
}
int jtable_get_selected_row_count(JTable *table) {
    return jtable_get_selected_rows(table, NULL, 0);
}
void jtable_set_row_selection_interval(JTable *table, int a, int b) {
    as_table(table);
    sync_rowsel(table);
    clear_sel(table);
    select_view_range(table, a, b);
    table->anchor_row = a;
    table->lead_row = nsw_max(-1, nsw_min(b, table->nview - 1));
    fire_sel(table, a, b);
}
void jtable_clear_selection(JTable *table) {
    as_table(table);
    sync_rowsel(table);
    clear_sel(table);
    fire_sel(table, 0, nsw_max(0, table->nview - 1));
}
void jtable_select_all(JTable *table) {
    as_table(table);
    sync_rowsel(table);
    if (table->sel_mode != ListSelectionModel_MULTIPLE_INTERVAL_SELECTION) {
        return;
    }
    for (int i = 0; i < table->nview; i++) {
        table->rowsel[table->v2m[i]] = true;
    }
    fire_sel(table, 0, nsw_max(0, table->nview - 1));
}
int jtable_convert_row_index_to_model(JTable *table, int v) {
    as_table(table);
    if (v >= 0 && v < table->nview) {
        return table->v2m[v];
    } else {
        return -1;
    }
}
int jtable_convert_row_index_to_view(JTable *table, int m) {
    as_table(table);
    for (int i = 0; i < table->nview; i++) {
        if (table->v2m[i] == m) {
            return i;
        }
    }
    return -1;
}
const char *jtable_get_value_at(JTable *table, int v, int c) {
    int m = jtable_convert_row_index_to_model(table, v);
    if (m < 0) {
        return "";
    } else {
        return tablemodel_get_value_at(table->model, m, c);
    }
}
void jtable_set_value_at(JTable *table, const char *val, int v, int c) {
    int m = jtable_convert_row_index_to_model(table, v);
    if (m >= 0) {
        tablemodel_set_value_at(table->model, val, m, c);
    }
}
void jtable_set_column_width(JTable *table, int c, int w) {
    as_table(table);
    ensure_cols(table);
    if (c < 0 || c >= table->ncols) {
        return;
    }
    table->pref_w[c] = nsw_max(1, w);
    table->user_w[c] = true;
    nsw_invalidate();
}
int jtable_get_column_width(JTable *table, int c) {
    as_table(table);
    ensure_cols(table);
    if (c >= 0 && c < table->ncols) {
        return table->w[c];
    } else {
        return 0;
    }
}
void jtable_set_auto_resize_mode(JTable *table, int m) {
    as_table(table)->auto_resize = m;
    nsw_invalidate();
}
void jtable_set_show_grid(JTable *table, bool b) {
    as_table(table)->show_v = b;
    nsw_invalidate();
}
void jtable_set_show_vertical_lines(JTable *table, bool b) {
    as_table(table)->show_v = b;
    nsw_invalidate();
}
void jtable_set_show_horizontal_lines(JTable *table, bool b) {
    (void)as_table(table);
    (void)b; /* not applicable: one row = one line */
}
void jtable_set_column_alignment(JTable *table, int c, int a) {
    as_table(table);
    ensure_cols(table);
    if (c >= 0 && c < table->ncols) {
        table->align[c] = a;
    }
}
void jtable_set_default_renderer(JTable *table, TableCellRenderer r, void *data) {
    as_table(table)->renderer = r;
    table->rdata = data;
}
void jtable_set_auto_create_row_sorter(JTable *table, bool b) {
    as_table(table)->autosort = b;
}
void jtable_sort_by_column(JTable *table, int col, int order) {
    if (order == 0) {
        jtable_set_sort_keys(table, NULL, 0);
        return;
    }
    SortKey key = {
        .column = col,
        .order = order,
    };
    jtable_set_sort_keys(table, &key, 1);
}

void jtable_set_sort_keys(JTable *table, const SortKey *keys, int count) {
    as_table(table);
    ensure_cols(table);
    int selm = jtable_convert_row_index_to_model(table, table->lead_row);
    table->nsort = 0;
    for (int i = 0; i < count && table->nsort < JTable_MAX_SORT_KEYS; i++) {
        bool valid = keys[i].column >= 0 && keys[i].column < table->ncols && keys[i].order != 0;
        if (valid && sort_key_index(table, keys[i].column) < 0) {
            table->sort_keys[table->nsort].column = keys[i].column;
            if (keys[i].order > 0) {
                table->sort_keys[table->nsort].order = 1;
            } else {
                table->sort_keys[table->nsort].order = -1;
            }
            table->nsort++;
        }
    }
    rebuild_view(table);
    if (selm >= 0) {
        table->lead_row = jtable_convert_row_index_to_view(table, selm);
    }
}
void jtable_set_column_comparator(JTable *table,
                                  int column,
                                  TableComparator comparator,
                                  void *user_data) {
    as_table(table);
    if (column < 0) {
        return;
    }
    if (column >= table->ncol_cmp) {
        table->col_cmp =
            nsw_realloc(table->col_cmp, sizeof(TableComparator) * (size_t)(column + 1));
        table->col_cmp_data =
            nsw_realloc(table->col_cmp_data, sizeof(void *) * (size_t)(column + 1));
        for (int i = table->ncol_cmp; i <= column; i++) {
            table->col_cmp[i] = NULL;
            table->col_cmp_data[i] = NULL;
        }
        table->ncol_cmp = column + 1;
    }
    table->col_cmp[column] = comparator;
    table->col_cmp_data[column] = user_data;
    if (table->nsort > 0) {
        rebuild_view(table); /* already sorted: with the new rule now */
    }
}

/* ---------------- ready-made comparators ----------------
 * A text that is not a number (or a date) goes before the ones that are, so empty cells and
 * dashes stay together at the top of an ascending order. */

/* reads "1.234,50 €" (decimal = ',') or "1,234.50" (decimal = '.'): the other separator groups
 * thousands, spaces and currency signs around the number are ignored. false if no digits. */
static bool parse_amount(const char *text, char decimal, double *out) {
    double integer_part = 0;
    double fraction = 0;
    double scale = 1;
    bool negative = false;
    bool in_fraction = false;
    bool digits = false;
    for (const char *p = text; *p != '\0'; p++) {
        char c = *p;
        if (c >= '0' && c <= '9') {
            digits = true;
            if (in_fraction) {
                scale = scale / 10;
                fraction = fraction + (c - '0') * scale;
            } else {
                integer_part = integer_part * 10 + (c - '0');
            }
        } else if (c == decimal) {
            in_fraction = true;
        } else if (c == '-' && !digits) {
            negative = true;
        }
        /* anything else (thousands separator, spaces, currency) is skipped */
    }
    *out = integer_part + fraction;
    if (negative) {
        *out = -*out;
    }
    return digits;
}

static int compare_amounts(const char *a, const char *b, char decimal) {
    double x;
    double y;
    bool a_is_number = parse_amount(a, decimal, &x);
    bool b_is_number = parse_amount(b, decimal, &y);
    if (a_is_number != b_is_number) {
        if (a_is_number) {
            return 1;
        }
        return -1;
    }
    if (!a_is_number) {
        return strcmp(a, b);
    }
    return (x > y) - (x < y);
}

int comparator_decimal_comma(const char *a, const char *b, void *unused) {
    (void)unused;
    return compare_amounts(a, b, ',');
}

int comparator_decimal_point(const char *a, const char *b, void *unused) {
    (void)unused;
    return compare_amounts(a, b, '.');
}

int comparator_date(const char *a, const char *b, void *strptime_format) {
    const char *format = nsw_str_or(strptime_format, "%Y-%m-%d");
    struct tm date_a = {0};
    struct tm date_b = {0};
    const char *end_a = strptime(a, format, &date_a);
    const char *end_b = strptime(b, format, &date_b);
    bool a_is_date = end_a != NULL;
    bool b_is_date = end_b != NULL;
    if (a_is_date != b_is_date) {
        if (a_is_date) {
            return 1;
        }
        return -1;
    }
    if (!a_is_date) {
        return strcmp(a, b);
    }
    /* field by field: no time zone or summer time involved */
    int fields_a[] = {date_a.tm_year,
                      date_a.tm_mon,
                      date_a.tm_mday,
                      date_a.tm_hour,
                      date_a.tm_min,
                      date_a.tm_sec};
    int fields_b[] = {date_b.tm_year,
                      date_b.tm_mon,
                      date_b.tm_mday,
                      date_b.tm_hour,
                      date_b.tm_min,
                      date_b.tm_sec};
    for (int i = 0; i < 6; i++) {
        if (fields_a[i] != fields_b[i]) {
            return (fields_a[i] > fields_b[i]) - (fields_a[i] < fields_b[i]);
        }
    }
    return 0;
}

/* "Screw 2" < "screw 10": runs of digits compare as numbers, letters without case */
int comparator_natural(const char *a, const char *b, void *unused) {
    (void)unused;
    const char *p = a;
    const char *q = b;
    while (*p != '\0' && *q != '\0') {
        bool p_digit = *p >= '0' && *p <= '9';
        bool q_digit = *q >= '0' && *q <= '9';
        if (p_digit && q_digit) {
            while (*p == '0') {
                p++; /* leading zeros do not count: "007" = "7" */
            }
            while (*q == '0') {
                q++;
            }
            const char *p_start = p;
            const char *q_start = q;
            while (*p >= '0' && *p <= '9') {
                p++;
            }
            while (*q >= '0' && *q <= '9') {
                q++;
            }
            long p_length = p - p_start;
            long q_length = q - q_start;
            if (p_length != q_length) {
                return (p_length > q_length) - (p_length < q_length); /* more digits: bigger */
            }
            int digits = strncmp(p_start, q_start, (size_t)p_length);
            if (digits != 0) {
                return digits;
            }
            continue;
        }
        int x = tolower((unsigned char)*p);
        int y = tolower((unsigned char)*q);
        if (x != y) {
            return x - y;
        }
        p++;
        q++;
    }
    return (*p != '\0') - (*q != '\0');
}

int jtable_get_sort_keys(JTable *table, SortKey *out, int max) {
    as_table(table);
    for (int i = 0; i < table->nsort && i < max; i++) {
        out[i] = table->sort_keys[i];
    }
    return table->nsort;
}

/* As a click on a header in Swing: the column becomes the first key (ascending); if it already
 * is the first key it turns descending, and then the sort is removed. The other keys move down
 * and break the ties. */
void jtable_toggle_sort_order(JTable *table, int column) {
    as_table(table);
    ensure_cols(table);
    if (column < 0 || column >= table->ncols) {
        return;
    }
    SortKey keys[JTable_MAX_SORT_KEYS];
    int count = 0;
    bool is_first = table->nsort > 0 && table->sort_keys[0].column == column;
    if (is_first && table->sort_keys[0].order > 0) {
        keys[0] = table->sort_keys[0];
        keys[0].order = -1; /* ascending -> descending */
        count = 1;
    } else if (is_first) {
        count = 0; /* descending -> not sorted by this column */
    } else {
        keys[0].column = column;
        keys[0].order = 1;
        count = 1;
    }
    for (int i = 0; i < table->nsort && count < JTable_MAX_SORT_KEYS; i++) {
        if (table->sort_keys[i].column != column) {
            keys[count] = table->sort_keys[i];
            count++;
        }
    }
    jtable_set_sort_keys(table, keys, count);
}

void jtable_set_row_filter(JTable *table, RowFilter f, void *data) {
    as_table(table);
    table->filter = f;
    table->fdata = data;
    rebuild_view(table);
    if (table->lead_row >= table->nview) {
        table->lead_row = table->nview - 1;
    }
}
void jtable_set_preferred_scrollable_viewport_size(JTable *table, int w, int h) {
    as_table(table)->vp_size = dimension_make(w, h);
    nsw_invalidate();
}
void jtable_set_fills_viewport_height(JTable *table, bool b) {
    as_table(table)->fills_height = b;
}
JTableHeader *jtable_get_table_header(JTable *table) {
    return as_table(table)->header;
}
void jtable_add_list_selection_listener(JTable *table, ListSelectionListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&as_table(table)->sel_l, &r);
}
void jtable_add_action_listener(JTable *table, ActionListener l, void *data) {
    NswRec r = {
        .fn = (NswFn)l,
        .data = data,
    };
    nsw_rec_add(&as_table(table)->action_l, &r);
}
