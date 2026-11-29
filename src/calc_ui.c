#include "calc.h"
#include <math.h>

static void format_number_clean(double val, char *buf, size_t len)
{
    if (fabs(val - round(val)) < 1e-11 && fabs(val) < 1e14)
        g_snprintf(buf, len, "%.0f", round(val));
    else
        g_snprintf(buf, len, "%.10g", val);
}

static void on_history_item_clicked(GtkButton *btn, gpointer user_data)
{
    CalcState *state = (CalcState *)user_data;
    const char *val_str = g_object_get_data(G_OBJECT(btn), "hist-val");
    if (val_str && state && state->expr_entry)
    {
        int pos = gtk_editable_get_position(GTK_EDITABLE(state->expr_entry));
        gtk_editable_insert_text(GTK_EDITABLE(state->expr_entry), val_str, -1, &pos);
        gtk_editable_set_position(GTK_EDITABLE(state->expr_entry), pos);
    }
}

static gboolean scroll_history_bottom_idle(gpointer user_data)
{
    GtkWidget *scroll = GTK_WIDGET(user_data);
    if (GTK_IS_SCROLLED_WINDOW(scroll))
    {
        GtkAdjustment *vadj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(scroll));
        if (vadj)
            gtk_adjustment_set_value(vadj, gtk_adjustment_get_upper(vadj));
    }
    return G_SOURCE_REMOVE;
}

static void append_history_entry(CalcState *state, const char *expr, const char *res_str)
{
    if (!state || !state->history_list)
        return;

    char *lbl = g_strdup_printf("%s  =  %s", expr, res_str);
    GtkWidget *row = gtk_button_new_with_label(lbl);
    g_free(lbl);
    gtk_widget_add_css_class(row, "calc-hist-btn");
    gtk_widget_set_halign(row, GTK_ALIGN_END);
    g_object_set_data_full(G_OBJECT(row), "hist-val", g_strdup(res_str), g_free);
    g_signal_connect(row, "clicked", G_CALLBACK(on_history_item_clicked), state);
    gtk_box_append(GTK_BOX(state->history_list), row);
    GtkWidget *scroll = gtk_widget_get_ancestor(state->history_list, GTK_TYPE_SCROLLED_WINDOW);
    if (scroll)
        g_idle_add(scroll_history_bottom_idle, scroll);
}

static void evaluate_current(CalcState *state, gboolean record_history)
{
    if (!state || !state->expr_entry || !state->result_label)
        return;

    const char *expr = gtk_editable_get_text(GTK_EDITABLE(state->expr_entry));
    if (!expr || !*expr)
    {
        gtk_label_set_text(GTK_LABEL(state->result_label), "0");
        return;
    }

    double res = 0.0;
    char *err = NULL;
    if (calc_evaluate_expression(expr, state->last_ans, &res, &err))
    {
        char buf[64];
        format_number_clean(res, buf, sizeof(buf));
        gtk_label_set_text(GTK_LABEL(state->result_label), buf);
        if (record_history)
        {
            state->last_ans = res;
            state->has_ans = TRUE;
            append_history_entry(state, expr, buf);
            gtk_editable_set_text(GTK_EDITABLE(state->expr_entry), buf);
            gtk_editable_set_position(GTK_EDITABLE(state->expr_entry), -1);
        }
    }
    else
    {
        if (record_history)
            gtk_label_set_text(GTK_LABEL(state->result_label), err ? err : "Error");
        g_free(err);
    }
}

static void on_expr_changed(GtkEditable *ed, gpointer user_data)
{
    (void)ed;
    evaluate_current((CalcState *)user_data, FALSE);
}

static void on_expr_activate(GtkEntry *entry, gpointer user_data)
{
    (void)entry;
    evaluate_current((CalcState *)user_data, TRUE);
}

static void on_keypad_btn_clicked(GtkButton *btn, gpointer user_data)
{
    CalcState *state = (CalcState *)user_data;
    const char *tok = g_object_get_data(G_OBJECT(btn), "calc-tok");
    if (!tok || !state || !state->expr_entry)
        return;

    if (g_strcmp0(tok, "AC") == 0)
    {
        gtk_editable_set_text(GTK_EDITABLE(state->expr_entry), "");
        gtk_label_set_text(GTK_LABEL(state->result_label), "0");
        return;
    }
    if (g_strcmp0(tok, "DEL") == 0)
    {
        const char *cur = gtk_editable_get_text(GTK_EDITABLE(state->expr_entry));
        glong len = g_utf8_strlen(cur, -1);
        if (len > 0)
            gtk_editable_delete_text(GTK_EDITABLE(state->expr_entry), (int)(len - 1), (int)len);
        return;
    }
    if (g_strcmp0(tok, "=") == 0)
    {
        evaluate_current(state, TRUE);
        return;
    }

    int pos = gtk_editable_get_position(GTK_EDITABLE(state->expr_entry));
    gtk_editable_insert_text(GTK_EDITABLE(state->expr_entry), tok, -1, &pos);
    gtk_editable_set_position(GTK_EDITABLE(state->expr_entry), pos);
    gtk_widget_grab_focus(state->expr_entry);
}

