/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/*
 * NcurSwing - extended API. Included automatically from nswing.h.
 */
#ifndef NSWING_EXT_H
#define NSWING_EXT_H

/* ======================================================================
 *  Additional opaque types
 * ====================================================================== */
typedef JTextField JTextComponent;
typedef JTextField JTextArea;
typedef JTextField JFormattedTextField;
typedef struct JScrollPane JScrollPane;
typedef struct JViewport JViewport;
typedef struct JScrollBar JScrollBar;
typedef struct JList JList;
typedef struct JComboBox JComboBox;
typedef struct JProgressBar JProgressBar;
typedef struct JSlider JSlider;
typedef struct JSpinner JSpinner;
typedef struct JCalendar JCalendar;       /* 0.5: a month to choose a day */
typedef struct JDateChooser JDateChooser; /* 0.5: a date field with a calendar */
typedef struct JTable JTable;
typedef struct JTableHeader JTableHeader;
typedef AbstractButton JMenuItem;
typedef AbstractButton JMenu;
typedef AbstractButton JCheckBoxMenuItem;
typedef AbstractButton JRadioButtonMenuItem;
typedef JComponent JMenuBar;
typedef NswWindow JPopupMenu;
typedef NswWindow JDialog;
typedef struct JTabbedPane JTabbedPane;
typedef struct JSplitPane JSplitPane;
typedef JComponent JToolBar;
typedef struct JTree JTree;
typedef struct JInternalFrame JInternalFrame;
typedef JComponent JDesktopPane;
typedef struct JFileChooser JFileChooser;
typedef struct ListModel ListModel;
typedef ListModel DefaultListModel;
typedef ListModel ComboBoxModel;
typedef struct SpinnerModel SpinnerModel;
typedef struct TableModel TableModel;
typedef TableModel DefaultTableModel;
typedef TableModel AbstractTableModel;
typedef struct TreeModel TreeModel;
typedef TreeModel DefaultTreeModel;
typedef struct DefaultMutableTreeNode DefaultMutableTreeNode;
typedef DefaultMutableTreeNode TreeNode;
typedef struct Action Action;
typedef Action AbstractAction;
typedef struct SwingWorker SwingWorker;

/* ======================================================================
 *  Additional events
 * ====================================================================== */
#define MouseEvent_MOUSE_MOVED   503
#define MouseEvent_MOUSE_DRAGGED 506
#define MouseEvent_MOUSE_ENTERED 504
#define MouseEvent_MOUSE_EXITED  505

typedef struct MouseMotionListener {
    void (*mouse_dragged)(MouseEvent *e, void *user_data);
    void (*mouse_moved)(MouseEvent *e, void *user_data);
    void *user_data;
    void *reserved[4]; /* room for new fields in later 1.x versions: leave it zero */
} MouseMotionListener;
int jcomponent_add_mouse_motion_listener(void *component, const MouseMotionListener *l);
void jcomponent_remove_mouse_motion_listener(void *component, int id);

typedef struct ListSelectionEvent {
    void *source;
    int first_index;
    int last_index;
    bool value_is_adjusting;
} ListSelectionEvent;
typedef void (*ListSelectionListener)(ListSelectionEvent *e, void *user_data);

#define ListDataEvent_CONTENTS_CHANGED 0
#define ListDataEvent_INTERVAL_ADDED   1
#define ListDataEvent_INTERVAL_REMOVED 2
typedef struct ListDataEvent {
    ListModel *source;
    int type;
    int index0;
    int index1;
} ListDataEvent;
typedef void (*ListDataListener)(ListDataEvent *e, void *user_data);

#define TableModelEvent_UPDATE      0
#define TableModelEvent_INSERT      1
#define TableModelEvent_DELETE      -1
#define TableModelEvent_ALL_COLUMNS -1
#define TableModelEvent_HEADER_ROW  -1
typedef struct TableModelEvent {
    TableModel *source;
    int type;
    int first_row;
    int last_row;
    int column; /* first_row=HEADER_ROW => structure change */
} TableModelEvent;
typedef void (*TableModelListener)(TableModelEvent *e, void *user_data);

typedef struct TreeSelectionEvent {
    JTree *source;
    void *old_node;
    void *new_node;
} TreeSelectionEvent;
typedef void (*TreeSelectionListener)(TreeSelectionEvent *e, void *user_data);
typedef struct TreeExpansionEvent {
    JTree *source;
    void *node;
    bool expanded;
} TreeExpansionEvent;
typedef void (*TreeExpansionListener)(TreeExpansionEvent *e, void *user_data);

typedef struct CaretEvent {
    void *source;
    int dot;
    int mark;
} CaretEvent;
typedef void (*CaretListener)(CaretEvent *e, void *user_data);

typedef struct AdjustmentEvent {
    JScrollBar *source;
    int value;
} AdjustmentEvent;
typedef void (*AdjustmentListener)(AdjustmentEvent *e, void *user_data);

/* ======================================================================
 *  KeyStroke, Action, InputMap/ActionMap
 * ====================================================================== */
typedef struct KeyStroke {
    int key_code;
    int modifiers;
} KeyStroke;
KeyStroke keystroke_get_key_stroke(int key_code, int modifiers);
KeyStroke keystroke_parse(const char *s);      /* "ctrl S", "alt shift F4", "F1", "ESCAPE" */
const char *keystroke_to_string(KeyStroke ks); /* "Ctrl+S" (static buffer) */
#define KeyStroke_NONE (keystroke_get_key_stroke(0, 0)) /* "no key" */

Action *action_new(const char *name, ActionListener fn, void *user_data); /* AbstractAction */
void action_set_enabled(Action *action, bool enabled);
bool action_is_enabled(Action *action);
void action_set_name(Action *action, const char *name);
const char *action_get_name(Action *action);
void action_set_accelerator(Action *action, KeyStroke ks);
void action_set_mnemonic(Action *action, wchar_t key);
void action_set_short_description(Action *action, const char *tooltip);
void action_set_action_command(Action *action, const char *cmd);
void action_perform(Action *action, void *source);
void action_free(Action *action);

#define JComponent_WHEN_FOCUSED                       0
#define JComponent_WHEN_ANCESTOR_OF_FOCUSED_COMPONENT 1
#define JComponent_WHEN_IN_FOCUSED_WINDOW             2
/* getInputMap(cond).put(ks, key) + getActionMap().put(key, action) */
void jcomponent_input_map_put(void *component, int condition, KeyStroke ks, const char *action_key);
void jcomponent_action_map_put(void *component, const char *action_key, Action *action);
void jcomponent_bind_key(void *component,
                         int condition,
                         KeyStroke ks,
                         Action *action); /* shortcut */

/* Tooltips: jcomponent_set_tool_tip_text() already exists; they appear when the mouse
 * rests over the component, or with Ctrl+F1 / F1 on the focused component. */
void tooltipmanager_set_initial_delay(int ms);
void tooltipmanager_set_enabled(bool enabled);

/* Context popup (right click, Shift+F10 or the Menu key) */
void jcomponent_set_component_popup_menu(void *component, JPopupMenu *popup);

/* Automatic scrolling to a rectangle (component coordinates) */
void jcomponent_scroll_rect_to_visible(void *component, Rectangle r);

/* ======================================================================
 *  Buttons created from an Action, and accelerators
 * ====================================================================== */
JButton *jbutton_new_action(Action *action);
void abstractbutton_set_action(AbstractButton *button, Action *action);
void abstractbutton_set_tool_tip_text(AbstractButton *button, const char *t);

/* ======================================================================
 *  JTextComponent (common to JTextField, JPasswordField, JTextArea, JFormattedTextField)
 * ====================================================================== */
