/* JScrollPane with a large view (a panel holding 200 buttons in a grid),
 * scroll bar policies, and a standalone JScrollBar with an AdjustmentListener. */
#include <stdio.h>
#include <nswing.h>

typedef struct {
    JLabel *info;
    JScrollBar *sb;
    JProgressBar *pb;
} App;

static void on_button(ActionEvent *e, void *d) {
    App *a = d;
    char buf[100];
    snprintf(buf,
             sizeof buf,
             "Pressed: %s  (Tab moves focus and the view scrolls by itself)",
             e->action_command);
    jlabel_set_text(a->info, buf);
}
static void on_adj(AdjustmentEvent *e, void *d) {
    App *a = d;
    jprogressbar_set_value(a->pb, e->value);
}

int main(void) {
    static App a;
    JFrame *f = jframe_new("JScrollPane and JScrollBar");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);

    JPanel *big = jpanel_new_layout(gridlayout_new_gaps(40, 5, 1, 0));
    for (int i = 0; i < 200; i++) {
        char t[32];
        snprintf(t, sizeof t, "Button %03d", i + 1);
        JButton *b = jbutton_new(t);
        jbutton_add_action_listener(b, on_button, &a);
        jcontainer_add(big, b);
    }
    JScrollPane *sp = jscrollpane_new(big);
    jscrollpane_set_horizontal_scroll_bar_policy(sp,
                                                 ScrollPaneConstants_HORIZONTAL_SCROLLBAR_ALWAYS);
    jcomponent_set_border(
        sp,
        borderfactory_create_titled_border("200 buttons: wheel, PgUp/PgDn, drag the bar"));
    jframe_add_with_constraints(f, sp, BorderLayout_CENTER);

    JPanel *south = jpanel_new_layout(borderlayout_new());
    a.sb = jscrollbar_new(SwingConstants_HORIZONTAL, 30, 10, 0, 110);
    jscrollbar_add_adjustment_listener(a.sb, on_adj, &a);
    a.pb = jprogressbar_new(0, 100);
    jprogressbar_set_value(a.pb, 30);
    jprogressbar_set_string_painted(a.pb, true);
    JPanel *standalone = jpanel_new_layout(gridlayout_new_gaps(2, 1, 0, 0));
    jcomponent_set_border(
        standalone,
        borderfactory_create_titled_border("Standalone JScrollBar → AdjustmentListener"));
    jcontainer_add(standalone, a.sb);
    jcontainer_add(standalone, a.pb);
    jcontainer_add_with_constraints(south, standalone, BorderLayout_CENTER);
    a.info = jlabel_new(" ");
    jcontainer_add_with_constraints(south, a.info, BorderLayout_SOUTH);
    jframe_add_with_constraints(f, south, BorderLayout_SOUTH);

    jframe_set_size(f, 70, 22);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    return nswing_main_loop();
}
