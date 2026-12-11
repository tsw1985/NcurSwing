/* Form validation (new in 0.4.0):
 *  - InputVerifier: the focus cannot leave "Age" or "E-mail" while they are wrong
 *    (Tab, Shift+Tab and clicks are refused, and the field turns red).
 *  - "Cancel" uses set_verify_input_when_focus_target(false): it always works.
 *  - DocumentFilter: "Code" uses a filter written here (A-Z, 0-9 and '-', upper
 *    case, at most 8), "Phone" a ready-made one (digits only) and "Notes" another
 *    (max 120 characters, with a DocumentListener counting what is left). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <nswing.h>

typedef struct {
    JFrame *frame;
    JTextField *name;
    JTextField *age;
    JTextField *email;
    JTextField *code;
    JTextField *phone;
    JTextArea *notes;
    JLabel *left;
    JLabel *status;
} App;

static void mark(JComponent *c, bool ok, App *a, const char *msg) {
    if (ok) {
        jcomponent_set_background(c, Color_INHERIT);
        jcomponent_set_foreground(c, Color_INHERIT);
        jlabel_set_text(a->status, " ");
    } else {
        jcomponent_set_background(c, Color_RED); /* the wrong field in red */
        jcomponent_set_foreground(c, Color_BRIGHT_WHITE);
        jlabel_set_text(a->status, msg);
    }
}
static bool verify_age(JComponent *c, void *d) {
    const char *t = jtextfield_get_text((JTextField *)c);
    char *end;
    long v = strtol(t, &end, 10);
    bool ok = *t && !*end && v >= 18 && v <= 120;
    mark(c, ok, d, " Age: a whole number between 18 and 120");
    return ok;
}
static bool verify_email(JComponent *c, void *d) {
    const char *t = jtextfield_get_text((JTextField *)c);
    const char *at = strchr(t, '@');
    bool ok = !*t || (at && at > t && strchr(at, '.') && at[strlen(at) - 1] != '.');
    mark(c, ok, d, " E-mail: name@domain.tld (or empty)");
    return ok;
}

/* A DocumentFilter written by hand: whatever is typed or pasted becomes upper case,
 * characters other than A-Z, 0-9 and '-' are dropped, and the text never passes 8. */
static void code_replace(FilterBypass *fb, int offset, int length, const char *text, void *d) {
    char clean[64];
    size_t k = 0;
    for (const char *p = text; *p && k < sizeof clean - 1; p++) {
        if (isalnum((unsigned char)*p) || *p == '-') {
            clean[k] = (char)toupper((unsigned char)*p);
            k++;
        }
    }
    clean[k] = 0;
    int room = 8 - (filterbypass_get_length(fb) - length);
    if (room < 0) {
        room = 0;
    }
    if ((int)k > room) {
        clean[room] = 0;
    }
    filterbypass_replace(fb, offset, length, clean);
}
static void code_insert(FilterBypass *fb, int offset, const char *text, void *d) {
    code_replace(fb, offset, 0, text, d);
}

static void on_notes(DocumentEvent *e, void *d) {
    App *a = d;
    char buf[32];
    snprintf(buf, sizeof buf, "%d characters left", 120 - jtextcomponent_get_length(a->notes));
    jlabel_set_text(a->left, buf);
}

static void on_save(ActionEvent *e, void *d) {
    App *a = d;
    /* the field with the focus is checked by the verifier; the rest are checked here */
    if (!jcomponent_verify_input(a->age)) {
        jcomponent_request_focus(a->age);
        return;
    }
    if (!jcomponent_verify_input(a->email)) {
        jcomponent_request_focus(a->email);
        return;
    }
    char msg[512];
    snprintf(msg,
             sizeof msg,
             "Name: %s\nAge: %s\nE-mail: %s\nCode: %s\nPhone: %s\nNotes: %d characters",
             jtextfield_get_text(a->name),
             jtextfield_get_text(a->age),
             jtextfield_get_text(a->email),
             jtextfield_get_text(a->code),
             jtextfield_get_text(a->phone),
             jtextcomponent_get_length(a->notes));
    joptionpane_show_message_dialog(a->frame, msg, "Saved", JOptionPane_INFORMATION_MESSAGE);
}
static void on_cancel(ActionEvent *e, void *d) {
    App *a = d;
    if (joptionpane_show_confirm_dialog(a->frame,
                                        "Discard the form?",
                                        "Cancel",
                                        JOptionPane_YES_NO_OPTION) == JOptionPane_YES_OPTION) {
        nswing_exit(0);
    }
}