void jtextcomponent_set_text(void *t, const char *text);
const char *jtextcomponent_get_text(void *t);
void jtextcomponent_select(void *t, int start, int end);
void jtextcomponent_select_all(void *t);
int jtextcomponent_get_selection_start(void *t);
int jtextcomponent_get_selection_end(void *t);
const char *jtextcomponent_get_selected_text(void *t); /* valid until the next call */
void jtextcomponent_replace_selection(void *t, const char *text);
void jtextcomponent_cut(void *t);
void jtextcomponent_copy(void *t);
void jtextcomponent_paste(void *t);
bool jtextcomponent_can_undo(void *t);
void jtextcomponent_undo(void *t);
void jtextcomponent_redo(void *t);
void jtextcomponent_set_editable(void *t, bool e);
bool jtextcomponent_is_editable(void *t);
void jtextcomponent_set_caret_position(void *t, int pos);
int jtextcomponent_get_caret_position(void *t);
int jtextcomponent_get_length(void *t);
int jtextcomponent_add_document_listener(void *t, const DocumentListener *l);
void jtextcomponent_add_caret_listener(void *t, CaretListener l, void *user_data);

/* JTextArea */
JTextArea *jtextarea_new(int rows, int columns);
JTextArea *jtextarea_new_text(const char *text, int rows, int columns);
#define jtextarea_set_text(t, s) jtextcomponent_set_text((t), (s))
#define jtextarea_get_text(t)    jtextcomponent_get_text((t))
void jtextarea_append(JTextArea *area, const char *text);
void jtextarea_insert(JTextArea *area, const char *text, int pos);
void jtextarea_replace_range(JTextArea *area, const char *text, int start, int end);
void jtextarea_set_line_wrap(JTextArea *area, bool wrap);
void jtextarea_set_wrap_style_word(JTextArea *area, bool word);
void jtextarea_set_tab_size(JTextArea *area, int size);
void jtextarea_set_rows(JTextArea *area, int rows);
void jtextarea_set_columns(JTextArea *area, int cols);
int jtextarea_get_line_count(JTextArea *area);
int jtextarea_get_line_of_offset(JTextArea *area, int offset);
int jtextarea_get_line_start_offset(JTextArea *area, int line);
void jtextarea_set_tab_inserts(JTextArea *area, bool inserts); /* by default Tab moves the focus */

/* JFormattedTextField */
#define FormattedTextField_INTEGER 1
#define FormattedTextField_DECIMAL 2
JFormattedTextField *jformattedtextfield_new_number(int kind, int columns);
JFormattedTextField *
jformattedtextfield_new_mask(const char *mask); /* MaskFormatter: # U L A ? * H */
typedef bool (*TextValidator)(const char *text, void *user_data);
JFormattedTextField *
jformattedtextfield_new_validator(TextValidator v, void *user_data, int columns);
void jformattedtextfield_set_value(JFormattedTextField *field, double v);
double jformattedtextfield_get_value(JFormattedTextField *field);
bool jformattedtextfield_is_edit_valid(JFormattedTextField *field);
void jformattedtextfield_set_range(JFormattedTextField *field, double min, double max);
void jformattedtextfield_set_decimals(JFormattedTextField *field, int decimals);
void jformattedtextfield_commit_edit(JFormattedTextField *field);

/* ======================================================================
 *  JScrollPane / JViewport / JScrollBar
 * ====================================================================== */
#define ScrollPaneConstants_VERTICAL_SCROLLBAR_AS_NEEDED   20
#define ScrollPaneConstants_VERTICAL_SCROLLBAR_NEVER       21
#define ScrollPaneConstants_VERTICAL_SCROLLBAR_ALWAYS      22
#define ScrollPaneConstants_HORIZONTAL_SCROLLBAR_AS_NEEDED 30
#define ScrollPaneConstants_HORIZONTAL_SCROLLBAR_NEVER     31
#define ScrollPaneConstants_HORIZONTAL_SCROLLBAR_ALWAYS    32
JScrollPane *jscrollpane_new(void *view);
void jscrollpane_set_viewport_view(JScrollPane *scroll_pane, void *view);
JViewport *jscrollpane_get_viewport(JScrollPane *scroll_pane);
void jscrollpane_set_column_header_view(JScrollPane *scroll_pane, void *view);
void jscrollpane_set_vertical_scroll_bar_policy(JScrollPane *scroll_pane, int policy);
void jscrollpane_set_horizontal_scroll_bar_policy(JScrollPane *scroll_pane, int policy);
JScrollBar *jscrollpane_get_vertical_scroll_bar(JScrollPane *scroll_pane);
JScrollBar *jscrollpane_get_horizontal_scroll_bar(JScrollPane *scroll_pane);
JComponent *jviewport_get_view(JViewport *viewport);
Point jviewport_get_view_position(JViewport *viewport);
void jviewport_set_view_position(JViewport *viewport, Point p);
Dimension jviewport_get_extent_size(JViewport *viewport);

JScrollBar *jscrollbar_new(int orientation, int value, int extent, int min, int max);
void jscrollbar_set_values(JScrollBar *bar, int value, int extent, int min, int max);
void jscrollbar_set_value(JScrollBar *bar, int value);
int jscrollbar_get_value(JScrollBar *bar);
int jscrollbar_get_maximum(JScrollBar *bar);
int jscrollbar_get_visible_amount(JScrollBar *bar);
void jscrollbar_set_unit_increment(JScrollBar *bar, int inc);
void jscrollbar_set_block_increment(JScrollBar *bar, int inc);
void jscrollbar_add_adjustment_listener(JScrollBar *bar, AdjustmentListener l, void *user_data);

/* ======================================================================
 *  ListModel / DefaultListModel / JList
 * ====================================================================== */
typedef struct ListModelFns {
    int (*get_size)(void *data);
    const char *(*get_element_at)(void *data, int index); /* text to display */
    void *reserved[4]; /* room for new fields in later 1.x versions: leave it zero */
} ListModelFns;
ListModel *listmodel_new_custom(const ListModelFns *fns, void *data); /* AbstractListModel */
int listmodel_get_size(ListModel *model);
const char *listmodel_get_element_at(ListModel *model, int i);
void listmodel_add_list_data_listener(ListModel *model, ListDataListener l, void *user_data);
void listmodel_remove_list_data_listener(ListModel *model, ListDataListener l, void *user_data);
void listmodel_fire_contents_changed(ListModel *model, int i0, int i1);
void listmodel_fire_interval_added(ListModel *model, int i0, int i1);
void listmodel_fire_interval_removed(ListModel *model, int i0, int i1);
void listmodel_free(ListModel *model); /* only if no JList/JComboBox uses it */

DefaultListModel *defaultlistmodel_new(void);
void defaultlistmodel_add_element(DefaultListModel *model, const char *s);
void defaultlistmodel_insert_element_at(DefaultListModel *model, const char *s, int index);
void defaultlistmodel_set_element_at(DefaultListModel *model, const char *s, int index);
void defaultlistmodel_remove_element_at(DefaultListModel *model, int index);
bool defaultlistmodel_remove_element(DefaultListModel *model, const char *s);
void defaultlistmodel_clear(DefaultListModel *model);
int defaultlistmodel_index_of(DefaultListModel *model, const char *s);
#define defaultlistmodel_size(m)              listmodel_get_size(m)
#define defaultlistmodel_get_element_at(m, i) listmodel_get_element_at((m), (i))

#define ListSelectionModel_SINGLE_SELECTION            0
#define ListSelectionModel_SINGLE_INTERVAL_SELECTION   1
#define ListSelectionModel_MULTIPLE_INTERVAL_SELECTION 2

