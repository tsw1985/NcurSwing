/* JOptionPane (message, confirm, input, list, custom options),
 * a custom modal JDialog, a modeless JDialog, and JColorChooser. */
#include <stdio.h>
#include <stdlib.h>
#include <nswing.h>

typedef struct {
    JFrame *frame;
    JLabel *res;
    JDialog *modeless;
    JTextField *ml_field;
} App;

static void res(App *a, const char *fmt, const char *s) {
    char b[300];
    snprintf(b, sizeof b, fmt, s);
    jlabel_set_text(a->res, b);
}

static void d_info(ActionEvent *e, void *d) {
    joptionpane_show_message_dialog(((App *)d)->frame,
                                    "Operation completed successfully.\n42 records were processed.",
                                    "Information",
                                    JOptionPane_INFORMATION_MESSAGE);
    res(d, "%s", "Information message closed");
}
static void d_warning(ActionEvent *e, void *d) {
    joptionpane_show_message_dialog(((App *)d)->frame,
                                    "The disk is almost full (95%).",
                                    "Warning",
                                    JOptionPane_WARNING_MESSAGE);
    res(d, "%s", "Warning closed");
}
static void d_error(ActionEvent *e, void *d) {
    joptionpane_show_message_dialog(
        ((App *)d)->frame,
        "Could not connect to the server. This text is long on purpose, to check that "
        "JOptionPane wraps lines automatically without running off the screen.",
        "Error",
        JOptionPane_ERROR_MESSAGE);
    res(d, "%s", "Error closed");
}
static void d_confirm(ActionEvent *e, void *d) {
    int r = joptionpane_show_confirm_dialog(((App *)d)->frame,
                                            "Save changes before quitting?",
                                            "Confirm",
                                            JOptionPane_YES_NO_CANCEL_OPTION);
    const char *answer;
    if (r == JOptionPane_YES_OPTION) {
        answer = "Yes";
    } else if (r == JOptionPane_NO_OPTION) {
        answer = "No";
    } else if (r == JOptionPane_CANCEL_OPTION) {
        answer = "Cancel";
    } else {
        answer = "closed (Esc)";
    }
    res(d, "Confirm: %s", answer);
}
static void d_input(ActionEvent *e, void *d) {
    char *s =
        joptionpane_show_input_dialog(((App *)d)->frame, "What is your name?", "Input", "Ada");
    if (s) {
        res(d, "Hello, %s", s);
        free(s);
    } else {
        res(d, "%s", "Input cancelled");
    }
}
static void d_list(ActionEvent *e, void *d) {
    const char *op[] = {"C", "Java", "Python", "Rust", "Go"};
    int i = joptionpane_show_input_dialog_choices(((App *)d)->frame,
                                                  "Favorite language:",
                                                  "Choose",
                                                  op,
                                                  5,
                                                  0);
    if (i >= 0) {
        res(d, "Chosen: %s", op[i]);
    } else {
        res(d, "Chosen: %s", "(nothing)");
    }
}
static void d_options(ActionEvent *e, void *d) {
    const char *op[] = {"Retry", "Ignore", "Abort"};
    int i = joptionpane_show_option_dialog(((App *)d)->frame,
                                           "Read error on sector 7.",
                                           "Custom options",
                                           JOptionPane_DEFAULT_OPTION,
                                           JOptionPane_QUESTION_MESSAGE,
                                           op,
                                           3,
                                           0);
    if (i >= 0) {
        res(d, "Option: %s", op[i]);
    } else {
        res(d, "Option: %s", "(closed)");
    }
}
static void d_color(ActionEvent *e, void *d) {
    App *a = d;
    Color c = jcolorchooser_show_dialog(a->frame, "Text color", Color_BRIGHT_CYAN);
    if (c != Color_INHERIT) {
        jcomponent_set_foreground(a->res, c);
        res(a, "%s", "Color changed");
    } else {
        res(a, "%s", "Color cancelled");
    }
}

