/* JComboBox: normal, editable and dependent (the second one changes with the first). */
#include <stdio.h>
#include <string.h>
#include <nswing.h>

typedef struct {
    JComboBox *country;
    JComboBox *city;
    JComboBox *editable;
    JComboBox *size;
    JLabel *result;
} App;

static const char *cities[][6] = {
    {"Madrid", "Barcelona", "Valencia", "Seville", "Bilbao", NULL},
    {"Mexico City", "Guadalajara", "Monterrey", "Puebla", NULL},
    {"Buenos Aires", "Cordoba", "Rosario", "Mendoza", NULL},
    {"Bogota", "Medellin", "Cali", "Barranquilla", NULL},
};

static void show_result(App *a) {
    char buf[300];
    snprintf(buf,
             sizeof buf,
             "Country: %s · City: %s · Language: %s · Size: %s",
             jcombobox_get_selected_item(a->country),
             jcombobox_get_selected_item(a->city),
             jcombobox_get_selected_item(a->editable),
             jcombobox_get_selected_item(a->size));
    jlabel_set_text(a->result, buf);
}
static void on_country(ActionEvent *e, void *d) {
    App *a = d;
    int p = jcombobox_get_selected_index(a->country);
    jcombobox_remove_all_items(a->city);
    for (int i = 0; p >= 0 && cities[p][i]; i++) {
        jcombobox_add_item(a->city, cities[p][i]);
    }
    show_result(a);
}
static void on_change(ActionEvent *e, void *d) {
    show_result(d);
}
static void on_item(ItemEvent *e, void *d) {
    /* ItemListener: called with DESELECTED and then SELECTED */
    (void)e;
    (void)d;
}

static JPanel *row(const char *txt, wchar_t mn, void *comp) {
    JPanel *p = jpanel_new_layout(flowlayout_new_full(FlowLayout_LEFT, 1, 0));
    JLabel *l = jlabel_new(txt);
    jcomponent_set_preferred_size(l, 22, 1);
    jlabel_set_displayed_mnemonic(l, mn);
    jlabel_set_label_for(l, comp);
    jcontainer_add(p, l);
    jcontainer_add(p, comp);
    return p;
}

int main(void) {
    static App a;
    JFrame *f = jframe_new("JComboBox");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);

    const char *countries[] = {"Spain", "Mexico", "Argentina", "Colombia"};
    a.country = jcombobox_new_items(countries, 4);
    a.city = jcombobox_new(NULL);
    const char *languages[] = {"C",
                               "Java",
                               "Python",
                               "Rust",
                               "Go",
                               "C++",
                               "JavaScript",
                               "Kotlin",
                               "Swift",
                               "Haskell",
                               "Lua",
                               "Ruby",
                               "Perl",
                               "Fortran",
                               "COBOL"};
    a.editable = jcombobox_new_items(languages, 15);
    jcombobox_set_editable(a.editable, true);
    jcombobox_set_maximum_row_count(a.editable, 6);
    const char *sizes[] = {"Small", "Medium", "Large", "Huge"};
    a.size = jcombobox_new_items(sizes, 4);
    jcombobox_set_selected_index(a.size, 1);

    jcombobox_add_action_listener(a.country, on_country, &a);
    jcombobox_add_action_listener(a.city, on_change, &a);
    jcombobox_add_action_listener(a.editable, on_change, &a);
    jcombobox_add_action_listener(a.size, on_change, &a);
    jcombobox_add_item_listener(a.size, on_item, &a);

    JPanel *form = jpanel_new();
    jcontainer_set_layout(form, boxlayout_new(form, BoxLayout_Y_AXIS));
    jcomponent_set_border(
        form,
        borderfactory_create_titled_border("Choose (Alt+Down or Space opens the list)"));
    jcontainer_add(form, row("Country:", 'C', a.country));
    jcontainer_add(form, row("City (dependent):", 'i', a.city));
    jcontainer_add(form, row("Language (editable):", 'L', a.editable));
    jcontainer_add(form, row("Size:", 'S', a.size));
    jframe_add_with_constraints(f, form, BorderLayout_CENTER);

    a.result = jlabel_new(" ");
    jframe_add_with_constraints(f, a.result, BorderLayout_SOUTH);
    on_country(NULL, &a);

    jframe_set_size(f, 74, 13);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    return nswing_main_loop();
}
