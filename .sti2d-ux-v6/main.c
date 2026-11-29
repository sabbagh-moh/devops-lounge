#include <eadk.h>
#include "engine.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <stdarg.h>

const char eadk_app_name[]
#if PLATFORM_DEVICE
__attribute__((section(".rodata.eadk_app_name")))
#endif
= "STI2D MATHS UX";
const uint32_t eadk_api_level
#if PLATFORM_DEVICE
__attribute__((section(".rodata.eadk_api_level")))
#endif
= 0;

#define WW 320
#define HH 240
#define BG 0x0842
#define CARD 0x1926
#define CARD2 0x29aa
#define BORDER 0x39cc
#define WHITE 0xffff
#define MUTED 0xad75
#define BLUE 0x64bf
#define CYAN 0x0e9c
#define GREEN 0x4ea9
#define AMBER 0xfd46
#define RED 0xe9a9
#define MAX_PAGE 32
#define TEXT_COLS 32
static int zero(double v){return fabs(v)<1e-10;}

static bool app_exit=false;
static Expr current;
static bool has_current=false;
static Expr table_expr;
static bool use_table_expr=false;
static char function_name='f';
static char formula_entered[130]="";

typedef enum {P_TEXT=0,P_SIGN=1,P_VARIATION=2,P_FORMULA=3} PageKind;
typedef struct {char title[36],eq[144],body[490];PageKind kind;} Page;
static Page pages[MAX_PAGE];
static int page_n=0;
static void fill(int x,int y,int w,int h,eadk_color_t c){if(x<0||y<0||w<=0||h<=0||x+w>WW||y+h>HH)return;eadk_display_push_rect_uniform((eadk_rect_t){(uint16_t)x,(uint16_t)y,(uint16_t)w,(uint16_t)h},c);}
static void rounded(int x,int y,int w,int h,int radius,eadk_color_t c){
 if(radius>h/2)radius=h/2;
 if(radius>w/2)radius=w/2;
 for(int j=0;j<h;j++){int inset=0;
  if(j<radius){double yy=radius-j-0.5;inset=radius-(int)sqrt((double)radius*radius-yy*yy);}
  else if(j>=h-radius){double yy=j-(h-radius)+0.5;inset=radius-(int)sqrt((double)radius*radius-yy*yy);}
  int x0=x+inset,w0=w-2*inset;if(x0>=0&&w0>0&&x0+w0<=WW&&y+j>=0&&y+j<HH)fill(x0,y+j,w0,1,c);
 }
}
static void text_at(const char*s,int x,int y,bool large,eadk_color_t fg,eadk_color_t bg){if(s&&*s&&x>=0&&y>=0&&x<WW&&y<HH)eadk_display_draw_string(s,(eadk_point_t){(uint16_t)x,(uint16_t)y},large,fg,bg);}
static void base(void){fill(0,0,320,240,BG);}
static void hline(int x,int y,int w,eadk_color_t c){if(w>0)fill(x,y,w,1,c);}
static void line(int x0,int y0,int x1,int y1,eadk_color_t c){int dx=abs(x1-x0),sx=x0<x1?1:-1;int dy=-abs(y1-y0),sy=y0<y1?1:-1;int err=dx+dy;
 for(;;){if(x0>=0&&x0<WW&&y0>=0&&y0<HH)fill(x0,y0,1,1,c);if(x0==x1&&y0==y1)break;int e2=2*err;if(e2>=dy){err+=dy;x0+=sx;}if(e2<=dx){err+=dx;y0+=sy;}}
}
static void box_header(const char*heading,const char*section){
 size_t n=strlen(heading);
 bool large=n<=12;
 char safe[37];snprintf(safe,sizeof(safe),"%.29s",heading);
 text_at(safe,13,large?9:14,large,WHITE,BG);
 if(section&&n<14){char sub[14];snprintf(sub,sizeof(sub),"%.7s",section);text_at(sub,239,14,false,BLUE,BG);}
 hline(13,36,294,BORDER);
}
static void footer(const char*s){fill(0,211,320,29,BG);hline(13,211,294,BORDER);if(s){char msg[46];snprintf(msg,sizeof(msg),"%.39s",s);text_at(msg,12,217,false,MUTED,BG);}}
static void text_wrap(const char*s,int x,int y,int width,int first,int max,eadk_color_t fg,eadk_color_t bg){
 char lines[42][38];int n=0,p=0;memset(lines,0,sizeof(lines));if(width>33)width=33;if(width<8)width=8;
 for(const char*t=s;*t&&n<41;t++){
  if(*t=='\n'){lines[n++][p]=0;p=0;continue;}
  if(p>=width){int cut=p;while(cut>width/2 && lines[n][cut-1]!=' ')cut--;
    if(cut>width/2){char remain[38]={0};strncpy(remain,lines[n]+cut,sizeof(remain)-1);lines[n][cut-1]=0;n++;if(n>=41)break;p=(int)strlen(remain);memcpy(lines[n],remain,p+1);}
    else{lines[n++][p]=0;if(n>=41)break;p=0;}}
  if(p<37)lines[n][p++]=*t;
 }
 if(n<42)lines[n++][p]=0;
 for(int i=first;i<n&&i<first+max;i++)text_at(lines[i],x,y+(i-first)*18,false,fg,bg);
}
/* Symbols drawn rather than relying on missing Unicode font glyphs. */
static void infinity_draw(int x,int y,eadk_color_t c){for(int i=0;i<42;i++){double t=6.283185307179586*i/42;
 int xx=x+10+(int)(9*sin(t)/(1+cos(t)*cos(t)));int yy=y+5+(int)(5*cos(t)*sin(t));
 if(xx>=0&&yy>=0&&xx<319&&yy<239)fill(xx,yy,2,2,c);
}}
static void relation_glyph(int x,int y,char sign,eadk_color_t c){
  if(sign=='<'){line(x+8,y+1,x+1,y+7,c);line(x+1,y+7,x+8,y+13,c);}
  else{line(x+1,y+1,x+8,y+7,c);line(x+8,y+7,x+1,y+13,c);}
  hline(x+1,y+17,10,c);
}
static int math_write(const char*s,int x,int y,eadk_color_t fg,eadk_color_t bg){int xx=x;
 for(int i=0;s[i]&&xx<307;i++){
  if((s[i]=='<'||s[i]=='>')&&s[i+1]=='='){relation_glyph(xx,y,s[i],fg);xx+=15;i++;}
  else if(s[i]=='^'&&(s[i+1]=='2'||s[i+1]=='3')){char b[]={s[++i],0};text_at(b,xx,y-8,false,fg,bg);xx+=8;}
  else if(s[i]=='~'){infinity_draw(xx,y+2,fg);xx+=20;}
  else {char b[]={s[i],0};text_at(b,xx,y,false,fg,bg);xx+=10;}
 }
 return xx;
}
static void fraction(const char*n,const char*d,int x,int top,int maxwidth,eadk_color_t fg,eadk_color_t bg){
 int nlen=(int)strlen(n),dlen=(int)strlen(d);int width=12+10*(nlen>dlen?nlen:dlen);if(width>maxwidth)width=maxwidth;
 int nx=x+(width-(int)(nlen*10))/2,dx=x+(width-(int)(dlen*10))/2;
 if(nx<x)nx=x;
 if(dx<x)dx=x;
 math_write(n,nx,top,fg,bg);hline(x,top+18,width,fg);math_write(d,dx,top+23,fg,bg);
}
static void short_num(double x,char*out,size_t size){if(fabs(x)<1e-10)x=0;snprintf(out,size,"%.5g",x);}
static void display_function_expr(const Expr *e,int x,int y,eadk_color_t fg,eadk_color_t bg){
 char form[145];char lead[16];snprintf(lead,sizeof(lead),"%c(x)=",function_name);
 int next=math_write(lead,x,y+21,fg,bg);
 if(e->kind==EK_RATIONAL){char n[60],d[60];Expr n_e={.kind=EK_POLY,.p={e->n[0],e->n[1],0}};Expr d_e={.kind=EK_POLY,.p={e->d[0],e->d[1],0}};
  expr_text(&n_e,n,sizeof(n));expr_text(&d_e,d,sizeof(d));fraction(n,d,next+3,y,WW-next-20,fg,bg);
 }else{expr_text(e,form,sizeof(form));math_write(form,next+3,y+21,fg,bg);}
}
static eadk_key_t wait_key(void){for(;;){eadk_keyboard_state_t st=eadk_keyboard_scan();
  static const eadk_key_t supported[]={eadk_key_home,eadk_key_back,eadk_key_ok,eadk_key_exe,eadk_key_up,eadk_key_down,eadk_key_left,eadk_key_right,eadk_key_alpha,eadk_key_toolbox,eadk_key_backspace,eadk_key_xnt,eadk_key_ln,eadk_key_exp,eadk_key_log,eadk_key_power,eadk_key_square,eadk_key_sqrt,eadk_key_pi,eadk_key_left_parenthesis,eadk_key_right_parenthesis,eadk_key_multiplication,eadk_key_division,eadk_key_plus,eadk_key_minus,eadk_key_dot,eadk_key_comma,eadk_key_zero,eadk_key_one,eadk_key_two,eadk_key_three,eadk_key_four,eadk_key_five,eadk_key_six,eadk_key_seven,eadk_key_eight,eadk_key_nine};
  for(size_t i=0;i<sizeof(supported)/sizeof(supported[0]);i++)if(eadk_keyboard_key_down(st,supported[i])){
   eadk_key_t k=supported[i];for(int j=0;j<90;j++){if(!eadk_keyboard_key_down(eadk_keyboard_scan(),k))break;eadk_timing_msleep(10);}return k;}
  eadk_timing_msleep(16);
 }}
