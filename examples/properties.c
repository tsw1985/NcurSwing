/* PropertyChangeListener and client properties (new in 0.4.0).
 * The log on the right shows every property change of the "Target" button and of
 * the check box. The buttons on the left change those properties. Each colour
 * button stores its colour as a client property (putClientProperty), so one
 * listener serves all of them. */
#include <stdio.h>
#include <nswing.h>

typedef struct {
    JButton *target;
    JCheckBox *check;
    JTextArea *log;
    int n;
} App;

/* how to show a property value: its text, "(object)" or "null" */
static const char *describe(const char *value, void *object) {
    if (value != NULL) {
        return value;
    }
    if (object != NULL) {
        return "(object)";
    }
    return "null";
}

static void on_property(PropertyChangeEvent *e, void *d) {
    App *a = d;
    char line[200];
    const char *source_name = "CheckBox";
    if (e->source == (void *)a->target) {
        source_name = "Target";
    }
    a->n++; /* number of the event */
    snprintf(line,
             sizeof line,
             "%3d %-10s %-12s %s -> %s\n",
             a->n,
             source_name,
             e->property_name,
             describe(e->old_value, e->old_object),
             describe(e->new_value, e->new_object));
    jtextarea_append(a->log, line);
    jtextcomponent_set_caret_position(a->log, jtextcomponent_get_length(a->log));
}

static void toggle_enabled(ActionEvent *e, void *d) {
    App *a = d;
    jcomponent_set_enabled(a->target, !jcomponent_is_enabled(a->target));
}
static void toggle_visible(ActionEvent *e, void *d) {
    App *a = d;
    jcomponent_set_visible(a->target, !jcomponent_is_visible(a->target));
}
static void do_rename(ActionEvent *e, void *d) {
    App *a = d;
    static int k;
    char t[32];
    k++;
    snprintf(t, sizeof t, "Target #%d", k);
    jbutton_set_text(a->target, t);
}
static void set_tip(ActionEvent *e, void *d) {
    App *a = d;
    jcomponent_set_tool_tip_text(a->target, "A tooltip set at run time");
}
static void set_color(ActionEvent *e, void *d) {
    App *a = d;
    Color *c = jcomponent_get_client_property(e->source, "color"); /* stored on each button */
    jcomponent_set_background(a->target, *c);
}
static void set_tag(ActionEvent *e, void *d) {
    App *a = d;
    static int tag;
    tag++;
    jcomponent_put_client_property(a->target, "tag", &tag); /* client properties fire events too */
}
static void clear_log(ActionEvent *e, void *d) {
    App *a = d;
    jtextarea_set_text(a->log, "");
    a->n = 0;
}

int main(void) {
    static App a;
    static Color colors[] = {Color_RED, Color_GREEN, Color_RGB(255, 135, 0), Color_INHERIT};
    static const char *cnames[] = {"Red", "Green", "Orange", "Default"};

    a.target = jbutton_new("Target");
    a.check = jcheckbox_new("Watch me (Space)");
    a.log = jtextarea_new(10, 50);
    jtextcomponent_set_editable(a.log, false);
    jcomponent_add_property_change_listener(a.target, on_property, &a);
    jcomponent_add_property_change_listener(a.check, on_property, &a);

    JPanel *left = jpanel_new_layout(gridlayout_new_gaps(0, 1, 0, 0));
    jcomponent_set_border(left, borderfactory_create_titled_border("Change"));
    const struct {
        const char *t;
        ActionListener fn;
    } acts[] = {
        {"Enable / disable", toggle_enabled},
        {"Show / hide", toggle_visible},
        {"Rename", do_rename},
        {"Set tooltip", set_tip},
        {"Client property \"tag\"", set_tag},
        {"Clear log", clear_log},
    };
    for (int i = 0; i < 6; i++) {
        JButton *b = jbutton_new(acts[i].t);
        jbutton_add_action_listener(b, acts[i].fn, &a);
        jcontainer_add(left, b);
    }
    for (int i = 0; i < 4; i++) {
        char t[32];
        snprintf(t, sizeof t, "Background: %s", cnames[i]);
        JButton *b = jbutton_new(t);
        jcomponent_put_client_property(b, "color", &colors[i]);
        jbutton_add_action_listener(b, set_color, &a);
        jcontainer_add(left, b);
    }

    JPanel *top = jpanel_new();
    jcontainer_add(top, a.target);
    jcontainer_add(top, a.check);
    JScrollPane *sp = jscrollpane_new(a.log);
    jcomponent_set_border(sp, borderfactory_create_titled_border("PropertyChangeEvent log"));
    JPanel *right = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(right, top, BorderLayout_NORTH);
    jcontainer_add_with_constraints(right, sp, BorderLayout_CENTER);

    JFrame *f = jframe_new("PropertyChangeListener + client properties (0.4.0)");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);
    jframe_add_with_constraints(f, left, BorderLayout_WEST);
    jframe_add_with_constraints(f, right, BorderLayout_CENTER);
    jframe_set_size(f, 96, 20);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    return nswing_main_loop();
}