/* Renderer: paints one cell (equivalent to ListCellRenderer) */
typedef void (*ListCellRenderer)(Graphics *g,
                                 JList *list,
                                 const char *value,
                                 int index,
                                 bool is_selected,
                                 bool cell_has_focus,
                                 int width,
                                 void *user_data);

JList *jlist_new(ListModel *model); /* NULL = new DefaultListModel */
JList *jlist_new_items(const char *items[], int n);
ListModel *jlist_get_model(JList *list);
void jlist_set_model(JList *list, ListModel *model);
void jlist_set_selection_mode(JList *list, int mode);
void jlist_set_selected_index(JList *list, int index);
int jlist_get_selected_index(JList *list);
const char *jlist_get_selected_value(JList *list);
int jlist_get_selected_indices(JList *list, int *out, int max); /* returns how many */
bool jlist_is_selected_index(JList *list, int index);
void jlist_set_selection_interval(JList *list, int a, int b);
void jlist_add_selection_interval(JList *list, int a, int b);
void jlist_clear_selection(JList *list);
bool jlist_is_selection_empty(JList *list);
void jlist_set_visible_row_count(JList *list, int rows);
void jlist_ensure_index_is_visible(JList *list, int index);
void jlist_set_cell_renderer(JList *list, ListCellRenderer r, void *user_data);
void jlist_set_fixed_cell_width(JList *list, int w);
int jlist_location_to_index(JList *list, Point p);
void jlist_add_list_selection_listener(JList *list, ListSelectionListener fn, void *user_data);
void jlist_add_action_listener(JList *list,
                               ActionListener fn,
                               void *user_data); /* Enter / double click */

/* ======================================================================
 *  JComboBox
 * ====================================================================== */
JComboBox *jcombobox_new(ListModel *model);
JComboBox *jcombobox_new_items(const char *items[], int n);
void jcombobox_add_item(JComboBox *combo, const char *item);
void jcombobox_insert_item_at(JComboBox *combo, const char *item, int index);
void jcombobox_remove_item_at(JComboBox *combo, int index);
void jcombobox_remove_all_items(JComboBox *combo);
int jcombobox_get_item_count(JComboBox *combo);
const char *jcombobox_get_item_at(JComboBox *combo, int index);
void jcombobox_set_selected_index(JComboBox *combo, int index);
int jcombobox_get_selected_index(JComboBox *combo);
const char *jcombobox_get_selected_item(JComboBox *combo); /* when editable, the typed text */
void jcombobox_set_selected_item(JComboBox *combo, const char *item);
void jcombobox_set_editable(JComboBox *combo, bool editable);
void jcombobox_set_maximum_row_count(JComboBox *combo, int rows);
void jcombobox_show_popup(JComboBox *combo);
void jcombobox_hide_popup(JComboBox *combo);
ListModel *jcombobox_get_model(JComboBox *combo);
void jcombobox_add_action_listener(JComboBox *combo, ActionListener l, void *user_data);
void jcombobox_add_item_listener(JComboBox *combo, ItemListener l, void *user_data);

/* ======================================================================
 *  JProgressBar / JSlider / JSpinner
 * ====================================================================== */
JProgressBar *jprogressbar_new(int min, int max);
JProgressBar *jprogressbar_new_orientation(int orientation, int min, int max);
void jprogressbar_set_value(JProgressBar *bar, int v);
int jprogressbar_get_value(JProgressBar *bar);
void jprogressbar_set_minimum(JProgressBar *bar, int v);
void jprogressbar_set_maximum(JProgressBar *bar, int v);
double jprogressbar_get_percent_complete(JProgressBar *bar);
void jprogressbar_set_string_painted(JProgressBar *bar, bool b);
void jprogressbar_set_string(JProgressBar *bar, const char *s); /* NULL = percentage */
void jprogressbar_set_indeterminate(JProgressBar *bar, bool b);
void jprogressbar_add_change_listener(JProgressBar *bar, ChangeListener l, void *user_data);

JSlider *jslider_new(int min, int max, int value);
JSlider *jslider_new_orientation(int orientation, int min, int max, int value);
void jslider_set_value(JSlider *slider, int v);
int jslider_get_value(JSlider *slider);
void jslider_set_minimum(JSlider *slider, int v);
void jslider_set_maximum(JSlider *slider, int v);
void jslider_set_major_tick_spacing(JSlider *slider, int n);
void jslider_set_minor_tick_spacing(JSlider *slider, int n);
void jslider_set_paint_ticks(JSlider *slider, bool b);
void jslider_set_paint_labels(JSlider *slider, bool b);
void jslider_set_snap_to_ticks(JSlider *slider, bool b);
void jslider_set_inverted(JSlider *slider, bool b);
bool jslider_get_value_is_adjusting(JSlider *slider);
void jslider_add_change_listener(JSlider *slider, ChangeListener l, void *user_data);

SpinnerModel *spinnernumbermodel_new(double value, double min, double max, double step);
SpinnerModel *spinnerlistmodel_new(const char *items[], int n);
JSpinner *jspinner_new(SpinnerModel *model);      /* NULL = unbounded integer; may be shared */
void spinnermodel_free(SpinnerModel *model);      /* only for a model no JSpinner uses */
double jspinner_get_value(JSpinner *spinner);     /* numeric */
const char *jspinner_get_text(JSpinner *spinner); /* displayed text (list) */
void jspinner_set_value(JSpinner *spinner, double v);
void jspinner_set_list_index(JSpinner *spinner, int index);
int jspinner_get_list_index(JSpinner *spinner);
void jspinner_set_decimals(JSpinner *spinner, int decimals);
void jspinner_set_columns(JSpinner *spinner, int cols);
void jspinner_add_change_listener(JSpinner *spinner, ChangeListener l, void *user_data);

/* ======================================================================
 *  TableModel / DefaultTableModel / JTable
 * ====================================================================== */
#define ColumnClass_STRING  0
#define ColumnClass_NUMBER  1
#define ColumnClass_BOOLEAN 2
typedef struct TableModelFns {
    int (*get_row_count)(void *data);
    int (*get_column_count)(void *data);
    const char *(*get_column_name)(void *data, int col); /* NULL = "A","B",... */
    const char *(*get_value_at)(void *data, int row, int col, char *buf, size_t bufsize);
    bool (*is_cell_editable)(void *data, int row, int col); /* NULL = not editable */
    void (*set_value_at)(void *data, const char *value, int row, int col);
    int (*get_column_class)(void *data, int col); /* NULL = STRING */
    void *reserved[4]; /* room for new fields in later 1.x versions: leave it zero */
} TableModelFns;
TableModel *tablemodel_new_custom(const TableModelFns *fns, void *data); /* AbstractTableModel */
int tablemodel_get_row_count(TableModel *model);
int tablemodel_get_column_count(TableModel *model);
const char *tablemodel_get_column_name(TableModel *model, int col);
/* The result is borrowed: it may point to one of 16 internal buffers used in turn (and is cut
 * at 511 bytes), so use it at once or copy it. tablemodel_copy_value_at has no such limits. */
const char *tablemodel_get_value_at(TableModel *model, int row, int col);
/* Copies the value into buffer (always ended by '\0'); returns the whole length, as snprintf:
 * a result >= size means the text was cut. */
