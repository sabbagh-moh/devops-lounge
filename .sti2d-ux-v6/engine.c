#include "engine.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define EP 1e-10
#define MAX_PARSE_DEPTH 25
static int zero(double x){return fabs(x)<EP;}
static int same(double a,double b){return fabs(a-b)<EP*(1+fabs(a)+fabs(b));}
static Expr invalid_expr(void){Expr e;memset(&e,0,sizeof(e));return e;}
static Expr poly(double a,double b,double c){Expr e=invalid_expr();e.kind=EK_POLY;e.p[0]=a;e.p[1]=b;e.p[2]=c;return e;}
static Expr constant(double k){return poly(k,0,0);}
static Expr variable(void){return poly(0,1,0);}
static int poly_deg(const Expr *e){if(!zero(e->p[2]))return 2;if(!zero(e->p[1]))return 1;return 0;}
static int is_pconstant(const Expr *e){return e->kind==EK_POLY && poly_deg(e)==0;}
static Expr escale(Expr e,double k){for(int i=0;i<3;i++)e.p[i]*=k;e.n[0]*=k;e.n[1]*=k;e.w*=k;return e;}
static int same_arg(const Expr*a,const Expr*b){return same(a->arg[0],b->arg[0])&&same(a->arg[1],b->arg[1]);}
static Expr eadd(Expr a,Expr b){
 if(!a.kind||!b.kind)return invalid_expr();
 if(a.kind==EK_POLY && b.kind==EK_POLY){for(int i=0;i<3;i++)a.p[i]+=b.p[i];return a;}
 if(a.kind==EK_POLY && b.kind!=EK_POLY){Expr t=a;a=b;b=t;}
 if(a.kind==EK_RATIONAL && b.kind==EK_POLY && poly_deg(&b)<=1){
   if(!zero(b.p[1]) && !zero(a.d[1]))return invalid_expr();
   a.n[0]+=b.p[0]*a.d[0]; a.n[1]+=b.p[0]*a.d[1]+b.p[1]*a.d[0];return a;
 }
 if((a.kind==EK_LOG||a.kind==EK_EXP) && b.kind==EK_POLY && poly_deg(&b)<=1){a.p[0]+=b.p[0];a.p[1]+=b.p[1];return a;}
 if(a.kind==EK_LOG && b.kind==EK_LOG && same_arg(&a,&b)){a.w+=b.w;a.p[0]+=b.p[0];a.p[1]+=b.p[1];return a;}
 if(a.kind==EK_RATIONAL&&b.kind==EK_RATIONAL&&same(a.d[0],b.d[0])&&same(a.d[1],b.d[1])){a.n[0]+=b.n[0];a.n[1]+=b.n[1];return a;}
 return invalid_expr();
}
static Expr emul(Expr a,Expr b){
 if(!a.kind||!b.kind)return invalid_expr();
 if(is_pconstant(&a))return escale(b,a.p[0]);
 if(is_pconstant(&b))return escale(a,b.p[0]);
 if(a.kind==EK_POLY&&b.kind==EK_POLY){
    int ad=poly_deg(&a),bd=poly_deg(&b);if(ad+bd>2)return invalid_expr();
    Expr r=constant(0);for(int i=0;i<=ad;i++)for(int j=0;j<=bd;j++)r.p[i+j]+=a.p[i]*b.p[j];return r;
 }
 return invalid_expr();
}
static Expr ediv(Expr a,Expr b){
 if(!a.kind||!b.kind)return invalid_expr();
 if(is_pconstant(&b)){if(zero(b.p[0]))return invalid_expr();return escale(a,1/b.p[0]);}
 if(a.kind==EK_POLY&&b.kind==EK_POLY && poly_deg(&a)<=1 && poly_deg(&b)==1){
   Expr e=invalid_expr();e.kind=EK_RATIONAL;e.n[0]=a.p[0];e.n[1]=a.p[1];e.d[0]=b.p[0];e.d[1]=b.p[1];return e;
 }
 return invalid_expr();
}
static Expr epow(Expr e,int n){
 if(n==0){if(is_pconstant(&e)&&zero(e.p[0]))return invalid_expr();return constant(1);}
 if(n==1)return e;
 if(n==2)return emul(e,e);
 if(n==-1)return ediv(constant(1),e);
 return invalid_expr();
}

