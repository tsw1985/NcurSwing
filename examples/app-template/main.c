/* Starting point for a new NcurSwing application.
 * Build: make   (needs the library installed: see Makefile) */
#include <nswing.h>

static void on_click(ActionEvent *e, void *data) {
    jlabel_set_text(data, "Hello from my new app!");
}

int main(void) {
    JFrame *frame = jframe_new("My app - NcurSwing " NSWING_VERSION);
    jframe_set_default_close_operation(frame, JFrame_EXIT_ON_CLOSE);

    JLabel *label = jlabel_new_align("Press the button (Ctrl+Q quits)", SwingConstants_CENTER);
    JButton *button = jbutton_new("OK");
    jbutton_add_action_listener(button, on_click, label);

    JPanel *south = jpanel_new();
    jcontainer_add(south, button);

    jframe_add_with_constraints(frame, label, BorderLayout_CENTER);
    jframe_add_with_constraints(frame, south, BorderLayout_SOUTH);
    jframe_set_size(frame, 44, 8);
    jframe_set_location_relative_to(frame, NULL);
    jframe_set_visible(frame, true);
    return nswing_main_loop();
}
