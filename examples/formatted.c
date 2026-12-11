/* JFormattedTextField: integer with a range, decimal, masks (phone, date,
 * license plate, hex color) and a custom validator (email). When focus leaves
 * the field the value is committed, or reverted if it is not valid. */
#include <stdio.h>
#include <string.h>
#include <nswing.h>

typedef struct {
    JFormattedTextField *age;
    JFormattedTextField *salary;
    JFormattedTextField *phone;
    JFormattedTextField *date;
    JFormattedTextField *plate;
    JFormattedTextField *hex;
    JFormattedTextField *email;
    JLabel *status;
} App;

static bool validate_email(const char *t, void *d) {
    const char *at = strchr(t, '@');
    return at && at != t && strchr(at, '.') && at[1] != '.' && t[strlen(t) - 1] != '.';
}

/* the text of the field, or "otherwise" when the field is not valid yet */
static const char *text_if_valid(JFormattedTextField *field, const char *otherwise) {
    if (jformattedtextfield_is_edit_valid(field)) {
        return jtextcomponent_get_text(field);
    }
    return otherwise;
}

static void on_check(ActionEvent *e, void *d) {
    App *a = d;
    char buf[400];
    snprintf(buf,
             sizeof buf,
             "age=%g salary=%.2f phone=%s date=%s plate=%s hex=%s email=%s",
             jformattedtextfield_get_value(a->age),
             jformattedtextfield_get_value(a->salary),
             text_if_valid(a->phone, "(incomplete)"),
             text_if_valid(a->date, "(incomplete)"),
             jtextcomponent_get_text(a->plate),
             jtextcomponent_get_text(a->hex),
             text_if_valid(a->email, "(invalid)"));
    jlabel_set_text(a->status, buf);
}

static void row(JPanel *p, const char *txt, const char *hint, wchar_t mn, void *c) {
    GridBagConstraints g = gridbagconstraints_default();
    g.anchor = GridBagConstraints_EAST;
    g.insets.right = 1;
    JLabel *l = jlabel_new(txt);
    jlabel_set_displayed_mnemonic(l, mn);
    jlabel_set_label_for(l, c);
    jcontainer_add_with_constraints(p, l, &g);
    g = gridbagconstraints_default();
    g.anchor = GridBagConstraints_WEST;
    jcontainer_add_with_constraints(p, c, &g);
    g.gridwidth = GridBagConstraints_REMAINDER;
    g.weightx = 1;
    g.insets.left = 2;
    JLabel *h = jlabel_new(hint);
    jcomponent_set_foreground(h, Color_GRAY);
    jcontainer_add_with_constraints(p, h, &g);
}

int main(void) {
    static App a;
    JFrame *f = jframe_new("JFormattedTextField");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);

    a.age = jformattedtextfield_new_number(FormattedTextField_INTEGER, 6);
    jformattedtextfield_set_range(a.age, 0, 120);
    jformattedtextfield_set_value(a.age, 30);
    a.salary = jformattedtextfield_new_number(FormattedTextField_DECIMAL, 12);
    jformattedtextfield_set_decimals(a.salary, 2);
    jformattedtextfield_set_value(a.salary, 1850.5);
    a.phone = jformattedtextfield_new_mask("(###) ###-####");
    a.date = jformattedtextfield_new_mask("##/##/####");
    a.plate = jformattedtextfield_new_mask("#### UUU");
    a.hex = jformattedtextfield_new_mask("HHHHHH");
    a.email = jformattedtextfield_new_validator(validate_email, NULL, 26);

    JPanel *form = jpanel_new_layout(gridbaglayout_new());
    jcomponent_set_border(form, borderfactory_create_titled_border("Formatted fields"));
    row(form, "Age:", "integer 0..120", 'A', a.age);
    row(form, "Salary:", "decimal, 2 digits", 'S', a.salary);
    row(form, "Phone:", "mask (###) ###-####", 'P', a.phone);
    row(form, "Date:", "mask ##/##/####", 'D', a.date);
    row(form, "Plate:", "4 digits + 3 letters (upper-cased)", 'l', a.plate);
    row(form, "Color #:", "hexadecimal (RRGGBB)", 'o', a.hex);
    row(form, "Email:", "custom validator (red when invalid)", 'E', a.email);
    jframe_add_with_constraints(f, form, BorderLayout_CENTER);

    JPanel *south = jpanel_new_layout(borderlayout_new());
    JButton *b = jbutton_new("Check");
    jbutton_set_mnemonic(b, 'C');
    jbutton_add_action_listener(b, on_check, &a);
    JPanel *bp = jpanel_new();
    jcontainer_add(bp, b);
    jcontainer_add_with_constraints(south, bp, BorderLayout_NORTH);
    a.status = jlabel_new(" ");
    jcontainer_add_with_constraints(south, a.status, BorderLayout_SOUTH);
    jframe_add_with_constraints(f, south, BorderLayout_SOUTH);
    jframe_set_default_button(f, b);

    jframe_set_size(f, 80, 17);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    return nswing_main_loop();
}