typedef struct{const char*s;int i,depth;ParseError*err;} Parser;
static void fail(Parser*p,const char*reason){if(p->err && !p->err->message[0]){snprintf(p->err->message,sizeof(p->err->message),"%s",reason);p->err->position=p->i;}}
static void spaces(Parser*p){while(p->s[p->i]==' '||p->s[p->i]=='\t')p->i++;}
static int starts_atom(char c){return c=='x'||c=='X'||c=='('||c=='l'||c=='e'||isdigit((unsigned char)c)||c=='.'||c==',';}
static Expr sum(Parser*p);
static Expr atom(Parser*p){
 spaces(p);if(p->depth++>MAX_PARSE_DEPTH){fail(p,"Expression trop imbriquee");p->depth--;return invalid_expr();}
 Expr e=invalid_expr();char c=p->s[p->i];
 if(c=='('){p->i++;e=sum(p);spaces(p);if(p->s[p->i]==')')p->i++;else{fail(p,"Parenthese fermante manquante");e=invalid_expr();}}
 else if(c=='x'||c=='X'){p->i++;e=variable();}
 else if((c=='l'&&strncmp(p->s+p->i,"ln(",3)==0) || (c=='e'&&strncmp(p->s+p->i,"exp(",4)==0)){
    int logflag=(c=='l');p->i+=logflag?3:4;Expr arg=sum(p);spaces(p);
    if(p->s[p->i]!=')'){fail(p,"Il manque ')' apres ln/exp");p->depth--;return invalid_expr();}p->i++;
    if(arg.kind!=EK_POLY||poly_deg(&arg)>1){fail(p,"ln/exp : argument ax+b seulement");p->depth--;return invalid_expr();}
    e=invalid_expr();e.kind=logflag?EK_LOG:EK_EXP;e.w=1;e.arg[0]=arg.p[0];e.arg[1]=arg.p[1];
 }
 else if(isdigit((unsigned char)c)||c=='.'||c==','){
    char buf[42];int k=0,dot=0;while(k<40){c=p->s[p->i];if(isdigit((unsigned char)c)){buf[k++]=c;p->i++;}else if((c=='.'||c==',')&&!dot){buf[k++]='.';dot=1;p->i++;}else break;}
    buf[k]=0; if(k==0|| (k==1&&buf[0]=='.')){fail(p,"Nombre invalide");p->depth--;return invalid_expr();}
    e=constant(atof(buf));
 }
 else{fail(p,"Ecriture non reconnue");}
 p->depth--;return e;
}
static Expr unary(Parser*p){spaces(p);if(p->s[p->i]=='+'){p->i++;return unary(p);}if(p->s[p->i]=='-'){p->i++;return escale(unary(p),-1);}Expr e=atom(p);spaces(p);
 if(p->s[p->i]=='^'){
    p->i++;spaces(p);int sign=1;if(p->s[p->i]=='-'){sign=-1;p->i++;}
    if(!isdigit((unsigned char)p->s[p->i])){fail(p,"Puissance entiere attendue");return invalid_expr();}
    int n=0;while(isdigit((unsigned char)p->s[p->i])){n=n*10+p->s[p->i++]-'0';if(n>5)break;}
    n*=sign;e=epow(e,n);if(!e.kind)fail(p,"Puissance non prise en charge (max 2)");
 }
 return e;
}
static Expr term(Parser*p){Expr e=unary(p);for(int j=0;j<90;j++){spaces(p);char c=p->s[p->i];if(c=='*'||c=='/'||starts_atom(c)){
    if(c=='*'||c=='/')p->i++;
    Expr b=unary(p);e=(c=='/')?ediv(e,b):emul(e,b);if(!e.kind){fail(p,"Cette combinaison n'est pas prise en charge");return e;}
 }else break;}return e;}
