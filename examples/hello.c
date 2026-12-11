/* Minimal example: the Swing "Hello World" in a terminal.
 *
 * Java equivalent:
 *   JFrame f = new JFrame("Hello NcurSwing");
 *   JLabel l = new JLabel("You clicked 0 times", SwingConstants.CENTER);
 *   JButton b = new JButton("Click me");
 *   b.addActionListener(e -> ...);
 *   f.add(l, BorderLayout.CENTER); f.add(buttonPanel, BorderLayout.SOUTH);
 *   f.setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
 *   f.setSize(44, 9); f.setLocationRelativeTo(null); f.setVisible(true);
 */
#include <stdio.h>
#include <nswing.h>

static int clicks = 0;

static void on_click(ActionEvent *e, void *data) {
    JLabel *label = data;
    char buf[64];
    clicks++;
    if (clicks == 1) {
        snprintf(buf, sizeof buf, "You clicked %d time", clicks);
    } else {
        snprintf(buf, sizeof buf, "You clicked %d times", clicks);
    }
    jlabel_set_text(label, buf);
}

static void on_exit(ActionEvent *e, void *data) {
    nswing_exit(0);
}

int main(void) {
    JFrame *frame = jframe_new("Hello NcurSwing");
    jframe_set_default_close_operation(frame, JFrame_EXIT_ON_CLOSE);

    JLabel *label = jlabel_new_align("You clicked 0 times", SwingConstants_CENTER);
    jframe_add_with_constraints(frame, label, BorderLayout_CENTER);

    JPanel *buttons = jpanel_new(); /* centered FlowLayout */
    JButton *click = jbutton_new("Click me");
    jbutton_set_mnemonic(click, 'C'); /* Alt+C */
    jbutton_add_action_listener(click, on_click, label);
    JButton *quit = jbutton_new("Exit");
    jbutton_set_mnemonic(quit, 'x');
    jbutton_add_action_listener(quit, on_exit, NULL);
    jcontainer_add(buttons, click);
    jcontainer_add(buttons, quit);
    jframe_add_with_constraints(frame, buttons, BorderLayout_SOUTH);

    jframe_set_size(frame, 44, 9);
    jframe_set_location_relative_to(frame, NULL);
    jframe_set_visible(frame, true);
    return nswing_main_loop();
}