size_t tablemodel_copy_value_at(TableModel *model, int row, int col, char *buffer, size_t size);
void tablemodel_set_value_at(TableModel *model, const char *v, int row, int col);
void tablemodel_add_table_model_listener(TableModel *model, TableModelListener l, void *user_data);
void tablemodel_fire_table_data_changed(TableModel *model);
void tablemodel_fire_table_structure_changed(TableModel *model);
void tablemodel_fire_table_rows_inserted(TableModel *model, int first, int last);
void tablemodel_fire_table_rows_deleted(TableModel *model, int first, int last);
void tablemodel_fire_table_rows_updated(TableModel *model, int first, int last);
void tablemodel_fire_table_cell_updated(TableModel *model, int row, int col);
void tablemodel_free(TableModel *model); /* only for a model no JTable uses */

DefaultTableModel *defaulttablemodel_new(const char *columns[], int ncols, int nrows);
/* "values" has one text per column (NULL = an empty row): the array is read, not kept */
void defaulttablemodel_add_row(DefaultTableModel *model, const char *values[]);
void defaulttablemodel_insert_row(DefaultTableModel *model, int row, const char *values[]);
void defaulttablemodel_remove_row(DefaultTableModel *model, int row);
void defaulttablemodel_set_row_count(DefaultTableModel *model, int rows);
void defaulttablemodel_add_column(DefaultTableModel *model, const char *name);
void defaulttablemodel_set_column_class(DefaultTableModel *model, int col, int column_class);
void defaulttablemodel_set_column_editable(DefaultTableModel *model, int col, bool editable);
#define defaulttablemodel_set_value_at  tablemodel_set_value_at
#define defaulttablemodel_get_value_at  tablemodel_get_value_at
#define defaulttablemodel_get_row_count tablemodel_get_row_count

#define JTable_AUTO_RESIZE_OFF         0
#define JTable_AUTO_RESIZE_LAST_COLUMN 3
#define JTable_AUTO_RESIZE_ALL_COLUMNS 4
typedef void (*TableCellRenderer)(Graphics *g,
                                  JTable *t,
                                  const char *value,
                                  bool is_selected,
                                  bool has_focus,
                                  int row,
                                  int column,
                                  int width,
                                  void *user_data);
typedef bool (*RowFilter)(TableModel *m, int model_row, void *user_data);

JTable *jtable_new(TableModel *model);
JTable *jtable_new_data(const char *columns[],
                        int ncols,
                        const char **rows,
                        int nrows); /* rows[r*ncols+c] */
TableModel *jtable_get_model(JTable *table);
void jtable_set_model(JTable *table, TableModel *model);
int jtable_get_row_count(JTable *table); /* visible rows (after filtering) */
int jtable_get_column_count(JTable *table);
void jtable_set_selection_mode(JTable *table, int mode);
void jtable_set_cell_selection_enabled(JTable *table, bool b);
int jtable_get_selected_row(JTable *table); /* view index, -1 if none */
int jtable_get_selected_column(JTable *table);
int jtable_get_selected_rows(JTable *table, int *out, int max);
int jtable_get_selected_row_count(JTable *table);
void jtable_set_row_selection_interval(JTable *table, int a, int b);
void jtable_clear_selection(JTable *table);
void jtable_select_all(JTable *table);
void jtable_change_selection(JTable *table, int row, int col, bool toggle, bool extend);
int jtable_convert_row_index_to_model(JTable *table, int view_row);
int jtable_convert_row_index_to_view(JTable *table, int model_row);
const char *jtable_get_value_at(JTable *table, int view_row, int col);
void jtable_set_value_at(JTable *table, const char *v, int view_row, int col);
void jtable_set_column_width(JTable *table, int col, int width);
int jtable_get_column_width(JTable *table, int col);
void jtable_set_auto_resize_mode(JTable *table, int mode);
void jtable_set_show_grid(JTable *table, bool b);
void jtable_set_show_vertical_lines(JTable *table, bool b);
void jtable_set_show_horizontal_lines(JTable *table, bool b);
void jtable_set_column_alignment(JTable *table, int col, int alignment);
void jtable_set_default_renderer(JTable *table, TableCellRenderer r, void *user_data);
void jtable_set_auto_create_row_sorter(JTable *table, bool b);
void jtable_sort_by_column(JTable *table, int col, int order); /* 1 asc, -1 desc, 0 unsorted */
/* Sorting by several columns (RowSorter.setSortKeys): the first key decides, the next ones
 * break the ties. At most JTable_MAX_SORT_KEYS keys. A click on a header (or F3 on the
 * current column) makes that column the first key, as in Swing; Ctrl+F3 removes the sort. */
#define JTable_MAX_SORT_KEYS 3
typedef struct SortKey {
    int column;
    int order; /* 1 ascending, -1 descending */
} SortKey;
void jtable_set_sort_keys(JTable *table, const SortKey *keys, int count); /* count 0 = unsorted */
int jtable_get_sort_keys(JTable *table, SortKey *out, int max);           /* returns how many */
void jtable_toggle_sort_order(JTable *table, int column); /* what a click on the header does */
/* How one column is sorted (TableRowSorter.setComparator): < 0 if a goes before b, 0 if equal,
 * > 0 if after (always ascending: the table reverses it for descending). NULL = by the column
 * class. The ready-made ones do not depend on the system locale (a server often runs in "C"). */
typedef int (*TableComparator)(const char *a, const char *b, void *user_data);
void jtable_set_column_comparator(JTable *table,
                                  int column,
                                  TableComparator comparator,
                                  void *user_data);
int comparator_decimal_comma(const char *a, const char *b, void *unused); /* "1.234,50 €" */
int comparator_decimal_point(const char *a, const char *b, void *unused); /* "1,234.50" */
int comparator_date(const char *a, const char *b, void *strptime_format); /* "%d/%m/%Y" */
int comparator_natural(const char *a, const char *b, void *unused);       /* A2 < A10 */
void jtable_set_row_filter(JTable *table, RowFilter f, void *user_data);  /* NULL = no filter */
bool jtable_edit_cell_at(JTable *table, int row, int col);
bool jtable_is_editing(JTable *table);
void jtable_set_preferred_scrollable_viewport_size(JTable *table, int w, int h);
void jtable_set_fills_viewport_height(JTable *table, bool b);
JTableHeader *jtable_get_table_header(JTable *table);
void jtable_add_list_selection_listener(JTable *table, ListSelectionListener l, void *user_data);
void jtable_add_action_listener(JTable *table,
                                ActionListener l,
                                void *user_data); /* Enter / double click */

/* ======================================================================
 *  Menus
 * ====================================================================== */
JMenuBar *jmenubar_new(void);
JMenu *jmenubar_add(JMenuBar *bar, JMenu *menu);
void jframe_set_jmenu_bar(JFrame *frame, JMenuBar *bar);
JMenuBar *jframe_get_jmenu_bar(JFrame *frame);

JMenu *jmenu_new(const char *text);
JMenuItem *jmenu_add(JMenu *menu, JMenuItem *item); /* also accepts a JMenu (submenu) */
JMenuItem *jmenu_add_action(JMenu *menu, Action *action);
void jmenu_add_separator(JMenu *menu);
int jmenu_get_item_count(JMenu *menu);
JPopupMenu *jmenu_get_popup_menu(JMenu *menu);

JMenuItem *jmenuitem_new(const char *text);
JMenuItem *jmenuitem_new_mnemonic(const char *text, wchar_t mnemonic);
JMenuItem *jmenuitem_new_action(Action *action);
JCheckBoxMenuItem *jcheckboxmenuitem_new(const char *text, bool selected);
JRadioButtonMenuItem *jradiobuttonmenuitem_new(const char *text, bool selected);
void jmenuitem_set_accelerator(JMenuItem *i, KeyStroke ks);
KeyStroke jmenuitem_get_accelerator(JMenuItem *i);
NSW_BUTTON_ALIASES(jmenuitem)
NSW_BUTTON_ALIASES(jcheckboxmenuitem)
NSW_BUTTON_ALIASES(jradiobuttonmenuitem)