static Expr sum(Parser*p){Expr e=term(p);for(int j=0;j<90;j++){spaces(p);char c=p->s[p->i];if(c=='+'||c=='-'){p->i++;Expr b=term(p);e=eadd(e,c=='-'?escale(b,-1):b);if(!e.kind){fail(p,"Cette somme n'est pas prise en charge");return e;}}else break;}return e;}
int expr_parse(const char*input,Expr*out,ParseError*err){
 if(err)memset(err,0,sizeof(*err));
 if(!input||!out)return 0;
 const char *s=input;while(isspace((unsigned char)*s))s++;
 /* Recognise any letter-labelled function name such as f(x)=, g(x)=, h(x)=, p(x)= */
 if(isalpha((unsigned char)s[0]) && s[1]=='(' && (s[2]=='x'||s[2]=='X') && s[3]==')'){
   s+=4;while(*s==' ')s++;if(*s=='=')s++;else {if(err)snprintf(err->message,sizeof(err->message),"Il manque '=' apres g(x)");return 0;}
 }
 Parser p={s,0,0,err};Expr e=sum(&p);spaces(&p);
 if(s[p.i]){fail(&p,"Caractere inattendu dans la formule");e=invalid_expr();}
 if(!e.kind && err && !err->message[0])snprintf(err->message,sizeof(err->message),"Expression hors des chapitres pris en charge");
 if(e.kind){*out=e;return 1;}return 0;
}

int expr_domain(const Expr*e,double x){if(!e||!e->kind||!isfinite(x))return 0;
 if(e->kind==EK_RATIONAL)return !zero(e->d[0]+e->d[1]*x);
 if(e->kind==EK_LOG)return e->arg[0]+e->arg[1]*x>0;
 return 1;
}
int expr_eval(const Expr*e,double x,double*out){if(!expr_domain(e,x))return 0;
 double v=e->p[0]+e->p[1]*x+e->p[2]*x*x;
 if(e->kind==EK_RATIONAL)v=(e->n[0]+e->n[1]*x)/(e->d[0]+e->d[1]*x);
 if(e->kind==EK_LOG)v+=e->w*log(e->arg[0]+e->arg[1]*x);
 if(e->kind==EK_EXP)v+=e->w*exp(e->arg[0]+e->arg[1]*x);
 if(!isfinite(v))return 0;
 if(out)*out=v;
 return 1;
}
int expr_derivative(const Expr*e,double x,double*out){if(!expr_domain(e,x))return 0;
 double v=e->p[1]+2*e->p[2]*x;
 if(e->kind==EK_RATIONAL){double den=e->d[0]+e->d[1]*x;v=(e->n[1]*e->d[0]-e->n[0]*e->d[1])/(den*den);}
 if(e->kind==EK_LOG)v+=e->w*e->arg[1]/(e->arg[0]+e->arg[1]*x);
 if(e->kind==EK_EXP)v+=e->w*e->arg[1]*exp(e->arg[0]+e->arg[1]*x);
 if(!isfinite(v))return 0;
 if(out)*out=v;
 return 1;
}
static int sortedadd(double *x,int *n,double v){if(!isfinite(v)||*n>=5)return 0;for(int i=0;i<*n;i++)if(same(x[i],v))return 1;
 int at=*n;while(at>0&&x[at-1]>v){x[at]=x[at-1];at--;}x[at]=v;(*n)++;return 1;}
