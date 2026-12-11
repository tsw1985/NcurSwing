/* JSpinner with SpinnerNumberModel (integers and decimals) and SpinnerListModel. */
#include <stdio.h>
#include <nswing.h>

typedef struct {
    JSpinner *age;
    JSpinner *price;
    JSpinner *month;
    JSpinner *quantity;
    JLabel *total;
} App;

static void on_change(ChangeEvent *e, void *d) {
    App *a = d;
    char buf[200];
    double t = jspinner_get_value(a->price) * jspinner_get_value(a->quantity);
    snprintf(buf,
             sizeof buf,
             "Age %d · Month: %s · %d x $%.2f = $%.2f",
             (int)jspinner_get_value(a->age),
             jspinner_get_text(a->month),
             (int)jspinner_get_value(a->quantity),
             jspinner_get_value(a->price),
             t);
    jlabel_set_text(a->total, buf);
}

static void row(JPanel *p, const char *txt, wchar_t mn, void *c) {
    JLabel *l = jlabel_new_align(txt, SwingConstants_RIGHT);
    jlabel_set_displayed_mnemonic(l, mn);
    jlabel_set_label_for(l, c);
    jcontainer_add(p, l);
    JPanel *w = jpanel_new_layout(flowlayout_new_full(FlowLayout_LEFT, 0, 0));
    jcontainer_add(w, c);
    jcontainer_add(p, w);
}

int main(void) {
    static App a;
    JFrame *f = jframe_new("JSpinner");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);

    a.age = jspinner_new(spinnernumbermodel_new(30, 0, 120, 1));
    a.price = jspinner_new(spinnernumbermodel_new(9.95, 0, 1000, 0.05));
    jspinner_set_decimals(a.price, 2);
    const char *months[] = {"January",
                            "February",
                            "March",
                            "April",
                            "May",
                            "June",
                            "July",
                            "August",
                            "September",
                            "October",
                            "November",
                            "December"};
    a.month = jspinner_new(spinnerlistmodel_new(months, 12));
    jspinner_set_columns(a.month, 11);
    a.quantity = jspinner_new(NULL); /* unbounded integer */
    jspinner_set_value(a.quantity, 3);

    JPanel *form = jpanel_new_layout(gridlayout_new_gaps(4, 2, 1, 1));
    jcomponent_set_border(form,
                          borderfactory_create_titled_border("Arrows, PgUp/PgDn, wheel or type"));
    row(form, "Age (0..120):", 'A', a.age);
    row(form, "Price (step 0.05):", 'P', a.price);
    row(form, "Month (list):", 'M', a.month);
    row(form, "Quantity (unbounded):", 'Q', a.quantity);
    jframe_add_with_constraints(f, form, BorderLayout_CENTER);

    a.total = jlabel_new(" ");
    jframe_add_with_constraints(f, a.total, BorderLayout_SOUTH);
    jspinner_add_change_listener(a.age, on_change, &a);
    jspinner_add_change_listener(a.price, on_change, &a);
    jspinner_add_change_listener(a.month, on_change, &a);
    jspinner_add_change_listener(a.quantity, on_change, &a);
    on_change(NULL, &a);

    jframe_pack(f);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    return nswing_main_loop();
}
