/* VIEW: the main window.
 *   north:  toolbar + search box
 *   center: JTable with the contacts (a custom TableModel that reads the book)
 *   south:  status bar                                                      */
#include <stdio.h>
#include "views.h"
#include "controller.h"

/* ---------------- TableModel: the JTable asks, the book answers ---------------- */
static int table_rows(void *data) {
    App *app = data;
    return contactbook_count(&app->book);
}
static int table_columns(void *data) {
    return 3;
}
static const char *table_column_name(void *data, int col) {
    static const char *names[] = {"Name", "First Name", "Phone"};
    return names[col];
}
static const char *table_value(void *data, int row, int col, char *buf, size_t size) {
    App *app = data;
    Contact *c = contactbook_get(&app->book, row);
    if (!c) {
        return "";
    }
    if (col == 0) {
        return c->name;
    }
    if (col == 1) {
        return c->first_name;
    }
    return c->phone;
}

/* ---------------- search ---------------- */
static bool search_filter(TableModel *model, int row, void *data) { /* RowFilter */
    App *app = data;
    return contact_matches(contactbook_get(&app->book, row), jtextfield_get_text(app->search));
}
static void on_search_changed(DocumentEvent *e, void *data) {
    App *app = data;
    jtable_set_row_filter(app->table, search_filter, app);
    main_window_refresh(app);
}

/* ---------------- events of the table and the window ---------------- */
static void on_table_action(ActionEvent *e, void *data) {
    controller_edit_contact(data);
} /* Enter / double click */
static void on_selection(ListSelectionEvent *e, void *data) {
    controller_selection_changed(data);
}
static void on_closing(WindowEvent *e, void *data) {
    controller_quit(data);
} /* [x] or Ctrl+Q */

/* ---------------- public functions ---------------- */
int main_window_selected_contact(App *app) {
    int view_row = jtable_get_selected_row(app->table);
    if (view_row < 0) {
        return -1;
    } else {
        return jtable_convert_row_index_to_model(app->table, view_row);
    }
}

void main_window_select_contact(App *app, int index) {
    int view_row = jtable_convert_row_index_to_view(app->table, index);
    if (view_row < 0) { /* hidden by the search: clear it */
        jtextfield_set_text(app->search, "");
        view_row = jtable_convert_row_index_to_view(app->table, index);
    }
    if (view_row >= 0) {
        jtable_change_selection(app->table, view_row, 0, false, false);
    }
    jcomponent_request_focus(app->table);
}

void main_window_refresh(App *app) {
    tablemodel_fire_table_data_changed(app->table_model);
    char text[640];
    const char *not_saved = "";
    if (app->book.modified) {
        not_saved = " (not saved)";
    }
    snprintf(text,
             sizeof text,
             " %d contacts · %d shown · %s%s",
             contactbook_count(&app->book),
             jtable_get_row_count(app->table),
             app->book.path,
             not_saved);
    jlabel_set_text(app->status, text);
    if (app->book.modified) {
        jframe_set_title(app->frame, "Phone book *");
    } else {
        jframe_set_title(app->frame, "Phone book");
    }
    controller_selection_changed(app);
}

JFrame *main_window_new(App *app) {
    app->frame = jframe_new("Phone book");
    jframe_set_default_close_operation(app->frame, JFrame_DO_NOTHING_ON_CLOSE); /* we ask first */
    WindowListener window_listener = {
        .window_closing = on_closing,
        .user_data = app,
    };
    jframe_add_window_listener(app->frame, &window_listener);
    jframe_set_jmenu_bar(app->frame, menu_bar_new(app));

    /* the table over our own model */
    static const TableModelFns fns = {
        .get_row_count = table_rows,
        .get_column_count = table_columns,
        .get_column_name = table_column_name,
        .get_value_at = table_value,
    };
    app->table_model = tablemodel_new_custom(&fns, app);
    app->table = jtable_new(app->table_model); /* the table frees the model */
    jtable_set_selection_mode(app->table, ListSelectionModel_SINGLE_SELECTION);
    jtable_set_auto_create_row_sorter(app->table, true); /* click a header to sort */
    jtable_add_action_listener(app->table, on_table_action, app);
    jtable_add_list_selection_listener(app->table, on_selection, app);
    app->table_popup = table_popup_new(app);
    jcomponent_set_component_popup_menu(app->table, app->table_popup); /* right click */
    JScrollPane *scroll = jscrollpane_new(app->table);
    jcomponent_set_border(scroll, borderfactory_create_titled_border("Contacts"));

    /* the search box */
    app->search = jtextfield_new(25);
    DocumentListener search_listener = {
        .insert_update = on_search_changed,
        .remove_update = on_search_changed,
        .user_data = app,
    };
    jtextfield_add_document_listener(app->search, &search_listener);
    JLabel *search_label = jlabel_new("Search:");
    jlabel_set_label_for(search_label, app->search);
    jlabel_set_displayed_mnemonic(search_label, 'r'); /* Alt+R */
    JPanel *search_row = jpanel_new_layout(flowlayout_new_align(FlowLayout_LEFT));
    jcontainer_add(search_row, search_label);
    jcontainer_add(search_row, app->search);

    JPanel *north = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(north, tool_bar_new(app), BorderLayout_NORTH);
    jcontainer_add_with_constraints(north, search_row, BorderLayout_SOUTH);

    app->status = jlabel_new("");

    jframe_add_with_constraints(app->frame, north, BorderLayout_NORTH);
    jframe_add_with_constraints(app->frame, scroll, BorderLayout_CENTER);
    jframe_add_with_constraints(app->frame, app->status, BorderLayout_SOUTH);
    jframe_set_size(app->frame, 70, 22);
    jframe_set_location_relative_to(app->frame, NULL);

    main_window_refresh(app);
    return app->frame;
}