JPopupMenu *jpopupmenu_new(void);
JMenuItem *jpopupmenu_add(JPopupMenu *popup, JMenuItem *item);
JMenuItem *jpopupmenu_add_action(JPopupMenu *popup, Action *action);
void jpopupmenu_add_separator(JPopupMenu *popup);
void jpopupmenu_show(JPopupMenu *popup,
                     void *invoker,
                     int x,
                     int y); /* x,y relative to the invoker */
void jpopupmenu_set_visible(JPopupMenu *popup, bool visible);
bool jpopupmenu_is_visible(JPopupMenu *popup);

/* ======================================================================
 *  JDialog / JOptionPane / JFileChooser / JColorChooser
 * ====================================================================== */
JDialog *jdialog_new(JFrame *owner, const char *title, bool modal);
void jdialog_set_modal(JDialog *dialog, bool modal);
void jdialog_set_visible(JDialog *dialog, bool visible); /* modal: blocks until closed */
#define jdialog_add(d, c)                          jframe_add((d), (c))
#define jdialog_add_with_constraints(d, c, k)      jframe_add_with_constraints((d), (c), (k))
#define jdialog_pack(d)                            jframe_pack(d)
#define jdialog_set_size(d, w, h)                  jframe_set_size((d), (w), (h))
#define jdialog_dispose(d)                         jframe_dispose(d)
#define jdialog_get_content_pane(d)                jframe_get_content_pane(d)
#define jdialog_set_default_button(d, b)           jframe_set_default_button((d), (b))
#define jdialog_set_location_relative_to(d, c)     jframe_set_location_relative_to((d), (c))
#define jdialog_set_default_close_operation(d, op) jframe_set_default_close_operation((d), (op))

#define JOptionPane_ERROR_MESSAGE        0
#define JOptionPane_INFORMATION_MESSAGE  1
#define JOptionPane_WARNING_MESSAGE      2
#define JOptionPane_QUESTION_MESSAGE     3
#define JOptionPane_PLAIN_MESSAGE        -1
#define JOptionPane_DEFAULT_OPTION       -1
#define JOptionPane_YES_NO_OPTION        0
#define JOptionPane_YES_NO_CANCEL_OPTION 1
#define JOptionPane_OK_CANCEL_OPTION     2
#define JOptionPane_YES_OPTION           0
#define JOptionPane_NO_OPTION            1
#define JOptionPane_CANCEL_OPTION        2
#define JOptionPane_OK_OPTION            0
#define JOptionPane_CLOSED_OPTION        -1
void joptionpane_show_message_dialog(void *parent,
                                     const char *message,
                                     const char *title,
                                     int message_type);
int joptionpane_show_confirm_dialog(void *parent,
                                    const char *message,
                                    const char *title,
                                    int option_type);
int joptionpane_show_confirm_dialog_type(void *parent,
                                         const char *message,
                                         const char *title,
                                         int option_type,
                                         int message_type);
char *joptionpane_show_input_dialog(void *parent,
                                    const char *message,
                                    const char *title,
                                    const char *initial); /* malloc'd or NULL; free() it */
int joptionpane_show_input_dialog_choices(void *parent,
                                          const char *message,
                                          const char *title,
                                          const char *choices[],
                                          int n,
                                          int initial); /* index or -1 */
int joptionpane_show_option_dialog(void *parent,
                                   const char *message,
                                   const char *title,
                                   int option_type,
                                   int message_type,
                                   const char *options[],
                                   int n,
                                   int initial);

#define JFileChooser_APPROVE_OPTION        0
#define JFileChooser_CANCEL_OPTION         1
#define JFileChooser_FILES_ONLY            0
#define JFileChooser_DIRECTORIES_ONLY      1
#define JFileChooser_FILES_AND_DIRECTORIES 2
JFileChooser *jfilechooser_new(const char *current_directory); /* NULL = current directory */
void jfilechooser_set_dialog_title(JFileChooser *chooser, const char *title);
void jfilechooser_set_file_selection_mode(JFileChooser *chooser, int mode);
void jfilechooser_add_choosable_file_filter(JFileChooser *chooser,
                                            const char *description,
                                            const char *extensions); /* "c,h,txt" */
void jfilechooser_set_accept_all_file_filter_used(JFileChooser *chooser, bool b);
void jfilechooser_set_file_hiding_enabled(JFileChooser *chooser, bool b);
void jfilechooser_set_current_directory(JFileChooser *chooser, const char *dir);
const char *jfilechooser_get_current_directory(JFileChooser *chooser);
void jfilechooser_set_selected_file(JFileChooser *chooser, const char *name);
const char *jfilechooser_get_selected_file(JFileChooser *chooser); /* absolute path */
int jfilechooser_show_open_dialog(JFileChooser *chooser, void *parent);
int jfilechooser_show_save_dialog(JFileChooser *chooser, void *parent);
int jfilechooser_show_dialog(JFileChooser *chooser, void *parent, const char *approve_text);
void jfilechooser_free(JFileChooser *chooser);

Color jcolorchooser_show_dialog(void *parent,
                                const char *title,
                                Color initial); /* Color_INHERIT = cancelled */

/* ======================================================================
 *  JTabbedPane / JSplitPane / JToolBar
 * ====================================================================== */
JTabbedPane *jtabbedpane_new(void);
JTabbedPane *jtabbedpane_new_placement(int placement); /* SwingConstants_TOP / BOTTOM */
void jtabbedpane_add_tab(JTabbedPane *tabs, const char *title, void *comp);
void jtabbedpane_add_tab_tip(JTabbedPane *tabs, const char *title, void *comp, const char *tip);
void jtabbedpane_insert_tab(JTabbedPane *tabs,
                            const char *title,
                            void *comp,
                            const char *tip,
                            int index);
void jtabbedpane_remove_tab_at(JTabbedPane *tabs, int index);
int jtabbedpane_get_tab_count(JTabbedPane *tabs);
int jtabbedpane_get_selected_index(JTabbedPane *tabs);
void jtabbedpane_set_selected_index(JTabbedPane *tabs, int index);
JComponent *jtabbedpane_get_selected_component(JTabbedPane *tabs);
JComponent *jtabbedpane_get_component_at(JTabbedPane *tabs, int index);
int jtabbedpane_index_of_component(JTabbedPane *tabs, void *comp);
void jtabbedpane_set_title_at(JTabbedPane *tabs, int index, const char *title);
const char *jtabbedpane_get_title_at(JTabbedPane *tabs, int index);
void jtabbedpane_set_enabled_at(JTabbedPane *tabs, int index, bool enabled);
void jtabbedpane_set_mnemonic_at(JTabbedPane *tabs, int index, wchar_t key);
void jtabbedpane_add_change_listener(JTabbedPane *tabs, ChangeListener l, void *user_data);

#define JSplitPane_HORIZONTAL_SPLIT 1
#define JSplitPane_VERTICAL_SPLIT   0
JSplitPane *jsplitpane_new(int orientation, void *left_or_top, void *right_or_bottom);
void jsplitpane_set_left_component(JSplitPane *split, void *component);
void jsplitpane_set_right_component(JSplitPane *split, void *component);
#define jsplitpane_set_top_component    jsplitpane_set_left_component
#define jsplitpane_set_bottom_component jsplitpane_set_right_component
void jsplitpane_set_divider_location(JSplitPane *split, int location);
void jsplitpane_set_divider_location_proportional(JSplitPane *split, double p);
int jsplitpane_get_divider_location(JSplitPane *split);
void jsplitpane_set_resize_weight(JSplitPane *split, double w);
void jsplitpane_set_orientation(JSplitPane *split, int orientation);
void jsplitpane_add_change_listener(JSplitPane *split, ChangeListener l, void *user_data);

