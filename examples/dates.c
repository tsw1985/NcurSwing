/* SpinnerDateModel (new in 0.4.0). Put the caret on the field you want to change
 * (day, month, hour...) with Left/Right and press Up/Down, or use the mouse wheel.
 * You can also type a date and press Enter: invalid text is reverted.
 * The trip cannot end before it starts, and the whole trip must be in 2025-2027. */
#include <stdio.h>
#include <time.h>
#include <nswing.h>

typedef struct {
    JSpinner *start;
    JSpinner *end;
    JSpinner *time;
    JLabel *info;
} App;

static time_t date_of(int y, int m, int d) {
    struct tm tm = {
        .tm_year = y - 1900,
        .tm_mon = m - 1,
        .tm_mday = d,
        .tm_hour = 12,
        .tm_isdst = -1,
    };
    return mktime(&tm);
}

static void update(App *a) {
    time_t s = jspinner_get_date(a->start);
    time_t e = jspinner_get_date(a->end);
    if (e < s) {
        jspinner_set_date(a->end, s);
        e = s;
    } /* the end follows the start */
    char ws[32];
    char we[32];
    char t[16];
    char buf[200];
    struct tm tm;
    localtime_r(&s, &tm);
    strftime(ws, sizeof ws, "%A %d %B %Y", &tm);
    localtime_r(&e, &tm);
    strftime(we, sizeof we, "%A %d %B %Y", &tm);
    time_t tt = jspinner_get_date(a->time);
    localtime_r(&tt, &tm);
    strftime(t, sizeof t, "%H:%M", &tm);
    long days = (long)((e - s + 43200) / 86400);
    const char *plural = "s";
    if (days == 1) {
        plural = "";
    }
    snprintf(buf,
             sizeof buf,
             " From %s\n to   %s\n %ld night%s · departure at %s",
             ws,
             we,
             days,
             plural,
             t);
    jlabel_set_text(a->info, buf);
}
static void on_change(ChangeEvent *e, void *d) {
    update(d);
}

static void row(JPanel *p, int y, const char *label, void *c) {
    GridBagConstraints g = gridbagconstraints_default();
    g.gridx = 0;
    g.gridy = y;
    g.anchor = GridBagConstraints_EAST;
    g.insets = insets_make(0, 1, 0, 1);
    jcontainer_add_with_constraints(p, jlabel_new(label), &g);
    g.gridx = 1;
    g.anchor = GridBagConstraints_WEST;
    jcontainer_add_with_constraints(p, c, &g);
}

int main(void) {
    static App a;
    time_t min = date_of(2025, 1, 1);
    time_t max = date_of(2027, 12, 31);
    time_t now = time(NULL);
    if (now < min || now > max) {
        now = date_of(2026, 6, 15);
    }
    a.start = jspinner_new(spinnerdatemodel_new(now, min, max, Calendar_DAY_OF_MONTH));
    a.end = jspinner_new(spinnerdatemodel_new(now + 7 * 86400, min, max, Calendar_DAY_OF_MONTH));
    jspinner_set_date_format(a.end, "%d/%m/%Y");
    a.time = jspinner_new(spinnerdatemodel_new(now, 0, 0, Calendar_MINUTE));
    jspinner_set_date_format(a.time, "%H:%M");

    JPanel *form = jpanel_new_layout(gridbaglayout_new());
    jcomponent_set_border(form, borderfactory_create_titled_border("Trip"));
    row(form, 0, "Start (%Y-%m-%d):", a.start);
    row(form, 1, "End (%d/%m/%Y):", a.end);
    row(form, 2, "Departure (%H:%M):", a.time);
    a.info = jlabel_new("");
    for (JSpinner **s = (JSpinner *[]){a.start, a.end, a.time, NULL}; *s; s++) {
        jspinner_add_change_listener(*s, on_change, &a);
    }
    update(&a);

    JFrame *f = jframe_new("SpinnerDateModel (0.4.0)");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);
    jframe_add_with_constraints(
        f,
        jlabel_new(" ←/→ choose the field · ↑/↓ or the wheel change it · type a date + Enter"),
        BorderLayout_NORTH);
    jframe_add_with_constraints(f, form, BorderLayout_CENTER);
    jframe_add_with_constraints(f, a.info, BorderLayout_SOUTH);
    jframe_set_size(f, 80, 13);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    return nswing_main_loop();
}
