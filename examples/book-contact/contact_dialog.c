/* VIEW: the contact form, in a modal JDialog. "Add" and "Edit" both use it.
 *  - DocumentFilters limit what can be typed in each field.
 *  - "OK" checks the contact with the model's rules (contact_validate) and keeps
 *    the dialog open, with the error in red, until the data is right.       */
#include <ctype.h>
#include <string.h>
#include "views.h"

typedef struct {
    JDialog *dialog;
    JTextField *name;
    JTextField *first_name;
    JTextField *phone;
    JLabel *error;
    bool accepted;
} ContactDialog;

/* ---------------- DocumentFilter for the phone ----------------
 * Keeps only digits, spaces and + - ( ), and never more than CONTACT_PHONE_MAX. */
static void phone_replace(FilterBypass *fb, int offset, int length, const char *text, void *data) {
    char clean[64];
    size_t k = 0;
    for (const char *p = text; *p && k < sizeof clean - 1; p++) {
        if (isdigit((unsigned char)*p) || strchr(" +-()", *p)) {
            clean[k] = *p;
            k++;
        }
    }
    clean[k] = '\0';
    int room = CONTACT_PHONE_MAX - (filterbypass_get_length(fb) - length);
    if (room < 0) {
        room = 0;
    }
    if ((int)k > room) {
        clean[room] = '\0';
    }
    filterbypass_replace(fb, offset, length, clean);
}
static void phone_insert(FilterBypass *fb, int offset, const char *text, void *data) {
    phone_replace(fb, offset, 0, text, data);
}

/* ---------------- buttons ---------------- */
static void on_ok(ActionEvent *e, void *data) {
    ContactDialog *d = data;
    Contact c;
    contact_set(&c,
                jtextfield_get_text(d->name),
                jtextfield_get_text(d->first_name),
                jtextfield_get_text(d->phone));
    const char *error = contact_validate(&c); /* the rules live in the model */
    if (error) {
        jlabel_set_text(d->error, error);
        return; /* the dialog stays open */
    }
    d->accepted = true;
    jdialog_set_visible(d->dialog, false); /* jdialog_set_visible(..., true) returns */
}
static void on_cancel(ActionEvent *e, void *data) {
    ContactDialog *d = data;
    jdialog_set_visible(d->dialog, false);
}

/* one row of the form: "Label:  [field]" */
static void add_row(JPanel *form, int row, const char *label, wchar_t mnemonic, JTextField *field) {
    GridBagConstraints g = gridbagconstraints_default();
    g.gridx = 0;
    g.gridy = row;
    g.anchor = GridBagConstraints_EAST;
    g.insets = insets_make(0, 1, 0, 1);
    JLabel *l = jlabel_new(label);
    jlabel_set_label_for(l, field); /* Alt+letter jumps to the field */
    jlabel_set_displayed_mnemonic(l, mnemonic);
    jcontainer_add_with_constraints(form, l, &g);

    g.gridx = 1;
    g.weightx = 1;
    g.fill = GridBagConstraints_HORIZONTAL;
    jcontainer_add_with_constraints(form, field, &g);
}

bool contact_dialog_run(App *app, const char *title, const char *ok_text, Contact *contact) {
    ContactDialog d = {0};
    d.dialog = jdialog_new(app->frame, title, true); /* modal */

    /* fields, with the current values */
    d.name = jtextfield_new_text(contact->name, 30);
    d.first_name = jtextfield_new_text(contact->first_name, 30);
    d.phone = jtextfield_new_text(contact->phone, 20);
    DocumentFilter max_name = documentfilter_max_length(CONTACT_NAME_MAX);
    jtextcomponent_set_document_filter(d.name, &max_name);
    jtextcomponent_set_document_filter(d.first_name, &max_name);
    DocumentFilter phone_filter = {
        .insert_string = phone_insert,
        .replace = phone_replace,
    };
    jtextcomponent_set_document_filter(d.phone, &phone_filter);

    JPanel *form = jpanel_new_layout(gridbaglayout_new());
    jcomponent_set_border(form, borderfactory_create_empty_border(1, 1, 0, 1));
    add_row(form, 0, "Name:", 'N', d.name);
    add_row(form, 1, "First Name:", 'F', d.first_name);
    add_row(form, 2, "Phone:", 'P', d.phone);

    d.error = jlabel_new(" ");
    jcomponent_set_foreground(d.error, Color_BRIGHT_RED);

    JButton *ok = jbutton_new(ok_text);
    JButton *cancel = jbutton_new("Cancel");
    jbutton_add_action_listener(ok, on_ok, &d);
    jbutton_add_action_listener(cancel, on_cancel, &d);
    JPanel *buttons = jpanel_new_layout(flowlayout_new_align(FlowLayout_RIGHT));
    jcontainer_add(buttons, ok);
    jcontainer_add(buttons, cancel);

    JPanel *south = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(south, d.error, BorderLayout_NORTH);
    jcontainer_add_with_constraints(south, buttons, BorderLayout_SOUTH);

    jdialog_add_with_constraints(d.dialog, form, BorderLayout_CENTER);
    jdialog_add_with_constraints(d.dialog, south, BorderLayout_SOUTH);
    jdialog_set_default_button(d.dialog, ok); /* Enter = OK, Esc = cancel */
    jdialog_set_default_close_operation(d.dialog, JFrame_HIDE_ON_CLOSE);
    jdialog_pack(d.dialog);
    jdialog_set_location_relative_to(d.dialog, app->frame);

    jdialog_set_visible(d.dialog, true); /* BLOCKS here until the dialog is hidden */

    if (d.accepted) { /* read the fields before freeing them */
        contact_set(contact,
                    jtextfield_get_text(d.name),
                    jtextfield_get_text(d.first_name),
                    jtextfield_get_text(d.phone));
    }
    jdialog_dispose(d.dialog);
    return d.accepted;
}