static void on_sci_toggle_clicked(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    CalcState *state = (CalcState *)user_data;
    gboolean vis = gtk_revealer_get_reveal_child(GTK_REVEALER(state->sci_revealer));
    gtk_revealer_set_reveal_child(GTK_REVEALER(state->sci_revealer), !vis);
    if (!vis)
        gtk_widget_add_css_class(state->sci_toggle_btn, "active");
    else
        gtk_widget_remove_css_class(state->sci_toggle_btn, "active");
}

static GtkWidget *make_key_btn(const char *label, const char *token, const char *extra_css, CalcState *state)
{
    GtkWidget *b = gtk_button_new_with_label(label);
    gtk_widget_add_css_class(b, "calc-key-btn");
    if (extra_css && *extra_css)
        gtk_widget_add_css_class(b, extra_css);
    gtk_widget_set_hexpand(b, TRUE);
    gtk_widget_set_vexpand(b, TRUE);
    g_object_set_data_full(G_OBJECT(b), "calc-tok", g_strdup(token), g_free);
    g_signal_connect(b, "clicked", G_CALLBACK(on_keypad_btn_clicked), state);
    return b;
}

static void on_min_clicked(GtkButton *btn, GtkWindow *win)
{
    (void)btn;
    gtk_window_minimize(win);
}

static void on_close_clicked(GtkButton *btn, GtkWindow *win)
{
    (void)btn;
    gtk_window_close(win);
}

static void load_calc_css(void)
{
    GtkCssProvider *provider = gtk_css_provider_new();
    if (g_file_test("src/calc.css", G_FILE_TEST_EXISTS))
        gtk_css_provider_load_from_path(provider, "src/calc.css");
    else if (g_file_test(DATADIR "/calc.css", G_FILE_TEST_EXISTS))
        gtk_css_provider_load_from_path(provider, DATADIR "/calc.css");

    gtk_style_context_add_provider_for_display(
        gdk_display_get_default(),
        GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(provider);
}

void activate_calc(GtkApplication *app, gpointer user_data)
{
    (void)user_data;
    load_calc_css();

    CalcState *state = g_new0(CalcState, 1);
    state->app = app;
    g_object_set_data_full(G_OBJECT(app), "calc-state", state, g_free);

    GtkWidget *win = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(win), "Blurred Calculator");
    gtk_window_set_decorated(GTK_WINDOW(win), FALSE);
    gtk_window_set_default_size(GTK_WINDOW(win), 460, 620);
    gtk_widget_set_size_request(win, 400, 540);
    gtk_widget_add_css_class(win, "blurred-calc-window");
    state->window = win;

    GtkWidget *overlay = gtk_overlay_new();
    GtkWidget *bg = gtk_drawing_area_new();
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(bg), on_draw_calc_surface, NULL, NULL);
    blurred_theme_register_canvas(bg);
    gtk_overlay_set_child(GTK_OVERLAY(overlay), bg);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_add_css_class(root, "calc-root-box");

    /* Draggable Header */
    GtkWidget *wh = gtk_window_handle_new();
    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);

    GtkWidget *title = gtk_label_new("Calculator");
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    gtk_widget_set_hexpand(title, TRUE);
    gtk_widget_add_css_class(title, "calc-title");

    GtkWidget *sci_btn = gtk_button_new_with_label("Scientific");
    gtk_widget_add_css_class(sci_btn, "calc-pill-btn");
    gtk_widget_set_valign(sci_btn, GTK_ALIGN_CENTER);
    g_signal_connect(sci_btn, "clicked", G_CALLBACK(on_sci_toggle_clicked), state);
    state->sci_toggle_btn = sci_btn;

    GtkWidget *win_ctrl = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_set_valign(win_ctrl, GTK_ALIGN_CENTER);
    gtk_widget_add_css_class(win_ctrl, "calc-win-ctrl");

    GtkWidget *min_b = gtk_button_new_from_icon_name("window-minimize-symbolic");
    GtkWidget *cls_b = gtk_button_new_from_icon_name("window-close-symbolic");
    gtk_widget_add_css_class(min_b, "calc-win-btn");
    gtk_widget_add_css_class(cls_b, "calc-win-btn");
    gtk_widget_set_valign(min_b, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(cls_b, GTK_ALIGN_CENTER);
    gtk_widget_set_size_request(min_b, 30, 30);
    gtk_widget_set_size_request(cls_b, 30, 30);
    g_signal_connect(min_b, "clicked", G_CALLBACK(on_min_clicked), win);
    g_signal_connect(cls_b, "clicked", G_CALLBACK(on_close_clicked), win);

    gtk_box_append(GTK_BOX(win_ctrl), min_b);
    gtk_box_append(GTK_BOX(win_ctrl), cls_b);

    gtk_box_append(GTK_BOX(header), title);
    gtk_box_append(GTK_BOX(header), sci_btn);
    gtk_box_append(GTK_BOX(header), win_ctrl);
    gtk_window_handle_set_child(GTK_WINDOW_HANDLE(wh), header);
    gtk_box_append(GTK_BOX(root), wh);

    /* Display Card (with In-Display Scrollable History Tape at Top) */
    GtkWidget *disp_ov = gtk_overlay_new();
    GtkWidget *disp_bg = gtk_drawing_area_new();
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(disp_bg), on_draw_calc_card, NULL, NULL);
    blurred_theme_register_canvas(disp_bg);
    gtk_overlay_set_child(GTK_OVERLAY(disp_ov), disp_bg);

    GtkWidget *disp_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_margin_start(disp_box, 16);
    gtk_widget_set_margin_end(disp_box, 16);
    gtk_widget_set_margin_top(disp_box, 10);
    gtk_widget_set_margin_bottom(disp_box, 12);

    GtkWidget *h_scroll = gtk_scrolled_window_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(h_scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(h_scroll, -1, 58);
    GtkWidget *h_list = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_widget_set_valign(h_list, GTK_ALIGN_END);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(h_scroll), h_list);
    state->history_list = h_list;

    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_alignment(GTK_ENTRY(entry), 1.0f);
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "Enter expression...");
    gtk_widget_add_css_class(entry, "calc-expr-entry");
    g_signal_connect(entry, "changed", G_CALLBACK(on_expr_changed), state);
    g_signal_connect(entry, "activate", G_CALLBACK(on_expr_activate), state);
    state->expr_entry = entry;

    GtkWidget *res_lbl = gtk_label_new("0");

