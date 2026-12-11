/* Copyright (c) 2026 TSW1985. SPDX-License-Identifier: MPL-2.0
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a
 * copy of the MPL was not distributed with this file, You can obtain one at
 * https://mozilla.org/MPL/2.0/. */
/* JCalendar (a month to choose a day) and JDateChooser (a date field with a calendar).
 * Everything works with the keyboard alone; the mouse is optional. */
#include "nsw_internal.h"
#include <stdio.h>
#include <time.h>

/* ======================= dates ======================= */

/* local midnight of year/month (1-12)/day; out-of-range values are normalized by mktime
 * (day 32 of January is the 1st of February) */
time_t calendar_make_date(int year, int month, int day) {
    struct tm parts = {0};
    parts.tm_year = year - 1900;
    parts.tm_mon = month - 1;
    parts.tm_mday = day;
    parts.tm_isdst = -1; /* let mktime decide (summer time) */
    return mktime(&parts);
}

/* the local midnight of the day that contains "date" */
static time_t start_of_day(time_t date) {
    struct tm parts;
    localtime_r(&date, &parts);
    return calendar_make_date(parts.tm_year + 1900, parts.tm_mon + 1, parts.tm_mday);
}

static int days_in_month(int year, int month) {
    struct tm parts = {0};
    parts.tm_year = year - 1900;
    parts.tm_mon = month; /* the next month (0-based) ... */
    parts.tm_mday = 0;    /* ... day 0 = the last day of this month */
    parts.tm_hour = 12;
    parts.tm_isdst = -1;
    mktime(&parts);
    return parts.tm_mday;
}

/* 0 = Sunday ... 6 = Saturday */
static int weekday_of(int year, int month, int day) {
    struct tm parts = {0};
    parts.tm_year = year - 1900;
    parts.tm_mon = month - 1;
    parts.tm_mday = day;
    parts.tm_hour = 12;
    parts.tm_isdst = -1;
    mktime(&parts);
    return parts.tm_wday;
}

/* ======================= JCalendar ======================= */
struct JCalendar {
    JComponent base;
    int year;
    int month; /* 1-12 */
    int day;
    int first_day_of_week; /* Calendar_SUNDAY or Calendar_MONDAY */
    time_t min_date;       /* 0 = no limit */
    time_t max_date;
    bool click_chooses; /* inside the popup of a JDateChooser: one click is enough */
    NswList change_listeners;
    NswList action_listeners;
};

#define CALENDAR_WIDTH  22 /* 7 days of 3 columns, and 1 */
#define CALENDAR_HEIGHT 8  /* title, day names, 6 weeks */

static const ComponentClass jcalendar_class;

static JCalendar *as_calendar(JCalendar *calendar) {
    return nsw_cast(calendar, &jcalendar_class);
}

static bool calendar_alive(JCalendar *calendar) {
    return calendar->base.magic == NSW_MAGIC;
}

static void fire_calendar_change(JCalendar *calendar) {
    ChangeEvent e = {
        .source = calendar,
    };
    for (int i = 0; i < calendar->change_listeners.n; i++) {
        NswRec *record = NSW_REC(&calendar->change_listeners, i);
        ((ChangeListener)record->fn)(&e, record->data);
        if (!calendar_alive(calendar)) {
            return;
        }
    }
}

static void fire_calendar_action(JCalendar *calendar) {
    ActionEvent e = {
        .source = calendar,
        .action_command = "date",
        .when = nsw_now_ms(),
    };
    for (int i = 0; i < calendar->action_listeners.n; i++) {
        NswRec *record = NSW_REC(&calendar->action_listeners, i);
        ((ActionListener)record->fn)(&e, record->data);
        if (!calendar_alive(calendar)) {
            return;
        }
    }
}

/* true when the day is inside the limits */
static bool day_allowed(JCalendar *calendar, int year, int month, int day) {
    time_t date = calendar_make_date(year, month, day);
    if (calendar->min_date != 0 && date < calendar->min_date) {
        return false;
    }
    if (calendar->max_date != 0 && date > calendar->max_date) {
        return false;
    }
    return true;
}