static int sign_of(double v){return v>EP?1:v<-EP?-1:0;}
static int sign_eval(const Expr*e,double x){double v;if(!expr_eval(e,x,&v))return 0;return sign_of(v);}
static int derivative_sign(const Expr*e,double x){double v;if(!expr_derivative(e,x,&v))return 0;return sign_of(v);}
static double mid_between(double left,double right,int li,int ri){
 if(!li&&!ri)return 0;
 if(!li){double scale=fmax(1,fabs(right));return right-2*scale;}
 if(!ri){double scale=fmax(1,fabs(left));return left+2*scale;}
 return left/2+right/2;
}
static int interval_defined(const Expr*e,double x){return expr_domain(e,x);}
int expr_sign_table(const Expr*e,SignTable*t){if(!e||!t||!e->kind)return 0;memset(t,0,sizeof(*t));
 if(e->kind==EK_POLY){int degree=poly_deg(e);if(degree==1)sortedadd(t->x,&t->n,-e->p[0]/e->p[1]);
 else if(degree==2){double a=e->p[2],b=e->p[1],c=e->p[0],D=b*b-4*a*c;
  if(D>EP){double q=-0.5*(b+copysign(sqrt(D),b));if(zero(q)){sortedadd(t->x,&t->n,-b/(2*a));}else{sortedadd(t->x,&t->n,q/a);sortedadd(t->x,&t->n,c/q);}}
  else if(fabs(D)<=EP)sortedadd(t->x,&t->n,-b/(2*a));
 }}
 else if(e->kind==EK_RATIONAL){if(!zero(e->n[1]))sortedadd(t->x,&t->n,-e->n[0]/e->n[1]);if(!zero(e->d[1]))sortedadd(t->x,&t->n,-e->d[0]/e->d[1]);}
 else if(e->kind==EK_LOG){
    if(!zero(e->p[1]))return 0; /* general ln + linear can have two roots: no pretence */
    if(zero(e->w)){if(!zero(e->arg[1]))sortedadd(t->x,&t->n,-e->arg[0]/e->arg[1]);}
    if(!zero(e->arg[1])&&!zero(e->w)){sortedadd(t->x,&t->n,-e->arg[0]/e->arg[1]);double root=(exp(-e->p[0]/e->w)-e->arg[0])/e->arg[1];sortedadd(t->x,&t->n,root);}
 }
 else if(e->kind==EK_EXP){
   if(!zero(e->p[1]))return 0;
   if(!zero(e->w) && !zero(e->arg[1])){double z=-e->p[0]/e->w;if(z>0)sortedadd(t->x,&t->n,(log(z)-e->arg[0])/e->arg[1]);}
 }
 for(int j=0;j<t->n;j++){t->excluded[j]=!expr_domain(e,t->x[j]);t->zeros[j]=!t->excluded[j] && sign_eval(e,t->x[j])==0;}
 for(int j=0;j<=t->n;j++){
   double x=mid_between(j? t->x[j-1]:0,j<t->n?t->x[j]:0,j>0,j<t->n);
   if(!interval_defined(e,x)){t->signs[j]=0;continue;}
   int sv=sign_eval(e,x);t->signs[j]=(sv==0?2:sv);
 }
 return 1;
}
int expr_variation_table(const Expr*e,VariationTable*t){if(!e||!t||!e->kind)return 0;memset(t,0,sizeof(*t));
 if(e->kind==EK_POLY){if(!zero(e->p[2]))sortedadd(t->x,&t->n,-e->p[1]/(2*e->p[2]));}
 if(e->kind==EK_RATIONAL && !zero(e->d[1]))sortedadd(t->x,&t->n,-e->d[0]/e->d[1]);
 if(e->kind==EK_LOG){
    if(!zero(e->arg[1]))sortedadd(t->x,&t->n,-e->arg[0]/e->arg[1]);
    if(!zero(e->p[1])&&!zero(e->w)&&!zero(e->arg[1])){
       double x=-(e->w*e->arg[1]+e->p[1]*e->arg[0])/(e->p[1]*e->arg[1]);
       if(expr_domain(e,x))sortedadd(t->x,&t->n,x);
    }
 }
 if(e->kind==EK_EXP && !zero(e->p[1]))return 0; /* general affine + exp critical needs log handling */
 for(int j=0;j<t->n;j++)t->excluded[j]=!expr_domain(e,t->x[j]);
 for(int j=0;j<=t->n;j++){
    double x=mid_between(j?t->x[j-1]:0,j<t->n?t->x[j]:0,j>0,j<t->n);
    if(!expr_domain(e,x)){t->signs[j]=0;}else{int sv=derivative_sign(e,x);t->signs[j]=(sv==0?2:sv);}
 }
 return 1;
}
int expr_shift(const Expr *e,double k,Expr*out){if(!e||!out||!e->kind)return 0;*out=*e;
 if(e->kind==EK_RATIONAL){out->n[0]-=k*e->d[0];out->n[1]-=k*e->d[1];}
 else out->p[0]-=k;
 return 1;}
