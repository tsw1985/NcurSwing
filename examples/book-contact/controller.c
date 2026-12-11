/* CONTROLLER: the only place that changes the model. Every command follows the
 * same steps: ask a view -> change the model -> refresh the main window. */
#include <stdio.h>
#include "controller.h"
#include "views.h"

/* ---------------- the commands ---------------- */
void controller_add_contact(App *app) {
    Contact c;
    if (!add_contact_view(app, &c)) {
        return; /* cancelled */
    }
    int index = contactbook_add(&app->book, &c);
    main_window_refresh(app);
    main_window_select_contact(app, index);
}

void controller_edit_contact(App *app) {
    int index = main_window_selected_contact(app);
    if (index < 0) {
        return;
    }
    Contact c = *contactbook_get(&app->book, index); /* work on a copy */
    if (!edit_contact_view(app, &c)) {
        return;
    }
    contactbook_update(&app->book, index, &c);
    main_window_refresh(app);
    main_window_select_contact(app, index);
}

void controller_delete_contact(App *app) {
    int index = main_window_selected_contact(app);
    if (index < 0) {
        return;
    }
    if (!delete_contact_view(app, contactbook_get(&app->book, index))) {
        return;
    }
    contactbook_remove(&app->book, index);
    main_window_refresh(app);
}

bool controller_save(App *app) {
    if (!contactbook_save(&app->book)) {
        joptionpane_show_message_dialog(app->frame,
                                        "The contacts could not be saved.",
                                        "Save",
                                        JOptionPane_ERROR_MESSAGE);
        return false;
    }
    main_window_refresh(app);
    return true;
}

void controller_quit(App *app) {
    if (app->book.modified) {
        int answer = joptionpane_show_confirm_dialog(app->frame,
                                                     "Save the changes before closing?",
                                                     "Phone book",
                                                     JOptionPane_YES_NO_CANCEL_OPTION);
        if (answer == JOptionPane_CANCEL_OPTION || answer == JOptionPane_CLOSED_OPTION) {
            return;
        }
        if (answer == JOptionPane_YES_OPTION && !controller_save(app)) {
            return;
        }
    }
    nswing_exit(0);
}

/* "Edit" and "Delete" only make sense with a contact selected */
void controller_selection_changed(App *app) {
    bool selected = main_window_selected_contact(app) >= 0;
    action_set_enabled(app->edit_action, selected);
    action_set_enabled(app->delete_action, selected);
}

/* ---------------- Actions ---------------- */
/* An ActionListener receives the App as its user data and calls the command */
static void on_add(ActionEvent *e, void *data) {
    controller_add_contact(data);
}
static void on_edit(ActionEvent *e, void *data) {
    controller_edit_contact(data);
}
static void on_delete(ActionEvent *e, void *data) {
    controller_delete_contact(data);
}
static void on_save(ActionEvent *e, void *data) {
    controller_save(data);
}
static void on_quit(ActionEvent *e, void *data) {
    controller_quit(data);
}
static void on_about(ActionEvent *e, void *data) {
    App *app = data;
    joptionpane_show_message_dialog(
        app->frame,
        "Phone book\n\nA small CRUD written with NcurSwing " NSWING_VERSION ",\n"
        "split into model, views and controller.",
        "About",
        JOptionPane_INFORMATION_MESSAGE);
}

static Action *new_action(App *app,
                          const char *name,
                          ActionListener fn,
                          const char *keys,
                          wchar_t mnemonic,
                          const char *tooltip) {
    Action *a = action_new(name, fn, app);
    if (keys) {
        action_set_accelerator(a, keystroke_parse(keys));
    }
    action_set_mnemonic(a, mnemonic);
    action_set_short_description(a, tooltip);
    return a;
}

void controller_create_actions(App *app) {
    app->add_action = new_action(app, "Add", on_add, "ctrl N", 'A', "Add a new contact");
    app->edit_action = new_action(app, "Edit", on_edit, "ctrl E", 'E', "Edit the selected contact");
    app->delete_action =
        new_action(app, "Delete", on_delete, "ctrl D", 'D', "Delete the selected contact");
    app->save_action =
        new_action(app, "Save", on_save, "ctrl S", 'S', "Save the contacts to the file");
    app->quit_action = new_action(app, "Quit", on_quit, NULL, 'Q', "Close the phone book");
    app->about_action = new_action(app, "About", on_about, "F1", 'b', "About this program");
}

void controller_free_actions(App *app) { /* after the window was destroyed */
    action_free(app->add_action);
    action_free(app->edit_action);
    action_free(app->delete_action);
    action_free(app->save_action);
    action_free(app->quit_action);
    action_free(app->about_action);
}
