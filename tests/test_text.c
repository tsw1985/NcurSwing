/* Text components: typing, selection, undo, clipboard, DocumentFilter, formats, paste. */
#include "check.h"

static JTextField *field_in_frame(const char *text) {
    JTextField *t = jtextfield_new_text(text, 20);
    JPanel *p = jpanel_new();
    jcontainer_add(p, t);
    test_frame(p, 40, 6);
    jcomponent_request_focus(t);
    nswtest_flush();
    return t;
}

static void test_typing_and_editing(void) {
    JTextField *t = field_in_frame("");
    nswtest_type("hello world");
    CHECK_STR(jtextfield_get_text(t), "hello world");
    nswtest_press("ctrl BACK_SPACE"); /* deletes the word */
    CHECK_STR(jtextfield_get_text(t), "hello ");
    nswtest_press("HOME");
    nswtest_press("DELETE");
    CHECK_STR(jtextfield_get_text(t), "ello ");
    nswtest_press("ctrl Z");
    CHECK_STR(jtextfield_get_text(t), "hello ");
    nswtest_press("ctrl Y");
    CHECK_STR(jtextfield_get_text(t), "ello ");
    nswtest_press("ctrl K"); /* to the end of line */
    CHECK_STR(jtextfield_get_text(t), "");
    CHECK_SCREEN("Test");
}

static void test_selection_and_clipboard(void) {
    JTextField *t = field_in_frame("abcdef");
    nswtest_press("HOME");
    nswtest_press("shift RIGHT");
    nswtest_press("shift RIGHT");
    CHECK_STR(jtextcomponent_get_selected_text(t), "ab");
    nswtest_press("ctrl X");
    CHECK_STR(jtextfield_get_text(t), "cdef");
    CHECK_STR(clipboard_get_contents(), "ab");
    nswtest_press("END");
    nswtest_press("ctrl V");
    CHECK_STR(jtextfield_get_text(t), "cdefab");
    clipboard_set_contents("XY");
    nswtest_press("ctrl A");
    nswtest_press("ctrl V");
    CHECK_STR(jtextfield_get_text(t), "XY");
}

static void test_filter_max_length(void) {
    JTextField *t = field_in_frame("");
    DocumentFilter f = documentfilter_max_length(5);
    jtextcomponent_set_document_filter(t, &f);
    nswtest_type("abcdefgh");
    CHECK_STR(jtextfield_get_text(t), "abcde");
    nswtest_press("ctrl A");
    nswtest_paste("123456789"); /* replace through the filter */
    CHECK_STR(jtextfield_get_text(t), "12345");
    jtextfield_set_text(t, "too long text"); /* set_text also goes through it */
    CHECK_STR(jtextfield_get_text(t), "too l");
    jtextcomponent_set_document_filter(t, NULL);
    jtextfield_set_text(t, "too long text");
    CHECK_STR(jtextfield_get_text(t), "too long text");
}

static void test_filter_upper_digits(void) {
    JTextField *t = field_in_frame("");
    DocumentFilter up = documentfilter_upper_case();
    jtextcomponent_set_document_filter(t, &up);
    nswtest_type("abc ñ");
    CHECK_STR(jtextfield_get_text(t), "ABC Ñ");
    CHECK_INT(jtextcomponent_get_caret_position(t), 5);
    DocumentFilter dg = documentfilter_digits_only();
    jtextcomponent_set_document_filter(t, &dg);
    jtextfield_set_text(t, "");
    nswtest_type("a1b2c3");
    CHECK_STR(jtextfield_get_text(t), "123");
    CHECK_INT(jtextcomponent_get_caret_position(t), 3);
}

/* a custom filter: rejects removals of the first 3 characters (a fixed prefix) */
static void prefix_remove(FilterBypass *fb, int off, int len, void *d) {
    (void)d;
    if (off < 3) {
        len -= 3 - off;
        off = 3;
    }
    if (len > 0) {
        filterbypass_remove(fb, off, len);
    }
}
static void prefix_replace(FilterBypass *fb, int off, int len, const char *text, void *d) {
    (void)d;
    if (off < 3) {
        return;
    }
    filterbypass_replace(fb, off, len, text);
}
static void test_filter_custom(void) {
    JTextField *t = field_in_frame("ID-");
    DocumentFilter f = {
        .remove = prefix_remove,
        .replace = prefix_replace,
        .insert_string = NULL,
    };
    jtextcomponent_set_document_filter(t, &f);
    nswtest_press("END");
    nswtest_type("42");
    CHECK_STR(jtextfield_get_text(t), "ID-42");
    for (int i = 0; i < 6; i++) {
        nswtest_press("BACK_SPACE");
    }
    CHECK_STR(jtextfield_get_text(t), "ID-");
    nswtest_press("HOME");
    nswtest_type("x"); /* insert_string NULL -> replace(): refused at 0 */
    CHECK_STR(jtextfield_get_text(t), "ID-");
}

