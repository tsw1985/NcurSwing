/* JTree: navigation, models and editing (F2, validation, custom models). */
#include "check.h"

static JTree *g_tree;
static DefaultMutableTreeNode *g_root;
static DefaultMutableTreeNode *g_docs;
static DefaultMutableTreeNode *g_a;

static void make_tree(void) {
    g_root = defaultmutabletreenode_new("root");
    g_docs = defaultmutabletreenode_new("docs");
    g_a = defaultmutabletreenode_new("a.txt");
    defaultmutabletreenode_add(g_root, g_docs);
    defaultmutabletreenode_add(g_docs, g_a);
    defaultmutabletreenode_add(g_docs, defaultmutabletreenode_new("b.txt"));
    defaultmutabletreenode_add(g_root, defaultmutabletreenode_new("src"));
    g_tree = jtree_new_root(g_root);
    test_frame(jscrollpane_new(g_tree), 40, 14);
    jcomponent_request_focus(g_tree);
    jtree_set_selected_node(g_tree, g_root);
    nswtest_flush();
}

static void test_navigation(void) {
    make_tree();
    CHECK_INT(jtree_get_row_count(g_tree), 3); /* root, docs, src */
    nswtest_press("DOWN");
    CHECK(jtree_get_selected_node(g_tree) == g_docs);
    nswtest_press("RIGHT"); /* expand */
    CHECK(jtree_is_expanded(g_tree, g_docs));
    CHECK_INT(jtree_get_row_count(g_tree), 5);
    CHECK_SCREEN("a.txt");
    nswtest_press("RIGHT"); /* first child */
    CHECK(jtree_get_selected_node(g_tree) == g_a);
    nswtest_press("LEFT"); /* parent */
    CHECK(jtree_get_selected_node(g_tree) == g_docs);
    nswtest_press("LEFT"); /* collapse */
    CHECK(!jtree_is_expanded(g_tree, g_docs));
    nswtest_type("s"); /* type-ahead */
    CHECK_STR(defaultmutabletreenode_to_string(jtree_get_selected_node(g_tree)), "src");
}

static void test_editing(void) {
    make_tree();
    nswtest_press("F2");
    CHECK(!jtree_is_editing(g_tree)); /* not editable by default */
    jtree_set_editable(g_tree, true);
    jtree_set_selected_node(g_tree, g_docs);
    nswtest_press("F2");
    CHECK(jtree_is_editing(g_tree));
    CHECK(jtree_get_editing_node(g_tree) == g_docs);
    nswtest_press("ctrl A");
    nswtest_type("documents");
    nswtest_press("ENTER");
    CHECK(!jtree_is_editing(g_tree));
    CHECK_STR(defaultmutabletreenode_to_string(g_docs), "documents");
    CHECK_SCREEN("documents");
    CHECK(nswtest_focus_owner() == (JComponent *)g_tree);
    nswtest_press("F2");
    nswtest_type("zzz");
    nswtest_press("ESCAPE");
    CHECK_STR(defaultmutabletreenode_to_string(g_docs), "documents");
}

static bool not_empty(const char *t, void *d) {
    (void)d;
    return *t != 0;
}
static void test_editing_validation(void) {
    make_tree();
    jtree_set_editable(g_tree, true);
    jtree_set_cell_editor(g_tree, defaultcelleditor_new_validated(not_empty, NULL));
    CHECK(jtree_start_editing_at_node(g_tree, g_docs));
    nswtest_press("ctrl A");
    nswtest_press("DELETE");
    nswtest_press("ENTER");
    CHECK(jtree_is_editing(g_tree)); /* empty names are refused */
    CHECK(!jtree_stop_editing(g_tree));
    nswtest_type("x");
    CHECK(jtree_stop_editing(g_tree));
    CHECK_STR(defaultmutabletreenode_to_string(g_docs), "x");
}

/* custom model: three fixed nodes whose names live in an array */
static char g_names[3][32] = {"Root", "One", "Two"};
static void *cm_root(void *d) {
    (void)d;
    return g_names[0];
}
static int cm_count(void *d, void *n) {
    (void)d;
    if (n == g_names[0]) {
        return 2;
    } else {
        return 0;
    }
}
static void *cm_child(void *d, void *n, int i) {
    (void)d;
    (void)n;
    return g_names[1 + i];
}
static bool cm_leaf(void *d, void *n) {
    (void)d;
    return n != g_names[0];
}
static const char *cm_str(void *d, void *n) {
    (void)d;
    return n;
}
static int g_changed;
static void cm_changed(void *d, void *n, const char *v) {
    (void)d;
    snprintf(n, 32, "%s", v);
    g_changed++;
}

static void test_custom_model_editing(void) {
    static const TreeModelFns f = {
        .get_root = cm_root,
        .get_child_count = cm_count,
        .get_child = cm_child,
        .is_leaf = cm_leaf,
        .to_string = cm_str,
        .value_for_path_changed = cm_changed,
    };
    g_tree = jtree_new(treemodel_new_custom(&f, NULL));
    jtree_set_editable(g_tree, true);
    test_frame(g_tree, 30, 10);
    jcomponent_request_focus(g_tree);
    jtree_set_selected_node(g_tree, g_names[2]);
    nswtest_press("F2");
    nswtest_press("ctrl A");
    nswtest_type("Deux");
    nswtest_press("ENTER");
    CHECK_INT(g_changed, 1);
    CHECK_STR(g_names[2], "Deux");
    CHECK_SCREEN("Deux");
}

int main(void) {
    RUN(test_navigation);
    RUN(test_editing);
    RUN(test_editing_validation);
    RUN(test_custom_model_editing);
    return TEST_REPORT();
}
