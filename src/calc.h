#ifndef CALC_H
#define CALC_H

#include <gtk/gtk.h>
#include "blurred_theme.h"

typedef struct {
    GtkApplication *app;
    GtkWidget *window;
    GtkWidget *expr_entry;
    GtkWidget *result_label;
    GtkWidget *sci_revealer;
    GtkWidget *sci_toggle_btn;
    GtkWidget *history_list;
    double last_ans;
    gboolean has_ans;
} CalcState;

/* calc_eval.c */
gboolean calc_evaluate_expression(const char *expr, double ans_val, double *out_result, char **out_error);

/* calc_squircle.c */
void on_draw_calc_surface(GtkDrawingArea *area, cairo_t *cr, int width, int height, gpointer data);
void on_draw_calc_card(GtkDrawingArea *area, cairo_t *cr, int width, int height, gpointer data);

/* calc_ui.c */
void activate_calc(GtkApplication *app, gpointer user_data);

#endif
