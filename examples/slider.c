/* JSlider: horizontal with ticks and labels, vertical, and "snap to ticks".
 * One ChangeListener reports all sliders and drives a progress bar. */
#include <stdio.h>
#include <nswing.h>

typedef struct {
    JSlider *vol;
    JSlider *temp;
    JSlider *snap;
    JSlider *vert;
    JLabel *info;
    JProgressBar *level;
} App;

static void on_change(ChangeEvent *e, void *d) {
    App *a = d;
    char buf[200];
    const char *dragging = "";
    if (jslider_get_value_is_adjusting(a->vol)) {
        dragging = " (dragging)";
    }
    snprintf(buf,
             sizeof buf,
             "Volume %d%%%s · Temperature %d °C · Step 25: %d · Vertical %d",
             jslider_get_value(a->vol),
             dragging,
             jslider_get_value(a->temp),
             jslider_get_value(a->snap),
             jslider_get_value(a->vert));
    jlabel_set_text(a->info, buf);
    jprogressbar_set_value(a->level, jslider_get_value(a->vol));
}

static JPanel *titled(const char *t, void *c) {
    JPanel *p = jpanel_new_layout(borderlayout_new());
    jcomponent_set_border(p, borderfactory_create_titled_border(t));
    jcontainer_add_with_constraints(p, c, BorderLayout_CENTER);
    return p;
}

int main(void) {
    static App a;
    JFrame *f = jframe_new("JSlider");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);

    a.vol = jslider_new(0, 100, 40);
    jslider_set_major_tick_spacing(a.vol, 25);
    jslider_set_minor_tick_spacing(a.vol, 5);
    jslider_set_paint_ticks(a.vol, true);
    jslider_set_paint_labels(a.vol, true);

    a.temp = jslider_new(-20, 45, 21);
    jslider_set_major_tick_spacing(a.temp, 10);
    jslider_set_paint_labels(a.temp, true);

    a.snap = jslider_new(0, 100, 50);
    jslider_set_major_tick_spacing(a.snap, 25);
    jslider_set_paint_ticks(a.snap, true);
    jslider_set_paint_labels(a.snap, true);
    jslider_set_snap_to_ticks(a.snap, true);

    a.vert = jslider_new_orientation(SwingConstants_VERTICAL, 0, 10, 3);
    jslider_set_major_tick_spacing(a.vert, 5);
    jslider_set_paint_ticks(a.vert, true);
    jslider_set_paint_labels(a.vert, true);
    jslider_set_inverted(a.vert, false);

    a.level = jprogressbar_new(0, 100);
    jprogressbar_set_string_painted(a.level, true);

    JPanel *col = jpanel_new();
    jcontainer_set_layout(col, boxlayout_new(col, BoxLayout_Y_AXIS));
    jcontainer_add(col, titled("Volume (ticks every 5, labels every 25)", a.vol));
    jcontainer_add(col, titled("Temperature (-20..45)", a.temp));
    jcontainer_add(col, titled("Snap to ticks", a.snap));
    jcontainer_add(col, titled("Bar linked to the volume", a.level));
    jframe_add_with_constraints(f, col, BorderLayout_CENTER);
    jframe_add_with_constraints(f, titled("Vert.", a.vert), BorderLayout_EAST);

    a.info = jlabel_new(" ");
    jframe_add_with_constraints(f, a.info, BorderLayout_SOUTH);
    jslider_add_change_listener(a.vol, on_change, &a);
    jslider_add_change_listener(a.temp, on_change, &a);
    jslider_add_change_listener(a.snap, on_change, &a);
    jslider_add_change_listener(a.vert, on_change, &a);
    on_change(NULL, &a);

    jframe_set_size(f, 78, 22);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    return nswing_main_loop();
}
