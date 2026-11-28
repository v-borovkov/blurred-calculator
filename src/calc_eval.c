#include "calc.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *p;
    double ans;
    const char *err;
} Parser;

static void skip_ws(Parser *ps)
{
    while (*ps->p && isspace((unsigned char)*ps->p))
        ps->p++;
}

static double parse_expr(Parser *ps);

static double parse_primary(Parser *ps)
{
    skip_ws(ps);
    if (ps->err)
        return 0.0;

    if (*ps->p == '(')
    {
        ps->p++;
        double v = parse_expr(ps);
        skip_ws(ps);
        if (*ps->p == ')')
            ps->p++;
        else if (!ps->err)
            ps->err = "Missing ')'";
        return v;
    }

    /* Unicode square root symbol √ */
    if (g_str_has_prefix(ps->p, "√"))
    {
        ps->p += strlen("√");
        double v = parse_primary(ps);
        if (v < 0.0)
        {
            ps->err = "Negative sqrt";
            return 0.0;
        }
        return sqrt(v);
    }

    /* Unicode pi symbol π */
    if (g_str_has_prefix(ps->p, "π"))
    {
        ps->p += strlen("π");
        return G_PI;
    }

    if (isalpha((unsigned char)*ps->p))
    {
        const char *start = ps->p;
        while (isalpha((unsigned char)*ps->p))
            ps->p++;
        size_t len = (size_t)(ps->p - start);

        if (len == 2 && g_ascii_strncasecmp(start, "pi", 2) == 0)
            return G_PI;
        if (len == 1 && (*start == 'e' || *start == 'E'))
            return G_E;
        if (len == 3 && g_ascii_strncasecmp(start, "ans", 3) == 0)
            return ps->ans;

        skip_ws(ps);
        if (*ps->p != '(')
        {
            ps->err = "Unknown symbol";
            return 0.0;
        }
        ps->p++;
        double arg = parse_expr(ps);
        skip_ws(ps);
        if (*ps->p == ')')
            ps->p++;
        else
        {
            ps->err = "Missing ')'";
            return 0.0;
        }

        if (len == 4 && g_ascii_strncasecmp(start, "sqrt", 4) == 0)
        {
            if (arg < 0.0) { ps->err = "Negative sqrt"; return 0.0; }
            return sqrt(arg);
        }
        if (len == 3 && g_ascii_strncasecmp(start, "sin", 3) == 0)
            return sin(arg * G_PI / 180.0);
        if (len == 3 && g_ascii_strncasecmp(start, "cos", 3) == 0)
            return cos(arg * G_PI / 180.0);
        if (len == 3 && g_ascii_strncasecmp(start, "tan", 3) == 0)
            return tan(arg * G_PI / 180.0);
        if (len == 2 && g_ascii_strncasecmp(start, "ln", 2) == 0)
        {
            if (arg <= 0.0) { ps->err = "Domain error"; return 0.0; }
            return log(arg);
        }
        if (len == 3 && g_ascii_strncasecmp(start, "log", 3) == 0)
        {
            if (arg <= 0.0) { ps->err = "Domain error"; return 0.0; }
            return log10(arg);
        }

        ps->err = "Unknown function";
        return 0.0;
    }

    if (isdigit((unsigned char)*ps->p) || *ps->p == '.')
    {
        char *endptr = NULL;
        double val = g_ascii_strtod(ps->p, &endptr);
        if (endptr == ps->p)
        {
            ps->err = "Invalid number";
            return 0.0;
        }
        ps->p = endptr;
        return val;
    }

    ps->err = "Syntax error";
    return 0.0;
}

static double parse_unary(Parser *ps)
{
    skip_ws(ps);
    if (*ps->p == '+')
    {
        ps->p++;
        return parse_unary(ps);
    }
    if (*ps->p == '-')
    {
        ps->p++;
        return -parse_unary(ps);
    }
    return parse_primary(ps);
}

static double parse_power(Parser *ps)
{
    double base = parse_unary(ps);
    skip_ws(ps);
    if (*ps->p == '^')
    {
        ps->p++;
        double exp = parse_power(ps);
        return pow(base, exp);
    }
    return base;
}

static double parse_term(Parser *ps)
{
    double left = parse_power(ps);
    while (!ps->err)
    {
        skip_ws(ps);
        if (*ps->p == '*')
        {
            ps->p++;
            left *= parse_power(ps);
        }
        else if (g_str_has_prefix(ps->p, "×"))
        {
            ps->p += strlen("×");
            left *= parse_power(ps);
        }
        else if (*ps->p == '/')
        {
            ps->p++;
            double r = parse_power(ps);
            if (fabs(r) < 1e-15) { ps->err = "Division by zero"; return 0.0; }
            left /= r;
        }
        else if (g_str_has_prefix(ps->p, "÷"))
        {
            ps->p += strlen("÷");
            double r = parse_power(ps);
            if (fabs(r) < 1e-15) { ps->err = "Division by zero"; return 0.0; }
            left /= r;
        }
        else if (*ps->p == '%')
        {
            ps->p++;
            left = fmod(left, parse_power(ps));
        }
        else
        {
            break;
        }
    }
    return left;
}

static double parse_expr(Parser *ps)
{
    double left = parse_term(ps);
    while (!ps->err)
    {
        skip_ws(ps);
        if (*ps->p == '+')
        {
            ps->p++;
            left += parse_term(ps);
        }
        else if (*ps->p == '-')
        {
            ps->p++;
            left -= parse_term(ps);
        }
        else if (g_str_has_prefix(ps->p, "−"))
        {
            ps->p += strlen("−");
            left -= parse_term(ps);
        }
        else
        {
            break;
        }
    }
    return left;
}

gboolean calc_evaluate_expression(const char *expr, double ans_val, double *out_result, char **out_error)
{
    if (!expr || !*expr)
    {
        if (out_error) *out_error = g_strdup("Empty");
        return FALSE;
    }

    Parser ps = {expr, ans_val, NULL};
    double res = parse_expr(&ps);
    skip_ws(&ps);

    if (!ps.err && *ps.p != '\0')
        ps.err = "Unexpected character";

    if (ps.err || !isfinite(res))
    {
        if (out_error)
            *out_error = g_strdup(ps.err ? ps.err : "Math error");
        return FALSE;
    }

    if (fabs(res) < 1e-14)
        res = 0.0;

    if (out_result)
        *out_result = res;
    return TRUE;
}
