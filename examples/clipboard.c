/* Clipboard (new in 0.4.0).
 *  - Copy (Ctrl+C / Ctrl+X) also reaches the system clipboard through the terminal
 *    (OSC 52): paste it in any other program, even when the app runs over ssh.
 *  - Paste from the desktop with your terminal's paste (Ctrl+Shift+V, middle click,
 *    Cmd+V...). The text arrives as ONE edit: Ctrl+Z removes all of it, and the
 *    line breaks inside it never "press" the default button.
 *  - clipboard_set_contents / clipboard_get_contents from code. */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <nswing.h>

typedef struct {
    JTextArea *text;
    JTextArea *view;
    JCheckBox *osc;
} App;

static void refresh_view(App *a) {
    jtextarea_set_text(a->view, clipboard_get_contents());
}
static void on_tick(ActionEvent *e, void *d) {
    App *a = d;
    if (strcmp(jtextarea_get_text(a->view), clipboard_get_contents()) != 0) {
        refresh_view(a);
    }
}
static void on_copy_all(ActionEvent *e, void *d) {
    App *a = d;
    jtextcomponent_select_all(a->text);
    jtextcomponent_copy(a->text);
    refresh_view(a);
}
static void on_now(ActionEvent *e, void *d) {
    char buf[64];
    time_t t = time(NULL);
    struct tm tm;
    localtime_r(&t, &tm);
    strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tm);
    clipboard_set_contents(buf); /* also sent to the system clipboard */
    refresh_view(d);
}
static void on_osc(ItemEvent *e, void *d) {
    App *a = d;
    clipboard_set_system_enabled(jcheckbox_is_selected(a->osc));
}
static void on_ok(ActionEvent *e, void *d) {
    joptionpane_show_message_dialog(
        NULL,
        "The default button was pressed.\n(Enter inside a paste never does this.)",
        "OK",
        JOptionPane_INFORMATION_MESSAGE);
}

int main(void) {
    static App a;
    a.text = jtextarea_new_text(
        "Select some text and press Ctrl+C,\nthen paste it in another program.\n\n"
        "Or paste something here with your terminal (Ctrl+Shift+V)\n"
        "and undo it with a single Ctrl+Z.\n",
        10,
        50);
    a.view = jtextarea_new(10, 30);
    jtextcomponent_set_editable(a.view, false);
    jtextarea_set_line_wrap(a.view, true);
    a.osc = jcheckbox_new_selected("Copy to the system clipboard (OSC 52)",
                                   clipboard_is_system_enabled());
    jcheckbox_add_item_listener(a.osc, on_osc, &a);

    JScrollPane *s1 = jscrollpane_new(a.text);
    JScrollPane *s2 = jscrollpane_new(a.view);
    jcomponent_set_border(s1, borderfactory_create_titled_border("Your text"));
    jcomponent_set_border(s2, borderfactory_create_titled_border("clipboard_get_contents()"));
    JSplitPane *split = jsplitpane_new(JSplitPane_HORIZONTAL_SPLIT, s1, s2);
    jsplitpane_set_resize_weight(split, 0.6);

    JButton *all = jbutton_new("Copy all");
    JButton *now = jbutton_new("Copy the date");
    JButton *ok = jbutton_new("OK (default)");
    jbutton_add_action_listener(all, on_copy_all, &a);
    jbutton_add_action_listener(now, on_now, &a);
    jbutton_add_action_listener(ok, on_ok, &a);
    JPanel *south = jpanel_new_layout(flowlayout_new_align(FlowLayout_LEFT));
    jcontainer_add(south, a.osc);
    jcontainer_add(south, all);
    jcontainer_add(south, now);
    jcontainer_add(south, ok);

    JFrame *f = jframe_new("Clipboard: OSC 52 + bracketed paste (0.4.0)");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);
    jframe_add_with_constraints(f, split, BorderLayout_CENTER);
    jframe_add_with_constraints(f, south, BorderLayout_SOUTH);
    jframe_set_default_button(f, ok);
    jframe_set_size(f, 96, 18);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    Timer *timer = timer_new(500, on_tick, &a);
    timer_start(timer);
    int exit_code = nswing_main_loop();
    timer_free(timer); /* timers belong to the program, not to the window */
    return exit_code;
}