/* selects a day (normalized by mktime, kept inside the limits) */
static void select_date(JCalendar *calendar, time_t date) {
    date = start_of_day(date);
    if (calendar->min_date != 0 && date < calendar->min_date) {
        date = calendar->min_date;
    }
    if (calendar->max_date != 0 && date > calendar->max_date) {
        date = calendar->max_date;
    }
    struct tm parts;
    localtime_r(&date, &parts);
    bool changed = parts.tm_year + 1900 != calendar->year || parts.tm_mon + 1 != calendar->month ||
                   parts.tm_mday != calendar->day;
    calendar->year = parts.tm_year + 1900;
    calendar->month = parts.tm_mon + 1;
    calendar->day = parts.tm_mday;
    nsw_request_repaint();
    if (changed) {
        fire_calendar_change(calendar);
    }
}

static void move_days(JCalendar *calendar, int days) {
    select_date(calendar,
                calendar_make_date(calendar->year, calendar->month, calendar->day + days));
}

/* moves whole months; the day is kept, or the last day of a shorter month is used */
static void move_months(JCalendar *calendar, int months) {
    int month_index = calendar->year * 12 + (calendar->month - 1) + months;
    int year = month_index / 12;
    int month = month_index % 12 + 1;
    int day = nsw_min(calendar->day, days_in_month(year, month));
    select_date(calendar, calendar_make_date(year, month, day));
}

/* column (0-6) of a weekday, depending on the first day of the week */
static int column_of_weekday(JCalendar *calendar, int weekday) {
    return (weekday - calendar->first_day_of_week + 7) % 7;
}

static Dimension calendar_preferred_size(JComponent *component) {
    (void)component;
    return dimension_make(CALENDAR_WIDTH, CALENDAR_HEIGHT);
}

/* the title: "<  December 2026  >" */
static void paint_title(JCalendar *calendar, Graphics *g, int width) {
    struct tm parts = {0};
    parts.tm_year = calendar->year - 1900;
    parts.tm_mon = calendar->month - 1;
    parts.tm_mday = 1;
    char title[64];
    strftime(title, sizeof title, "%B %Y", &parts); /* month name in the user's language */
    Graphics title_graphics = *g;
    title_graphics.style |= Font_BOLD;
    int title_width = nsw_string_width(title);
    graphics_draw_string(&title_graphics, title, (width - title_width) / 2, 0);
    graphics_draw_char(g, nsw_glyph(L'◀', '<'), 1, 0);
    graphics_draw_char(g, nsw_glyph(L'▶', '>'), width - 2, 0);
}

/* the day names: two letters each, from the locale ("lu ma mi ...") */
static void paint_day_names(JCalendar *calendar, Graphics *g) {
    Graphics names = *g;
    names.style |= Font_DIM;
    for (int column = 0; column < 7; column++) {
        int weekday = (column + calendar->first_day_of_week) % 7;
        struct tm parts = {0};
        parts.tm_wday = weekday;
        char name[32];
        strftime(name, sizeof name, "%a", &parts);
        int count;
        wchar_t *wide = nsw_utf8_to_wcs(name, &count);
        nsw_draw_wcs(&names, wide, nsw_min(count, 2), 1 + column * 3, 1);
        free(wide);
    }
}

static void calendar_paint(JComponent *component, Graphics *g) {
    JCalendar *calendar = (JCalendar *)component;
    int width = component->bounds.width;
    paint_title(calendar, g, width);
    paint_day_names(calendar, g);

    time_t now = time(NULL);
    struct tm today;
    localtime_r(&now, &today);
    bool focused = jcomponent_has_focus(component);
    int first_column = column_of_weekday(calendar, weekday_of(calendar->year, calendar->month, 1));
    int days = days_in_month(calendar->year, calendar->month);
    for (int day = 1; day <= days; day++) {
        int cell = first_column + day - 1;
        int x = 1 + (cell % 7) * 3;
        int y = 2 + cell / 7;
        Graphics day_graphics = *g;
        bool is_today = day == today.tm_mday && calendar->month == today.tm_mon + 1 &&
                        calendar->year == today.tm_year + 1900;
        if (is_today) {
            day_graphics.style |= Font_UNDERLINE;
        }
        if (!day_allowed(calendar, calendar->year, calendar->month, day)) {
            day_graphics.style |= Font_DIM; /* outside the limits */
        }
        if (day == calendar->day) {
            if (focused) {
                day_graphics.bg = nsw_laf->focus_bg;
                day_graphics.fg = nsw_laf->focus_fg;
                day_graphics.style |= nsw_laf->focus_style | Font_BOLD;
            } else {
                day_graphics.style |= Font_REVERSE;
            }
        }
        char text[16]; /* "%2d" of an int: room for any value */
        snprintf(text, sizeof text, "%2d", day);
        graphics_draw_string(&day_graphics, text, x, y);
    }
    if (focused) {
        Point origin = nsw_abs_location(component);
        int cell = first_column + calendar->day - 1;
        nsw_set_cursor(origin.x + 2 + (cell % 7) * 3, origin.y + 2 + cell / 7);
    }
}

