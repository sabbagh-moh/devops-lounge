#ifndef STI2D_ENGINE_H
#define STI2D_ENGINE_H
#include <stddef.h>

typedef enum { EK_BAD=0, EK_POLY=1, EK_RATIONAL=2, EK_LOG=3, EK_EXP=4 } ExprKind;
typedef struct {
    ExprKind kind;
    double p[3];       /* polynomial contribution, degree <= 2 */
    double n[2];       /* rational numerator n0+n1*x */
    double d[2];       /* rational denominator d0+d1*x */
    double w;          /* coefficient for log or exp */
    double arg[2];     /* arg0+arg1*x inside ln/exp */
} Expr;
typedef struct {
    char message[90];
    int position;
} ParseError;
typedef struct {
    int n;
    double x[5];
    int excluded[5];
    int zeros[5];
    int signs[6]; /* -1 negative, 1 positive, 2 zero, 0 undefined */
} SignTable;
typedef struct {
    int n;
    double x[5];
    int excluded[5];
    int signs[6]; /* sign of derivative: 2 means identically zero */
} VariationTable;

int expr_parse(const char *input, Expr *out, ParseError *err);
int expr_domain(const Expr *e, double x);
int expr_eval(const Expr *e, double x, double *out);
int expr_derivative(const Expr *e, double x, double *out);
int expr_sign_table(const Expr *e, SignTable *t);
int expr_variation_table(const Expr *e, VariationTable *t);
void expr_text(const Expr *e, char *out, size_t cap);
void expr_derivative_text(const Expr *e, char *out, size_t cap);
void expr_domain_text(const Expr *e, char *out, size_t cap);
int expr_shift(const Expr *e, double k, Expr *out);
int expr_is_constant(const Expr *e);
#endif
