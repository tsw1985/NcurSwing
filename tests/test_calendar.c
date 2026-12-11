/* JCalendar and JDateChooser: keyboard (the main way), mouse, limits, the date field and
 * the calendar dialogs (answered by a modal handler). */
#include "check.h"
#include <string.h>
#include <time.h>

static int g_changes;
static int g_actions;

static void count_change(ChangeEvent *e, void *data) {
    (void)e;
    (void)data;
    g_changes++;
}

static void count_action(ActionEvent *e, void *data) {
    (void)e;
    (void)data;
    g_actions++;
}

/* "YYYY-MM-DD" of a date, for the checks */
static const char *ymd(time_t date) {
    static char text[32];
    struct tm parts;
    localtime_r(&date, &parts);
    strftime(text, sizeof text, "%Y-%m-%d", &parts);
    return text;
}

static void test_dates(void) {
    CHECK_STR(ymd(calendar_make_date(2026, 1, 31)), "2026-01-31");
    CHECK_STR(ymd(calendar_make_date(2026, 1, 32)), "2026-02-01"); /* normalized */
    CHECK_STR(ymd(calendar_make_date(2024, 2, 29)), "2024-02-29"); /* leap year */
    CHECK_STR(ymd(calendar_make_date(2026, 13, 1)), "2027-01-01");
}

static void test_calendar_keyboard(void) {
    JCalendar *calendar = jcalendar_new(calendar_make_date(2026, 1, 31));
    jcalendar_add_change_listener(calendar, count_change, NULL);
    jcalendar_add_action_listener(calendar, count_action, NULL);
    test_frame(calendar, 30, 12);
    jcomponent_request_focus(calendar);
    nswtest_flush();
    CHECK_SCREEN("January 2026");
    CHECK_SCREEN("Mo Tu We Th Fr Sa Su"); /* the week starts on Monday */
    CHECK_SCREEN("31");

    g_changes = 0;
    nswtest_press("RIGHT"); /* next day: another month */
    CHECK_STR(ymd(jcalendar_get_date(calendar)), "2026-02-01");
    CHECK_SCREEN("February 2026");
    nswtest_press("LEFT");
    nswtest_press("PAGE_DOWN"); /* January 31 + one month = the last day of February */
    CHECK_STR(ymd(jcalendar_get_date(calendar)), "2026-02-28");
    nswtest_press("PAGE_UP");
    CHECK_STR(ymd(jcalendar_get_date(calendar)), "2026-01-28");
    nswtest_press("DOWN"); /* one week */
    CHECK_STR(ymd(jcalendar_get_date(calendar)), "2026-02-04");
    nswtest_press("UP");
    nswtest_press("END"); /* one year */
    CHECK_STR(ymd(jcalendar_get_date(calendar)), "2027-01-28");
    nswtest_press("HOME");
    CHECK_STR(ymd(jcalendar_get_date(calendar)), "2026-01-28");
    CHECK_INT(g_changes, 8); /* every step changed the date */
    nswtest_type("t");       /* today */
    time_t now = time(NULL);
    CHECK_STR(ymd(jcalendar_get_date(calendar)), ymd(now));
    g_actions = 0;
    nswtest_press("ENTER");
    nswtest_press("SPACE");
    CHECK_INT(g_actions, 2);
    nswtest_press("ctrl LEFT"); /* with Ctrl: not a calendar key */
    nswtest_type("x");

    /* the week can start on Sunday */
    jcalendar_set_first_day_of_week(calendar, Calendar_SUNDAY);
    nswtest_flush();
    CHECK_SCREEN("Su Mo Tu We Th Fr Sa");
}

static void test_calendar_limits_and_mouse(void) {
    JCalendar *calendar = jcalendar_new(calendar_make_date(2026, 3, 15));
    jcalendar_add_action_listener(calendar, count_action, NULL);
    jcalendar_set_min_date(calendar, calendar_make_date(2026, 3, 10));
    jcalendar_set_max_date(calendar, calendar_make_date(2026, 3, 20));
    test_frame(calendar, 30, 12);
    jcomponent_request_focus(calendar);
    nswtest_flush();
    nswtest_press("PAGE_DOWN"); /* April is out of the limits: the last allowed day */
    CHECK_STR(ymd(jcalendar_get_date(calendar)), "2026-03-20");
    nswtest_press("HOME");
    CHECK_STR(ymd(jcalendar_get_date(calendar)), "2026-03-10");
    jcalendar_set_date(calendar, calendar_make_date(2020, 1, 1)); /* also from the program */
    CHECK_STR(ymd(jcalendar_get_date(calendar)), "2026-03-10");
    jcalendar_set_min_date(calendar, 0); /* no limits any more */
    jcalendar_set_max_date(calendar, 0);

    /* the mouse: a day, a double click (action), the arrows of the title, the wheel */
    int x;
    int y;
    CHECK(nswtest_find_text("12", &x, &y));
    nswtest_click(x, y, 1, 1);
    CHECK_STR(ymd(jcalendar_get_date(calendar)), "2026-03-12");
    g_actions = 0;
    nswtest_click(x, y, 1, 2);
    CHECK_INT(g_actions, 1);
    Point at = jcomponent_get_location_on_screen(calendar);
    nswtest_click(at.x + 1, at.y, 1, 1); /* "<" */
    CHECK_STR(ymd(jcalendar_get_date(calendar)), "2026-02-12");
    nswtest_click(at.x + jcomponent_get_width(calendar) - 2, at.y, 1, 1); /* ">" */
    CHECK_STR(ymd(jcalendar_get_date(calendar)), "2026-03-12");
    nswtest_wheel(at.x + 5, at.y + 4, 1);
    CHECK_STR(ymd(jcalendar_get_date(calendar)), "2026-04-12");
    nswtest_click(at.x + 1, at.y + 7, 1, 1); /* an empty cell: nothing */
    nswtest_click(at.x + 9, at.y + 1, 1, 1); /* the day names: nothing */
}

