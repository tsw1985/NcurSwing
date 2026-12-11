/* Event model demo: KeyListener, MouseListener, FocusListener,
 * DocumentListener, ItemListener, WindowListener and javax.swing.Timer. */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <nswing.h>

#define LOG_LINES 10
static JLabel *log_lines[LOG_LINES];
static JLabel *clock_label;
static JLabel *counter;
static JLabel *echo;
static int close_attempts = 0;

static void log_msg(const char *fmt, const char *a) {
    char buf[160];
    snprintf(buf, sizeof buf, fmt, a);
    for (int i = 0; i < LOG_LINES - 1; i++) {
        jlabel_set_text(log_lines[i], jlabel_get_text(log_lines[i + 1]));
    }
    jlabel_set_text(log_lines[LOG_LINES - 1], buf);
}

/* KeyListener (like a KeyAdapter: we only implement what we need) */
static void key_pressed(KeyEvent *e, void *d) {
    char k[64];
    if (e->key_char != KeyEvent_CHAR_UNDEFINED && e->key_char >= 32) {
        snprintf(k,
                 sizeof k,
                 "keyPressed: '%lc' (code=%d mods=%d)",
                 (wint_t)e->key_char,
                 e->key_code,
                 e->modifiers);
    } else {
        snprintf(k, sizeof k, "keyPressed: code=%d mods=%d", e->key_code, e->modifiers);
    }
    log_msg("%s", k);
}

/* MouseListener */
static void mouse_clicked(MouseEvent *e, void *d) {
    char k[96];
    const char *name = jcomponent_get_name(e->source);
    if (name == NULL) {
        name = "?";
    }
    snprintf(k,
             sizeof k,
             "mouseClicked on %s: x=%d y=%d button=%d clicks=%d",
             name,
             e->x,
             e->y,
             e->button,
             e->click_count);
    log_msg("%s", k);
}
static void wheel(MouseWheelEvent *e, void *d) {
    if (e->wheel_rotation < 0) {
        log_msg("mouseWheelMoved: %s", "up");
    } else {
        log_msg("mouseWheelMoved: %s", "down");
    }
}

/* FocusListener */
static void focus_gained(FocusEvent *e, void *d) {
    log_msg("focusGained: %s", jcomponent_get_name(e->source));
}
static void focus_lost(FocusEvent *e, void *d) {
    log_msg("focusLost:   %s", jcomponent_get_name(e->source));
}

/* DocumentListener: live echo of what is typed */
static void doc_changed(DocumentEvent *e, void *d) {
    char buf[128];
    snprintf(buf, sizeof buf, "Echo: %s", jtextfield_get_text(e->source));
    jlabel_set_text(echo, buf);
}

/* Timers: a clock every second and a counter every 100 ms */
static void tick_clock(ActionEvent *e, void *d) {
    char buf[32];
    time_t t = time(NULL);
    strftime(buf, sizeof buf, "%H:%M:%S", localtime(&t));
    jlabel_set_text(clock_label, buf);
}
static void tick_counter(ActionEvent *e, void *d) {
    static int n = 0;
    char buf[32];
    snprintf(buf, sizeof buf, "Counter: %d.%d s", n / 10, n % 10);
    n++;
    jlabel_set_text(counter, buf);
}

/* ItemListener on a JToggleButton that starts/stops the Timer */
static void toggle_timer(ItemEvent *e, void *d) {
    Timer *t = d;
    if (e->state_change == ItemEvent_SELECTED) {
        timer_start(t);
        log_msg("%s", "Timer started");
    } else {
        timer_stop(t);
        log_msg("%s", "Timer stopped");
    }
}

/* WindowListener: confirm closing (DO_NOTHING_ON_CLOSE + windowClosing) */
static void window_closing(WindowEvent *e, void *d) {
    close_attempts++;
    if (close_attempts < 2) {
        log_msg("%s", "windowClosing: press Ctrl+Q (or [×]) again to exit");
    } else {
        nswing_exit(0);
    }
}

static JComponent *named(void *c, const char *n) {
    jcomponent_set_name(c, n);
    return c;
}

int main(void) {
    JFrame *frame = jframe_new("Events");
    jframe_set_default_close_operation(frame, JFrame_DO_NOTHING_ON_CLOSE);
    WindowListener window_listener = {
        .window_closing = window_closing,
    };
    jframe_add_window_listener(frame, &window_listener);

    FocusListener fl = {
        .focus_gained = focus_gained,
        .focus_lost = focus_lost,
    };
    MouseListener ml = {
        .mouse_clicked = mouse_clicked,
    };

    JTextField *field = jtextfield_new(30);
    named(field, "field");
    KeyListener key_listener = {
        .key_pressed = key_pressed,
    };
    jcomponent_add_key_listener(field, &key_listener);
    jcomponent_add_focus_listener(field, &fl);
    jcomponent_add_mouse_listener(field, &ml);
    DocumentListener document_listener = {
        .insert_update = doc_changed,
        .remove_update = doc_changed,
    };
    jtextfield_add_document_listener(field, &document_listener);

    Timer *t_counter = timer_new(100, tick_counter, NULL);
    JToggleButton *tog = jtogglebutton_new("Counter");
    named(tog, "toggle");
    jtogglebutton_add_item_listener(tog, toggle_timer, t_counter);
    jcomponent_add_focus_listener(tog, &fl);
    jcomponent_add_mouse_listener(tog, &ml);

    JButton *button = jbutton_new("Click here");
    named(button, "button");
    jcomponent_add_focus_listener(button, &fl);
    jcomponent_add_mouse_listener(button, &ml);

    JPanel *top = jpanel_new_layout(flowlayout_new_full(FlowLayout_LEFT, 1, 0));
    jcontainer_add(top, jlabel_new("Type:"));
    jcontainer_add(top, field);
    jcontainer_add(top, tog);
    jcontainer_add(top, button);

    echo = jlabel_new("Echo: ");
    clock_label = jlabel_new_align("--:--:--", SwingConstants_RIGHT);
    jcomponent_set_font_style(clock_label, Font_BOLD);
    counter = jlabel_new("Counter: 0.0 s");
    JPanel *info = jpanel_new_layout(gridlayout_new(1, 3));
    jcontainer_add(info, echo);
    jcontainer_add(info, counter);
    jcontainer_add(info, clock_label);

    JPanel *north = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(north, top, BorderLayout_NORTH);
    jcontainer_add_with_constraints(north, info, BorderLayout_SOUTH);

    JPanel *logp = jpanel_new();
    jcontainer_set_layout(logp, boxlayout_new(logp, BoxLayout_Y_AXIS));
    jcomponent_set_border(logp, borderfactory_create_titled_border("Event log"));
    named(logp, "log");
    jcomponent_add_mouse_listener(logp, &ml);
    jcomponent_add_mouse_wheel_listener(logp, wheel, NULL);
    for (int i = 0; i < LOG_LINES; i++) {
        log_lines[i] = jlabel_new("");
        jcontainer_add(logp, log_lines[i]);
    }

    jframe_add_with_constraints(frame, north, BorderLayout_NORTH);
    jframe_add_with_constraints(frame, logp, BorderLayout_CENTER);
    jframe_set_size(frame, 78, 18);
    jframe_set_location_relative_to(frame, NULL);

    Timer *t_clock = timer_new(1000, tick_clock, NULL);
    timer_set_initial_delay(t_clock, 0);
    timer_start(t_clock);

    jframe_set_visible(frame, true);
    int rc = nswing_main_loop();
    timer_free(t_clock);
    timer_free(t_counter);
    return rc;
}