static void calendar_key(JComponent *component, KeyEvent *e) {
    JCalendar *calendar = (JCalendar *)component;
    if (e->modifiers & (InputEvent_CTRL_DOWN_MASK | InputEvent_ALT_DOWN_MASK)) {
        return;
    }
    switch (e->key_code) {
        case VK_LEFT:
            move_days(calendar, -1);
            break;
        case VK_RIGHT:
            move_days(calendar, 1);
            break;
        case VK_UP:
            move_days(calendar, -7);
            break;
        case VK_DOWN:
            move_days(calendar, 7);
            break;
        case VK_PAGE_UP:
            move_months(calendar, -1);
            break;
        case VK_PAGE_DOWN:
            move_months(calendar, 1);
            break;
        case VK_HOME:
            move_months(calendar, -12);
            break;
        case VK_END:
            move_months(calendar, 12);
            break;
        case VK_ENTER:
        case VK_SPACE:
            fire_calendar_action(calendar);
            break;
        default:
            if (e->key_char == 't' || e->key_char == 'T') {
                select_date(calendar, time(NULL)); /* today */
                break;
            }
            return;
    }
    e->consumed = true;
}

/* the day under (x, y), or 0 */
static int day_at(JCalendar *calendar, int x, int y) {
    if (y < 2 || x < 1) {
        return 0;
    }
    int column = (x - 1) / 3;
    if (column > 6) {
        return 0;
    }
    int first_column = column_of_weekday(calendar, weekday_of(calendar->year, calendar->month, 1));
    int day = (y - 2) * 7 + column - first_column + 1;
    if (day < 1 || day > days_in_month(calendar->year, calendar->month)) {
        return 0;
    }
    return day;
}

static void calendar_mouse(JComponent *component, MouseEvent *e) {
    JCalendar *calendar = (JCalendar *)component;
    if (e->id == MouseEvent_MOUSE_WHEEL) {
        move_months(calendar, e->wheel_rotation);
        e->consumed = true;
        return;
    }
    if (e->id == MouseEvent_MOUSE_CLICKED && e->button == 1) {
        /* the click count is only known in CLICKED: a double click on a day chooses it */
        int clicked = day_at(calendar, e->x, e->y);
        if (clicked != 0 && clicked == calendar->day && e->click_count >= 2) {
            e->consumed = true;
            fire_calendar_action(calendar);
        }
        return;
    }
    if (e->id != MouseEvent_MOUSE_PRESSED || e->button != 1) {
        return;
    }
    e->consumed = true;
    jcomponent_request_focus(component);
    if (e->y == 0) {
        if (e->x <= 2) {
            move_months(calendar, -1); /* the left arrow of the title */
        } else if (e->x >= component->bounds.width - 3) {
            move_months(calendar, 1);
        }
        return;
    }
    int day = day_at(calendar, e->x, e->y);
    if (day == 0 || !day_allowed(calendar, calendar->year, calendar->month, day)) {
        return;
    }
    select_date(calendar, calendar_make_date(calendar->year, calendar->month, day));
    if (!calendar_alive(calendar)) {
        return;
    }
    if (calendar->click_chooses) {
        fire_calendar_action(calendar); /* in the popup of a JDateChooser one click is enough */
    }
}

static void calendar_destroy(JComponent *component) {
    JCalendar *calendar = (JCalendar *)component;
    nsw_list_free_all(&calendar->change_listeners);
    nsw_list_free_all(&calendar->action_listeners);
}

static const ComponentClass jcalendar_class = {
    .name = "JCalendar",
    .super = &nsw_jcomponent_class,
    .paint = calendar_paint,
    .preferred_size = calendar_preferred_size,
    .process_key = calendar_key,
    .process_mouse = calendar_mouse,
    .destroy = calendar_destroy,
};