gtk_widget_set_halign(res_lbl, GTK_ALIGN_END);
gtk_label_set_selectable(GTK_LABEL(res_lbl), TRUE);
gtk_widget_add_css_class(res_lbl, "calc-result-label");
state->result_label = res_lbl;
gtk_box_append(GTK_BOX(disp_box), h_scroll);
gtk_box_append(GTK_BOX(disp_box), entry);
gtk_box_append(GTK_BOX(disp_box), res_lbl);
gtk_overlay_add_overlay(GTK_OVERLAY(disp_ov), disp_box);
gtk_overlay_set_measure_overlay(GTK_OVERLAY(disp_ov), disp_box, TRUE);
gtk_box_append(GTK_BOX(root), disp_ov);
/* Collapsible Scientific Keys */
GtkWidget *rev = gtk_revealer_new();
gtk_revealer_set_transition_type(GTK_REVEALER(rev), GTK_REVEALER_TRANSITION_TYPE_SLIDE_DOWN);
GtkWidget *sci_grid = gtk_grid_new();
gtk_grid_set_row_spacing(GTK_GRID(sci_grid), 6);
gtk_grid_set_column_spacing(GTK_GRID(sci_grid), 6);
gtk_grid_set_column_homogeneous(GTK_GRID(sci_grid), TRUE);
const char *sci_lbls[10] = {"sin", "cos", "tan", "√", "^", "ln", "log", "π", "e", "Ans"};
const char *sci_toks[10] = {"sin(", "cos(", "tan(", "√(", "^", "ln(", "log(", "π", "e", "Ans"};
for (int i = 0; i < 10; i++)
{
gtk_grid_attach(GTK_GRID(sci_grid),
make_key_btn(sci_lbls[i], sci_toks[i], "sci", state),
i % 5, i / 5, 1, 1);
}
gtk_revealer_set_child(GTK_REVEALER(rev), sci_grid);
state->sci_revealer = rev;
gtk_box_append(GTK_BOX(root), rev);
/* Standard Keypad (5x4) */
GtkWidget *grid = gtk_grid_new();
gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
gtk_grid_set_row_homogeneous(GTK_GRID(grid), TRUE);
gtk_grid_set_column_homogeneous(GTK_GRID(grid), TRUE);
gtk_widget_set_vexpand(grid, TRUE);
static const struct { const char *l; const char *t; const char *css; } keys[20] = {
{"AC", "AC", "op"}, {"(", "(", "op"}, {")", ")", "op"}, {"÷", "÷", "op"},
{"7", "7", ""},    {"8", "8", ""},    {"9", "9", ""},    {"×", "×", "op"},
{"4", "4", ""},    {"5", "5", ""},    {"6", "6", ""},    {"−", "−", "op"},
{"1", "1", ""},    {"2", "2", ""},    {"3", "3", ""},    {"+", "+", "op"},
{"0", "0", ""},    {".", ".", ""},    {"⌫", "DEL", "op"},{"=", "=", "eq"}
};
for (int i = 0; i < 20; i++)
{
gtk_grid_attach(GTK_GRID(grid),
make_key_btn(keys[i].l, keys[i].t, keys[i].css, state),
i % 4, i / 4, 1, 1);
}
gtk_box_append(GTK_BOX(root), grid);
gtk_overlay_add_overlay(GTK_OVERLAY(overlay), root);
gtk_overlay_set_measure_overlay(GTK_OVERLAY(overlay), root, TRUE);
gtk_window_set_child(GTK_WINDOW(win), overlay);
gtk_widget_grab_focus(entry);
gtk_window_present(GTK_WINDOW(win));
}
