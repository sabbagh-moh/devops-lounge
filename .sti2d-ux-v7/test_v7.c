#include "engine.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
static void parse(const char*s,Expr*e){ParseError err={0};if(!expr_parse(s,e,&err)){fprintf(stderr,"%s: %s (%d)\n",s,err.message,err.position);assert(0);}}
static void near(double a,double b){assert(fabs(a-b)<1e-8*(1+fabs(a)+fabs(b)));}
int main(void){
 Expr e;double v;SignTable st;VariationTable vt;
 parse("g(x)=(2x+3)/(x-1)",&e);assert(e.kind==EK_RATIONAL);near(e.n[0],3);near(e.n[1],2);
 parse("gx=(2x+3)/(x-1)",&e);near(e.d[0],-1);
 parse("g x = (2x+3)/(x-1)",&e);near(e.n[1],2);
 parse("(2x+3)/(x-1)",&e);assert(expr_eval(&e,2,&v));near(v,7);assert(expr_derivative(&e,2,&v));near(v,-5);
 assert(expr_sign_table(&e,&st)&&st.n==2);near(st.x[0],-1.5);near(st.x[1],1);assert(st.excluded[1]);
 assert(expr_variation_table(&e,&vt)&&vt.n==1);near(vt.x[0],1);assert(vt.signs[0]==-1&&vt.signs[1]==-1);
 Expr sh;assert(expr_shift(&e,1,&sh));assert(expr_sign_table(&sh,&st));near(st.x[0],-4);
 parse("ln(2x-4)",&e);assert(!expr_domain(&e,2));assert(expr_sign_table(&e,&st));near(st.x[0],2);near(st.x[1],2.5);
 parse("x^2-5x+6",&e);assert(expr_sign_table(&e,&st));near(st.x[0],2);near(st.x[1],3);assert(expr_variation_table(&e,&vt));near(vt.x[0],2.5);
 parse("f(x)=exp(2x-1)",&e);assert(expr_derivative(&e,0,&v));near(v,2*exp(-1));
 ParseError er={0};assert(!expr_parse("g(x)=sin(x)",&e,&er));
 puts("V7: parser, equations, domain, derivatives, tables OK");return 0;
}