static void row(JPanel *p, int y, const char *label, void *field, wchar_t mn, const char *hint) {
    GridBagConstraints g = gridbagconstraints_default();
    g.gridx = 0;
    g.gridy = y;
    g.anchor = GridBagConstraints_EAST;
    g.insets = insets_make(0, 1, 0, 1);
    JLabel *l = jlabel_new(label);
    jlabel_set_label_for(l, field);
    jlabel_set_displayed_mnemonic(l, mn);
    jcontainer_add_with_constraints(p, l, &g);
    g.gridx = 1;
    g.weightx = 1;
    g.fill = GridBagConstraints_HORIZONTAL;
    g.anchor = GridBagConstraints_WEST;
    jcontainer_add_with_constraints(p, field, &g);
    g.gridx = 2;
    g.weightx = 0;
    g.fill = GridBagConstraints_NONE;
    JLabel *h = jlabel_new(hint);
    jcomponent_set_foreground(h, Color_GRAY);
    jcontainer_add_with_constraints(p, h, &g);
}

int main(void) {
    static App a;
    a.name = jtextfield_new(24);
    a.age = jtextfield_new(5);
    a.email = jtextfield_new(24);
    a.code = jtextfield_new(10);
    a.phone = jtextfield_new(14);
    a.notes = jtextarea_new(4, 40);
    jtextarea_set_line_wrap(a.notes, true);
    jtextarea_set_wrap_style_word(a.notes, true);
    a.status = jlabel_new(" ");
    jcomponent_set_foreground(a.status, Color_BRIGHT_YELLOW);
    a.left = jlabel_new("120 characters left");

    jcomponent_set_input_verifier(a.age, verify_age, &a);
    jcomponent_set_input_verifier(a.email, verify_email, &a);

    DocumentFilter code_filter = {
        .insert_string = code_insert,
        .replace = code_replace,
    };
    jtextcomponent_set_document_filter(a.code, &code_filter);
    DocumentFilter digits = documentfilter_digits_only();
    DocumentFilter max120 = documentfilter_max_length(120);
    jtextcomponent_set_document_filter(a.phone, &digits);
    jtextcomponent_set_document_filter(a.notes, &max120);
    DocumentListener notes_listener = {
        .insert_update = on_notes,
        .remove_update = on_notes,
        .user_data = &a,
    };
    jtextcomponent_add_document_listener(a.notes, &notes_listener);

    JPanel *form = jpanel_new_layout(gridbaglayout_new());
    jcomponent_set_border(form, borderfactory_create_titled_border("Customer"));
    row(form, 0, "Name:", a.name, 'N', "");
    row(form, 1, "Age:", a.age, 'A', "18..120 (InputVerifier)");
    row(form, 2, "E-mail:", a.email, 'E', "optional (InputVerifier)");
    row(form, 3, "Code:", a.code, 'C', "A-Z 0-9 -, max 8 (DocumentFilter)");
    row(form, 4, "Phone:", a.phone, 'P', "digits only (DocumentFilter)");
    GridBagConstraints g = gridbagconstraints_default();
    g.gridx = 0;
    g.gridy = 5;
    g.gridwidth = 3;
    g.fill = GridBagConstraints_BOTH;
    g.weighty = 1;
    JScrollPane *sp = jscrollpane_new(a.notes);
    jcomponent_set_border(sp, borderfactory_create_titled_border("Notes (max 120)"));
    jcontainer_add_with_constraints(form, sp, &g);
    g.gridy = 6;
    g.weighty = 0;
    g.fill = GridBagConstraints_NONE;
    g.anchor = GridBagConstraints_EAST;
    jcontainer_add_with_constraints(form, a.left, &g);

    JButton *save = jbutton_new("Save");
    JButton *cancel = jbutton_new("Cancel");
    jbutton_set_mnemonic(save, 'S');
    jbutton_add_action_listener(save, on_save, &a);
    jbutton_add_action_listener(cancel, on_cancel, &a);
    jcomponent_set_verify_input_when_focus_target(cancel, false); /* Cancel always works */
    JPanel *south = jpanel_new_layout(borderlayout_new());
    JPanel *buttons = jpanel_new_layout(flowlayout_new_align(FlowLayout_RIGHT));
    jcontainer_add(buttons, save);
    jcontainer_add(buttons, cancel);
    jcontainer_add_with_constraints(south, a.status, BorderLayout_CENTER);
    jcontainer_add_with_constraints(south, buttons, BorderLayout_EAST);

    a.frame = jframe_new("Validation: InputVerifier + DocumentFilter (0.4.0)");
    jframe_set_default_close_operation(a.frame, JFrame_EXIT_ON_CLOSE);
    jframe_add_with_constraints(a.frame, form, BorderLayout_CENTER);
    jframe_add_with_constraints(a.frame, south, BorderLayout_SOUTH);
    jframe_set_default_button(a.frame, save);
    jframe_set_size(a.frame, 76, 20);
    jframe_set_location_relative_to(a.frame, NULL);
    jframe_set_visible(a.frame, true);
    return nswing_main_loop();
}