JCalendar *jcalendar_new(time_t date) {
    JCalendar *calendar = nsw_new_component(sizeof(JCalendar), &jcalendar_class);
    calendar->base.focusable = true;
    calendar->first_day_of_week = Calendar_MONDAY;
    if (date == 0) {
        date = time(NULL);
    }
    select_date(calendar, date);
    return calendar;
}

void jcalendar_set_date(JCalendar *calendar, time_t date) {
    select_date(as_calendar(calendar), date);
}

time_t jcalendar_get_date(JCalendar *calendar) {
    as_calendar(calendar);
    return calendar_make_date(calendar->year, calendar->month, calendar->day);
}

void jcalendar_set_min_date(JCalendar *calendar, time_t date) {
    as_calendar(calendar);
    calendar->min_date = 0;
    if (date != 0) {
        calendar->min_date = start_of_day(date);
    }
    select_date(calendar, jcalendar_get_date(calendar)); /* back inside the limits */
}

void jcalendar_set_max_date(JCalendar *calendar, time_t date) {
    as_calendar(calendar);
    calendar->max_date = 0;
    if (date != 0) {
        calendar->max_date = start_of_day(date);
    }
    select_date(calendar, jcalendar_get_date(calendar));
}

void jcalendar_set_first_day_of_week(JCalendar *calendar, int day) {
    as_calendar(calendar);
    if (day == Calendar_SUNDAY) {
        calendar->first_day_of_week = Calendar_SUNDAY;
    } else {
        calendar->first_day_of_week = Calendar_MONDAY;
    }
    nsw_request_repaint();
}

void jcalendar_add_change_listener(JCalendar *calendar, ChangeListener l, void *user_data) {
    NswRec record = {
        .fn = (NswFn)l,
        .data = user_data,
    };
    nsw_rec_add(&as_calendar(calendar)->change_listeners, &record);
}

void jcalendar_add_action_listener(JCalendar *calendar, ActionListener l, void *user_data) {
    NswRec record = {
        .fn = (NswFn)l,
        .data = user_data,
    };
    nsw_rec_add(&as_calendar(calendar)->action_listeners, &record);
}

/* ======================= the calendar dialog ======================= */
typedef struct {
    JDialog *dialog;
    JCalendar *calendar;
    bool chosen;
} CalendarDialog;

static void dialog_choose(ActionEvent *e, void *data) {
    (void)e;
    CalendarDialog *state = data;
    state->chosen = true;
    jframe_set_visible(state->dialog, false);
}

static void dialog_cancel(ActionEvent *e, void *data) {
    (void)e;
    CalendarDialog *state = data;
    jframe_set_visible(state->dialog, false);
}

/* Shows a modal calendar. "below" is the component under which it opens (NULL = centered).
 * Returns the chosen date, or (time_t)-1. */
static time_t run_calendar_dialog(void *parent,
                                  const char *title,
                                  time_t initial,
                                  JComponent *below,
                                  JCalendar *settings) {
    JFrame *owner = NULL;
    if (parent != NULL) {
        owner = nsw_window_of(nsw_c(parent));
    }
    CalendarDialog state = {0};
    state.dialog = jdialog_new(owner, nsw_str_or(title, "Choose a date"), true);
    jframe_set_default_close_operation(state.dialog, JFrame_HIDE_ON_CLOSE);
    state.calendar = jcalendar_new(initial);
    if (settings != NULL) {
        state.calendar->first_day_of_week = settings->first_day_of_week;
        jcalendar_set_min_date(state.calendar, settings->min_date);
        jcalendar_set_max_date(state.calendar, settings->max_date);
        jcalendar_set_date(state.calendar, initial);
    }
    state.calendar->click_chooses = below != NULL;
    jcalendar_add_action_listener(state.calendar, dialog_choose, &state);

    JLabel *help = jlabel_new("PgUp/PgDn month  Home/End year  T today");
    jcomponent_set_font_style(help, Font_DIM);
    JPanel *buttons = jpanel_new_layout(flowlayout_new_full(FlowLayout_CENTER, 2, 0));
    JButton *ok = jbutton_new("OK");
    JButton *cancel = jbutton_new("Cancel");
    jbutton_add_action_listener(ok, dialog_choose, &state);
    jbutton_add_action_listener(cancel, dialog_cancel, &state);
    jcontainer_add(buttons, ok);
    jcontainer_add(buttons, cancel);
    JPanel *south = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(south, help, BorderLayout_NORTH);
    jcontainer_add_with_constraints(south, buttons, BorderLayout_SOUTH);

    JPanel *center = jpanel_new_layout(flowlayout_new_full(FlowLayout_CENTER, 0, 0));
    jcontainer_add(center, state.calendar);
    jframe_add_with_constraints(state.dialog, center, BorderLayout_CENTER);
    jframe_add_with_constraints(state.dialog, south, BorderLayout_SOUTH);
    jframe_pack(state.dialog);
    if (below != NULL) {
        Point at = nsw_abs_location(below);
        jframe_set_location(state.dialog, at.x, at.y + 1); /* like a combo box popup */
    }
    state.dialog->focus_owner = (JComponent *)state.calendar;
    jframe_set_visible(state.dialog, true); /* modal: waits for the answer */

    time_t result = (time_t)-1;
    if (state.chosen) {
        result = jcalendar_get_date(state.calendar);
    }
    jframe_dispose(state.dialog);
    return result;
}