/* --- Custom modal JDialog: a small login form --- */
typedef struct {
    JDialog *dlg;
    JTextField *user;
    JPasswordField *pass;
    bool ok;
} Login;
static void login_ok(ActionEvent *e, void *d) {
    Login *l = d;
    l->ok = true;
    jframe_set_visible(l->dlg, false);
}
static void login_cancel(ActionEvent *e, void *d) {
    Login *l = d;
    jframe_set_visible(l->dlg, false);
}
static void d_login(ActionEvent *e, void *d) {
    App *a = d;
    Login l = {0};
    l.dlg = jdialog_new(a->frame, "Sign in", true);
    l.user = jtextfield_new(18);
    l.pass = jpasswordfield_new(18);
    JPanel *form = jpanel_new_layout(gridlayout_new_gaps(2, 2, 1, 1));
    jcomponent_set_border(form, borderfactory_create_empty_border(1, 1, 1, 1));
    jcontainer_add(form, jlabel_new_align("User:", SwingConstants_RIGHT));
    jcontainer_add(form, l.user);
    jcontainer_add(form, jlabel_new_align("Password:", SwingConstants_RIGHT));
    jcontainer_add(form, l.pass);
    JPanel *btn = jpanel_new();
    JButton *ok = jbutton_new("Sign in");
    JButton *ca = jbutton_new("Cancel");
    jbutton_add_action_listener(ok, login_ok, &l);
    jbutton_add_action_listener(ca, login_cancel, &l);
    jcontainer_add(btn, ok);
    jcontainer_add(btn, ca);
    jdialog_add_with_constraints(l.dlg, form, BorderLayout_CENTER);
    jdialog_add_with_constraints(l.dlg, btn, BorderLayout_SOUTH);
    jdialog_set_default_button(l.dlg, ok);
    jdialog_set_default_close_operation(l.dlg, JFrame_HIDE_ON_CLOSE);
    jdialog_pack(l.dlg);
    jdialog_set_location_relative_to(l.dlg, a->frame);
    jdialog_set_visible(l.dlg, true); /* blocks until hidden */
    if (l.ok) {
        res(a, "Signed in as \"%s\"", jtextfield_get_text(l.user));
    } else {
        res(a, "%s", "Login cancelled");
    }
    jdialog_dispose(l.dlg);
}

/* --- Modeless JDialog: the main window keeps working --- */
static void ml_apply(ActionEvent *e, void *d) {
    App *a = d;
    res(a, "From the modeless dialog: %s", jtextfield_get_text(a->ml_field));
}
static void d_modeless(ActionEvent *e, void *d) {
    App *a = d;
    if (!a->modeless) {
        a->modeless = jdialog_new(a->frame, "Tools (modeless)", false);
        a->ml_field = jtextfield_new_text("text", 16);
        JButton *b = jbutton_new("Apply");
        jbutton_add_action_listener(b, ml_apply, a);
        JPanel *p = jpanel_new();
        jcontainer_add(p, a->ml_field);
        jcontainer_add(p, b);
        jdialog_add(a->modeless, p);
        jdialog_add_with_constraints(a->modeless,
                                     jlabel_new(" Click the window behind to switch"),
                                     BorderLayout_SOUTH);
        jdialog_set_default_close_operation(a->modeless, JFrame_HIDE_ON_CLOSE);
        jdialog_pack(a->modeless);
        jframe_set_location(a->modeless, 2, 2);
    }
    jdialog_set_visible(a->modeless, true);
}

int main(void) {
    static App a;
    a.frame = jframe_new("Dialogs: JOptionPane, JDialog, JColorChooser");
    jframe_set_default_close_operation(a.frame, JFrame_EXIT_ON_CLOSE);
    struct {
        const char *t;
        ActionListener fn;
    } bs[] = {
        {"Information", d_info},
        {"Warning", d_warning},
        {"Error", d_error},
        {"Confirm", d_confirm},
        {"Text input", d_input},
        {"Choose from list", d_list},
        {"Custom options", d_options},
        {"JColorChooser", d_color},
        {"Modal JDialog (login)", d_login},
        {"Modeless JDialog", d_modeless},
    };
    JPanel *grid = jpanel_new_layout(gridlayout_new_gaps(5, 2, 2, 1));
    jcomponent_set_border(
        grid,
        borderfactory_create_titled_border("Press a button (Tab and arrows to move)"));
    for (int i = 0; i < 10; i++) {
        JButton *b = jbutton_new(bs[i].t);
        jbutton_add_action_listener(b, bs[i].fn, &a);
        jcontainer_add(grid, b);
    }
    jframe_add_with_constraints(a.frame, grid, BorderLayout_CENTER);
    a.res = jlabel_new_align("Result: -", SwingConstants_CENTER);
    jframe_add_with_constraints(a.frame, a.res, BorderLayout_SOUTH);
    jframe_pack(a.frame);
    jframe_set_location_relative_to(a.frame, NULL);
    jframe_set_visible(a.frame, true);
    return nswing_main_loop();
}
