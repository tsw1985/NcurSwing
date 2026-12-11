/* Client properties and PropertyChangeListener. */
#include "check.h"

static int g_events;
static char g_log[512];
/* the value, or "-" when there is none */
static const char *value_or_dash(const char *value) {
    if (value == NULL) {
        return "-";
    }
    return value;
}

static void on_prop(PropertyChangeEvent *e, void *d) {
    (void)d;
    g_events++;
    size_t n = strlen(g_log);
    snprintf(g_log + n,
             sizeof g_log - n,
             "%s:%s>%s;",
             e->property_name,
             value_or_dash(e->old_value),
             value_or_dash(e->new_value));
}

static void test_client_properties(void) {
    JLabel *l = jlabel_new("x");
    int a = 1;
    int b = 2;
    jcomponent_put_client_property(l, "row", &a);
    jcomponent_put_client_property(l, "col", &b);
    CHECK(jcomponent_get_client_property(l, "row") == &a);
    CHECK(jcomponent_get_client_property(l, "col") == &b);
    CHECK(jcomponent_get_client_property(l, "none") == NULL);
    g_events = 0;
    jcomponent_add_property_change_listener(l, on_prop, NULL);
    jcomponent_put_client_property(l, "row", &b); /* fires, with the pointers */
    CHECK_INT(g_events, 1);
    jcomponent_put_client_property(l, "row", &b); /* same value: nothing */
    CHECK_INT(g_events, 1);
    jcomponent_put_client_property(l, "row", NULL); /* removed */
    CHECK(jcomponent_get_client_property(l, "row") == NULL);
    CHECK_INT(g_events, 2);
    jcomponent_destroy(l); /* frees the properties (ASan) */
}

static void test_standard_properties(void) {
    JButton *b = jbutton_new("Save");
    JCheckBox *c = jcheckbox_new("Bold");
    JPanel *p = jpanel_new();
    jcontainer_add(p, b);
    jcontainer_add(p, c);
    test_frame(p, 40, 6);
    g_events = 0;
    g_log[0] = 0;
    jcomponent_add_property_change_listener(b, on_prop, NULL);
    jcomponent_add_property_change_listener(c, on_prop, NULL);
    jcomponent_set_enabled(b, false);
    jcomponent_set_enabled(b, false); /* no change: no event */
    jbutton_set_text(b, "Save as");
    jcomponent_set_name(b, "saveButton");
    jcomponent_set_tool_tip_text(b, "Saves");
    jcomponent_set_visible(b, false);
    CHECK_STR(g_log,
              "enabled:true>false;text:Save>Save "
              "as;name:->saveButton;toolTipText:->Saves;visible:true>false;");
    g_log[0] = 0;
    jcomponent_request_focus(c);
    nswtest_press("SPACE");
    CHECK_STR(g_log, "selected:false>true;");
}

static void test_filtered_and_removed(void) {
    JLabel *l = jlabel_new("a");
    g_events = 0;
    g_log[0] = 0;
    int id = jcomponent_add_property_change_listener_for(l, "text", on_prop, NULL);
    jcomponent_set_enabled(l, false); /* not "text": ignored */
    jlabel_set_text(l, "b");
    CHECK_INT(g_events, 1);
    CHECK_STR(g_log, "text:a>b;");
    jcomponent_fire_property_change(l, "text", "x", "y"); /* own components */
    CHECK_INT(g_events, 2);
    jcomponent_remove_property_change_listener(l, id);
    jlabel_set_text(l, "c");
    CHECK_INT(g_events, 2);
    jcomponent_destroy(l);
}

/* a listener that removes itself while the event is being delivered */
static int g_self_id;
static int g_self_calls;
static void self_remove(PropertyChangeEvent *e, void *d) {
    g_self_calls++;
    jcomponent_remove_property_change_listener(e->source, g_self_id);
    (void)d;
}
static void test_listener_removes_itself(void) {
    JLabel *l = jlabel_new("a");
    g_events = 0;
    g_self_calls = 0;
    g_self_id = jcomponent_add_property_change_listener(l, self_remove, NULL);
    jcomponent_add_property_change_listener(l, on_prop, NULL);
    jlabel_set_text(l, "b");
    jlabel_set_text(l, "c");
    CHECK_INT(g_self_calls, 1);
    CHECK_INT(g_events, 2);
    jcomponent_destroy(l);
}

int main(void) {
    RUN(test_client_properties);
    RUN(test_standard_properties);
    RUN(test_filtered_and_removed);
    RUN(test_listener_removes_itself);
    return TEST_REPORT();
}
