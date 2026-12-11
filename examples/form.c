/* Sign-up form: GridLayout, BorderLayout, FlowLayout, TitledBorder,
 * JTextField, JPasswordField, JCheckBox, JRadioButton + ButtonGroup,
 * mnemonics (Alt+letter), JLabel.setLabelFor and the default button (Enter). */
#include <stdio.h>
#include <string.h>
#include <nswing.h>

typedef struct {
    JTextField *name;
    JTextField *email;
    JPasswordField *password;
    JRadioButton *beginner;
    JRadioButton *intermediate;
    JRadioButton *expert;
    ButtonGroup *level;
    JCheckBox *newsletter;
    JCheckBox *terms;
    JButton *ok;
    JLabel *status;
} Form;

static void on_ok(ActionEvent *e, void *data) {
    Form *f = data;
    char buf[256];
    if (!*jtextfield_get_text(f->name)) {
        jlabel_set_text(f->status, "✗ The name is required");
        jcomponent_set_foreground(f->status, Color_BRIGHT_RED);
        jcomponent_request_focus(f->name);
        return;
    }
    if (!jcheckbox_is_selected(f->terms)) {
        jlabel_set_text(f->status, "✗ You must accept the terms");
        jcomponent_set_foreground(f->status, Color_BRIGHT_RED);
        return;
    }
    AbstractButton *s = buttongroup_get_selection(f->level);
    const char *level = "no level";
    if (s != NULL) {
        level = abstractbutton_get_text(s);
    }
    const char *newsletter = "";
    if (jcheckbox_is_selected(f->newsletter)) {
        newsletter = " +newsletter";
    }
    snprintf(buf,
             sizeof buf,
             "✓ Signed up: %s <%s> (%s)%s, %zu-character password",
             jtextfield_get_text(f->name),
             jtextfield_get_text(f->email),
             level,
             newsletter,
             strlen(jpasswordfield_get_password(f->password)));
    jlabel_set_text(f->status, buf);
    jcomponent_set_foreground(f->status, Color_BRIGHT_GREEN);
}

static void on_clear(ActionEvent *e, void *data) {
    Form *f = data;
    jtextfield_set_text(f->name, "");
    jtextfield_set_text(f->email, "");
    jtextfield_set_text(f->password, "");
    buttongroup_clear_selection(f->level);
    jcheckbox_set_selected(f->newsletter, false);
    jcheckbox_set_selected(f->terms, false);
    jlabel_set_text(f->status, "Form cleared");
    jcomponent_set_foreground(f->status, Color_INHERIT);
    jcomponent_request_focus(f->name);
}

static void on_terms(ItemEvent *e, void *data) {
    Form *f = data;
    jcomponent_set_enabled(f->ok, e->state_change == ItemEvent_SELECTED);
}

static void on_exit(ActionEvent *e, void *data) {
    nswing_exit(0);
}

static JLabel *label_for(const char *text, wchar_t mnem, void *target) {
    JLabel *l = jlabel_new_align(text, SwingConstants_RIGHT);
    jlabel_set_displayed_mnemonic(l, mnem);
    jlabel_set_label_for(l, target);
    return l;
}

int main(void) {
    static Form f;
    JFrame *frame = jframe_new("Sign up");
    jframe_set_default_close_operation(frame, JFrame_EXIT_ON_CLOSE);

    /* --- Personal data: 3x2 GridLayout --- */
    f.name = jtextfield_new(24);
    f.email = jtextfield_new(24);
    f.password = jpasswordfield_new(24);
    JPanel *data = jpanel_new_layout(gridlayout_new_gaps(3, 2, 1, 0));
    jcomponent_set_border(data, borderfactory_create_titled_border("Personal data"));
    jcontainer_add(data, label_for("Name:", 'N', f.name));
    jcontainer_add(data, f.name);
    jcontainer_add(data, label_for("Email:", 'E', f.email));
    jcontainer_add(data, f.email);
    jcontainer_add(data, label_for("Password:", 'P', f.password));
    jcontainer_add(data, f.password);

    /* --- Level: JRadioButton + ButtonGroup in a FlowLayout --- */
    f.beginner = jradiobutton_new("Beginner");
    f.intermediate = jradiobutton_new("Intermediate");
    f.expert = jradiobutton_new("Expert");
    f.level = buttongroup_new();
    buttongroup_add(f.level, f.beginner);
    buttongroup_add(f.level, f.intermediate);
    buttongroup_add(f.level, f.expert);
    JPanel *level = jpanel_new_layout(flowlayout_new_full(FlowLayout_LEFT, 2, 0));
    jcomponent_set_border(level, borderfactory_create_titled_border("Experience"));
    jcontainer_add(level, f.beginner);
    jcontainer_add(level, f.intermediate);
    jcontainer_add(level, f.expert);

    /* --- Options: vertical BoxLayout --- */
    f.newsletter = jcheckbox_new_selected("Receive the newsletter", true);
    jcheckbox_set_mnemonic(f.newsletter, 'R');
    f.terms = jcheckbox_new("I accept the terms of use");
    jcheckbox_set_mnemonic(f.terms, 'A');
    jcheckbox_add_item_listener(f.terms, on_terms, &f);
    JPanel *options = jpanel_new();
    jcontainer_set_layout(options, boxlayout_new(options, BoxLayout_Y_AXIS));
    jcomponent_set_border(options, borderfactory_create_titled_border("Options"));
    jcontainer_add(options, f.newsletter);
    jcontainer_add(options, f.terms);

    /* --- Center: everything stacked with BoxLayout --- */
    JPanel *center = jpanel_new();
    jcontainer_set_layout(center, boxlayout_new(center, BoxLayout_Y_AXIS));
    jcontainer_add(center, data);
    jcontainer_add(center, level);
    jcontainer_add(center, options);
    jcontainer_add(center, box_create_vertical_glue());

    /* --- South: status + buttons --- */
    f.status = jlabel_new_align("Fill in the form and press Enter", SwingConstants_CENTER);
    f.ok = jbutton_new("OK");
    jbutton_add_action_listener(f.ok, on_ok, &f);
    jcomponent_set_enabled(f.ok, false);
    JButton *clear = jbutton_new("Clear");
    jbutton_set_mnemonic(clear, 'C');
    jbutton_add_action_listener(clear, on_clear, &f);
    JButton *quit = jbutton_new("Exit");
    jbutton_set_mnemonic(quit, 'x');
    jbutton_add_action_listener(quit, on_exit, NULL);
    JPanel *buttons = jpanel_new_layout(flowlayout_new_full(FlowLayout_RIGHT, 2, 0));
    jcontainer_add(buttons, f.ok);
    jcontainer_add(buttons, clear);
    jcontainer_add(buttons, quit);
    JPanel *south = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(south, jseparator_new(), BorderLayout_NORTH);
    jcontainer_add_with_constraints(south, f.status, BorderLayout_CENTER);
    jcontainer_add_with_constraints(south, buttons, BorderLayout_SOUTH);

    jframe_add_with_constraints(frame, center, BorderLayout_CENTER);
    jframe_add_with_constraints(frame, south, BorderLayout_SOUTH);
    jframe_set_default_button(frame, f.ok);

    jframe_pack(frame);
    jframe_set_location_relative_to(frame, NULL);
    jframe_set_visible(frame, true);
    int rc = nswing_main_loop();
    buttongroup_free(f.level);
    return rc;
}
