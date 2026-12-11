/* JSpinner: number, list and date models. */
#include "check.h"

static int g_changes;
static void on_change(ChangeEvent *e, void *d) {
    (void)e;
    (void)d;
    g_changes++;
}

static time_t make_date(int y, int m, int d, int hh, int mm) {
    struct tm tm = {
        .tm_year = y - 1900,
        .tm_mon = m - 1,
        .tm_mday = d,
        .tm_hour = hh,
        .tm_min = mm,
        .tm_isdst = -1,
    };
    return mktime(&tm);
}
static void fmt(time_t t, char *out) {
    struct tm tm;
    localtime_r(&t, &tm);
    strftime(out, 32, "%Y-%m-%d %H:%M", &tm);
}

static void test_number_spinner(void) {
    JSpinner *s = jspinner_new(spinnernumbermodel_new(5, 0, 10, 2));
    test_frame(s, 30, 5);
    jcomponent_request_focus(jcontainer_get_component(s, 0));
    g_changes = 0;
    jspinner_add_change_listener(s, on_change, NULL);
    nswtest_press("UP");
    CHECK_INT(jspinner_get_value(s), 7);
    nswtest_press("UP");
    nswtest_press("UP");
    CHECK_INT(jspinner_get_value(s), 10); /* 5 -> 7 -> 9 -> 10 (clamped to max) */
    CHECK_INT(g_changes, 3);
    nswtest_press("ctrl A");
    nswtest_type("3");
    nswtest_press("ENTER");
    CHECK_INT(jspinner_get_value(s), 3);
    CHECK_SCREEN("3");
}

static void test_list_spinner(void) {
    const char *days[] = {"Mon", "Tue", "Wed"};
    JSpinner *s = jspinner_new(spinnerlistmodel_new(days, 3));
    test_frame(s, 30, 5);
    jcomponent_request_focus(jcontainer_get_component(s, 0));
    nswtest_press("UP");
    CHECK_STR(jspinner_get_text(s), "Tue");
    CHECK_INT(jspinner_get_list_index(s), 1);
}

static void test_date_spinner(void) {
    char buf[32];
    JSpinner *s = jspinner_new(
        spinnerdatemodel_new(make_date(2024, 1, 31, 10, 30), 0, 0, Calendar_DAY_OF_MONTH));
    test_frame(s, 30, 5);
    JComponent *ed = jcontainer_get_component(s, 0);
    jcomponent_request_focus(ed);
    nswtest_flush();
    CHECK_SCREEN("2024-01-31");
    nswtest_press("UP"); /* caret on the day field */
    fmt(jspinner_get_date(s), buf);
    CHECK_STR(buf, "2024-02-01 10:30");
    /* the caret on the month: Up changes the month (31 Jan + 1 month = 29 Feb in a leap year) */
    jspinner_set_date(s, make_date(2024, 1, 31, 10, 30));
    jtextcomponent_set_caret_position(ed, 6);
    nswtest_press("UP");
    fmt(jspinner_get_date(s), buf);
    CHECK_STR(buf, "2024-02-29 10:30");
    jtextcomponent_set_caret_position(ed, 1); /* year */
    nswtest_press("DOWN");
    fmt(jspinner_get_date(s), buf);
    CHECK_STR(buf, "2023-02-28 10:30");
    /* format with time, and typing a date */
    jspinner_set_date_format(s, "%d/%m/%Y %H:%M");
    nswtest_flush();
    CHECK_SCREEN("28/02/2023 10:30");
    nswtest_press("ctrl A");
    nswtest_type("15/08/2025 09:05");
    nswtest_press("ENTER");
    fmt(jspinner_get_date(s), buf);
    CHECK_STR(buf, "2025-08-15 09:05");
    nswtest_press("ctrl A");
    nswtest_type("not a date");
    nswtest_press("ENTER"); /* invalid: reverted */
    CHECK_STR(jspinner_get_text(s), "15/08/2025 09:05");
    jtextcomponent_set_caret_position(ed, 15); /* minutes */
    nswtest_press("UP");
    fmt(jspinner_get_date(s), buf);
    CHECK_STR(buf, "2025-08-15 09:06");
}

static void test_date_limits(void) {
    time_t lo = make_date(2025, 1, 1, 0, 0);
    time_t hi = make_date(2025, 1, 3, 0, 0);
    JSpinner *s = jspinner_new(
        spinnerdatemodel_new(make_date(2025, 1, 2, 0, 0), lo, hi, Calendar_DAY_OF_MONTH));
    test_frame(s, 30, 5);
    jcomponent_request_focus(jcontainer_get_component(s, 0));
    for (int i = 0; i < 5; i++) {
        nswtest_press("UP");
    }
    CHECK(jspinner_get_date(s) == hi);
    for (int i = 0; i < 5; i++) {
        nswtest_press("DOWN");
    }
    CHECK(jspinner_get_date(s) == lo);
    jspinner_set_date(s, make_date(2030, 1, 1, 0, 0));
    CHECK(jspinner_get_date(s) == hi);
}

int main(void) {
    RUN(test_number_spinner);
    RUN(test_list_spinner);
    RUN(test_date_spinner);
    RUN(test_date_limits);
    return TEST_REPORT();
}