JToolBar *jtoolbar_new(void);
JToolBar *jtoolbar_new_orientation(int orientation);
JButton *jtoolbar_add_action(JToolBar *toolbar, Action *action);
void jtoolbar_add_separator(JToolBar *toolbar);

/* ======================================================================
 *  JTree / TreeModel / DefaultMutableTreeNode
 * ====================================================================== */
DefaultMutableTreeNode *defaultmutabletreenode_new(const char *text);
DefaultMutableTreeNode *
defaultmutabletreenode_new_data(const char *text, void *user_object, bool allows_children);
void defaultmutabletreenode_add(DefaultMutableTreeNode *parent, DefaultMutableTreeNode *child);
void defaultmutabletreenode_insert(DefaultMutableTreeNode *parent,
                                   DefaultMutableTreeNode *child,
                                   int index);
void defaultmutabletreenode_remove(DefaultMutableTreeNode *parent, int index);
void defaultmutabletreenode_remove_from_parent(DefaultMutableTreeNode *node);
int defaultmutabletreenode_get_child_count(DefaultMutableTreeNode *node);
DefaultMutableTreeNode *defaultmutabletreenode_get_child_at(DefaultMutableTreeNode *node, int i);
DefaultMutableTreeNode *defaultmutabletreenode_get_parent(DefaultMutableTreeNode *node);
int defaultmutabletreenode_get_index(DefaultMutableTreeNode *parent, DefaultMutableTreeNode *child);
bool defaultmutabletreenode_is_leaf(DefaultMutableTreeNode *node);
void defaultmutabletreenode_set_allows_children(DefaultMutableTreeNode *node, bool b);
const char *defaultmutabletreenode_to_string(DefaultMutableTreeNode *node);
void defaultmutabletreenode_set_text(DefaultMutableTreeNode *node, const char *text);
void *defaultmutabletreenode_get_user_object(DefaultMutableTreeNode *node);
void defaultmutabletreenode_set_user_object(DefaultMutableTreeNode *node, void *obj);
int defaultmutabletreenode_get_level(DefaultMutableTreeNode *node);
void defaultmutabletreenode_free(DefaultMutableTreeNode *node); /* frees the subtree */

typedef struct TreeModelFns {
    void *(*get_root)(void *data);
    int (*get_child_count)(void *data, void *node);
    void *(*get_child)(void *data, void *node, int index);
    bool (*is_leaf)(void *data, void *node);
    const char *(*to_string)(void *data, void *node);
    /* optional (0.4.0): the user edited "node" in a JTree (valueForPathChanged) */
    void (*value_for_path_changed)(void *data, void *node, const char *new_value);
    void *reserved[4]; /* room for new fields in later 1.x versions: leave it zero */
} TreeModelFns;
TreeModel *treemodel_new_custom(const TreeModelFns *fns, void *data);
DefaultTreeModel *defaulttreemodel_new(DefaultMutableTreeNode *root);
void *treemodel_get_root(TreeModel *model);
void treemodel_reload(TreeModel *model); /* notifies the JTrees */
void treemodel_free(TreeModel *model);   /* only for a model no JTree uses (frees its nodes) */
void defaulttreemodel_insert_node_into(DefaultTreeModel *model,
                                       DefaultMutableTreeNode *child,
                                       DefaultMutableTreeNode *parent,
                                       int index);
void defaulttreemodel_remove_node_from_parent(DefaultTreeModel *model,
                                              DefaultMutableTreeNode *node);
void defaulttreemodel_node_changed(DefaultTreeModel *model, DefaultMutableTreeNode *node);

JTree *jtree_new(TreeModel *model);
JTree *jtree_new_root(DefaultMutableTreeNode *root);
TreeModel *jtree_get_model(JTree *tree);
void jtree_set_root_visible(JTree *tree, bool b);
void jtree_set_shows_root_handles(JTree *tree, bool b);
void jtree_expand_node(JTree *tree, void *node);
void jtree_collapse_node(JTree *tree, void *node);
bool jtree_is_expanded(JTree *tree, void *node);
void jtree_expand_all(JTree *tree);
void jtree_set_selected_node(JTree *tree, void *node);
void *jtree_get_selected_node(JTree *tree); /* "getLastSelectedPathComponent" */
int jtree_get_row_count(JTree *tree);
void jtree_set_visible_row_count(JTree *tree, int rows);
void jtree_scroll_node_to_visible(JTree *tree, void *node);
void jtree_add_tree_selection_listener(JTree *tree, TreeSelectionListener l, void *user_data);
void jtree_add_tree_expansion_listener(JTree *tree, TreeExpansionListener l, void *user_data);
void jtree_add_action_listener(JTree *tree,
                               ActionListener l,
                               void *user_data); /* Enter / double click */

/* ======================================================================
 *  JDesktopPane / JInternalFrame
 * ====================================================================== */
JDesktopPane *jdesktoppane_new(void);
JInternalFrame *
jinternalframe_new(const char *title, bool resizable, bool closable, bool maximizable);
void jinternalframe_set_title(JInternalFrame *frame, const char *title);
JPanel *jinternalframe_get_content_pane(JInternalFrame *frame);
void jinternalframe_add(JInternalFrame *frame, void *component);
void jinternalframe_add_with_constraints(JInternalFrame *frame,
                                         void *component,
                                         const void *constraints);
void jinternalframe_pack(JInternalFrame *frame);
void jinternalframe_set_selected(JInternalFrame *frame, bool selected);
void jinternalframe_set_maximum(JInternalFrame *frame, bool maximum);
void jinternalframe_dispose(JInternalFrame *frame);
int jdesktoppane_get_frame_count(JDesktopPane *desktop);
JInternalFrame *jdesktoppane_get_selected_frame(JDesktopPane *desktop);

/* ======================================================================
 *  GridBagLayout
 * ====================================================================== */
#define GridBagConstraints_RELATIVE   -1
#define GridBagConstraints_REMAINDER  0
#define GridBagConstraints_NONE       0
#define GridBagConstraints_BOTH       1
#define GridBagConstraints_HORIZONTAL 2
#define GridBagConstraints_VERTICAL   3
#define GridBagConstraints_CENTER     10
#define GridBagConstraints_NORTH      11
#define GridBagConstraints_NORTHEAST  12
#define GridBagConstraints_EAST       13
#define GridBagConstraints_SOUTHEAST  14
#define GridBagConstraints_SOUTH      15
#define GridBagConstraints_SOUTHWEST  16
#define GridBagConstraints_WEST       17
#define GridBagConstraints_NORTHWEST  18
#define GridBagConstraints_LINE_START GridBagConstraints_WEST
#define GridBagConstraints_LINE_END   GridBagConstraints_EAST
typedef struct GridBagConstraints {
    int gridx;
    int gridy;
    int gridwidth;
    int gridheight;
    double weightx;
    double weighty;
    int anchor;
    int fill;
    Insets insets;
    int ipadx;
    int ipady;
    void *reserved[4]; /* room for new fields in later 1.x versions: leave it zero */
} GridBagConstraints;
GridBagConstraints gridbagconstraints_default(void); /* Swing default values */
LayoutManager *gridbaglayout_new(void); /* add with &GridBagConstraints (it is copied) */

/* ======================================================================
 *  SwingWorker (background work with pthreads)
 * ====================================================================== */