time_t jdatechooser_show_dialog(void *parent, const char *title, time_t initial) {
    if (initial == 0) {
        initial = time(NULL);
    }
    return run_calendar_dialog(parent, title, initial, NULL, NULL);
}

/* ======================= JDateChooser ======================= */
struct JDateChooser {
    JComponent base;
    JTextField *field;
    JButton *button;
    JCalendar *settings; /* not shown: keeps the limits and the first day of the week */
    time_t date;
    char *format;
    NswList change_listeners;
};

static const ComponentClass jdatechooser_class;

static JDateChooser *as_chooser(JDateChooser *chooser) {
    return nsw_cast(chooser, &jdatechooser_class);
}

/* writes the date in the field, with the chooser's format */
static void show_date(JDateChooser *chooser) {
    struct tm parts;
    localtime_r(&chooser->date, &parts);
    char text[64];
    strftime(text, sizeof text, chooser->format, &parts);
    jtextfield_set_text(chooser->field, text);
}

/* sets the date (inside the limits), shows it and tells the listeners if it changed */
static void chooser_set(JDateChooser *chooser, time_t date) {
    jcalendar_set_date(chooser->settings, date); /* applies the limits */
    time_t allowed = jcalendar_get_date(chooser->settings);
    bool changed = allowed != chooser->date;
    chooser->date = allowed;
    show_date(chooser);
    if (!changed) {
        return;
    }
    ChangeEvent e = {
        .source = chooser,
    };
    for (int i = 0; i < chooser->change_listeners.n; i++) {
        NswRec *record = NSW_REC(&chooser->change_listeners, i);
        ((ChangeListener)record->fn)(&e, record->data);
        if (chooser->base.magic != NSW_MAGIC) {
            return;
        }
    }
}

/* reads what was typed: a valid date is taken, anything else is undone */
static void commit_text(JDateChooser *chooser) {
    const char *text = jtextfield_get_text(chooser->field);
    struct tm parts = {0};
    const char *end = strptime(text, chooser->format, &parts);
    if (end == NULL || *end != '\0') {
        show_date(chooser); /* not a date: the last valid one comes back */
        return;
    }
    chooser_set(chooser, calendar_make_date(parts.tm_year + 1900, parts.tm_mon + 1, parts.tm_mday));
}

static void open_calendar(JDateChooser *chooser) {
    commit_text(chooser);
    time_t chosen =
        run_calendar_dialog(chooser, NULL, chooser->date, &chooser->base, chooser->settings);
    if (chooser->base.magic != NSW_MAGIC) {
        return;
    }
    if (chosen != (time_t)-1) {
        chooser_set(chooser, chosen);
    }
    jcomponent_request_focus(chooser->field);
}

static void on_button(ActionEvent *e, void *data) {
    (void)e;
    open_calendar(data);
}

static void on_field_enter(ActionEvent *e, void *data) {
    (void)e;
    commit_text(data);
}

static void on_field_focus_lost(FocusEvent *e, void *data) {
    (void)e;
    commit_text(data);
}