static void test_textarea_filter_append(void) {
    JTextArea *a = jtextarea_new(5, 20);
    test_frame(jscrollpane_new(a), 40, 10);
    DocumentFilter f = documentfilter_max_length(10);
    jtextcomponent_set_document_filter(a, &f);
    jtextarea_append(a, "line1\n");
    jtextarea_append(a, "line2\nline3");
    CHECK_STR(jtextarea_get_text(a), "line1\nline");
    CHECK_INT(jtextarea_get_line_count(a), 2);
}

static void test_bracketed_paste(void) {
    JTextArea *a = jtextarea_new(5, 30);
    JButton *ok = jbutton_new("OK");
    JPanel *p = jpanel_new_layout(borderlayout_new());
    jcontainer_add_with_constraints(p, a, BorderLayout_CENTER);
    jcontainer_add_with_constraints(p, ok, BorderLayout_SOUTH);
    JFrame *f = test_frame(p, 40, 12);
    jframe_set_default_button(f, ok);
    jcomponent_request_focus(a);
    nswtest_paste("one\r\ntwo\rthree");
    CHECK_STR(jtextarea_get_text(a), "one\ntwo\nthree");
    /* one edit: a single undo removes the whole paste */
    nswtest_press("ctrl Z");
    CHECK_STR(jtextarea_get_text(a), "");
}

static int g_value_events;
static char g_last_value[64];
static void on_value(PropertyChangeEvent *e, void *d) {
    (void)d;
    g_value_events++;
    if (e->new_value != NULL) {
        snprintf(g_last_value, sizeof g_last_value, "%s", e->new_value);
    } else {
        g_last_value[0] = '\0';
    }
}
static void test_formatted_value_property(void) {
    JFormattedTextField *f = jformattedtextfield_new_number(FormattedTextField_INTEGER, 8);
    jformattedtextfield_set_range(f, 0, 100);
    JTextField *other = jtextfield_new(5);
    JPanel *p = jpanel_new();
    jcontainer_add(p, f);
    jcontainer_add(p, other);
    test_frame(p, 40, 6);
    g_value_events = 0;
    jcomponent_add_property_change_listener_for(f, "value", on_value, NULL);
    jcomponent_request_focus(f);
    nswtest_press("ctrl A");
    nswtest_type("42");
    nswtest_press("TAB"); /* focus lost: commit */
    CHECK_INT(jformattedtextfield_get_value(f), 42);
    CHECK_INT(g_value_events, 1);
    CHECK_STR(g_last_value, "42");
    jcomponent_request_focus(f);
    nswtest_press("ctrl A");
    nswtest_type("500"); /* out of range: reverted */
    nswtest_press("TAB");
    CHECK_STR(jtextfield_get_text(f), "42");
    CHECK_INT(g_value_events, 1);
    jformattedtextfield_set_value(f, 7);
    CHECK_INT(g_value_events, 2);
    CHECK_STR(g_last_value, "7");
}

static void test_mask(void) {
    JFormattedTextField *f = jformattedtextfield_new_mask("(###) UU");
    test_frame(f, 30, 5);
    jcomponent_request_focus(f);
    nswtest_type("12x3ab");
    CHECK_STR(jtextfield_get_text(f), "(123) AB");
    CHECK(jformattedtextfield_is_edit_valid(f));
}

static void test_paste_into_non_text(void) {
    /* pasting over a list types the characters (type-ahead), never Enter */
    const char *items[] = {"apple", "banana", "cherry"};
    JList *l = jlist_new_items(items, 3);
    test_frame(l, 30, 8);
    jcomponent_request_focus(l);
    nswtest_paste("c");
    CHECK_STR(jlist_get_selected_value(l), "cherry");
}

int main(void) {
    RUN(test_typing_and_editing);
    RUN(test_selection_and_clipboard);
    RUN(test_filter_max_length);
    RUN(test_filter_upper_digits);
    RUN(test_filter_custom);
    RUN(test_textarea_filter_append);
    RUN(test_bracketed_paste);
    RUN(test_formatted_value_property);
    RUN(test_mask);
    RUN(test_paste_into_non_text);
    return TEST_REPORT();
}