typedef void *(*SwingWorkerBackground)(SwingWorker *w, void *user_data); /* separate thread */
typedef void (*SwingWorkerProcess)(SwingWorker *w, void *chunk, void *user_data);   /* EDT */
typedef void (*SwingWorkerDone)(SwingWorker *w, void *result, void *user_data);     /* EDT */
typedef void (*SwingWorkerProgress)(SwingWorker *w, int progress, void *user_data); /* EDT */
SwingWorker *swingworker_new(SwingWorkerBackground bg,
                             SwingWorkerProcess process,
                             SwingWorkerDone done,
                             void *user_data);
void swingworker_set_progress_listener(SwingWorker *worker, SwingWorkerProgress fn);
void swingworker_execute(SwingWorker *worker);
void swingworker_publish(SwingWorker *worker, void *chunk); /* from the background thread */
void swingworker_set_progress(SwingWorker *worker,
                              int progress); /* 0..100, from the background thread */
void swingworker_cancel(SwingWorker *worker);
bool swingworker_is_cancelled(SwingWorker *worker);
bool swingworker_is_done(SwingWorker *worker);
void swingworker_free(SwingWorker *worker); /* if still running: freed when it finishes */

/* invoke_later is safe from any thread */
void swingutilities_invoke_and_wait(void (*fn)(void *data), void *data); /* from another thread */
bool swingutilities_is_event_dispatch_thread(void);

/* ######################################################################
 *  New in 0.4.0
 * ###################################################################### */

/* ======================================================================
 *  Client properties (JComponent.putClientProperty / getClientProperty)
 * ====================================================================== */
void jcomponent_put_client_property(void *component,
                                    const char *key,
                                    void *value); /* NULL removes it */
void *jcomponent_get_client_property(void *component, const char *key);

/* ======================================================================
 *  PropertyChangeListener (java.beans)
 *  Fired by: "enabled", "visible", "focusable", "opaque", "background", "foreground",
 *  "font", "name", "toolTipText", "border", "text" (JLabel, buttons), "editable"
 *  (text components), "value" (JFormattedTextField), "selected" (buttons) and every
 *  client property (its key is the property name).
 * ====================================================================== */
typedef struct PropertyChangeEvent {
    void *source;
    const char *property_name;
    const char *old_value;
    const char *new_value; /* text form ("true", "12", "Hello"), may be NULL */
    void *old_object;
    void *new_object; /* pointer form (client properties, border) */
} PropertyChangeEvent;
typedef void (*PropertyChangeListener)(PropertyChangeEvent *e, void *user_data);
int jcomponent_add_property_change_listener(void *component,
                                            PropertyChangeListener l,
                                            void *user_data);
/* only for one property (addPropertyChangeListener(String, l)) */
int jcomponent_add_property_change_listener_for(void *component,
                                                const char *property,
                                                PropertyChangeListener l,
                                                void *user_data);
void jcomponent_remove_property_change_listener(void *component, int id);
/* for your own components (firePropertyChange); nothing is fired if old equals new */
void jcomponent_fire_property_change(void *component,
                                     const char *property,
                                     const char *old_value,
                                     const char *new_value);

/* ======================================================================
 *  InputVerifier: the focus cannot leave the component while verify() returns false
 * ====================================================================== */
typedef bool (*InputVerifier)(JComponent *c, void *user_data);
void jcomponent_set_input_verifier(void *component,
                                   InputVerifier v,
                                   void *user_data); /* NULL removes it */
bool jcomponent_verify_input(void *component); /* runs the verifier now (true if there is none) */
/* false on a "Cancel" button: clicking it or tabbing to it does not run the verifier
 * of the component that is losing the focus (setVerifyInputWhenFocusTarget) */
void jcomponent_set_verify_input_when_focus_target(void *component, bool b);

/* ======================================================================
 *  DocumentFilter (javax.swing.text): intercepts every change made to the text
 *  (typing, paste, delete, set_text). Each method decides what really happens by
 *  calling the FilterBypass functions; doing nothing rejects the change.
 *  A NULL method lets that kind of change through unchanged.
 * ====================================================================== */
typedef struct FilterBypass FilterBypass;
typedef struct DocumentFilter {
    void (*insert_string)(FilterBypass *fb, int offset, const char *text, void *user_data);
    void (*remove)(FilterBypass *fb, int offset, int length, void *user_data);
    void (*replace)(FilterBypass *fb, int offset, int length, const char *text, void *user_data);
    void *user_data;
    void *reserved[4]; /* room for new fields in later 1.x versions: leave it zero */
} DocumentFilter;
void jtextcomponent_set_document_filter(void *t,
                                        const DocumentFilter *f); /* NULL removes it (copied) */
void filterbypass_insert_string(FilterBypass *bypass, int offset, const char *text);
void filterbypass_remove(FilterBypass *bypass, int offset, int length);
void filterbypass_replace(FilterBypass *bypass, int offset, int length, const char *text);
void *filterbypass_get_component(FilterBypass *bypass); /* the text component */
int filterbypass_get_length(FilterBypass *bypass);      /* current length in characters */
/* Ready-made filters (each one returns a filled DocumentFilter) */
DocumentFilter documentfilter_max_length(int max_chars);
DocumentFilter documentfilter_upper_case(void);
DocumentFilter documentfilter_digits_only(void);

/* ======================================================================
 *  Cell editors: CellEditor / TableCellEditor / TreeCellEditor
 *  An editor creates a component (text field, combo, spinner...) that is shown over
 *  the cell while it is edited, and turns it back into the text stored in the model.
 *  Ownership: a JTable/JTree that receives an editor keeps a reference to it; the
 *  editor is freed when the last table/tree that uses it is destroyed. The same
 *  editor can be shared by several columns, tables and trees.
 * ====================================================================== */
typedef struct CellEditor CellEditor;
typedef CellEditor TableCellEditor;
typedef CellEditor TreeCellEditor;
typedef struct CellEditorFns {
    /* creates the editing component showing "value" (owner = the JTable or JTree) */
    JComponent *(
        *get_component)(void *data, JComponent *owner, const char *value, int row, int column);
    /* text to store in the model (getCellEditorValue); valid until the next call */
    const char *(*get_value)(void *data, JComponent *editor);
    /* optional: return false to refuse the value; the editor stays open (stopCellEditing) */
    bool (*stop)(void *data, JComponent *editor);
    /* optional: frees "data" when the editor is freed */
    void (*free_data)(void *data);
    void *reserved[4]; /* room for new fields in later 1.x versions: leave it zero */
} CellEditorFns;
CellEditor *celleditor_new_custom(const CellEditorFns *fns, void *data);
/* DefaultCellEditor equivalents */
CellEditor *defaultcelleditor_new_text(void);                                       /* JTextField */
CellEditor *defaultcelleditor_new_combo(const char *items[], int n, bool editable); /* JComboBox */
CellEditor *defaultcelleditor_new_spinner(double min, double max, double step, int decimals);
CellEditor *defaultcelleditor_new_list_spinner(const char *items[], int n);
CellEditor *
defaultcelleditor_new_number(int kind, double min, double max); /* FormattedTextField_* */
CellEditor *defaultcelleditor_new_mask(const char *mask);
CellEditor *defaultcelleditor_new_validated(TextValidator v,
                                            void *user_data);        /* refuses invalid text */
