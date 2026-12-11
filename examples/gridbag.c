/* GridBagLayout: Swing's most flexible layout. A form with right-aligned
 * labels, fields that stretch (weightx), a text area spanning several rows and
 * columns (gridwidth/gridheight + weighty) and buttons at the bottom. */
#include <stdio.h>
#include <nswing.h>

static GridBagConstraints
gbc(int x, int y, int w, int h, double wx, double wy, int fill, int anchor) {
    GridBagConstraints c = gridbagconstraints_default();
    c.gridx = x;
    c.gridy = y;
    c.gridwidth = w;
    c.gridheight = h;
    c.weightx = wx;
    c.weighty = wy;
    c.fill = fill;
    c.anchor = anchor;
    c.insets = insets_make(0, 1, 0, 1);
    return c;
}
static void on_submit(ActionEvent *e, void *d) {
    joptionpane_show_message_dialog(d,
                                    "Form submitted.",
                                    "GridBagLayout",
                                    JOptionPane_INFORMATION_MESSAGE);
}
static void on_quit(ActionEvent *e, void *d) {
    nswing_exit(0);
}

int main(void) {
    JFrame *f = jframe_new("GridBagLayout (resize the terminal to watch it adapt)");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);
    JPanel *p = jpanel_new_layout(gridbaglayout_new());
    jcomponent_set_border(p, borderfactory_create_empty_border(1, 1, 0, 1));
    GridBagConstraints c;
    const int H = GridBagConstraints_HORIZONTAL;
    const int B = GridBagConstraints_BOTH;
    const int N = GridBagConstraints_NONE;
    const int E = GridBagConstraints_EAST;
    const int W = GridBagConstraints_WEST;
    const int NE = GridBagConstraints_NORTHEAST;

    c = gbc(0, 0, 1, 1, 0, 0, N, E);
    jcontainer_add_with_constraints(p, jlabel_new("First name:"), &c);
    c = gbc(1, 0, 1, 1, 1, 0, H, W);
    jcontainer_add_with_constraints(p, jtextfield_new(15), &c);
    c = gbc(2, 0, 1, 1, 0, 0, N, E);
    jcontainer_add_with_constraints(p, jlabel_new("Last name:"), &c);
    c = gbc(3, 0, 1, 1, 1, 0, H, W);
    jcontainer_add_with_constraints(p, jtextfield_new(15), &c);

    c = gbc(0, 1, 1, 1, 0, 0, N, E);
    jcontainer_add_with_constraints(p, jlabel_new("Email:"), &c);
    c = gbc(1, 1, 3, 1, 1, 0, H, W);
    jcontainer_add_with_constraints(p, jtextfield_new(20), &c); /* spans 3 columns */

    c = gbc(0, 2, 1, 1, 0, 0, N, E);
    jcontainer_add_with_constraints(p, jlabel_new("Country:"), &c);
    const char *countries[] = {"Spain", "Mexico", "Argentina", "Chile", "Peru"};
    c = gbc(1, 2, 1, 1, 0, 0, N, W);
    jcontainer_add_with_constraints(p,
                                    jcombobox_new_items(countries, 5),
                                    &c); /* no fill: natural size */
    c = gbc(2, 2, 1, 1, 0, 0, N, E);
    jcontainer_add_with_constraints(p, jlabel_new("ZIP:"), &c);
    c = gbc(3, 2, 1, 1, 0, 0, N, W);
    jcontainer_add_with_constraints(p, jformattedtextfield_new_mask("#####"), &c);

    c = gbc(0, 3, 1, 1, 0, 0, N, NE);
    jcontainer_add_with_constraints(p, jlabel_new("Comments:"), &c);
    c = gbc(1, 3, 3, 1, 1, 1, B, W);
    c.insets.top = 1; /* grows on both axes */
    jcontainer_add_with_constraints(
        p,
        jscrollpane_new(jtextarea_new_text(
            "This area grows with the window (weightx = weighty = 1, fill = BOTH).",
            4,
            30)),
        &c);

    c = gbc(1, 4, 3, 1, 0, 0, N, W);
    c.insets.top = 1;
    jcontainer_add_with_constraints(p, jcheckbox_new("I accept the terms"), &c);

    JPanel *btns = jpanel_new_layout(flowlayout_new_full(FlowLayout_RIGHT, 2, 0));
    JButton *ok = jbutton_new("Submit");
    JButton *quit = jbutton_new("Quit");
    jbutton_add_action_listener(ok, on_submit, f);
    jbutton_add_action_listener(quit, on_quit, NULL);
    jcontainer_add(btns, ok);
    jcontainer_add(btns, quit);
    c = gridbagconstraints_default();
    c.gridy = 5;
    c.gridwidth = GridBagConstraints_REMAINDER;
    c.fill = H;
    c.insets.top = 1; /* REMAINDER: up to the end */
    jcontainer_add_with_constraints(p, btns, &c);

    jframe_add(f, p);
    jframe_set_size(f, 70, 18);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    return nswing_main_loop();
}
