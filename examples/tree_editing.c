/* Editable JTree (new in 0.4.0): F2 renames the selected node, Enter saves, Esc
 * cancels. Names cannot be empty or contain '/'. Insert adds a child, Delete
 * removes the node. A second tree edits with a combo box (a fixed set of tags).
 * Renaming goes through TreeModel.valueForPathChanged. */
#include <stdio.h>
#include <string.h>
#include <nswing.h>

typedef struct {
    JTree *tree;
    JTree *tags;
    DefaultTreeModel *model;
    JLabel *status;
    int counter;
} App;

static bool valid_name(const char *t, void *d) {
    return *t && !strchr(t, '/');
}

static void on_add(ActionEvent *e, void *d) {
    App *a = d;
    DefaultMutableTreeNode *p = jtree_get_selected_node(a->tree);
    if (!p) {
        return;
    }
    char name[32];
    a->counter++;
    snprintf(name, sizeof name, "new-%d", a->counter);
    DefaultMutableTreeNode *n = defaultmutabletreenode_new(name);
    defaulttreemodel_insert_node_into(a->model, n, p, -1);
    jtree_expand_node(a->tree, p);
    jtree_start_editing_at_node(a->tree, n); /* rename it straight away */
}
static void on_delete(ActionEvent *e, void *d) {
    App *a = d;
    DefaultMutableTreeNode *n = jtree_get_selected_node(a->tree);
    if (!n || !defaultmutabletreenode_get_parent(n)) {
        return;
    }
    defaulttreemodel_remove_node_from_parent(a->model, n);
    defaultmutabletreenode_free(n);
}
static void on_rename(ActionEvent *e, void *d) {
    App *a = d;
    jtree_start_editing_at_node(a->tree, jtree_get_selected_node(a->tree));
}
static void on_stopped(ChangeEvent *e, void *d) {
    App *a = d;
    char buf[128];
    snprintf(buf,
             sizeof buf,
             " Renamed to \"%s\"",
             defaultmutabletreenode_to_string(jtree_get_selected_node(e->source)));
    jlabel_set_text(a->status, buf);
}
static void on_canceled(ChangeEvent *e, void *d) {
    jlabel_set_text(((App *)d)->status, " Rename cancelled");
}

static DefaultMutableTreeNode *dir(DefaultMutableTreeNode *p, const char *name) {
    DefaultMutableTreeNode *n = defaultmutabletreenode_new(name);
    if (p) {
        defaultmutabletreenode_add(p, n);
    }
    return n;
}

int main(void) {
    static App a;
    DefaultMutableTreeNode *root = dir(NULL, "project");
    DefaultMutableTreeNode *src = dir(root, "src");
    DefaultMutableTreeNode *doc = dir(root, "doc");
    dir(src, "main.c");
    dir(src, "util.c");
    dir(src, "util.h");
    dir(doc, "manual.md");
    dir(doc, "notes.txt");
    dir(root, "Makefile");
    a.model = defaulttreemodel_new(root);
    a.tree = jtree_new(a.model);
    jtree_set_editable(a.tree, true);
    CellEditor *ed = defaultcelleditor_new_validated(valid_name, NULL);
    CellEditorListener editor_listener = {
        .editing_stopped = on_stopped,
        .editing_canceled = on_canceled,
        .user_data = &a,
    };
    celleditor_add_cell_editor_listener(ed, &editor_listener);
    jtree_set_cell_editor(a.tree, ed);
    jtree_expand_all(a.tree);
    jtree_set_selected_node(a.tree, root);

    /* second tree: the values come from a combo box */
    DefaultMutableTreeNode *troot = dir(NULL, "tasks");
    dir(troot, "todo");
    dir(troot, "doing");
    dir(troot, "done");
    a.tags = jtree_new_root(troot);
    jtree_set_editable(a.tags, true);
    const char *states[] = {"todo", "doing", "review", "done", "blocked"};
    jtree_set_cell_editor(a.tags, defaultcelleditor_new_combo(states, 5, false));
    jtree_expand_all(a.tags);

    JPanel *buttons = jpanel_new_layout(flowlayout_new_align(FlowLayout_LEFT));
    const struct {
        const char *t;
        ActionListener fn;
    } bs[] = {{"Add child", on_add}, {"Rename (F2)", on_rename}, {"Delete", on_delete}};
    for (int i = 0; i < 3; i++) {
        JButton *b = jbutton_new(bs[i].t);
        jbutton_add_action_listener(b, bs[i].fn, &a);
        jcontainer_add(buttons, b);
    }
    jcomponent_bind_key(a.tree,
                        JComponent_WHEN_FOCUSED,
                        keystroke_parse("INSERT"),
                        action_new("add", on_add, &a));
    jcomponent_bind_key(a.tree,
                        JComponent_WHEN_FOCUSED,
                        keystroke_parse("DELETE"),
                        action_new("del", on_delete, &a));

    JScrollPane *s1 = jscrollpane_new(a.tree);
    JScrollPane *s2 = jscrollpane_new(a.tags);
    jcomponent_set_border(s1,
                          borderfactory_create_titled_border("Files (text editor + validation)"));
    jcomponent_set_border(s2, borderfactory_create_titled_border("States (combo editor)"));
    JSplitPane *split = jsplitpane_new(JSplitPane_HORIZONTAL_SPLIT, s1, s2);
    jsplitpane_set_resize_weight(split, 0.5);
    jsplitpane_set_divider_location_proportional(split, 0.5);

    a.status =
        jlabel_new(" F2: rename · Insert: add child · Delete: remove · Enter: save · Esc: cancel");
    JFrame *f = jframe_new("Editable JTree (0.4.0)");
    jframe_set_default_close_operation(f, JFrame_EXIT_ON_CLOSE);
    jframe_add_with_constraints(f, buttons, BorderLayout_NORTH);
    jframe_add_with_constraints(f, split, BorderLayout_CENTER);
    jframe_add_with_constraints(f, a.status, BorderLayout_SOUTH);
    jframe_set_size(f, 80, 20);
    jframe_set_location_relative_to(f, NULL);
    jframe_set_visible(f, true);
    jcomponent_request_focus(a.tree);
    return nswing_main_loop();
}