static void on_field_key(KeyEvent *e, void *data) {
    bool alt = e->modifiers & InputEvent_ALT_DOWN_MASK;
    if (e->key_code == VK_F4 || (alt && e->key_code == VK_DOWN)) {
        e->consumed = true; /* the same keys as a JComboBox */
        open_calendar(data);
    }
}

static Dimension chooser_preferred_size(JComponent *component) {
    JDateChooser *chooser = (JDateChooser *)component;
    Dimension field = jcomponent_get_preferred_size(chooser->field);
    Dimension button = jcomponent_get_preferred_size(chooser->button);
    return dimension_make(field.width + button.width, 1);
}

static void chooser_layout(JComponent *component) {
    JDateChooser *chooser = (JDateChooser *)component;
    int width = component->bounds.width;
    int button_width = jcomponent_get_preferred_size(chooser->button).width;
    int field_width = nsw_max(1, width - button_width);
    int y = (component->bounds.height - 1) / 2; /* centered in a taller cell, like a label */
    nsw_c(chooser->field)->bounds = rectangle_make(0, y, field_width, 1);
    nsw_c(chooser->button)->bounds = rectangle_make(field_width, y, button_width, 1);
}

static void chooser_destroy(JComponent *component) {
    JDateChooser *chooser = (JDateChooser *)component;
    jcomponent_destroy(chooser->settings); /* never added to the tree */
    free(chooser->format);
    nsw_list_free_all(&chooser->change_listeners);
}

static const ComponentClass jdatechooser_class = {
    .name = "JDateChooser",
    .super = &nsw_jcomponent_class,
    .preferred_size = chooser_preferred_size,
    .do_layout = chooser_layout,
    .destroy = chooser_destroy,
};

JDateChooser *jdatechooser_new(time_t date) {
    JDateChooser *chooser = nsw_new_component(sizeof(JDateChooser), &jdatechooser_class);
    chooser->format = nsw_strdup("%Y-%m-%d");
    chooser->settings = jcalendar_new(date);
    chooser->date = jcalendar_get_date(chooser->settings);
    chooser->field = jtextfield_new(11);
    chooser->button = jbutton_new(nsw_glyph_str("▼", "v"));
    jcomponent_set_focusable(chooser->button, false); /* Tab goes to the field only */
    jtextfield_add_action_listener(chooser->field, on_field_enter, chooser);
    FocusListener focus_listener = {
        .focus_lost = on_field_focus_lost,
        .user_data = chooser,
    };
    jcomponent_add_focus_listener(chooser->field, &focus_listener);
    KeyListener key_listener = {
        .key_pressed = on_field_key,
        .user_data = chooser,
    };
    jcomponent_add_key_listener(chooser->field, &key_listener);
    jbutton_add_action_listener(chooser->button, on_button, chooser);
    jcontainer_add(chooser, chooser->field);
    jcontainer_add(chooser, chooser->button);
    show_date(chooser);
    return chooser;
}

void jdatechooser_set_date(JDateChooser *chooser, time_t date) {
    as_chooser(chooser);
    if (date == 0) {
        date = time(NULL);
    }
    chooser_set(chooser, date);
}

time_t jdatechooser_get_date(JDateChooser *chooser) {
    as_chooser(chooser);
    return chooser->date;
}

void jdatechooser_set_date_format(JDateChooser *chooser, const char *strftime_format) {
    as_chooser(chooser);
    nsw_set_string(&chooser->format, nsw_str_or(strftime_format, "%Y-%m-%d"));
    show_date(chooser);
}

void jdatechooser_set_min_date(JDateChooser *chooser, time_t date) {
    as_chooser(chooser);
    jcalendar_set_min_date(chooser->settings, date);
    chooser_set(chooser, chooser->date);
}

void jdatechooser_set_max_date(JDateChooser *chooser, time_t date) {
    as_chooser(chooser);
    jcalendar_set_max_date(chooser->settings, date);
    chooser_set(chooser, chooser->date);
}

void jdatechooser_set_first_day_of_week(JDateChooser *chooser, int day) {
    jcalendar_set_first_day_of_week(as_chooser(chooser)->settings, day);
}

void jdatechooser_add_change_listener(JDateChooser *chooser, ChangeListener l, void *user_data) {
    NswRec record = {
        .fn = (NswFn)l,
        .data = user_data,
    };
    nsw_rec_add(&as_chooser(chooser)->change_listeners, &record);
}