int expr_is_constant(const Expr*e){if(!e)return 0;if(e->kind==EK_POLY)return zero(e->p[1])&&zero(e->p[2]);
 if(e->kind==EK_RATIONAL)return zero(e->n[1]*e->d[0]-e->n[0]*e->d[1]);
 return 0;
}
static void fmt_num(char*buf,size_t cap,double v){if(zero(v))v=0;snprintf(buf,cap,"%.7g",v);}
static void fmt_linear(char*buf,size_t cap,double a,double b){char x[24],y[24];fmt_num(x,sizeof(x),a);fmt_num(y,sizeof(y),b);
 if(zero(a)){snprintf(buf,cap,"%s",y);return;}if(zero(b)){snprintf(buf,cap,"%sx",same(a,1)?"":same(a,-1)?"-":x);return;}
 snprintf(buf,cap,"%sx%+g",same(a,1)?"":same(a,-1)?"-":x,b);
}
static void fmt_poly(char*buf,size_t cap,const Expr *e){char b[128]={0};int used=0;
 if(!zero(e->p[2])){char xx[28];fmt_num(xx,sizeof(xx),e->p[2]);snprintf(b+used,sizeof(b)-used,"%sx^2",same(e->p[2],1)?"":same(e->p[2],-1)?"-":xx);used=(int)strlen(b);}
 if(!zero(e->p[1])){char a[28];fmt_num(a,sizeof(a),fabs(e->p[1]));snprintf(b+used,sizeof(b)-used,"%s%sx",used?(e->p[1]>0?"+":"-"):(e->p[1]<0?"-":""),same(fabs(e->p[1]),1)?"":a);used=(int)strlen(b);}
 if(!zero(e->p[0])||used==0){snprintf(b+used,sizeof(b)-used,"%s%.7g",used&&e->p[0]>0?"+":"",e->p[0]);}
 snprintf(buf,cap,"%s",b);
}
void expr_text(const Expr *e,char*out,size_t cap){if(!e||!out||!cap)return;out[0]=0;
 if(e->kind==EK_POLY){fmt_poly(out,cap,e);return;}
 if(e->kind==EK_RATIONAL){char n[60],d[60];fmt_linear(n,sizeof(n),e->n[1],e->n[0]);fmt_linear(d,sizeof(d),e->d[1],e->d[0]);snprintf(out,cap,"(%s)/(%s)",n,d);return;}
 if(e->kind==EK_LOG||e->kind==EK_EXP){char a[60],p[80];fmt_linear(a,sizeof(a),e->arg[1],e->arg[0]);Expr pol=poly(e->p[0],e->p[1],0);fmt_poly(p,sizeof(p),&pol);char w[24];fmt_num(w,sizeof(w),e->w);
  snprintf(out,cap,"%s%s(%s)%s%s",same(e->w,1)?"":same(e->w,-1)?"-":w,e->kind==EK_LOG?"ln":"exp",a,zero(e->p[0])&&zero(e->p[1])?"":(e->p[1]>0||(zero(e->p[1])&&e->p[0]>0)?"+":""),zero(e->p[0])&&zero(e->p[1])?"":p);
  return;}
 snprintf(out,cap,"Forme non reconnue");
}
void expr_derivative_text(const Expr*e,char*out,size_t cap){out[0]=0;if(!e)return;
 if(e->kind==EK_POLY){Expr d=poly(e->p[1],2*e->p[2],0);fmt_poly(out,cap,&d);return;}
 if(e->kind==EK_RATIONAL){double D=e->n[1]*e->d[0]-e->n[0]*e->d[1];char q[60];fmt_linear(q,sizeof(q),e->d[1],e->d[0]);snprintf(out,cap,"%.7g/(%s)^2",D,q);return;}
 if(e->kind==EK_LOG){char q[60];fmt_linear(q,sizeof(q),e->arg[1],e->arg[0]);snprintf(out,cap,"%.7g/(%s)%+g",e->w*e->arg[1],q,e->p[1]);return;}
 if(e->kind==EK_EXP){char q[60];fmt_linear(q,sizeof(q),e->arg[1],e->arg[0]);snprintf(out,cap,"%.7g exp(%s)%+g",e->w*e->arg[1],q,e->p[1]);}
}
void expr_domain_text(const Expr*e,char*out,size_t cap){out[0]=0;if(!e)return;
 if(e->kind==EK_RATIONAL&&!zero(e->d[1]))snprintf(out,cap,"R sauf x=%.7g",-e->d[0]/e->d[1]);
 else if(e->kind==EK_LOG && !zero(e->arg[1]))snprintf(out,cap,"%.7gx%+.7g > 0",e->arg[1],e->arg[0]);
 else if(e->kind==EK_LOG && e->arg[0]<=0)snprintf(out,cap,"Ensemble vide");
 else snprintf(out,cap,"R (tous les reels)");
}