/* ---------------- the date field and the dialogs ---------------- */

static const char *g_keys[6];

static void press_keys(JFrame *dialog, void *data) {
    (void)dialog;
    (void)data;
    CHECK_SCREEN("PgUp/PgDn month");
    for (int i = 0; i < 6 && g_keys[i] != NULL; i++) {
        if (strncmp(g_keys[i], "CLICK:", 6) == 0) {
            int x;
            int y;
            CHECK(nswtest_find_text(g_keys[i] + 6, &x, &y));
            nswtest_click(x + 1, y, 1, 1);
        } else {
            nswtest_press(g_keys[i]);
        }
    }
}

static void answer(const char *k1, const char *k2, const char *k3) {
    memset(g_keys, 0, sizeof g_keys);
    g_keys[0] = k1;
    g_keys[1] = k2;
    g_keys[2] = k3;
}

static void test_date_chooser(void) {
    nswtest_set_modal_handler(press_keys, NULL);
    JDateChooser *chooser = jdatechooser_new(calendar_make_date(2026, 5, 10));
    jdatechooser_add_change_listener(chooser, count_change, NULL);
    JTextField *other = jtextfield_new(10);
    JPanel *panel = jpanel_new();
    jcontainer_add(panel, chooser);
    jcontainer_add(panel, other);
    test_frame(panel, 50, 20);
    CHECK_SCREEN("2026-05-10");

    /* typed: Enter takes a valid date; a wrong one is undone */
    Point at = jcomponent_get_location_on_screen(chooser);
    nswtest_click(at.x + 1, at.y, 1, 1);
    nswtest_press("ctrl A");
    nswtest_type("2026-06-01");
    g_changes = 0;
    nswtest_press("ENTER");
    CHECK_STR(ymd(jdatechooser_get_date(chooser)), "2026-06-01");
    CHECK_INT(g_changes, 1);
    nswtest_press("ctrl A");
    nswtest_type("not a date");
    nswtest_press("TAB"); /* leaving the field also commits: here it is undone */
    CHECK_SCREEN("2026-06-01");
    CHECK_STR(ymd(jdatechooser_get_date(chooser)), "2026-06-01");

    /* F4 opens the calendar: Right + Enter = the next day */
    nswtest_click(at.x + 1, at.y, 1, 1);
    answer("RIGHT", "ENTER", NULL);
    nswtest_press("F4");
    CHECK_STR(ymd(jdatechooser_get_date(chooser)), "2026-06-02");
    /* Alt+Down opens it too; Escape cancels */
    answer("PAGE_DOWN", "ESCAPE", NULL);
    nswtest_press("alt DOWN");
    CHECK_STR(ymd(jdatechooser_get_date(chooser)), "2026-06-02");
    /* the [v] button, and one click on a day chooses it */
    answer("CLICK:15", NULL, NULL);
    int x;
    int y;
    CHECK(nswtest_find_text("▼", &x, &y) || nswtest_find_text(" v ", &x, &y));
    nswtest_click(x, y, 1, 1);
    CHECK_STR(ymd(jdatechooser_get_date(chooser)), "2026-06-15");

    /* format and limits */
    jdatechooser_set_date_format(chooser, "%d/%m/%Y");
    nswtest_flush();
    CHECK_SCREEN("15/06/2026");
    jdatechooser_set_max_date(chooser, calendar_make_date(2026, 6, 10));
    CHECK_STR(ymd(jdatechooser_get_date(chooser)), "2026-06-10");
    jdatechooser_set_min_date(chooser, calendar_make_date(2026, 6, 5));
    jdatechooser_set_first_day_of_week(chooser, Calendar_SUNDAY);
    jdatechooser_set_date(chooser, calendar_make_date(2026, 1, 1));
    CHECK_STR(ymd(jdatechooser_get_date(chooser)), "2026-06-05");
    jdatechooser_set_date(chooser, 0);           /* today, inside the limits */
    jdatechooser_set_date_format(chooser, NULL); /* back to the default */
}

static void test_date_dialog(void) {
    nswtest_set_modal_handler(press_keys, NULL);
    JFrame *frame = test_frame(jlabel_new("main"), 50, 20);
    answer("DOWN", "ENTER", NULL);
    time_t chosen =
        jdatechooser_show_dialog(frame, "Delivery date", calendar_make_date(2026, 7, 1));
    CHECK_STR(ymd(chosen), "2026-07-08");
    answer("ESCAPE", NULL, NULL);
    CHECK(jdatechooser_show_dialog(NULL, NULL, 0) == (time_t)-1);
    answer("CLICK:OK", NULL, NULL);
    chosen = jdatechooser_show_dialog(frame, NULL, calendar_make_date(2026, 7, 1));
    CHECK_STR(ymd(chosen), "2026-07-01");
}

int main(void) {
    RUN(test_dates);
    RUN(test_calendar_keyboard);
    RUN(test_calendar_limits_and_mouse);
    RUN(test_date_chooser);
    RUN(test_date_dialog);
    return TEST_REPORT();
}
