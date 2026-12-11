/* JDesktopPane + JInternalFrame: windows inside the window (MDI).
 * Drag the title to move, the ◢ corner to resize, [□] maximizes, [×] closes.
 * Keyboard: Ctrl+F6 next window, Ctrl+F4 close, Ctrl+F10 maximize. */
#include <stdio.h>
#include <string.h>
#include <nswing.h>

typedef struct {
    JFrame *frame;
    JDesktopPane *desk;
    int n;
} App;

static void new_note(App *a) {
    char t[32];
    a->n++;
    snprintf(t, sizeof t, "Note %d", a->n);
    JInternalFrame *f = jinternalframe_new(t, true, true, true);
    JTextArea *area = jtextarea_new_text("Type here...", 6, 28);
    jinternalframe_add_with_constraints(f, jscrollpane_new(area), BorderLayout_CENTER);
    jinternalframe_pack(f);
    jcomponent_set_location(f, 2 + (a->n * 4) % 30, 1 + (a->n * 2) % 10);
    jcontainer_add(a->desk, f);
    jinternalframe_set_selected(f, true);
}
static void on_new(ActionEvent *e, void *d) {
    new_note(d);
}

static void calc_click(ActionEvent *e, void *d) {
    JTextField *display = d;
    char buf[64];
    const char *c = e->action_command;
    const char *t = jtextfield_get_text(display);
    if (c[0] == 'C') {
        jtextfield_set_text(display, "");
        return;
    }
    if (c[0] == '=') {
        double x = 0;
        double y = 0;
        char op = 0;
        if (sscanf(t, "%lf %c %lf", &x, &op, &y) == 3) {
            double r;
            if (op == '+') {
                r = x + y;
            } else if (op == '-') {
                r = x - y;
            } else if (op == '*') {
                r = x * y;
            } else if (op == '/' && y != 0) {
                r = x / y;
            } else {
                r = 0;
            }
            snprintf(buf, sizeof buf, "%g", r);
            jtextfield_set_text(display, buf);
        }
        return;
    }
    bool op = strchr("+-*/", c[0]) != NULL;
    if (op) {
        snprintf(buf, sizeof buf, "%s %s ", t, c); /* spaces around the operator */
    } else {
        snprintf(buf, sizeof buf, "%s%s", t, c);
    }
    jtextfield_set_text(display, buf);
}
static void new_calc(App *a) {
    JInternalFrame *f = jinternalframe_new("Calculator", false, true, false);
    JTextField *display = jtextfield_new(18);
    jtextfield_set_editable(display, false);
    jinternalframe_add_with_constraints(f, display, BorderLayout_NORTH);
    JPanel *keys = jpanel_new_layout(gridlayout_new_gaps(4, 4, 0, 0));
    const char *k[] =
        {"7", "8", "9", "/", "4", "5", "6", "*", "1", "2", "3", "-", "C", "0", "=", "+"};
    for (int i = 0; i < 16; i++) {
        JButton *b = jbutton_new(k[i]);
        jbutton_add_action_listener(b, calc_click, display);
        jcontainer_add(keys, b);
    }
    jinternalframe_add_with_constraints(f, keys, BorderLayout_CENTER);
    jinternalframe_pack(f);
    jcomponent_set_location(f, 44, 2);
    jcontainer_add(a->desk, f);
}
static void on_calc(ActionEvent *e, void *d) {
    new_calc(d);
}
static void on_info(ActionEvent *e, void *d) {
    App *a = d;
    char buf[200];
    JInternalFrame *s = jdesktoppane_get_selected_frame(a->desk);
    const char *selected = "none";
    if (s != NULL) {
        selected = "yes";
    }
    snprintf(buf,
             sizeof buf,
             "There are %d internal frames.\nSelected: %s",
             jdesktoppane_get_frame_count(a->desk),
             selected);
    joptionpane_show_message_dialog(a->frame, buf, "Windows", JOptionPane_INFORMATION_MESSAGE);
}

int main(void) {
    static App a;
    a.frame = jframe_new("JDesktopPane / JInternalFrame");
    jframe_set_default_close_operation(a.frame, JFrame_EXIT_ON_CLOSE);

    JMenuBar *bar = jmenubar_new();
    JMenu *m = jmenu_new("Window");
    jmenuitem_set_mnemonic(m, 'W');
    JMenuItem *i;
    i = jmenuitem_new_mnemonic("New note", 'N');
    jmenuitem_set_accelerator(i, keystroke_parse("ctrl N"));
    jmenuitem_add_action_listener(i, on_new, &a);
    jmenu_add(m, i);
    i = jmenuitem_new_mnemonic("Calculator", 'C');
    jmenuitem_set_accelerator(i, keystroke_parse("ctrl K"));
    jmenuitem_add_action_listener(i, on_calc, &a);
    jmenu_add(m, i);
    jmenu_add_separator(m);
    i = jmenuitem_new_mnemonic("Information", 'I');
    jmenuitem_add_action_listener(i, on_info, &a);
    jmenu_add(m, i);
    jmenubar_add(bar, m);
    jframe_set_jmenu_bar(a.frame, bar);

    a.desk = jdesktoppane_new();
    jframe_add_with_constraints(a.frame, a.desk, BorderLayout_CENTER);
    JLabel *help = jlabel_new(
        " Ctrl+N note · Ctrl+K calculator · Ctrl+F6 next · Ctrl+F4 close · Ctrl+F10 maximize");
    jframe_add_with_constraints(a.frame, help, BorderLayout_SOUTH);

    new_note(&a);
    new_note(&a);
    new_calc(&a);

    jframe_set_size(a.frame, 80, 24);
    jframe_set_extended_state(a.frame, JFrame_MAXIMIZED_BOTH);
    jframe_set_visible(a.frame, true);
    return nswing_main_loop();
}