void celleditor_set_click_count_to_start(CellEditor *e, int clicks); /* default 2 (combo: 1) */
/* CellEditorListener: editingStopped / editingCanceled (source = the JTable/JTree) */
typedef struct CellEditorListener {
    void (*editing_stopped)(ChangeEvent *e, void *user_data);
    void (*editing_canceled)(ChangeEvent *e, void *user_data);
    void *user_data;
    void *reserved[4]; /* room for new fields in later 1.x versions: leave it zero */
} CellEditorListener;
void celleditor_add_cell_editor_listener(CellEditor *e, const CellEditorListener *l);
void celleditor_free(CellEditor *e); /* only for an editor never given to a JTable/JTree */

/* JTable */
void jtable_set_column_cell_editor(JTable *table,
                                   int column,
                                   CellEditor *e); /* TableColumn.setCellEditor */
void jtable_set_default_editor(JTable *table,
                               int column_class,
                               CellEditor *e); /* by ColumnClass_* */
CellEditor *jtable_get_cell_editor(JTable *table, int row, int column);
void jtable_set_column_cell_renderer(JTable *table,
                                     int column,
                                     TableCellRenderer r,
                                     void *user_data);
bool jtable_stop_cell_editing(JTable *table); /* commits; false if the editor refused the value */
void jtable_cancel_cell_editing(JTable *table);
int jtable_get_editing_row(JTable *table); /* view row, -1 if not editing */
int jtable_get_editing_column(JTable *table);
JComponent *jtable_get_editor_component(JTable *table);

/* JTree: F2 edits the selected node */
void jtree_set_editable(JTree *tree, bool editable);
bool jtree_is_editable(JTree *tree);
void jtree_set_cell_editor(JTree *tree, CellEditor *e); /* NULL = text field */
bool jtree_start_editing_at_node(JTree *tree, void *node);
bool jtree_stop_editing(JTree *tree); /* commits; false if refused */
void jtree_cancel_editing(JTree *tree);
bool jtree_is_editing(JTree *tree);
void *jtree_get_editing_node(JTree *tree);
/* TreeModel.valueForPathChanged: DefaultTreeModel renames the node; custom models use
 * TreeModelFns.value_for_path_changed */
void treemodel_value_for_path_changed(TreeModel *model, void *node, const char *new_value);

/* ======================================================================
 *  SpinnerDateModel: dates and times in a JSpinner. Up/Down (and the wheel) change the
 *  field under the caret: move the caret with Left/Right to change the month, the
 *  hour... like Swing's JSpinner.DateEditor. The text can also be typed.
 * ====================================================================== */
#define Calendar_YEAR         1
#define Calendar_MONTH        2
#define Calendar_WEEK_OF_YEAR 3
#define Calendar_DAY_OF_MONTH 5
#define Calendar_HOUR_OF_DAY  11
#define Calendar_MINUTE       12
#define Calendar_SECOND       13
/* min/max = 0: no limit. calendar_field: the field changed when the caret is not on one */
SpinnerModel *spinnerdatemodel_new(time_t value, time_t min, time_t max, int calendar_field);
void jspinner_set_date_format(JSpinner *spinner,
                              const char *strftime_format); /* default "%Y-%m-%d" */
time_t jspinner_get_date(JSpinner *spinner);
void jspinner_set_date(JSpinner *spinner, time_t t);

/* ======================================================================
 *  JCalendar and JDateChooser (0.5): choosing a date, with or without a mouse.
 *  Swing has no calendar of its own; these follow the well-known JCalendar library.
 *
 *  JCalendar is a month: Left/Right = one day, Up/Down = one week, PgUp/PgDn = one month,
 *  Home/End = one year, T = today, Enter or Space = choose (action listeners). With a
 *  mouse: a click selects a day, a double click chooses it, the arrows of the title
 *  change the month. Month and day names follow the locale (Spanish on a Spanish system).
 *
 *  JDateChooser is a date field with a [▼] button: type the date, or open the calendar
 *  with F4, Alt+Down or the button.
 *
 *  Dates are time_t values at local midnight. A min/max of 0 means "no limit".
 * ====================================================================== */
#define Calendar_SUNDAY 0
#define Calendar_MONDAY 1
JCalendar *jcalendar_new(time_t date); /* 0 = today */
void jcalendar_set_date(JCalendar *calendar, time_t date);
time_t jcalendar_get_date(JCalendar *calendar);
void jcalendar_set_min_date(JCalendar *calendar, time_t date);
void jcalendar_set_max_date(JCalendar *calendar, time_t date);
void jcalendar_set_first_day_of_week(JCalendar *calendar, int day); /* Calendar_MONDAY */
void jcalendar_add_change_listener(JCalendar *calendar, ChangeListener l, void *user_data);
void jcalendar_add_action_listener(JCalendar *calendar, ActionListener l, void *user_data);

JDateChooser *jdatechooser_new(time_t date); /* 0 = today */
void jdatechooser_set_date(JDateChooser *chooser, time_t date);
time_t jdatechooser_get_date(JDateChooser *chooser);
void jdatechooser_set_date_format(JDateChooser *chooser, const char *strftime_format);
/* default "%Y-%m-%d"; "%d/%m/%Y" is the usual one in Spain */
void jdatechooser_set_min_date(JDateChooser *chooser, time_t date);
void jdatechooser_set_max_date(JDateChooser *chooser, time_t date);
void jdatechooser_set_first_day_of_week(JDateChooser *chooser, int day);
void jdatechooser_add_change_listener(JDateChooser *chooser, ChangeListener l, void *user_data);

/* a modal dialog with a calendar: the chosen date, or (time_t)-1 if cancelled */
time_t jdatechooser_show_dialog(void *parent, const char *title, time_t initial);

/* local midnight of a day (month 1-12): a helper to build dates */
time_t calendar_make_date(int year, int month, int day);

/* ======================================================================
 *  More colors: 256-color palette and RGB. Colors 16..255 are the xterm palette
 *  (16-231: 6x6x6 cube, 232-255: grays). On terminals with fewer colors every color
 *  is mapped to the nearest one available.
 * ====================================================================== */
#define Color_RGB_FLAG     0x1000000
#define Color_RGB(r, g, b) (Color_RGB_FLAG | (((r) & 255) << 16) | (((g) & 255) << 8) | ((b) & 255))
Color color_rgb(int r, int g, int b);
Color color_index(int index);        /* 0..255 */
Color color_decode(const char *s);   /* "#1e90ff", "rgb(30,144,255)", "blue", "bright_red", "208" */
int color_get_terminal_colors(void); /* COLORS (8, 16, 256...) after initialization */

/* ======================================================================
 *  Themes: UIManager.put and Look & Feel files
 *    # my.theme
 *    base = Dark                 (start from Metal, Dark or Plain)
 *    background = #1e1e2e
 *    button_focus_style = bold|underline
 *    shadows = false
 *  NSWING_LAF=/path/to/my.theme also loads a file.
 * ====================================================================== */
bool uimanager_put(const char *key, const char *value); /* false: unknown key or bad value */
bool uimanager_load_theme(const char *path); /* false: file not found / errors (stderr) */
const char **uimanager_get_keys(int *count); /* every key accepted by uimanager_put */

/* ======================================================================
 *  Clipboard. Copying from text components also reaches the system clipboard through
 *  the terminal (OSC 52: works over ssh in xterm, kitty, iTerm2, WezTerm, Windows
 *  Terminal, tmux with set-clipboard on). Pasting from the system is done by the
 *  terminal itself (bracketed paste), and is inserted as one edit, never as keystrokes.
 *  NSWING_OSC52=0 turns the system copy off.
 * ====================================================================== */
void clipboard_set_contents(const char *utf8);
const char *clipboard_get_contents(void); /* valid until the next change */
void clipboard_set_system_enabled(bool enabled);
bool clipboard_is_system_enabled(void);

#endif /* NSWING_EXT_H */