static int k_is_digit(eadk_key_t k){const eadk_key_t digits[]={eadk_key_zero,eadk_key_one,eadk_key_two,eadk_key_three,eadk_key_four,eadk_key_five,eadk_key_six,eadk_key_seven,eadk_key_eight,eadk_key_nine};for(int i=0;i<10;i++)if(k==digits[i])return i;return -1;}
static int key_menu(const char*title,const char* const*choices,int n,int first){int selected=(first>=0&&first<n)?first:0;
 while(!app_exit){base();box_header(title,"CHOISIR");int top=selected-2;if(top<0)top=0;if(top>n-4)top=n-4;if(top<0)top=0;
  for(int j=0;j<4 && top+j<n;j++){int i=top+j,y=43+j*41;eadk_color_t c=(i==selected?CARD2:CARD);rounded(10,y,300,38,10,c);
   if(i==selected)rounded(16,y+11,4,16,2,CYAN);
   char line[35];snprintf(line,sizeof(line),"%.29s",choices[i]);text_at(line,28,y+11,false,i==selected?WHITE:MUTED,c);
  }
  char foot[46];snprintf(foot,sizeof(foot),"%d/%d  HAUT/BAS   EXE   BACK",selected+1,n);footer(foot);
  eadk_key_t k=wait_key();if(k==eadk_key_home){app_exit=true;return -1;}
  if(k==eadk_key_back||k==eadk_key_left)return -1;
  if(k==eadk_key_down)selected=(selected+1)%n;
  if(k==eadk_key_up)selected=(selected+n-1)%n;
  if(k==eadk_key_exe||k==eadk_key_ok||k==eadk_key_right)return selected;
 }
 return -1;
}
static void info(const char*title,const char*message){base();box_header(title,"INFO");rounded(10,48,300,144,13,CARD);text_wrap(message,21,62,29,0,7,WHITE,CARD);footer("EXE/BACK RETOUR   HOME SORTIE");while(!app_exit){eadk_key_t k=wait_key();if(k==eadk_key_home){app_exit=true;return;}if(k==eadk_key_back||k==eadk_key_exe||k==eadk_key_ok)return;}}
static void field_insert(char *buf,int *len,int *cursor,const char*s,int limit){size_t add=strlen(s);if(*len+(int)add>limit)return;
 memmove(buf+*cursor+add,buf+*cursor,*len-*cursor+1);memcpy(buf+*cursor,s,add);*len+=(int)add;*cursor+=(int)add;
}
static bool edit_formula(void){char b[128]={0};int len=(int)strlen(formula_entered);if(len>116)len=0;strncpy(b,formula_entered,sizeof(b)-1);int cursor=len;
 while(!app_exit){base();box_header("SAISIR LA FONCTION","ETAPE 1");
  rounded(10,45,300,112,13,CARD);char label[20];snprintf(label,sizeof(label),"%c(x) =",function_name);text_at(label,21,55,true,CYAN,CARD);
  int start=cursor>24?cursor-24:0;if(start>len)start=len;char visible[31]={0};strncpy(visible,b+start,27);
  text_at(visible[0]?visible:"(tape la formule)",21,91,false,visible[0]?WHITE:MUTED,CARD);
  int caret=cursor-start;if(caret>26)caret=26;fill(21+10*caret,108,8,2,BLUE);
  text_at("XNT=x   LN=ln(   EXP=exp(",14,167,false,MUTED,BG);
  text_at("ALPHA : changer f/g/h/p",14,184,false,MUTED,BG);
  footer("EXE OK   TOOLS EXEMPLES   BACK");
  eadk_key_t k=wait_key();if(k==eadk_key_home){app_exit=true;return false;}
  if(k==eadk_key_back)return false;
  if(k==eadk_key_alpha){const char arr[]="fghp";const char *where=strchr(arr,function_name);function_name=(where&&where[1])?where[1]:'f';continue;}
  if(k==eadk_key_toolbox){const char*const ex[]={"1/x","(2x+3)/(x-1)","ln(2x-4)","x^2-5x+6","2ln(x)-x+1","exp(2x-1)"};int q=key_menu("EXEMPLES RAPIDES",ex,6,0);if(q>=0){snprintf(b,sizeof(b),"%s",ex[q]);len=(int)strlen(b);cursor=len;}continue;}
  if(k==eadk_key_left&&cursor>0){cursor--;continue;}if(k==eadk_key_right&&cursor<len){cursor++;continue;}
  if(k==eadk_key_backspace){if(cursor>0){memmove(b+cursor-1,b+cursor,len-cursor+1);cursor--;len--;}continue;}
  if(k==eadk_key_exe||k==eadk_key_ok){if(!len){info("ENTREE VIDE","Saisis le membre droit de la formule. Exemple: g(x)=ln(2x-4), entre seulement ln(2x-4).");continue;}
    char full[150];snprintf(full,sizeof(full),"%c(x)=%s",function_name,b);ParseError err={0};Expr candidate;
    if(!expr_parse(full,&candidate,&err)){
       char msg[220];snprintf(msg,sizeof(msg),"Cette ecriture n'est pas supportee. %s (position %d). Essaie: 1/x, (2x+3)/(x-1), ln(2x-4), x^2-5x+6, 2ln(x)-x+1.",err.message,err.position);info("CORRIGER LA FORMULE",msg);continue;}
    current=candidate;has_current=true;snprintf(formula_entered,sizeof(formula_entered),"%s",b);return true;
  }
  int dig=k_is_digit(k);char toadd[8]={0};
  if(dig>=0){toadd[0]=(char)('0'+dig);}else if(k==eadk_key_xnt)strcpy(toadd,"x");
  else if(k==eadk_key_ln)strcpy(toadd,"ln(");else if(k==eadk_key_exp)strcpy(toadd,"exp(");
  else if(k==eadk_key_left_parenthesis)strcpy(toadd,"(");else if(k==eadk_key_right_parenthesis)strcpy(toadd,")");
  else if(k==eadk_key_power)strcpy(toadd,"^");else if(k==eadk_key_square)strcpy(toadd,"^2");
  else if(k==eadk_key_multiplication)strcpy(toadd,"*");else if(k==eadk_key_division)strcpy(toadd,"/");
  else if(k==eadk_key_plus)strcpy(toadd,"+");else if(k==eadk_key_minus)strcpy(toadd,"-");
  else if(k==eadk_key_dot||k==eadk_key_comma)strcpy(toadd,".");
  if(toadd[0])field_insert(b,&len,&cursor,toadd,116);
 }
 return false;
}
static bool input_value(const char*title,double*out){char b[36]={0};int len=0,cursor=0;
 while(!app_exit){base();box_header("VALEUR DONNEE","ENTREE");rounded(10,49,300,88,12,CARD);char head[38];snprintf(head,sizeof(head),"%.29s",title);text_at(head,20,60,false,MUTED,CARD);
  text_at(len?b:"0",20,89,true,WHITE,CARD);fill(20+cursor*10,115,8,2,CYAN);
  text_at("Ex. : -2,5  ou  0.25",14,156,false,MUTED,BG);footer("EXE VALIDER    DEL EFFACER");
  eadk_key_t k=wait_key();if(k==eadk_key_home){app_exit=true;return false;}if(k==eadk_key_back)return false;
  if(k==eadk_key_left&&cursor>0){cursor--;continue;}if(k==eadk_key_right&&cursor<len){cursor++;continue;}
  if(k==eadk_key_backspace){if(cursor>0){memmove(b+cursor-1,b+cursor,len-cursor+1);cursor--;len--;}continue;}
  if(k==eadk_key_exe||k==eadk_key_ok){char*end=0;double v=strtod(b,&end);if(len&&end!=b&&!*end&&isfinite(v)){*out=v;return true;}info("VALEUR INVALIDE","Entre un nombre reel : par exemple -2.5 ou 0.75.");continue;}
  int dig=k_is_digit(k);char add[3]={0};if(dig>=0)add[0]=(char)('0'+dig);
  else if(k==eadk_key_minus){if(b[0]=='-'){memmove(b,b+1,len);len--;if(cursor>0)cursor--;}else if(len<29){memmove(b+1,b,len+1);b[0]='-';len++;cursor++;}continue;}
  else if((k==eadk_key_dot||k==eadk_key_comma)&&!strchr(b,'.'))add[0]='.';
  if(add[0])field_insert(b,&len,&cursor,add,29);
 }
 return false;
}
static void pages_reset(void){page_n=0;}
static void page_add(PageKind kind,const char*title,const char*eq,const char*body){if(page_n>=MAX_PAGE)return;Page*p=&pages[page_n++];memset(p,0,sizeof(*p));p->kind=kind;
 snprintf(p->title,sizeof(p->title),"%.34s",title?title:"");snprintf(p->eq,sizeof(p->eq),"%.139s",eq?eq:"");snprintf(p->body,sizeof(p->body),"%.480s",body?body:"");
}
static void page_format(PageKind kind,const char*title,const char*body,const char*format,...){char eq[144];va_list a;va_start(a,format);vsnprintf(eq,sizeof(eq),format,a);va_end(a);page_add(kind,title,eq,body);}
static void tag_number(double v,char*b,size_t cap){short_num(v,b,cap);}
static void draw_axis_label(int x,int y,int which,double v){if(which==-1){text_at("-",x-6,y,false,WHITE,CARD);infinity_draw(x+4,y,CYAN);}
 else if(which==1){text_at("+",x-6,y,false,WHITE,CARD);infinity_draw(x+4,y,CYAN);}
 else{char b[22];tag_number(v,b,sizeof(b));int len=(int)strlen(b);text_at(b,x-(len*9)/2,y,false,WHITE,CARD);}
}
static int node_x(int index,int critical_count){int xleft=66,xright=287;return xleft+((xright-xleft)*index)/(critical_count+1);}
static void draw_sign_table(void){SignTable t;const Expr *active=use_table_expr?&table_expr:&current;if(!expr_sign_table(active,&t)){
 text_at("Signe non exact pour",21,89,false,AMBER,CARD);text_at("cette forme de fonction",21,109,false,WHITE,CARD);return;}
 hline(15,100,290,MUTED);hline(15,155,290,MUTED);
 text_at("x",19,77,true,CYAN,CARD);char fn[15];snprintf(fn,sizeof(fn),"%c(x)",use_table_expr?'F':function_name);text_at(fn,14,118,false,WHITE,CARD);
 draw_axis_label(node_x(0,t.n),79,-1,0);
 for(int j=0;j<t.n;j++)draw_axis_label(node_x(j+1,t.n),79,0,t.x[j]);
 draw_axis_label(node_x(t.n+1,t.n),79,1,0);
 for(int j=0;j<=t.n;j++){
   int mid=(node_x(j,t.n)+node_x(j+1,t.n))/2;
   text_at(t.signs[j]==1?"+":t.signs[j]==-1?"-":t.signs[j]==2?"0":"N.D.",mid-5,118,t.signs[j]!=0,t.signs[j]==1?GREEN:t.signs[j]==-1?RED:MUTED,CARD);
 }
 for(int j=0;j<t.n;j++){
   int x=node_x(j+1,t.n);
   if(t.excluded[j]){fill(x-3,104,1,48,AMBER);fill(x+1,104,1,48,AMBER);text_at("||",x-10,174,false,AMBER,CARD);}
   else if(t.zeros[j]){rounded(x-6,117,13,16,5,BLUE);text_at("0",x-4,117,false,BG,BLUE);}
 }
 text_at("0 = racine   || = interdit",19,187,false,MUTED,CARD);
}
static void limit_at_infty(const Expr*e,int direction,char*b,size_t cap){
 if(e->kind==EK_RATIONAL){if(!isfinite(e->n[1]/e->d[1])){snprintf(b,cap,"?");return;}short_num(e->n[1]/e->d[1],b,cap);return;}
 if(e->kind==EK_POLY){int degree=(!zero(e->p[2])?2:!zero(e->p[1])?1:0);
   if(degree==0){short_num(e->p[0],b,cap);return;}int s=(degree==2? (e->p[2]>0?1:-1):((e->p[1]>0?1:-1)*direction));
   snprintf(b,cap,"%s~",s>0?"+":"-");return;
 }
 if(e->kind==EK_LOG){
   if(zero(e->arg[1])){if(e->arg[0]<=0){snprintf(b,cap,"N.D.");return;}
    if(!zero(e->p[1])){int s=(e->p[1]>0?1:-1)*direction;snprintf(b,cap,"%s~",s>0?"+":"-");return;}
    short_num(e->p[0]+e->w*log(e->arg[0]),b,cap);return;}
   if(e->arg[1]*direction<0){snprintf(b,cap,"N.D.");return;}
   if(!zero(e->p[1])){int s=(e->p[1]>0?1:-1)*direction;snprintf(b,cap,"%s~",s>0?"+":"-");return;}
   if(!zero(e->w)){snprintf(b,cap,"%s~",e->w>0?"+":"-");return;}short_num(e->p[0],b,cap);return;
 }
 if(e->kind==EK_EXP){
   if(!zero(e->arg[1]) && e->arg[1]*direction>0){snprintf(b,cap,"%s~",e->w>0?"+":"-");return;}
   short_num(e->p[0]+(zero(e->arg[1])?e->w*exp(e->arg[0]):0),b,cap);return;
 }
 snprintf(b,cap,"?");
}
static void value_at_node(const Expr*e,double x,char*b,size_t cap){double val;if(expr_eval(e,x,&val)){short_num(val,b,cap);return;}
 if(e->kind==EK_RATIONAL && !zero(e->d[1])){
   double N=e->n[0]+e->n[1]*x;if(zero(N)){short_num(e->n[1]/e->d[1],b,cap);return;}
   snprintf(b,cap,"||");return;}
 if(e->kind==EK_LOG){snprintf(b,cap,"||");return;}
 snprintf(b,cap,"N.D.");
}
static void draw_arrow(int x0,int y0,int x1,int y1,eadk_color_t c){line(x0,y0,x1,y1,c);int dx=x1-x0,dy=y1-y0;double angle=atan2((double)dy,(double)dx);
 line(x1,y1,x1-(int)(7*cos(angle-0.6)),y1-(int)(7*sin(angle-0.6)),c);
 line(x1,y1,x1-(int)(7*cos(angle+0.6)),y1-(int)(7*sin(angle+0.6)),c);
}
static void draw_variation_table(void){VariationTable t;if(!expr_variation_table(&current,&t)){
 text_at("Variations non exactes",21,92,false,AMBER,CARD);text_at("pour cette expression",21,114,false,WHITE,CARD);return;}
 hline(15,99,290,MUTED);hline(15,137,290,MUTED);
 text_at("x",20,79,false,CYAN,CARD);char dfn[20];snprintf(dfn,sizeof(dfn),"%c'(x)",function_name);text_at(dfn,17,110,false,BLUE,CARD);
 snprintf(dfn,sizeof(dfn),"%c(x)",function_name);text_at(dfn,17,169,false,WHITE,CARD);
 draw_axis_label(node_x(0,t.n),77,-1,0);
 for(int j=0;j<t.n;j++)draw_axis_label(node_x(j+1,t.n),77,0,t.x[j]);
 draw_axis_label(node_x(t.n+1,t.n),77,1,0);
 for(int j=0;j<=t.n;j++){
   int a=node_x(j,t.n),b=node_x(j+1,t.n),mid=(a+b)/2;int s=t.signs[j];
   text_at(s==1?"+":s==-1?"-":s==2?"0":"N.D.",mid-7,109,false,s==1?GREEN:s==-1?RED:MUTED,CARD);
   if(s==0)continue;
   if(s==2){draw_arrow(a+13,170,b-13,170,BLUE);continue;}
   int y0=s>0?185:155,y1=s>0?155:185;draw_arrow(a+13,y0,b-13,y1,s>0?GREEN:BLUE);
 }
 char val[42];for(int j=0;j<t.n+2;j++){
   int x=node_x(j,t.n);if(j==0)limit_at_infty(&current,-1,val,sizeof(val));
   else if(j==t.n+1)limit_at_infty(&current,1,val,sizeof(val));
   else value_at_node(&current,t.x[j-1],val,sizeof(val));
   if(j>0&&j<t.n+1&&t.excluded[j-1]){fill(x-2,105,1,90,AMBER);fill(x+2,105,1,90,AMBER);}
   else {int len=(int)strlen(val);math_write(val,x-(len*9)/2,193,WHITE,CARD);}
 }
}
static int row_count(const char*s,int width){int n=1,col=0;for(;*s;s++){if(*s=='\n'){n++;col=0;}else if(++col>width){n++;col=1;}}return n;}
static void show_pages(const char*heading){int pos=0,scroll=0;if(!page_n)return;
 while(!app_exit){base();box_header(heading,"A COPIER");Page*p=&pages[pos];char counter[28];snprintf(counter,sizeof(counter),"ETAPE %02d / %02d",pos+1,page_n);
 rounded(9,43,302,26,8,CARD2);text_at(p->title,17,50,false,WHITE,CARD2);text_at(counter,218,50,false,CYAN,CARD2);
 rounded(9,77,302,129,12,CARD);
 if(p->kind==P_SIGN){draw_sign_table();}
 else if(p->kind==P_VARIATION){draw_variation_table();}
 else if(p->kind==P_FORMULA){display_function_expr(&current,19,92,WHITE,CARD);text_wrap(p->body,18,162,28,scroll,2,MUTED,CARD);}
 else{
    if(p->eq[0]){
  size_t len=strlen(p->eq);
  if(len>27){
    char first[28]={0},second[28]={0};
    memcpy(first,p->eq,27);
    strncpy(second,p->eq+27,27);
    math_write(first,18,85,CYAN,CARD);
    math_write(second,18,103,CYAN,CARD);
  }else math_write(p->eq,18,92,CYAN,CARD);
  hline(19,122,282,BORDER);text_wrap(p->body,18,134,28,scroll,4,WHITE,CARD);
}
    else text_wrap(p->body,18,93,28,scroll,6,WHITE,CARD);
 }
 footer("GAUCHE PREC  DROITE SUIV  BACK");
 eadk_key_t k=wait_key();if(k==eadk_key_home){app_exit=true;return;}if(k==eadk_key_back)return;
 if(k==eadk_key_right||k==eadk_key_ok||k==eadk_key_exe){if(pos+1<page_n){pos++;scroll=0;}else return;}
 if(k==eadk_key_left){if(pos>0){pos--;scroll=0;}}
 if(k==eadk_key_down)scroll++;
 if(k==eadk_key_up&&scroll>0)scroll--;
 if(scroll>row_count(p->body,28))scroll=row_count(p->body,28);
 }
}
static void add_domain_pages(void){char d[110];expr_domain_text(&current,d,sizeof(d));page_add(P_TEXT,"01  DOMAINE",d,
 "Commencer toujours par le domaine de definition avant de faire un tableau. Pour une fraction, le denominateur doit etre non nul. Pour ln(u), il faut u>0.");
 if(current.kind==EK_RATIONAL && !zero(current.d[1])){
   page_format(P_TEXT,"EXCLUSION", "La valeur qui annule le denominateur n'appartient jamais au domaine.","x!=%.7g",-current.d[0]/current.d[1]);
 }
 if(current.kind==EK_LOG&& !zero(current.arg[1])){
   double a=current.arg[1],b=current.arg[0];page_format(P_TEXT,"RESOUDRE u(x)>0",a>0?"Comme a est positif, x doit etre strictement superieur a cette borne.":"Comme a est negatif, x doit etre strictement inferieur a cette borne.","x%s%.7g",a>0?">":"<",-b/a);
 }
}
static void derivative_pages(void){char s[144];expr_derivative_text(&current,s,sizeof(s));
 if(current.kind==EK_RATIONAL){char n[60],d[60];Expr n_e={.kind=EK_POLY,.p={current.n[0],current.n[1],0}};Expr d_e={.kind=EK_POLY,.p={current.d[0],current.d[1],0}};expr_text(&n_e,n,sizeof(n));expr_text(&d_e,d,sizeof(d));
  page_add(P_TEXT,"REGLE DU QUOTIENT","(u'v-uv')/v^2","Posons u(x)=numerateur, v(x)=denominateur. Alors u'(x) et v'(x) sont les coefficients de x. Cette formule vaut pour v(x) non nul.");
  page_format(P_TEXT,"NUMERATEUR SIMPLIFIE","On developpe u'v-uv'. Les termes en x s'annulent dans un quotient de deux fonctions affines.","u'v-uv'=%.7g",current.n[1]*current.d[0]-current.n[0]*current.d[1]);
 }else if(current.kind==EK_LOG){page_add(P_TEXT,"REGLE DE ln(u)","(ln(u))'=u'/u","Pour ln(ax+b), u=ax+b et u'=a. Pour a ln(x)+bx+c, on derive chaque terme. Ne pas oublier u>0.");}
 else if(current.kind==EK_POLY){page_add(P_TEXT,"REGLES DE DERIVATION","(x^2)'=2x","On derive terme par terme : la derivee de ax^2 est 2ax, de bx est b et d'une constante est 0.");}
 else if(current.kind==EK_EXP){page_add(P_TEXT,"REGLE DE exp(u)","(exp(u))'=u'exp(u)","Pour exp(ax+b), la derivee de l'exposant est a. Le facteur exponentiel reste strictement positif.");}
 page_add(P_TEXT,"DERIVEE FINALE",s,"C'est l'expression de la derivee sur le domaine de definition. Pour un tableau de variations, il faudra etudier son signe.");
}
static void add_sign_explanation(const Expr*e,const SignTable*t){char b[150];char name=function_name;
 if(e->kind==EK_RATIONAL){
  if(!zero(e->n[1]))page_format(P_TEXT,"ZERO DU NUMERATEUR","On resout ax+b=0. En ce point, la fonction vaut zero SI le denominateur n'est pas nul.","x=%.7g",-e->n[0]/e->n[1]);
  if(!zero(e->d[1]))page_format(P_TEXT,"ZERO DU DENOMINATEUR","On resout cx+d=0. C'est une valeur interdite, meme si le numerateur s'annule aussi.","x=%.7g",-e->d[0]/e->d[1]);
  page_add(P_TEXT,"METHODE","signe(N)/signe(D)","Le signe d'un quotient est le produit des signes de son numerateur et de son denominateur. On les etudie separement.");
 }else if(e->kind==EK_POLY && !zero(e->p[2])){
   double D=e->p[1]*e->p[1]-4*e->p[2]*e->p[0];page_format(P_TEXT,"DISCRIMINANT","Pour ax^2+bx+c, calculer Delta=b^2-4ac. Si Delta>0: deux racines. Si Delta=0: une racine double.","Delta=%.7g",D);
 }else if(e->kind==EK_LOG){page_add(P_TEXT,"SIGNE DU LOGARITHME","ln(1)=0","ln(u)<0 pour 0<u<1, ln(u)=0 pour u=1, ln(u)>0 pour u>1. Verifier d'abord u>0.");}
 page_add(P_SIGN,"TABLEAU DE SIGNES","","Ligne des abscisses et signes sur chaque intervalle. La double barre indique une valeur interdite.");
 for(int i=0;i<t->n;i++){
  if(t->excluded[i]){page_format(P_TEXT,"VALEUR INTERDITE","Le denominateur est nul ou le logarithme n'est pas defini a cette abscisse. Ne jamais inclure cette valeur dans la solution.","%c(%.5g) non defini",name,t->x[i]);}
  else if(t->zeros[i]){page_format(P_TEXT,"RACINE","Cette valeur annule la fonction et appartient au domaine. Elle est incluse dans les solutions des inegalites larges.","%c(%.5g)=0",name,t->x[i]);}
 }
 for(int i=0;i<=t->n;i++){
  if(t->signs[i]==0)continue;
  char l[25],r[25];if(i==0)strcpy(l,"-~");else short_num(t->x[i-1],l,sizeof(l));if(i==t->n)strcpy(r,"+~");else short_num(t->x[i],r,sizeof(r));
  snprintf(b,sizeof(b),"%c(x)%s0 sur ]%s;%s[",name,t->signs[i]==1?">":t->signs[i]==-1?"<":"=",l,r);
  page_add(P_TEXT,"CONCLUSION A RECOPIER",b,"Sur cet intervalle ouvert, l'expression est de signe constant. Il faut ecrire l'intervalle de definition correct.");
 }
}
static void sign_exercise(void){SignTable t;use_table_expr=false;pages_reset();page_add(P_FORMULA,"FONCTION DONNEE","","Etudier le signe de cette fonction.");add_domain_pages();
 if(!expr_sign_table(&current,&t)){page_add(P_TEXT,"NON PRIS EN CHARGE","","Pour cette expression, la recherche exacte des zeros n'est pas disponible. Le programme ne fabrique pas un tableau non justifie.");show_pages("SIGNES");return;}
 add_sign_explanation(&current,&t);show_pages("SIGNES");
}
static void variation_exercise(void){VariationTable t;pages_reset();page_add(P_FORMULA,"FONCTION DONNEE","","Dresser le tableau de variations, avec justification.");add_domain_pages();derivative_pages();
 if(!expr_variation_table(&current,&t)){page_add(P_TEXT,"NON PRIS EN CHARGE","","L'etude exacte de la derivee n'est pas disponible pour cette forme.");show_pages("VARIATIONS");return;}
 page_add(P_VARIATION,"TABLEAU DE VARIATIONS","","La ligne derivee donne + ou -. Les fleches traduisent la croissance ou decroissance. || : valeur interdite.");
 for(int i=0;i<t.n;i++){
  if(t.excluded[i])page_format(P_TEXT,"COUPURE DU DOMAINE","On etudie les variations separement des deux cotes d'une valeur interdite. Ne jamais dessiner une fleche qui traverse cette valeur.","x=%.6g",t.x[i]);
  else{double v;if(expr_eval(&current,t.x[i],&v)){char buf[200];snprintf(buf,sizeof(buf),"On remplace x par %.6g dans la fonction. Si la derivee change de signe ici, c'est un extremum local.",t.x[i]);page_format(P_TEXT,"VALEUR AU POINT CRITIQUE",buf,"%c(%.6g)=%.6g",function_name,t.x[i],v);}}
 }
 for(int i=0;i<=t.n;i++){
  if(!t.signs[i])continue;
  char l[23],r[23];if(i==0)strcpy(l,"-~");else short_num(t.x[i-1],l,sizeof(l));if(i==t.n)strcpy(r,"+~");else short_num(t.x[i],r,sizeof(r));
  char eq[120];snprintf(eq,sizeof(eq),"%c'(x)%s0",function_name,t.signs[i]==1?">":t.signs[i]==-1?"<":"=");
  char explain[250];snprintf(explain,sizeof(explain),"Sur l'intervalle ouvert ]%s ; %s[, la fonction est %s car sa derivee est %s.",l,r,t.signs[i]==1?"strictement croissante":t.signs[i]==-1?"strictement decroissante":"constante",t.signs[i]==1?"positive":t.signs[i]==-1?"negative":"nulle");
  page_add(P_TEXT,"JUSTIFICATION / COPIE",eq,explain);
 }
 show_pages("VARIATIONS");
}
static void domain_exercise(void){pages_reset();page_add(P_FORMULA,"FONCTION DONNEE","","Determiner son ensemble de definition.");add_domain_pages();show_pages("DOMAINE");}
static void derivative_exercise(void){pages_reset();page_add(P_FORMULA,"FONCTION DONNEE","","Calculer la derivee de cette expression.");add_domain_pages();derivative_pages();show_pages("DERIVEE");}
static void image_exercise(void){double x,y;if(!input_value("Abscisse a (donnee)",&x))return;
 pages_reset();page_add(P_FORMULA,"FONCTION DONNEE","","La question donne a et demande l'image de a par la fonction.");
 if(!expr_eval(&current,x,&y)){page_format(P_TEXT,"IMPOSSIBLE","Cette valeur de x n'appartient pas au domaine. Il n'existe pas d'image pour cette abscisse.","x=%.7g non defini",x);show_pages("IMAGE");return;}
 page_format(P_TEXT,"01  QU'EST-CE QU'ON CHERCHE ?","L'image d'un nombre a se note f(a), g(a)... et s'obtient en remplacant x par a dans l'expression.","%c(%.7g)",function_name,x);
 page_format(P_TEXT,"02  REMPLACER x","Calculer le numerateur et le denominateur separement si la fonction est une fraction. Verifier les conditions du logarithme.","x=%.7g",x);
 page_format(P_TEXT,"03  RESULTAT","Il faut ecrire la valeur avec le bon nom de fonction. Tu peux controler le resultat avec la calculatrice officielle.","%c(%.7g)=%.8g",function_name,x,y);
 show_pages("IMAGE");
}
static void tangent_exercise(void){double a,y,m;if(!input_value("Tangente : x = a",&a))return;
 pages_reset();if(!expr_eval(&current,a,&y)||!expr_derivative(&current,a,&m)){
 page_add(P_TEXT,"POINT INTERDIT","","Impossible de tracer la tangente: le point donne ne se trouve pas dans le domaine.");show_pages("TANGENTE");return;}
 page_add(P_TEXT,"REGLE A UTILISER","y=f'(a)(x-a)+f(a)","Il faut calculer deux nombres : f(a) et f'(a). Puis les remplacer dans l'equation de la tangente.");
 page_format(P_TEXT,"CALCULER L'IMAGE","On remplace x par a dans la fonction initiale.","%c(%.7g)=%.8g",function_name,a,y);
 page_format(P_TEXT,"CALCULER LA PENTE","On calcule la derivee, puis sa valeur pour x=a. Cette valeur est le coefficient directeur.","%c'(%.7g)=%.8g",function_name,a,m);
 page_format(P_TEXT,"REMPLACER DANS LA FORMULE","On remplace f(a) et f'(a) dans l'expression de la tangente.","y=%.6g(x-(%.6g))%+.6g",m,a,y);
 page_format(P_TEXT,"REPONSE A RECOPIER","On developpe le produit pour obtenir la forme reduite de la droite.","y=%.7gx%+.7g",m,y-m*a);
 show_pages("TANGENTE");
}
static void equation_exercise(void){double k;if(!input_value("Equation : f(x)=k, donne k",&k))return;
 Expr shifted;if(!expr_shift(&current,k,&shifted))return;SignTable t;
 pages_reset();page_format(P_TEXT,"01  ECRIRE L'EQUATION","La question demande les antecedents de k. On ramene tous les termes dans un membre.","%c(x)=%.6g",function_name,k);
 page_format(P_TEXT,"02  SE RAMENER A ZERO","Definir F(x)=f(x)-k. Il faut chercher les racines qui appartiennent au domaine de f.","F(x)=%c(x)-%.6g",function_name,k);
 add_domain_pages();
 if(!expr_sign_table(&shifted,&t)){page_add(P_TEXT,"SOLUTION NON DISPONIBLE","","Le moteur ne sait pas isoler exactement les racines de cette expression. Il ne propose pas de solutions inventees.");show_pages("EQUATION");return;}
 int nsol=0;char buf[200]={0};for(int i=0;i<t.n;i++)if(t.zeros[i]){char x[24];short_num(t.x[i],x,sizeof(x));if(nsol>0)strcat(buf," ; ");strcat(buf,x);nsol++;}
 if(expr_is_constant(&shifted)){
  double v;double xx=1;if(!expr_domain(&shifted,xx))xx=2;
  if(expr_eval(&shifted,xx,&v)&&fabs(v)<1e-10)page_add(P_TEXT,"SOLUTION","S=D","L'egalite est vraie pour tous les x du domaine de definition (les valeurs interdites restent exclues).");
  else page_add(P_TEXT,"SOLUTION","S=vide","La fonction n'atteint pas la valeur cible sur son domaine.");
 }else if(nsol==0)page_add(P_TEXT,"SOLUTION","S=vide","Il n'existe aucun zero reel valide de f(x)-k dans les familles resolues par ce moteur.");
 else {char eq[144];snprintf(eq,sizeof(eq),"S={%s}",buf);page_add(P_TEXT,"SOLUTIONS","","Les nombres trouves annulent f(x)-k. Tous ont ete verifies dans le domaine.");page_add(P_TEXT,"ENSEMBLE S",eq,"Ecrire l'ensemble des solutions dans les accolades, puis verifier par substitution dans l'expression initiale.");}
 show_pages("EQUATION");
}
static void inequality_exercise(void){const char *const ops[]={"f(x) > k","f(x) >= k","f(x) < k","f(x) <= k"};int op=key_menu("SIGNE DE L'INEQUATION",ops,4,0);if(op<0)return;
 double k;if(!input_value("Seuil k donne dans l'enonce",&k))return;Expr shift;if(!expr_shift(&current,k,&shift))return;
 SignTable t;table_expr=shift;use_table_expr=true;pages_reset();const char*rel[]={">",">=","<","<="};page_format(P_TEXT,"01  QUESTION", "On met toute l'inequation sous la forme f(x)-k compare a zero.","%c(x)%s%.5g",function_name,rel[op],k);
 page_format(P_TEXT,"02  TRANSFORMER","Soustraire la meme valeur k des deux cotes ne change pas le sens de l'inegalite.","F(x)=%c(x)-%.5g",function_name,k);add_domain_pages();
 if(!expr_sign_table(&shift,&t)){page_add(P_TEXT,"NON PRIS EN CHARGE","","Ce moteur ne peut pas justifier tous les signes de F(x) pour cette expression. Il refuse de fournir une inegalite approximative comme exacte.");show_pages("INEQUATION");return;}
 page_add(P_SIGN,"TABLEAU DE F(x)-k","","Le signe indique si f(x)-k est positif ou negatif. Une double barre represente un point interdit.");
 int wantPositive=(op==0||op==1);int inclusive=(op==1||op==3);
 int ok[6]={0},root_ok[5]={0},count=0;
 for(int i=0;i<=t.n;i++)ok[i]=wantPositive?(t.signs[i]==1):(t.signs[i]==-1);
 for(int i=0;i<t.n;i++)root_ok[i]=(inclusive&&t.zeros[i]&&!t.excluded[i]);
 char setbuf[480]="S = ";
 for(int i=0;i<=t.n;i++)if(ok[i]){
   char left[24],right[24],piece[74];
   if(i==0)strcpy(left,"-~");else short_num(t.x[i-1],left,sizeof(left));
   if(i==t.n)strcpy(right,"+~");else short_num(t.x[i],right,sizeof(right));
   const char l=(i>0&&root_ok[i-1])?'[':']';
   const char r=(i<t.n&&root_ok[i])?']':'[';
   snprintf(piece,sizeof(piece),"%c%s;%s%c",l,left,right,r);
   page_format(P_TEXT,"INTERVALLE A RECOPIER","Cette partie verifie l'inequation. Le crochet ferme inclut une racine admise; une valeur interdite reste ouverte.","%s",piece);
   if(count++)strcat(setbuf," U ");
   strcat(setbuf,piece);
 }
 for(int i=0;i<t.n;i++)if(root_ok[i]&&!ok[i]&&!ok[i+1]){
    char piece[50];snprintf(piece,sizeof(piece),"{%.7g}",t.x[i]);
    page_format(P_TEXT,"SOLUTION ISOLEE","Cette racine est admise car l'inequation est large (>= ou <=). Elle n'est pas couverte par un intervalle retenu.","x=%.7g",t.x[i]);
    if(count++)strcat(setbuf," U ");
   strcat(setbuf,piece);
 }
 if(expr_is_constant(&shift)){
  double v;double xx=1;if(!expr_domain(&shift,xx))xx=2;
  if(expr_eval(&shift,xx,&v)){
   int true_test=(wantPositive?(inclusive?v>=0:v>0):(inclusive?v<=0:v<0));
   page_add(P_TEXT,"REPONSE",true_test?"S=D":"S=vide",true_test?"Toute valeur du domaine convient. Les points interdits restent exclus.":"Aucune valeur du domaine ne satisfait cette inegalite.");}
 }else if(count==0)page_add(P_TEXT,"REPONSE","S=vide","Aucune portion du domaine ne satisfait l'inequation.");
 else page_add(P_TEXT,"RESULTAT A RECOPIER","",setbuf);
 show_pages("INEQUATION");
}
static void show_limit_exercise(void){const char*const choices[]={"x -> + infini","x -> - infini","x -> a (limite a gauche)","x -> a (limite a droite)"};int c=key_menu("CALCULER UNE LIMITE",choices,4,0);if(c<0)return;
 pages_reset();char ans[42];if(c<=1){limit_at_infty(&current,c==0?1:-1,ans,sizeof(ans));
 page_add(P_TEXT,"ETAPE 1 : DOMAINE","","Verifier le domaine et la possibilite de tendre vers cet infini. Par exemple ln(ax+b) est defini seulement si ax+b>0.");
 page_format(P_TEXT,"LIMITE A L'INFINI","Le resultat est obtenu par le terme dominant pour les polynomes ou par le quotient des termes dominants pour les fractions affines.","lim %c(x)=%s",function_name,ans);
 if(current.kind==EK_LOG){page_add(P_TEXT,"REGLE LOGARITHME","ln(t)->+~","Si t tend vers +infini, ln(t) tend vers +infini. En revanche ln(0+) tend vers moins infini.");}
 }else{double a;if(!input_value("Point a donne",&a))return;
   if(expr_domain(&current,a)){double val;if(expr_eval(&current,a,&val))page_format(P_TEXT,"FONCTION CONTINUE AU POINT","Pour une fonction continue en a, les limites a gauche et a droite valent f(a).", "lim %c(x)=%.7g",function_name,val);}
   else if(current.kind==EK_RATIONAL && !zero(current.d[1]) && fabs(current.d[0]+a*current.d[1])<1e-8){
       double numerator=current.n[0]+current.n[1]*a;char eq[80];if(fabs(numerator)<1e-9){snprintf(eq,sizeof(eq),"lim=%.7g",current.n[1]/current.d[1]);
          page_add(P_TEXT,"DISCONTINUITE AMOVIBLE",eq,"Le numerateur et le denominateur s'annulent. On simplifie avant de chercher la limite, mais le point reste exclu du domaine.");}
       else{int side=c==2?-1:1;int sign=(numerator*current.d[1]*side)>0?1:-1;snprintf(eq,sizeof(eq),"lim=%s~",sign>0?"+":"-");
          page_add(P_TEXT,"ASYMPTOTE VERTICALE",eq,"Le numerateur ne s'annule pas et le denominateur tend vers zero. Le signe du quotient determine l'infini lateral.");}
   }else if(current.kind==EK_LOG && fabs(current.arg[0]+a*current.arg[1])<1e-8){
       int side=c==2?-1:1;int valid=current.arg[1]*side>0;
       if(!valid)page_add(P_TEXT,"HORS DOMAINE","Non definie","La fonction logarithme n'est pas definie du cote indique. La limite reelle laterale n'existe pas sur ce cote.");
       else page_add(P_TEXT,"LIMITE ln(0+)",current.w>0?"-~":"+~","Quand l'argument de ln tend vers 0 par valeurs positives, ln tend vers moins infini. Multiplier par un coefficient negatif change le signe.");
   }else page_add(P_TEXT,"LIMITE A VERIFIER","","Ce point est hors du domaine. Une limite exacte n'a pas ete determinee automatiquement; verifier le cote et la fonction.");
 }
 show_pages("LIMITES");
}
static void lesson_help(void){pages_reset();page_add(P_TEXT,"LES 2 TABLEAUX","","Tableau de signes : le signe de f(x). Tableau de variations : le sens de croissance ou de decroissance de f, trouve avec le signe de f'(x).");
 page_add(P_TEXT,"TABLEAU DE SIGNES","f(x)>0 / f(x)<0","1. Chercher le domaine. 2. Trouver les racines. 3. Trouver les valeurs interdites. 4. Ranger les points sur l'axe. 5. Mettre + ou - sur chaque intervalle.");
 page_add(P_TEXT,"TABLEAU DE VARIATIONS","f'(x)>0 / f'(x)<0","1. Chercher le domaine. 2. Calculer f'(x). 3. Resoudre f'(x)=0. 4. Etudier son signe. 5. Dessiner les fleches : + croissante, - decroissante.");
 page_add(P_TEXT,"REMARQUE POUR ln","ln(u): u>0","Exemple g(x)=ln(2x-4). Domaine x>2. Zero : 2x-4=1 donc x=2.5. Derivee : 2/(2x-4)>0 sur x>2. Donc g croissante.");
 page_add(P_TEXT,"REMARQUE POUR 1/x","(1/x)'=-1/x^2","Sur ]-inf;0[ et ]0;+inf[, la derivee est negative. Deux branches decroissantes, separees par la valeur interdite x=0.");
 show_pages("METHODE");
}
static void solve_menu(void){if(!has_current){if(!edit_formula())return;}
 const char *const actions[]={"TABLEAU DE SIGNES","TABLEAU DE VARIATIONS","DERIVEE (JUSTIFIEE)","DOMAINE DE DEFINITION","CALCULER UNE IMAGE", "RESOUDRE f(x)=k","RESOUDRE INEQUATION", "EQUATION DE TANGENTE", "CALCULER UNE LIMITE", "CHANGER LA FONCTION", "COMMENT FAIRE UN TABLEAU ?"};
 int last_choice=0;while(!app_exit){int k=key_menu("RESOUDRE EXERCICE",actions,11,last_choice);if(k<0)return;last_choice=k;
  if(k==0)sign_exercise();
  if(k==1)variation_exercise();
  if(k==2)derivative_exercise();
  if(k==3)domain_exercise();
  if(k==4)image_exercise();
  if(k==5)equation_exercise();
  if(k==6)inequality_exercise();
  if(k==7)tangent_exercise();
  if(k==8)show_limit_exercise();
  if(k==9){if(!edit_formula())return;}
  if(k==10)lesson_help();
 }
}
/* Automatismes: ask exactly which values appear in the exercise, then show calculations. */
static void percent_exercise(void){const char *const choices[]={"PROPORTION : PARTIE/TOTAL","VALEUR FINALE APRES TAUX", "VALEUR INITIALE RETROUVEE", "TAUX Vi -> Vf", "DEUX EVOLUTIONS SUCCESSIVES", "EVOLUTION RECIPROQUE", "POURCENTAGE D'UNE VALEUR"};
 while(!app_exit){int q=key_menu("AUTOMATISMES",choices,7,0);if(q<0)return;double a,b=0,c=0;pages_reset();
  if(q==0){if(!input_value("PARTIE (effectif)",&a)||!input_value("TOTAL (effectif)",&b))continue;
    if(b<=0||a<0||a>b){info("DONNEES INCORRECTES","Le total doit etre positif et la partie comprise entre 0 et total.");continue;}
    page_add(P_TEXT,"FORMULE","p=partie/total","Une proportion compare une partie a l'ensemble.");
    page_format(P_TEXT,"REMPLACEMENT","On divise la partie par le total.","p=%.6g/%.6g",a,b);
    page_format(P_TEXT,"REPONSE A RECOPIER","Multiplier la proportion par 100 pour obtenir le pourcentage.","p=%.7g%%",100*a/b);
  }else if(q==1){if(!input_value("VALEUR INITIALE Vi",&a)||!input_value("TAUX en %% avec signe",&b))continue;
     page_add(P_TEXT,"FORMULE","CM=1+t/100","Pour une hausse, t>0. Pour une baisse, t<0.");
     page_format(P_TEXT,"COEFFICIENT","Remplacer t par le taux donne dans l'enonce.","CM=1+(%.6g/100)",b);
     page_format(P_TEXT,"VALEUR FINALE","On multiplie la valeur initiale par le coefficient multiplicateur.","Vf=%.7g",a*(1+b/100));
  }else if(q==2){if(!input_value("VALEUR FINALE Vf",&a)||!input_value("TAUX en %% avec signe",&b))continue;
    if(fabs(1+b/100)<1e-12){info("CAS IMPOSSIBLE","-100 pourcent donne toujours une valeur finale 0. La valeur initiale n'est pas unique.");continue;}
    page_add(P_TEXT,"FORMULE","Vi=Vf/(1+t/100)","Pour retrouver la valeur initiale, diviser par le coefficient multiplicateur; ne pas soustraire t%.");
    page_format(P_TEXT,"REMPLACER","Calculer d'abord 1+t/100, puis diviser Vf par ce nombre.","Vi=%.6g/(1%+.5g)",a,b/100);
    page_format(P_TEXT,"RESULTAT","Verifier en multipliant Vi par 1+t/100.","Vi=%.8g",a/(1+b/100));
  }else if(q==3){if(!input_value("VALEUR INITIALE Vi",&a)||!input_value("VALEUR FINALE Vf",&b))continue;
    if(fabs(a)<1e-12){info("TAUX INDEFINI","Le taux relatif n'est pas defini si la valeur initiale est zero.");continue;}
    page_add(P_TEXT,"FORMULE","t=(Vf-Vi)/Vi","On rapporte la variation de la valeur a la valeur de depart.");
    page_format(P_TEXT,"REMPLACER","Attention a l'ordre : finale moins initiale.","t=(%.6g-%.6g)/%.6g",b,a,a);
    page_format(P_TEXT,"REPONSE","Le taux en pourcentage est le taux decimal multiplie par 100.","t=%.7g%%",100*(b-a)/a);
  }else if(q==4){if(!input_value("TAUX 1 en %%",&a)||!input_value("TAUX 2 en %%",&b))continue;
    c=(1+a/100)*(1+b/100);
    page_add(P_TEXT,"FORMULE","CM=(1+t1)(1+t2)","Pour deux evolutions successives, multiplier les coefficients. Ne pas additionner directement les pourcentages.");
    page_format(P_TEXT,"REMPLACER","Transformer les taux en ecriture decimale.","CM=(1%+.4g)(1%+.4g)",a/100,b/100);
    page_format(P_TEXT,"REPONSE","Le taux global est (CM-1) fois 100.","t_global=%.7g%%",100*(c-1));
  }else if(q==5){if(!input_value("TAUX INITIAL en %%",&a))continue;
    if(fabs(a+100)<1e-10){info("NON REVERSIBLE","Une diminution de 100% donne zero, sans coefficient reciproque fini.");continue;}
    page_add(P_TEXT,"FORMULE","CM_reciproque=1/CM","Le coefficient reciproque n'est pas obtenu en changeant simplement le signe du taux.");
    page_format(P_TEXT,"CALCUL","CM=1+t/100. Calculer ensuite 1/CM.","CMr=1/(1%+.5g)",a/100);
    page_format(P_TEXT,"REPONSE","Le taux reciproque vaut (CMr-1) fois 100.","tr=%.7g%%",100*(1/(1+a/100)-1));
  }else if(q==6){if(!input_value("VALEUR TOTALE",&a)||!input_value("POURCENTAGE p",&b))continue;
    page_add(P_TEXT,"FORMULE","partie=total*p/100","Calculer p% d'une quantite revient a la multiplier par p/100.");
    page_format(P_TEXT,"REMPLACEMENT","Diviser le taux par 100 avant le produit.","partie=%.6g*%.6g/100",a,b);
    page_format(P_TEXT,"REPONSE","La partie est exprimee dans la meme unite que le total.","partie=%.8g",a*b/100);
  }
  show_pages("POURCENTAGES");
 }
}
static void course_menu(void){const char*const options[]={"DIFFERENCE DES 2 TABLEAUX", "DOMAINES : FRACTION ET ln", "REGLES DE DERIVATION", "LIMITES : REGLES", "ECRITURE DES FONCTIONS"};
 while(!app_exit){int q=key_menu("COURS / METHODES",options,5,0);if(q<0)return;if(q==0){lesson_help();continue;}
  pages_reset();if(q==1){page_add(P_TEXT,"UNE FRACTION","denominateur !=0","Les x qui annulent le denominateur sont interdits, meme s'ils annulent aussi le numerateur.");
    page_add(P_TEXT,"LOGARITHME","ln(u): u>0","La condition est STRICTE. ln(0) n'existe pas et ln(nombre negatif) non plus en reel.");}
  if(q==2){page_add(P_TEXT,"REGLE 1/x","(1/x)'=-1/x^2","Le denominateur x^2 est strictement positif si x different de 0. La derivee est donc toujours negative sur le domaine.");
   page_add(P_TEXT,"REGLE DE ln(u)","(ln(u))'=u'/u","Pour u=ax+b on a u'=a. La condition u>0 doit etre verifiee avant de calculer ln(u).");
   page_add(P_TEXT,"REGLE QUOTIENT","(u'v-uv')/v^2","Cette formule fonctionne uniquement pour v(x) different de zero.");}
  if(q==3){page_add(P_TEXT,"LIMITE EN 0+","ln(x)->-~","Pour x>0 qui se rapproche de zero, ln(x) descend sans borne.");
   page_add(P_TEXT,"LIMITE A + INFINI","ln(x)->+~","Le logarithme grandit lentement, mais sans borne superieure.");
   page_add(P_TEXT,"FONCTION INVERSE","1/x->0","Aux deux infinis, 1/x tend vers zero. Au voisinage de zero, les deux limites laterales sont opposees.");}
  if(q==4){page_add(P_TEXT,"FONCTION NOMMEE","g(x)=ln(2x-4)","ALPHA permet de selectionner f, g, h ou p. Entre simplement l'expression a droite de =, avec XNT pour x.");
   page_add(P_TEXT,"TOUCHES IMPORTANTES","x, ln(...), exp(...)","XNT ecrit x. LN ecrit ln(. POWER pour la puissance, x^2 pour le carre. Ajoute les parentheses comme sur la feuille.");
   page_add(P_TEXT,"EXEMPLES SUPPORTES","(2x+3)/(x-1)","Aussi: x^2-5x+6, 2(x+1)^2-3, ln(2x-4), 2ln(x)-x+1, 1/x, exp(2x-1).");}
  show_pages("METHODE");
 }
}
static void home(void){const char*const items[]={"RESOUDRE EXERCICE", "TABLEAU DE SIGNES", "TABLEAU DE VARIATIONS", "AUTOMATISMES / POURCENTAGES", "COURS : LES METHODES", "CHANGER LA FONCTION"};
 while(!app_exit){int q=key_menu("STI2D MATHS",items,6,0);if(q<0){if(!app_exit)app_exit=true;break;}
  if(q==3){percent_exercise();continue;}if(q==4){course_menu();continue;}
  if(q==5){if(edit_formula())solve_menu();continue;}
  if(!has_current && !edit_formula())continue;
  if(q==0)solve_menu();
  if(q==1)sign_exercise();
  if(q==2)variation_exercise();
 }
}
int main(void){base();home();return 0;}
