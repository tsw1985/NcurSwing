/* JProgressBar + SwingWorker: a long task on a separate thread that publishes
 * progress and partial results without blocking the UI. Also an indeterminate
 * bar and a vertical bar driven by a Timer. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <nswing.h>

typedef struct {
    JProgressBar *bar;
    JProgressBar *indet;
    JProgressBar *vertical;
    JTextArea *log;
    JButton *start;
    JButton *cancel;
    SwingWorker *worker;
    Timer *timer;
    int tick;
} App;

/* --- background thread: do NOT touch components here --- */
static void *work(SwingWorker *w, void *d) {
    long primes = 0;
    for (int n = 2, done = 0; n <= 60000 && !swingworker_is_cancelled(w); n++) {
        bool p = true;
        for (int k = 2; k * k <= n; k++) {
            if (n % k == 0) {
                p = false;
                break;
            }
        }
        if (p) {
            primes++;
            if (primes % 500 == 0) {
                char *msg = malloc(64);
                snprintf(msg, 64, "Found %ld primes (last: %d)\n", primes, n);
                swingworker_publish(w, msg); /* -> process() on the EDT */
            }
        }
        int pct = n * 100 / 60000;
        if (pct != done) {
            done = pct;
            swingworker_set_progress(w, pct);
            usleep(20000);
        }
    }
    long *r = malloc(sizeof *r);
    *r = primes;
    return r;
}
/* --- on the EDT --- */
static void process(SwingWorker *w, void *chunk, void *d) {
    App *a = d;
    jtextarea_append(a->log, chunk);
    jtextcomponent_set_caret_position(a->log, jtextcomponent_get_length(a->log));
    free(chunk);
}
static void on_progress(SwingWorker *w, int p, void *d) {
    jprogressbar_set_value(((App *)d)->bar, p);
}
static void done(SwingWorker *w, void *res, void *d) {
    App *a = d;
    char buf[128];
    if (swingworker_is_cancelled(w)) {
        snprintf(buf, sizeof buf, "** Cancelled **\n");
    } else {
        long primes = 0;
        if (res != NULL) {
            long *result = res;
            primes = *result;
        }
        snprintf(buf, sizeof buf, "** Finished: %ld primes below 60000 **\n", primes);
    }
    free(res);
    jtextarea_append(a->log, buf);
    jprogressbar_set_indeterminate(a->indet, false);
    jprogressbar_set_string(a->indet, "idle");
    jcomponent_set_enabled(a->start, true);
    jcomponent_set_enabled(a->cancel, false);
}
static void free_worker(void *d) {
    App *a = d;
    if (a->worker && swingworker_is_done(a->worker)) {
        swingworker_free(a->worker);
        a->worker = NULL;
    }
}
static void on_start(ActionEvent *e, void *d) {
    App *a = d;
    free_worker(a);
    if (a->worker) {
        return;
    }
    jprogressbar_set_value(a->bar, 0);
    jtextarea_set_text(a->log, "");
    a->worker = swingworker_new(work, process, done, a);
    swingworker_set_progress_listener(a->worker, on_progress);
    swingworker_execute(a->worker);
    jprogressbar_set_indeterminate(a->indet, true);
    jprogressbar_set_string(a->indet, "working...");
    jcomponent_set_enabled(a->start, false);
    jcomponent_set_enabled(a->cancel, true);
    jcomponent_request_focus(a->cancel);
}
static void on_cancel(ActionEvent *e, void *d) {
    App *a = d;
    if (a->worker) {
        swingworker_cancel(a->worker);
    }
}
static void on_tick(ActionEvent *e, void *d) {
    App *a = d;
    a->tick = (a->tick + 1) % 41;
    if (a->tick <= 20) {
        jprogressbar_set_value(a->vertical, a->tick * 5); /* going up */
    } else {
        jprogressbar_set_value(a->vertical, (40 - a->tick) * 5); /* going down */
    }
}
static void on_close(WindowEvent *e, void *d) {
    App *a = d;
    if (a->worker && !swingworker_is_done(a->worker)) {
        swingworker_cancel(a->worker);
    }
}

int main(void) {
    static App a;
    JFrame *f = jframe_new("JProgressBar + SwingWorker");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);
    WindowListener wl = {
        .window_closing = on_close,
        .user_data = &a,
    };
    jframe_add_window_listener(f, &wl);

    a.bar = jprogressbar_new(0, 100);
    jprogressbar_set_string_painted(a.bar, true);
    a.indet = jprogressbar_new(0, 100);
    jprogressbar_set_string_painted(a.indet, true);
    jprogressbar_set_string(a.indet, "idle");
    a.vertical = jprogressbar_new_orientation(SwingConstants_VERTICAL, 0, 100);

    JPanel *bars = jpanel_new();
    jcontainer_set_layout(bars, boxlayout_new(bars, BoxLayout_Y_AXIS));
    jcomponent_set_border(bars, borderfactory_create_titled_border("Progress"));
    jcontainer_add(bars, jlabel_new("Determinate (setProgress from the thread):"));
    jcontainer_add(bars, a.bar);
    jcontainer_add(bars, box_create_vertical_strut(1));
    jcontainer_add(bars, jlabel_new("Indeterminate:"));
    jcontainer_add(bars, a.indet);
    jframe_add_with_constraints(f, bars, BorderLayout_NORTH);

    a.log = jtextarea_new(8, 50);
    jtextcomponent_set_editable(a.log, false);
    JScrollPane *sp = jscrollpane_new(a.log);
    jcomponent_set_border(sp, borderfactory_create_titled_border("publish() / process()"));
    jframe_add_with_constraints(f, sp, BorderLayout_CENTER);
    JPanel *vp = jpanel_new_layout(borderlayout_new());
    jcomponent_set_border(vp, borderfactory_create_titled_border("Timer"));
    jcontainer_add_with_constraints(vp, a.vertical, BorderLayout_CENTER);
    jframe_add_with_constraints(f, vp, BorderLayout_EAST);

    JPanel *btns = jpanel_new();
    a.start = jbutton_new("Start");
    jbutton_set_mnemonic(a.start, 'S');
    jbutton_add_action_listener(a.start, on_start, &a);
    a.cancel = jbutton_new("Cancel");
    jbutton_set_mnemonic(a.cancel, 'C');
    jbutton_add_action_listener(a.cancel, on_cancel, &a);
    jcomponent_set_enabled(a.cancel, false);
    jcontainer_add(btns, a.start);
    jcontainer_add(btns, a.cancel);
    jframe_add_with_constraints(f, btns, BorderLayout_SOUTH);

    a.timer = timer_new(100, on_tick, &a);
    timer_start(a.timer);

    jframe_set_size(f, 70, 24);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    int r = nswing_main_loop();
    timer_free(a.timer);
    /* the loop may also end with Ctrl+C or nswing_exit: stop the worker before waiting */
    if (a.worker) {
        swingworker_cancel(a.worker);
        while (!swingworker_is_done(a.worker)) {
            usleep(10000);
        }
        swingworker_free(a.worker);
    }
    return r;
}
