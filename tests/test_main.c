#include "../src/calc.h"
#include <math.h>

static void test_calc_expression_evaluator(void)
{
    double res = 0.0;
    char *err = NULL;

    g_assert_true(calc_evaluate_expression("(8 + 4) ÷ 3 × 5 - 2^3", 0.0, &res, &err));
    g_assert_cmpfloat_with_epsilon(res, 12.0, 1e-9);

    g_assert_true(calc_evaluate_expression("sin(30) + cos(60) + √(16)", 0.0, &res, &err));
    g_assert_cmpfloat_with_epsilon(res, 5.0, 1e-9);

    g_assert_true(calc_evaluate_expression("Ans * 2", 21.0, &res, &err));
    g_assert_cmpfloat_with_epsilon(res, 42.0, 1e-9);

    g_assert_false(calc_evaluate_expression("10 / 0", 0.0, &res, &err));
    g_assert_nonnull(err);
    g_free(err);
}

static void test_calc_cairo_render(void)
{
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 460, 620);
    cairo_t *cr = cairo_create(surf);
    on_draw_calc_surface(NULL, cr, 460, 620, NULL);
    on_draw_calc_card(NULL, cr, 380, 140, NULL);
    g_assert_cmpint(cairo_status(cr), ==, CAIRO_STATUS_SUCCESS);
    cairo_destroy(cr);
    cairo_surface_destroy(surf);
}

int main(int argc, char **argv)
{
    g_setenv("GSK_RENDERER", "cairo", FALSE);
    g_setenv("GTK_A11Y", "none", FALSE);
    g_test_init(&argc, &argv, NULL);
    gtk_init();

    g_test_add_func("/calc/expression_evaluator", test_calc_expression_evaluator);
    g_test_add_func("/calc/cairo_render", test_calc_cairo_render);
    return g_test_run();
}
