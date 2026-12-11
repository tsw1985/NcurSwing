/* Choosing dates: a JCalendar on the screen, two JDateChoosers (an order date and a
 * delivery date that cannot be before it) and the calendar dialog.
 *
 * Everything works without a mouse:
 *   calendar: arrows (day / week), PgUp/PgDn (month), Home/End (year), T (today), Enter
 *   date field: type the date, or F4 / Alt+Down to open the calendar
 *   Tab / Shift+Tab move between the fields, Ctrl+Q quits. */
#include <nswing.h>
#include <stdio.h>
#include <time.h>

typedef struct {
    JCalendar *calendar;
    JDateChooser *order_date;
    JDateChooser *delivery_date;
    JLabel *status;
} App;

/* "Monday 2 March 2026" (in the language of the system) */
static void describe(time_t date, char *text, size_t size) {
    struct tm parts;
    localtime_r(&date, &parts);
    strftime(text, size, "%A %d %B %Y", &parts);
}

static void on_calendar_chosen(ActionEvent *e, void *data) {
    (void)e;
    App *app = data;
    char day[64];
    describe(jcalendar_get_date(app->calendar), day, sizeof day);
    char text[128];
    snprintf(text, sizeof text, " Calendar: %s", day);
    jlabel_set_text(app->status, text);
}

/* the delivery cannot be before the order */
static void on_order_changed(ChangeEvent *e, void *data) {
    (void)e;
    App *app = data;
    jdatechooser_set_min_date(app->delivery_date, jdatechooser_get_date(app->order_date));
}

static void on_delivery_changed(ChangeEvent *e, void *data) {
    (void)e;
    App *app = data;
    double seconds =
        difftime(jdatechooser_get_date(app->delivery_date), jdatechooser_get_date(app->order_date));
    long days = (long)(seconds / 86400 + 0.5);
    char text[128];
    snprintf(text, sizeof text, " Delivery in %ld day(s)", days);
    jlabel_set_text(app->status, text);
}

static void on_pick(ActionEvent *e, void *data) {
    App *app = data;
    time_t chosen = jdatechooser_show_dialog(e->source, "Holiday", 0);
    if (chosen == (time_t)-1) {
        jlabel_set_text(app->status, " Cancelled");
        return;
    }
    char day[64];
    describe(chosen, day, sizeof day);
    char text[128];
    snprintf(text, sizeof text, " Holiday: %s", day);
    jlabel_set_text(app->status, text);
}

int main(void) {
    static App app;
    JFrame *frame = jframe_new("Dates");
    jframe_set_default_close_operation(frame, JFrame_EXIT_ON_CLOSE);

    app.calendar = jcalendar_new(0);
    jcalendar_add_action_listener(app.calendar, on_calendar_chosen, &app);
    JPanel *left = jpanel_new();
    jcomponent_set_border(left, borderfactory_create_titled_border("Calendar"));
    jcontainer_add(left, app.calendar);

    app.order_date = jdatechooser_new(0);
    jdatechooser_set_date_format(app.order_date, "%d/%m/%Y"); /* as usual in Spain */
    app.delivery_date = jdatechooser_new(0);
    jdatechooser_set_date_format(app.delivery_date, "%d/%m/%Y");
    jdatechooser_add_change_listener(app.order_date, on_order_changed, &app);
    jdatechooser_add_change_listener(app.delivery_date, on_delivery_changed, &app);
    jdatechooser_set_min_date(app.delivery_date, jdatechooser_get_date(app.order_date));

    JPanel *form = jpanel_new_layout(gridlayout_new_gaps(0, 2, 1, 1));
    jcomponent_set_border(form, borderfactory_create_titled_border("Order"));
    jcontainer_add(form, jlabel_new("Ordered on:"));
    jcontainer_add(form, app.order_date);
    jcontainer_add(form, jlabel_new("Delivery on:"));
    jcontainer_add(form, app.delivery_date);
    JButton *pick = jbutton_new("Pick a holiday...");
    jbutton_set_mnemonic(pick, 'P');
    jbutton_add_action_listener(pick, on_pick, &app);
    jcontainer_add(form, jlabel_new(""));
    jcontainer_add(form, pick);

    app.status = jlabel_new(" Enter on a day of the calendar, or F4 in a date field");
    jframe_add_with_constraints(frame, left, BorderLayout_WEST);
    jframe_add_with_constraints(frame, form, BorderLayout_CENTER);
    jframe_add_with_constraints(frame, app.status, BorderLayout_SOUTH);
    jframe_set_size(frame, 70, 16);
    jframe_set_location_relative_to(frame, NULL);
    jframe_set_visible(frame, true);
    return nswing_main_loop();
}
