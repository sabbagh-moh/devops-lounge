#include <eadk.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

const char eadk_app_name[]
#if PLATFORM_DEVICE
__attribute__((section(".rodata.eadk_app_name")))
#endif
= "MATHS STI2D";
const uint32_t eadk_api_level
#if PLATFORM_DEVICE
__attribute__((section(".rodata.eadk_api_level")))
#endif
= 0;

#define W 320
#define H 240
#define rgb(r,g,b) (eadk_color_t)((((r)&248)<<8)|(((g)&252)<<3)|((b)>>3))
static const eadk_color_t BG=0x0842, CARD=0x18e4, CARD2=0x2928, WHITE=0xffff;
static const eadk_color_t DIM=0xa534, BLUE=0x649f, GREEN=0x362b, PURPLE=0x9b7f, AMBER=0xf5c4;
static int EXIT_APP=0;
static int CUR_CHAPTER=0;
static void rr(int x,int y,int w,int h, int r, eadk_color_t c){
  if(w<=0||h<=0)return; if(r>w/2)r=w/2;if(r>h/2)r=h/2;
  for(int j=0;j<h;j++){
    int inset=0;
    if(j<r){double dy=(double)(r-j-0.5); inset=r-(int)sqrt((double)r*r-dy*dy);}
    else if(j>=h-r){double dy=(double)(j-(h-r)+0.5); inset=r-(int)sqrt((double)r*r-dy*dy);}
    int xx=x+inset,ww=w-2*inset;
    if(xx<0){ww+=xx;xx=0;} if(xx+ww>W)ww=W-xx;
    if(y+j>=0&&y+j<H && ww>0)eadk_display_push_rect_uniform((eadk_rect_t){xx,y+j,ww,1},c);
  }
}
static void rect(int x,int y,int w,int h,eadk_color_t c){if(w<=0||h<=0||x<0||y<0||x+w>W||y+h>H)return; eadk_display_push_rect_uniform((eadk_rect_t){x,y,w,h},c);}
static void txt(const char*s,int x,int y,int lg,eadk_color_t fg,eadk_color_t bg){if(!s)return;eadk_display_draw_string(s,(eadk_point_t){x,y},lg,fg,bg);}
static void clear(void){eadk_display_push_rect_uniform((eadk_rect_t){0,0,W,H},BG);}
static int pressed(eadk_keyboard_state_t st, eadk_key_t key){return eadk_keyboard_key_down(st,key);}
static void release(void){for(int i=0;i<200;i++){if(eadk_keyboard_scan()==0)return;eadk_timing_msleep(15);}}
/* key numbers 1=up 2=down 3=left 4=right 5=ok 6=back 7=home, 8=toolbox */
static int key(void){for(;;){eadk_keyboard_state_t st=eadk_keyboard_scan();int q=0;
 if(pressed(st,eadk_key_home))q=7;
 else if(pressed(st,eadk_key_back))q=6;
 else if(pressed(st,eadk_key_up))q=1;
 else if(pressed(st,eadk_key_down))q=2;
 else if(pressed(st,eadk_key_left))q=3;
 else if(pressed(st,eadk_key_right))q=4;
 else if(pressed(st,eadk_key_toolbox))q=8;
 else if(pressed(st,eadk_key_ok)||pressed(st,eadk_key_exe))q=5;
 if(q){release();return q;}eadk_timing_msleep(20);
}}
static void header(const char *text, const char *tag){
 txt(text,13,9,1,WHITE,BG); if(tag)txt(tag,264,16,0,BLUE,BG);
 rect(13,36,294,1,CARD2);
}
static void foot(const char *text){rect(0,213,320,27,BG);rect(12,212,296,1,CARD2);txt(text,10,219,0,DIM,BG);}
static void lines_small(const char *s,int x,int y,eadk_color_t fg,eadk_color_t bg){
 char line[43];int k=0, xx=x,yy=y;
 for(const char*p=s; ;p++){
  char c=*p; int break_line=(c=='\n'||c==0||k>=36);
  if(break_line){line[k]=0;txt(line,xx,yy,0,fg,bg);yy+=18;k=0;if(!c)break;if(c=='\n')continue;}
  if(k<42)line[k++]=c;
 }
}
/* Rounded title cards, reliable 5 visible rows */
static int menu(const char *title,const char *arr[],int n,int start){int s=start;if(s<0||s>=n)s=0;
 for(;;){clear();header(title,"STI2D");
 int top=s-2;if(top<0)top=0;if(top>n-5)top=n-5;if(top<0)top=0;
 int y=43;
 for(int i=top;i<n&&i<top+5;i++){
  eadk_color_t bg=(i==s?CARD2:CARD);rr(10,y,300,32,9,bg);
  if(i==s)rr(14,y+7,4,18,2,BLUE);
  char v[41];snprintf(v,sizeof(v),"%s",arr[i]);v[38]=0;
  txt(v,27,y+9,0,i==s?WHITE:DIM,bg);y+=34;
 }
 foot("HAUT/BAS Choisir   OK Ouvrir  BACK");
 int k=key();if(k==1)s=(s+n-1)%n;else if(k==2)s=(s+1)%n;
 else if(k==5)return s;else if(k==6||k==3)return -1;else if(k==7){EXIT_APP=1;return -1;}
 }}
/* Math glyph primitives: real superscript, horizontal fraction, inequality symbols */
static void point(int x,int y,eadk_color_t c){rect(x,y,1,1,c);}
static void infinity_glyph(int x,int y,eadk_color_t c){
 for(int t=0;t<26;t++){
  double a=(double)t/26*6.28318530718;
  int px=x+11+(int)(10.0*sin(a)/(1.0+cos(a)*cos(a)));
  int py=y+6+(int)(4.0*sin(a)*cos(a));
  if(px>=0&&px<W&&py>=0&&py<H)rr(px,py,2,2,1,c);
 }
}
static int formula_width(const char*s){int x=0;for(int i=0;s[i];i++){if(s[i]=='^'&&s[i+1]){x+=8;i++;}else if(s[i]=='~')x+=18;else x+=10;}return x;}
static void formula_text(const char*s,int x,int y,eadk_color_t fg,eadk_color_t bg){
 for(int i=0;s[i]&&x<308;i++){
  if(s[i]=='^'&&s[i+1]){char p[2]={s[++i],0};txt(p,x,y-9,0,fg,bg);x+=8;}
  else if(s[i]=='~'){infinity_glyph(x,y+3,fg);x+=18;}
  else{char v[2]={s[i],0};txt(v,x,y,0,fg,bg);x+=10;}
 }}
static void frac(const char*num,const char*den,int x,int y,eadk_color_t fg,eadk_color_t bg){
 int len1=formula_width(num),len2=formula_width(den);int wi=(len1>len2?len1:len2)+14;
 if(wi>280)wi=280;
 formula_text(num,x+(wi-len1)/2,y,fg,bg);rect(x,y+21,wi,2,fg);
 formula_text(den,x+(wi-len2)/2,y+26,fg,bg);
}
/* Steps display with readable formulas and scroll; each page is separate to prevent truncation */
#define MAX_STEPS 24
typedef struct {char title[50];char formula[100];char explain[210];int fraction;char denom[90];} Step;
static Step steps[MAX_STEPS];static int SN=0;
static void reset_steps(void){SN=0;}
static void add(const char *title,const char* formula,const char *explain){if(SN>=MAX_STEPS)return;Step *s=&steps[SN++];memset(s,0,sizeof(*s));snprintf(s->title,50,"%s",title);snprintf(s->formula,100,"%s",formula);snprintf(s->explain,210,"%s",explain);}
static void add_frac(const char*title,const char*num,const char*den,const char *explain){if(SN>=MAX_STEPS)return;Step *s=&steps[SN++];memset(s,0,sizeof(*s));snprintf(s->title,50,"%s",title);snprintf(s->formula,100,"%s",num);snprintf(s->denom,90,"%s",den);snprintf(s->explain,210,"%s",explain);s->fraction=1;}
static int paragraph_lines(const char *text, char lines[12][38]){
  int count=0,pos=0;const char *p=text;
  memset(lines,0,12*38);
  while(*p && count<12){
    if(*p=='\n'){lines[count++][pos]=0;pos=0;p++;continue;}
    if(pos>=35){
      int cut=pos;
      while(cut>19 && lines[count][cut-1]!=' ')cut--;
      if(cut>19){
        char trail[38];memset(trail,0,sizeof(trail));
        memcpy(trail,lines[count]+cut,pos-cut);
        lines[count][cut-1]=0;
        count++;if(count>=12)break;
        pos=0;for(int z=0;trail[z]&&pos<36;z++)lines[count][pos++]=trail[z];
      }else{lines[count++][pos]=0;pos=0;if(count>=12)break;}
    }
    if(pos<36)lines[count][pos++]=*p;
    p++;
  }
  if(count<12 && (pos || count==0)){lines[count][pos]=0;count++;}
  return count;
}
static void formula_panel(const Step *s){
  rr(11,77,298,66,13,CARD2);
  if(s->fraction){frac(s->formula,s->denom,22,82,WHITE,CARD2);return;}
  const char *eqchar=strchr(s->formula,'=');
  const char *slash=eqchar?strchr(eqchar+1,'/'):NULL;
  if(slash && !strchr(slash+1,'/') && strchr(s->formula,'(')==NULL){
    char prefix[40]={0},num[48]={0},den[48]={0};
    int pref=(int)(eqchar-s->formula)+1;
    int nu=(int)(slash-(eqchar+1));
    if(pref<28&&nu>0&&nu<23&&(int)strlen(slash+1)<23){
      memcpy(prefix,s->formula,pref);memcpy(num,eqchar+1,nu);snprintf(den,sizeof(den),"%s",slash+1);
      formula_text(prefix,19,100,WHITE,CARD2);
      frac(num,den,19+formula_width(prefix),82,WHITE,CARD2);
      return;
    }
  }
  if(formula_width(s->formula)<284){formula_text(s->formula,18,98,WHITE,CARD2);}
  else lines_small(s->formula,19,88,WHITE,CARD2);
}
static void display_steps(const char *label){int pos=0,scroll=0;if(SN==0)return;
 for(;;){clear();header(label,"ETAPES");char n[26];snprintf(n,sizeof(n),"%02d / %02d",pos+1,SN);
 rr(11,44,298,27,9,CARD);txt(steps[pos].title,19,51,0,BLUE,CARD);txt(n,253,51,0,DIM,CARD);
 formula_panel(&steps[pos]);
 char paragraphs[12][38];int total=paragraph_lines(steps[pos].explain,paragraphs);
 if(scroll>total-3)scroll=total>3?total-3:0;
 for(int i=scroll;i<total && i<scroll+3;i++)txt(paragraphs[i],13,151+(i-scroll)*18,0,DIM,BG);
 foot(total>3?"HAUT/BAS TEXTE  <> ETAPES  OK SUIV":"GAUCHE PREC  DROITE/OK SUIV  BACK");
 int k=key();if(k==1&&scroll>0)scroll--;
 else if(k==2&&scroll+3<total)scroll++;
 else if(k==3){if(pos>0){pos--;scroll=0;}}
 else if(k==4||k==5){if(pos<SN-1){pos++;scroll=0;}else return;}
 else if(k==6)return;else if(k==7){EXIT_APP=1;return;}
 }}
static int dig(eadk_keyboard_state_t k){eadk_key_t keys[]={eadk_key_zero,eadk_key_one,eadk_key_two,eadk_key_three,eadk_key_four,eadk_key_five,eadk_key_six,eadk_key_seven,eadk_key_eight,eadk_key_nine};for(int i=0;i<10;i++)if(pressed(k,keys[i]))return i;return -1;}
/* Enter with physical number keys; robust edit/backspace, no arbitrary expression parser */
static int number(const char *prompt,double *out){char b[26]="";int len=0;for(;;){
 clear();header("ENTRER UNE VALEUR",NULL);txt(prompt,14,54,0,DIM,BG);rr(12,84,296,50,12,CARD2);
 txt(len?b:"0",25,96,1,WHITE,CARD2);txt("Ex.: 2.5 / -3 / 0.1",14,156,0,DIM,BG);
 foot("EXE VALIDER BACK ANNULER  <-- EFF");eadk_keyboard_state_t k=eadk_keyboard_scan();int d=dig(k);
 if(d>=0&&len<21){b[len++]=(char)('0'+d);b[len]=0;release();continue;}
 if(pressed(k,eadk_key_dot)&&len<21){if(!strchr(b,'.')){if(!len)b[len++]='0';b[len++]='.';b[len]=0;}release();continue;}
 if(pressed(k,eadk_key_minus)){if(len==0){b[len++]='-';b[len]=0;}else if(b[0]=='-'){memmove(b,b+1,len);len--;}else if(len<21){memmove(b+1,b,len+1);b[0]='-';len++;}release();continue;}
 if(pressed(k,eadk_key_left)||pressed(k,eadk_key_backspace)){if(len)b[--len]=0;release();continue;}
 if(pressed(k,eadk_key_ok)||pressed(k,eadk_key_exe)){release();if(!len||strcmp(b,"-")==0)continue;char*end=0;double v=strtod(b,&end);if(end==b||*end||!isfinite(v))continue;*out=v;return 0;}
 if(pressed(k,eadk_key_back)){release();return -1;}
 if(pressed(k,eadk_key_home)){release();EXIT_APP=1;return -1;}eadk_timing_msleep(18);
 }}
static int get2(const char *a,double*x,const char*b,double*y){if(number(a,x)<0)return -1;if(number(b,y)<0)return -1;return 0;}
static void fnum(char*d,double v){if(fabs(v)<0.00000000001)v=0;snprintf(d,28,"%.7g",v);}
static void u_num(char*d,double v){snprintf(d,28,"%.7g",v);}
static void invalid(const char*heading,const char*reason){reset_steps();add("ATTENTION","NON DEFINI",reason);display_steps(heading);}
static double fracfun(double a,double b,double c,double d,double x){return (a*x+b)/(c*x+d);}
static int eq(double a,double b){return fabs(a-b)<1e-10*(1+fabs(a)+fabs(b));}

/* POURCENTAGES */
static void solve_percent(int task){double a=0,b=0,t=0,u=0;char x[40],y[40],f[100];reset_steps();
 switch(task){
 case 0: // proportion
  if(get2("Effectif partie",&a,"Effectif total",&b)<0)return;
  if(b<=0||a<0||a>b){invalid("PROPORTION","Le total doit etre positif et la partie comprise entre 0 et total.");return;}
  add("QUAND ?","p=partie/total","On demande la part representee par un sous-ensemble.");
  fnum(x,a);fnum(y,b);snprintf(f,100,"p=(%s)/(%s)",x,y);add("REMPLACER",f,"Diviser la partie par le total.");
  snprintf(f,100,"p=%.6g%%",100*a/b);add("REPONSE",f,"Pourcentage = proportion multipliee par 100.");break;
 case 1: // p % of amount
  if(get2("Valeur de depart",&a,"Pourcentage (ex: 15)",&b)<0)return;
  add("QUAND ?","partie=total*t/100","Pour trouver une fraction d'une quantite.");
  snprintf(f,100,"%.6g * %.6g / 100",a,b);add("CALCUL",f,"Le taux est d'abord divise par 100.");
  snprintf(f,100,"resultat=%.7g",a*b/100.0);add("REPONSE",f,"Verifier que 10% represente environ un dixieme.");break;
 case 2: // evolution
  if(get2("Valeur initiale Vi",&a,"Valeur finale Vf",&b)<0)return;
  if(a==0){invalid("EVOLUTION","Valeur initiale nulle : taux relatif non defini.");return;}
  add_frac("FORMULE","Vf - Vi","Vi","Le taux d'evolution est la variation relative.");
  snprintf(f,100,"t=(%.6g-%.6g)/%.6g",b,a,a);add("REMPLACER",f,"Taux positif : hausse ; negatif : baisse.");
  snprintf(f,100,"t=%.6g%%",100*(b-a)/a);add("REPONSE",f,"Un taux en pourcentage se multiplie par 100.");break;
 case 3: // final
  if(get2("Valeur initiale Vi",&a,"Taux en %% (signe +/-)",&t)<0)return;
  add("FORMULE","Vf=Vi*(1+t/100)","Hausse : t positif ; baisse : t negatif.");
  snprintf(f,100,"CM=1+(%.6g/100)",t);add("COEFFICIENT",f,"CM = coefficient multiplicateur.");
  snprintf(f,100,"Vf=%.6g*%.6g",a,1+t/100);add("REMPLACER",f,"Multiplier la valeur initiale par CM.");
  snprintf(f,100,"Vf=%.7g",a*(1+t/100));add("REPONSE",f,"Verifier le sens hausse/baisse du resultat.");break;
 case 4: // initial
  if(get2("Valeur finale Vf",&a,"Taux en %% (signe +/-)",&t)<0)return;
  if(eq(t,-100)){invalid("VALEUR INITIALE","Pour -100%, la valeur finale vaut toujours 0 : on ne peut pas retrouver une unique valeur initiale.");return;}
  add_frac("FORMULE","Vf","1+t/100","La valeur initiale se retrouve en divisant par CM.");
  snprintf(f,100,"Vi=%.6g/%.6g",a,1+t/100);add("REMPLACER",f,"On ne soustrait PAS simplement le pourcentage.");
  snprintf(f,100,"Vi=%.7g",a/(1+t/100));add("REPONSE",f,"Verifier: Vi multiplie par CM redonne Vf.");break;
 case 5: // successive
  if(get2("Taux 1 en %% (signe)",&t,"Taux 2 en %% (signe)",&u)<0)return;
  add("FORMULE","CM=CM1*CM2","On multiplie les coefficients. On n'additionne PAS les taux.");
  snprintf(f,100,"CM=(1%+.5g)*(1%+.5g)",t/100,u/100);add("REMPLACER",f,"Utiliser les taux sous forme decimale.");
  snprintf(f,100,"CM=%.8g",(1+t/100)*(1+u/100));add("MULTIPLIER",f,"C'est le coefficient global.");
  snprintf(f,100,"t_global=%.6g%%",100*((1+t/100)*(1+u/100)-1));add("REPONSE",f,"Taux global : 100*(CM-1).");break;
 case 6: // reciprocal
  if(number("Taux initial en %%",&t)<0)return;
  if(eq(t,-100)){invalid("TAUX RECIPROQUE","Une baisse de 100% donne zero, l'operation est irreversible.");return;}
  add_frac("FORMULE","1","1+t/100","Coefficient reciproque = inverse de CM.");
  snprintf(f,100,"CMr=1/(1%+.5g)",t/100);add("REMPLACER",f,"Puis taux reciproque = (CMr-1)*100.");
  snprintf(f,100,"tr=%.7g%%",100*(1/(1+t/100)-1));add("REPONSE",f,"Ex.: +25% puis -20% revient a la valeur de depart.");break;
 case 7: // coefficients
  if(number("Taux en %% (signe +/-)",&t)<0)return;
  add("FORMULE","CM=1+t/100","Coefficient multiplicateur lie au taux.");
  snprintf(f,100,"CM=1+(%.6g/100)",t);add("REMPLACER",f,"Une baisse de 30% correspond a CM=0.7.");
  snprintf(f,100,"CM=%.7g",1+t/100);add("REPONSE",f,"CM>1 : hausse ; 0<CM<1 : baisse.");break;
 }
 display_steps("POURCENTAGES");
}
static void percent_menu(void){const char *v[]={"Proportion : partie/total","Calculer p %% d'une valeur","Taux : initiale vers finale","Retrouver valeur finale","Retrouver valeur initiale","Deux evolutions successives","Taux d'evolution reciproque","Coefficient multiplicateur"};for(;;){int k=menu("POURCENTAGES",v,8,0);if(k<0||EXIT_APP)return;solve_percent(k);}}

/* FUNCTION INVERSE and rational family */
typedef struct {double a,b,c,d;int valid;} Rat;
static Rat rat={0,1,1,0,1};
static int rat_defined(double x){return !eq(rat.c*x+rat.d,0);}
static void rat_enter(void){const char *choices[]={"1 / x (fonction inverse)","(a x + b)/(c x + d)"};int q=menu("SAISIR f(x)",choices,2,0);if(q<0)return;if(q==0){rat=(Rat){0,1,1,0,1};return;}
 Rat r; if(number("a (numerateur: ax+b)",&r.a)<0)return;if(number("b (numerateur)",&r.b)<0)return;
 if(number("c (denominateur: cx+d)",&r.c)<0)return;if(number("d (denominateur)",&r.d)<0)return;
 if(eq(r.c,0)&&eq(r.d,0)){invalid("FONCTION","Denominateur toujours nul. Expression non definie.");return;}
 r.valid=1;rat=r;
}
static void solve_rat(int task){double a=rat.a,b=rat.b,c=rat.c,d=rat.d,delta=a*d-b*c;
 char f[110];double x,v;reset_steps();
 if(task==0){if(eq(c,0))add("DOMAINE","D = R","Denominateur constant non nul.");else{snprintf(f,100,"x != %.7g",-d/c);add("EXCLUSION",f,"On ne peut jamais diviser par zero.");add("DOMAINE","D=R sauf x interdit","La valeur qui annule cx+d est exclue.");}}
 if(task==1){if(number("x (image demandee)",&x)<0)return;if(!rat_defined(x)){invalid("IMAGE","Ce x annule le denominateur: l'image n'existe pas.");return;}
 add_frac("FORMULE","ax+b","cx+d","Calculer d'abord numerateur et denominateur.");
 snprintf(f,100,"f(%.5g)=(%.5g)/(%.5g)",x,a*x+b,c*x+d);add("REMPLACER",f,"Respecter les priorites et le signe.");
 snprintf(f,100,"f(%.5g)=%.8g",x,fracfun(a,b,c,d,x));add("REPONSE",f,"Verifier : denominateur non nul.");}
 if(task==2){if(number("y (resoudre f(x)=y)",&v)<0)return;
 add_frac("EQUATION","ax+b","cx+d","Egaler la fraction a la valeur y.");
 snprintf(f,100,"(a-yc)x=yd-b");add("TRANSFORMER",f,"Multiplier par cx+d, avec cx+d non nul.");
 double p=a-v*c,q=v*d-b;
 if(eq(p,0)){if(eq(q,0))add("REPONSE","Tous x du domaine","Identite sur le domaine de definition.");else add("REPONSE","Aucune solution","Equation incompatible.");}
 else {x=q/p;snprintf(f,100,"x=%.8g",x);add("ISOLER x",f,"Verifier le denominateur avant de conclure.");if(!rat_defined(x))add("EXCLUSION","Aucune solution","La valeur candidate est interdite.");else add("REPONSE",f,"La valeur appartient au domaine.");}}
 if(task==3){add("REGLE","(u/v)'=(u'v-uv')/v^2","Quotient : u=ax+b et v=cx+d.");
 snprintf(f,100,"ad-bc=%.8g",delta);add("SIMPLIFIER",f,"Le numerateur de f' est constant.");
 snprintf(f,100,"f'(x)=%.6g/(cx+d)^2",delta);add("DERIVEE",f,"Valable uniquement sur le domaine D.");}
 if(task==4){if(eq(c,0)){add("LIMITE","polynome affine","Denominateur constant : etudier ax+b.");}
 else {snprintf(f,100,"lim=%.7g",a/c);add("INFINIS",f,"Aux deux infinis, quotient des coefficients dominants a/c.");
 double x0=-d/c;snprintf(f,100,"x=%.7g",x0);add("POINT EXCLU",f,"Le denominateur s'annule ici.");
 if(eq(delta,0))add("TROU, PAS ASYMPTOTE","limite finie","Numerateur et denominateur ont un facteur commun. Trou amovible.");
 else {add("ASYMPTOTE", "x = -d/c", "Il existe une asymptote verticale si ad-bc n'est pas nul.");
 double k=delta/(c*c);snprintf(f,100,"gauche: %s~",k>0?"+":"-");add("LIMITE A GAUCHE",f,"Le signe vient du numerateur et du denominateur.");
 snprintf(f,100,"droite: %s~",k>0?"-":"+");add("LIMITE A DROITE",f,"Les deux limites laterales sont opposees.");}}
 }
 if(task==5){add_frac("DERIVEE","ad - bc","(cx+d)^2","Un carre strictement positif sur le domaine.");
 if(delta>0)add("VARIATIONS","f' > 0","f est croissante sur chaque intervalle de son domaine.");
 else if(delta<0)add("VARIATIONS","f' < 0","f est decroissante sur chaque intervalle de son domaine.");
 else add("VARIATIONS","f' = 0","f est constante sur chaque composante de son domaine.");
 if(!eq(c,0))add("IMPORTANT","Pas traverser le pole","Etudier les deux intervalles separement.");}
 if(task==6){if(number("x = a (pour tangente)",&x)<0)return;if(!rat_defined(x)){invalid("TANGENTE","Tangente impossible au point interdit.");return;}
 double y=fracfun(a,b,c,d,x),slope=delta/((c*x+d)*(c*x+d));
 add("FORMULE","y=f'(a)(x-a)+f(a)","Equation de la tangente au point d'abscisse a.");
 snprintf(f,100,"f(a)=%.8g",y);add("IMAGE",f,"Calculer la valeur au point.");
 snprintf(f,100,"f'(a)=%.8g",slope);add("PENTE",f,"Utiliser la derivee du quotient.");
 snprintf(f,100,"y=%.6g(x-(%.6g))%+.6g",slope,x,y);add("TANGENTE",f,"La tangente passe par (a,f(a)).");
 snprintf(f,100,"y=%.6gx%+.6g",slope,y-slope*x);add("REDUIRE",f,"Forme y=mx+p.");}
 if(task==7){if(eq(a,0)){if(eq(b,0))add("SENS","f(x)=0","Le numerateur est nul pour tout x du domaine.");else add("SENS","Numerateur constant","Son signe ne depend pas de x.");}
 else{snprintf(f,100,"x_0=%.7g",-b/a);add("ZERO NUMERATEUR",f,"Le numerateur ax+b change de signe ici.");}
 if(!eq(c,0)){snprintf(f,100,"x_p=%.7g",-d/c);add("ZERO DENOMINATEUR",f,"Cette valeur est toujours interdite.");}
 add("TABLEAU DE SIGNES","signe(f)=signe(N)/signe(D)","Placer les valeurs critiques dans l'ordre puis multiplier les signes.");}
 display_steps("FONCTION INVERSE");}
static void solve_rat_inequality(void){
  double k;const char *v[]={"f(x)>k","f(x)>=k","f(x)<k","f(x)<=k"};
  int op=menu("INEQUATION",v,4,0);if(op<0||EXIT_APP)return;
  if(number("Valeur k",&k)<0)return;
  const double A=rat.a-k*rat.c,B=rat.b-k*rat.d,C=rat.c,D=rat.d;
  reset_steps();
  add("DOMAIN",C==0?"cx+d ne s'annule pas":"cx+d != 0","Commencer par exclure toute valeur qui annule le denominateur.");
  add_frac("PASSER A ZERO","(a-kc)x+(b-kd)","cx+d","Etudier le signe de f(x)-k, sans multiplier par x sans connaitre son signe.");
  if(eq(A,0)&&eq(B,0)){
    add("EGALITE",op==1||op==3?"Tous x du domaine":"Aucune solution","f(x)=k identiquement sur son domaine.");
    display_steps("INEQUATION");return;
  }
  double cuts[2];int types[2];int n=0;
  if(!eq(A,0)){cuts[n]=-B/A;types[n]=1;n++;}
  if(!eq(C,0)){double z=-D/C;
    if(n==0||!eq(z,cuts[0])){cuts[n]=z;types[n]=2;n++;}
    else types[0]=3;}
  if(n==2&&cuts[0]>cuts[1]){double z=cuts[0];cuts[0]=cuts[1];cuts[1]=z;int t=types[0];types[0]=types[1];types[1]=t;}
  char form[100];if(!eq(A,0)){snprintf(form,sizeof(form),"N(x)=0: x=%.8g",-B/A);add("ZERO NUMERATEUR",form,"Valeur pouvant etre incluse selon >,>=,<,<=, si elle n'est pas interdite.");}
  if(!eq(C,0)){snprintf(form,sizeof(form),"D(x)=0: x=%.8g",-D/C);add("VALEUR INTERDITE",form,"Toujours exclue, meme si le numerateur s'annule egalement.");}
  int accepted[3]={0,0,0};
  for(int j=0;j<=n;j++){
    double test=0;
    if(n==0)test=0;
    else if(j==0)test=cuts[0]-(fabs(cuts[0])+1);
    else if(j==n)test=cuts[n-1]+fabs(cuts[n-1])+1;
    else test=(cuts[j-1]+cuts[j])*0.5;
    if(eq(C*test+D,0)){test+=0.17;}
    double q=(A*test+B)/(C*test+D);
    accepted[j]=((op==0||op==1)?q>0:q<0);
    char segment[70];
    if(n==0)snprintf(segment,sizeof(segment),"]-~;+~[");
    else if(j==0)snprintf(segment,sizeof(segment),"]-~;%.6g[",cuts[0]);
    else if(j==n)snprintf(segment,sizeof(segment),"]%.6g;+~[",cuts[n-1]);
    else snprintf(segment,sizeof(segment),"]%.6g;%.6g[",cuts[j-1],cuts[j]);
    snprintf(form,sizeof(form),"%s : %s",segment,q>0?"+":"-");
    add("SIGNE DE f(x)-k",form,accepted[j]?"L'inequation est vraie sur cet intervalle.":"L'inequation est fausse sur cet intervalle.");
  }
  if(op==1||op==3){
    if(!eq(A,0)){
      double root=-B/A;
      if(eq(C*root+D,0))add("ATTENTION","RACINE INTERDITE","Le denominateur vaut zero; cette racine n'est jamais solution.");
      else add("BORNE INCLUSE","Inclure N(x)=0","Pour >= ou <=, le zero du numerateur fait partie de la solution.");
    }
  }else add("BORNES STRICTES","Exclure les zeros","Pour > ou <, un resultat nul ne convient pas.");
  add("CONCLUSION","Reunir les intervalles","Copier uniquement les intervalles marques vrais et tenir compte des bornes.");
  display_steps("INEQUATION");
}
static void inverse_menu(void){const char *v[]={"Changer f(x) / entrer fonction","Domaine de definition","Calculer une image f(a)","Antecedent : f(x)=y","Derivee f'(x)","Limites et asymptotes","Sens de variation","Tangente en x=a","Tableau de signes : methode","Resoudre inequation f(x) ? k"};for(;;){int k=menu("FONCTION INVERSE",v,10,0);if(k<0||EXIT_APP)return;if(k==0)rat_enter();else if(k==9)solve_rat_inequality();else solve_rat(k-1);}}

/* LOGARITHME */
typedef struct {int kind;double a,b,c;} LogFn;
static LogFn log_choice={0,1,0,0};
static void log_enter(void){const char *v[]={"f(x)=ln(x)","f(x)=ln(ax+b)","f(x)=a ln(x)+b x+c","f(x)=exp(ax+b)"};int k=menu("SAISIR f(x)",v,4,0);if(k<0)return;LogFn z={k,1,0,0};
 if(k==1||k==3){if(get2("a (ax+b)",&z.a,"b (ax+b)",&z.b)<0)return;}
 if(k==2){if(number("a devant ln(x)",&z.a)<0)return;if(number("b devant x",&z.b)<0)return;if(number("c constante",&z.c)<0)return;}
 log_choice=z;
}
static int log_defined(double x){if(log_choice.kind==3)return 1;if(log_choice.kind==0||log_choice.kind==2)return x>0;return log_choice.a*x+log_choice.b>0;}
static double log_value(double x){if(log_choice.kind==0)return log(x);if(log_choice.kind==1)return log(log_choice.a*x+log_choice.b);if(log_choice.kind==2)return log_choice.a*log(x)+log_choice.b*x+log_choice.c;return exp(log_choice.a*x+log_choice.b);}
static double log_deriv(double x){if(log_choice.kind==0)return 1/x;if(log_choice.kind==1)return log_choice.a/(log_choice.a*x+log_choice.b);if(log_choice.kind==2)return log_choice.a/x+log_choice.b;return log_choice.a*exp(log_choice.a*x+log_choice.b);}
static void solve_log(int t){double a=log_choice.a,b=log_choice.b,x,y,k;char f[110];reset_steps();
 if(t==0){if(log_choice.kind==3){add("DOMAINE","D = R","L'exponentielle est definie sur tous les reels.");}
 else if(log_choice.kind==0||log_choice.kind==2){add("DOMAINE","x > 0","Le logarithme exige un argument strictement positif.");}
 else {add("CONDITION","ax+b > 0","L'argument de ln doit etre strictement positif.");
 if(eq(a,0)){add("DOMAINE",b>0?"D = R":"D = vide",b>0?"ln(b) est constant.":"Argument constant non positif.");}
 else {snprintf(f,100,"x %s %.7g",a>0?">":"<",-b/a);add("RESOUDRE",f,"Le sens change quand on divise par un nombre negatif.");}}}
 if(t==1){if(number("x (calculer image)",&x)<0)return;
 if(!log_defined(x)){invalid("LOGARITHME","Argument de ln non positif : f(x) n'existe pas.");return;}
 add("CONTROLE","argument de ln > 0","Toujours commencer par le domaine.");
 snprintf(f,100,"f(%.5g)=%.8g",x,log_value(x));add("REPONSE",f,"La calculatrice utilise le logarithme neperien ln.");}
 if(t==2){if(log_choice.kind==0)add_frac("DERIVEE","1","x","Pour ln(x), on a f'(x)=1/x et x>0.");
 if(log_choice.kind==1){add("CHAIN RULE","(ln u)'=u'/u","Pour u=ax+b, on a u'=a.");
 snprintf(f,100,"f'(x)=%.6g/(%.6gx%+.6g)",a,a,b);add("RESULTAT",f,"Uniquement sur le domaine.");}
 if(log_choice.kind==2){add("REGLES","(ln x)'=1/x","Derivee de b x+c : b.");snprintf(f,100,"f'(x)=%.6g/x%+.6g",a,b);add("RESULTAT",f,"Etudier le signe de a+bx pour x>0.");}
 if(log_choice.kind==3){add("CHAIN RULE","(exp u)'=u' exp(u)","Pour u=ax+b, sa derivee est a.");snprintf(f,100,"f'(x)=%.6g exp(%.6gx%+.6g)",a,a,b);add("RESULTAT",f,"L'exponentielle est toujours positive.");}}
 if(t==3){if(log_choice.kind==0){add("SIGNE","ln(x)=0 si x=1","ln(x) <0 pour 0<x<1, positif pour x>1.");}
 else if(log_choice.kind==1){add("COND. DEFINITION","ax+b > 0","ln(u) a le signe de u-1.");
 if(!eq(a,0)){snprintf(f,100,"ln=0 si x=%.8g",(1-b)/a);add("ZERO",f,"Verifier que l'argument vaut 1.");}
 else add("SIGNE",b>0?(b>1?"ln(b)>0":(b<1?"ln(b)<0":"ln(b)=0")):"NON DEFINI","Argument constant.");}
 else if(log_choice.kind==3){add("SIGNE","exp(u)>0","Une exponentielle est strictement positive.");}
 else add("SIGNE","Etudier a ln(x)+bx+c","En general, commencer par la derivee et les variations.");}
 if(t==4){if(log_choice.kind==0){add_frac("DERIVEE","1","x","Sur x>0, la derivee est positive.");add("VARIATIONS","ln croissante","De moins l'infini vers plus l'infini.");}
 if(log_choice.kind==1){if(a>0)add("VARIATIONS","f'(x)>0","ln(ax+b) est croissante sur son domaine.");else if(a<0)add("VARIATIONS","f'(x)<0","ln(ax+b) est decroissante sur son domaine.");else add("VARIATIONS","f'(x)=0","Fonction constante si b>0, sinon non definie.");}
 if(log_choice.kind==2){add("DERIVEE","f'(x)=a/x+b","Comme x>0, le signe depend de a+bx.");if(!eq(b,0)){double z=-a/b;if(z>0){snprintf(f,100,"f'=0 pour x=%.8g",z);add("POINT CRITIQUE",f,"Faire un tableau de signes de a+bx sur x>0.");}else add("SIGNES","Pas de zero pour x>0","Signe de la derivee constant sur (0,+inf).");}else add("SIGNES",a>=0?"f' >=0":"f' <0","Etudier le signe de a/x.");}
 if(log_choice.kind==3)add("VARIATIONS",a>0?"f croissante":(a<0?"f decroissante":"f constante"),"Le signe de f' est celui de a.");}
 if(t==5){if(number("abscisse a de tangence",&x)<0)return;if(!log_defined(x)){invalid("TANGENTE","Le point n'appartient pas au domaine.");return;}
 y=log_value(x);k=log_deriv(x);add("FORMULE","y=f'(a)(x-a)+f(a)","L'equation utilise une image et une derivee.");
 snprintf(f,100,"f(a)=%.8g",y);add("IMAGE",f,"Valeur de la fonction au point.");
 snprintf(f,100,"f'(a)=%.8g",k);add("PENTE",f,"Calculer la derivee au point.");
 snprintf(f,100,"y=%.6gx%+.6g",k,y-k*x);add("TANGENTE",f,"Verifier qu'elle passe par (a,f(a)).");}
 if(t==6){if(log_choice.kind==0){add("LIMITE x->0+","ln(x) -> -~","ln(x) tend vers moins l'infini a droite de 0.");add("LIMITE x->+~","ln(x) -> +~","Croissance non bornee, mais lente.");}
 else if(log_choice.kind==1){add("DOMAINE","ax+b>0","Une borne de domaine existe si a n'est pas nul.");if(!eq(a,0))add("BORD DE DOMAINE","ln(0+) -> -~","Quand l'argument tend vers 0 par valeurs positives.");
 if(!eq(a,0))add("INFINI DU DOMAINE","ln(+~) -> +~","Quand l'argument tend vers plus l'infini.");}
 else if(log_choice.kind==3){add("LIMITE","exp(u)>0","Lorsque u->-inf: exp(u)->0; si u->+inf: exp(u)->+inf.");}
 else {add("LIMITE x->0+",a>0?"-~":(a<0?"+~":"limite finie"),"La partie a ln(x) domine bx+c pres de zero.");
 add("LIMITE x->+~","Depend de b puis de a","Si b!=0, bx domine ln(x). Sinon le signe depend de a.");}}
 if(t==7){if(log_choice.kind!=0&&log_choice.kind!=1&&log_choice.kind!=3){add("MODELE","ln(x) = k","Pour a ln(x)+bx+c, pas de formule elementaire generale.");}
 else{if(number("Valeur cible k",&k)<0)return;
 if(log_choice.kind==0){add("EQUIVALENCE","ln(x)=k <=> x=exp(k)","Appliquer exp aux deux membres.");snprintf(f,100,"x=%.8g",exp(k));add("RESULTAT",f,"La solution est strictement positive.");}
 if(log_choice.kind==1){add("EQUIVALENCE","ln(ax+b)=k","equivaut a ax+b=exp(k).");if(eq(a,0))add("CONSTANTE",b>0&&eq(log(b),k)?"Tous x":"Aucune solution","Verifier la condition b>0 avant ln.");else{double z=(exp(k)-b)/a;snprintf(f,100,"x=%.8g",z);add("RESULTAT",f,"exp(k)>0 garantit la condition de definition.");}}
 if(log_choice.kind==3){if(k<=0){add("RESULTAT","Aucune solution","exp(u) est toujours positif.");}
 else if(eq(a,0))add("CONSTANTE",eq(exp(b),k)?"Tous x":"Aucune solution","La fonction est constante.");
 else{add("EQUIVALENCE","exp(ax+b)=k","On applique ln: ax+b=ln(k), avec k>0.");snprintf(f,100,"x=%.8g",(log(k)-b)/a);add("RESULTAT",f,"Verifier par substitution.");}}}}
 if(t==8){if(number("Seuil k (ln(x) >= k)",&k)<0)return;
 if(log_choice.kind==0){add("CROISSANCE","ln(x)>=k <=> x>=exp(k)","La fonction ln est croissante.");snprintf(f,100,"x >= %.8g",exp(k));add("RESULTAT",f,"La borne est incluse pour >=.");}
 else if(log_choice.kind==1){add("DOMAINE","ax+b > 0","Commencer par le domaine.");add("CROISSANCE","ln(u)>=k <=> u>=exp(k)","Puis resoudre ax+b>=exp(k).");if(!eq(a,0)){snprintf(f,100,"x %s %.7g",a>0?">=":"<=",(exp(k)-b)/a);add("RESULTAT",f,"Le signe change si a est negatif.");}else add("CONSTANTE","Comparer ln(b) a k","Possible seulement si b>0.");}
 else add("CAS SPECIFIQUE","Utiliser l'etude de fonction","L'inequation se traite selon l'expression complete de f(x).");}
 display_steps("LOGARITHME ln");}
static void ln_decompose(void){
  double nn; if(number("Entier N > 0 pour ln(N)",&nn)<0)return;
  if(nn<1||nn>1000000000||floor(nn)!=nn){invalid("ln(N)","N doit etre un entier positif entre 1 et 1 milliard.");return;}
  long long N=(long long)nn,other=N;int t=0,q=0;
  while(other%2==0){other/=2;t++;}while(other%3==0){other/=3;q++;}
  char result[110]="",tmp[38];
  if(t){snprintf(tmp,sizeof(tmp),"%d ln(2)",t);strcat(result,tmp);}
  if(q){snprintf(tmp,sizeof(tmp),"%s%d ln(3)",result[0]?" + ":"",q);strcat(result,tmp);}
  if(other>1){snprintf(tmp,sizeof(tmp),"%sln(%lld)",result[0]?" + ":"",other);strcat(result,tmp);}
  if(!result[0])snprintf(result,sizeof(result),"0");
  reset_steps();add("DECOMPOSER","N=2^a * 3^b * reste","On factorise N pour utiliser les proprietes de ln.");
  char f[110];snprintf(f,sizeof(f),"%lld=2^%d*3^%d*%lld",N,t,q,other);add("FACTEURS",f,"Le reste peut etre egal a 1.");
  add("FORMULE","ln(ab)=ln(a)+ln(b)","Et ln(a^n)=n ln(a), pour a>0.");
  add("REPONSE",result,other==1?"Expression uniquement avec ln(2) et ln(3).":"Le reste a une autre decomposition premiere.");
  display_steps("DEVELOPPER ln");
}
static void ln_equal_linear(int inequality){
  double a,b,c,d;
  if(number("Premier a : ln(ax+b)",&a)<0)return;
  if(number("Premier b",&b)<0)return;
  if(number("Second c : ln(cx+d)",&c)<0)return;
  if(number("Second d",&d)<0)return;
  reset_steps();
  add("CONDITIONS","ax+b>0 et cx+d>0","LES DEUX logarithmes doivent etre definis.");
  add("STRICT. CROISSANTE",inequality?"ax+b>=cx+d":"ax+b=cx+d",inequality?"ln conserve le sens de l'inegalite.":"ln(u)=ln(v) si et seulement si u=v pour u,v>0.");
  char f[110];double A=a-c,B=d-b;
  if(eq(A,0)){
    add("REDUCTION",inequality?(B<=0?"Vrai sur domaine":"Aucune solution"):(eq(B,0)?"Vrai sur domaine":"Aucune solution"),"Avec a=c, comparer seulement les constantes b et d.");
    add("CONDITION", "Verifier les deux domaines","L'equation peut etre vraie pour tous les x du domaine commun ou aucun.");
  }else{
    snprintf(f,sizeof(f),"x %s %.8g",inequality?(A>0?">=":"<="):"=",B/A);
    add("ISOLER x",f,"Puis croiser avec les deux conditions de definition.");
    if(!inequality){double root=B/A;add("TEST",a*root+b>0&&c*root+d>0?"Solution admise":"Solution rejetee","Evaluer les deux arguments en x avant de conclure.");}
  }
  display_steps("EQUATIONS ln");
}
static void log_menu(void){const char *v[]={"Choisir la forme de f(x)","Domaine de definition","Image f(a)","Derivee f'(x)","Signe et zero","Variations","Tangente en x=a","Limites","Equation f(x)=k","Inequation >= k","Decomposer ln(N) (ln2/ln3)","ln(ax+b)=ln(cx+d)","ln(ax+b)>=ln(cx+d)"};for(;;){int k=menu("LOGARITHME ln",v,13,0);if(k<0||EXIT_APP)return;if(k==0)log_enter();else if(k==10)ln_decompose();else if(k==11)ln_equal_linear(0);else if(k==12)ln_equal_linear(1);else solve_log(k-1);}}

/* GUIDES: formulas not requiring input */
static void learn_pct(void){reset_steps();add("PROPORTION","p=partie/total","C'est une part d'un ensemble. Exemple: 18 sur 60 = 30%.");add("TAUX","t=(Vf-Vi)/Vi","Mesure la variation relative entre deux valeurs.");add("COEFFICIENT","CM=1+t","t en decimal: 15%=0.15; pour une baisse, t<0.");add("EVOLUTIONS","CM_total=CM1*CM2","Deux taux successifs ne s'additionnent pas.");add("RETOUR EN ARRIERE","CMr=1/CM","Ex.: +25% puis -20% revient au depart.");add("VALEUR INITIALE","Vi=Vf/CM","Diviser par CM pour revenir a la valeur de depart.");display_steps("FICHE AUTOMATISMES");}
static void learn_inv(void){reset_steps();add_frac("DEFINITION","1","x","La fonction inverse est f(x)=1/x, x different de 0.");add("SIGNE","f(x)<0 si x<0","f(x)>0 si x>0. Jamais f(x)=0.");add_frac("DERIVEE","-1","x^2","La derivee est negative sur chaque intervalle de definition.");add("VARIATIONS","decroissante","Sur ]-inf;0[ et ]0;+inf[ SEPAREMENT.");add("LIMITES","f(x)->0 aux infinis","Pres de zero: gauche -> moins infini, droite -> plus infini.");add("INEQUATIONS","tableau de signes","Ne jamais multiplier par x sans etudier son signe.");display_steps("FICHE 1/x");}
static void learn_ln(void){reset_steps();add("DEFINITION","ln(x): x>0","Inverse de la fonction exponentielle. ln(1)=0, ln(e)=1.");add("EXP / LN","ln(exp(x))=x","Et exp(ln(x))=x seulement pour x>0.");add("PRODUIT","ln(ab)=ln(a)+ln(b)","Conditions: a>0, b>0.");add("QUOTIENT","ln(a/b)=ln(a)-ln(b)","Conditions: a>0, b>0.");add("PUISSANCE","ln(a^n)=n ln(a)","Condition: a>0; n reel sous cette forme.");add("SIGNE","ln(x)<0 si 0<x<1","ln(1)=0 et ln(x)>0 si x>1.");add_frac("DERIVEE","1","x","Pour ln(x). Pour ln(u), derivee = u'/u si u>0.");add("VARIATIONS","ln strictement croissante","Limite en 0+ : moins infini; en +inf : plus infini.");add("EQUATIONS","ln(u)=k <=> u=exp(k)","Toujours commencer par la condition u>0.");display_steps("FICHE ln");}
static void practice(void);
static void guides(int ch){const char *v[]={"Comprendre (fiche de cours)","Resoudre exercice","Exercices corriges"};for(;;){int k=menu(ch==0?"AUTOMATISMES":(ch==1?"FONCTION INVERSE":"LOGARITHME ln"),v,3,1);if(k<0||EXIT_APP)return;
 if(k==0){if(ch==0)learn_pct();else if(ch==1)learn_inv();else learn_ln();}
 else if(k==1){if(ch==0)percent_menu();else if(ch==1)inverse_menu();else log_menu();}
 else practice();
 }}

typedef struct{const char*subject;const char*ques;const char*hint;const char*rule;const char*calc;const char*end;}Exercise;
static const Exercise exercises[]={
 {"POURCENTAGES","Dans un lycee: 36 sur 120. Determiner le pourcentage.","Pense: partie / total * 100.","p=partie/total","36/120=0.3","30% des eleves."},
 {"POURCENTAGES","Un prix de 240 EUR baisse de 15%. Quel est le nouveau prix ?","Une baisse donne CM<1.","CM=1-15/100=0.85","240*0.85=204","Prix final: 204 EUR."},
 {"POURCENTAGES","Un prix est passe de 80 a 92 EUR. Quel taux ?","Comparer la variation a la valeur initiale.","t=(Vf-Vi)/Vi","(92-80)/80=0.15","Hausse de 15%."},
 {"POURCENTAGES","Apres une hausse de 20%, le prix vaut 180 EUR. Trouver Vi.","Division par le coefficient !","Vi=Vf/CM","CM=1.2; 180/1.2=150","Vi=150 EUR."},
 {"POURCENTAGES","+10% puis -10%. Quel est le taux global ?","Multiplier 1.10 et 0.90.","CM=1.10*0.90","CM=0.99; t=CM-1","Taux global: -1%."},
 {"POURCENTAGES","Quel taux annule une hausse de 25% ?","Coefficient reciproque 1/1.25.","CMr=1/1.25","CMr=0.8; t=0.8-1","Baisse reciproque 20%."},
 {"FONCTION INVERSE","Pour f(x)=1/x, calculer f(-4) et f(0).","La division par zero est interdite.","f(x)=1/x","f(-4)=1/(-4)=-1/4","f(0) non defini."},
 {"FONCTION INVERSE","Resoudre 1/x = -2.","Multiplier seulement avec x!=0.","1/x=-2 <=> 1=-2x","x=-1/2","Solution: {-1/2}."},
 {"FONCTION INVERSE","Etudier le sens de variation de f(x)=1/x.","Calculer sa derivee sur chaque intervalle.","f'(x)=-1/x^2","x^2>0 si x!=0 donc f'<0","Decroissante sur chaque intervalle."},
 {"FONCTION INVERSE","Resoudre 1/x > 2.","Etudier (1-2x)/x >0.","(1-2x)/x > 0","Zeros: 0 interdit, 1/2 annule","Solution: ]0;1/2[."},
 {"FONCTION INVERSE","f(x)=(2x+3)/(x-1). Donner f'(x).","Formule: (u'v-uv')/v^2.","(2(x-1)-(2x+3))/(x-1)^2","Numerateur: -5","f'(x)=-5/(x-1)^2."},
 {"FONCTION INVERSE","Tangente a f(x)=1/x en x=2.","Calcule f(2) et f'(2).","y=f'(a)(x-a)+f(a)","f(2)=1/2, f'(2)=-1/4","y=-x/4+1."},
 {"LOGARITHME ln","Calculer ln(1), ln(e) et ln(e^3).","ln est reciproque de exp.","ln(1)=0, ln(e)=1","ln(exp(3))=3","Reponses: 0,1,3."},
 {"LOGARITHME ln","Domaine de f(x)=ln(2x-6).","Toujours imposer argument>0.","2x-6>0","2x>6 => x>3","D=]3;+inf[."},
 {"LOGARITHME ln","Developper ln(18) en ln(2),ln(3).","18=2*3^2.","ln(ab)=ln(a)+ln(b)","ln(18)=ln(2)+2ln(3)","Expression finale correcte."},
 {"LOGARITHME ln","Resoudre ln(x+2)=ln(5).","ln est injective sur ]0;+inf[.","x+2=5","x=3; argument=5>0","Solution: {3}."},
 {"LOGARITHME ln","Resoudre ln(2x-1)>=0.","ln(u)>=0 equivaut a u>=1.","2x-1>=1","2x>=2 => x>=1","Solution: [1;+inf[."},
 {"LOGARITHME ln","Deriver f(x)=ln(3x+1).","Derivee ln(u) = u'/u.","u=3x+1 et u'=3","f'(x)=3/(3x+1)","Valable pour x>-1/3."},
 {"LOGARITHME ln","Tangente a ln(x) en x=1.","f(1)=0 et f'(1)=1.","y=f'(1)(x-1)+f(1)","y=1*(x-1)+0","y=x-1."},
 {"LOGARITHME ln","Resoudre exp(2x-3)=7.","Prendre ln des deux cotes.","2x-3=ln(7)","x=(3+ln(7))/2","Solution unique x~2.47295."}
};
#define NEX ((int)(sizeof(exercises)/sizeof(exercises[0])))
static void practice(void){const char *v[]={"Pourcentages (6 exercices)","Fonction inverse (6 exercices)","Logarithme ln (8 exercices)"};int chapter=menu("EXERCICES GUIDES",v,3,0);if(chapter<0)return;int start=(chapter==0?0:chapter==1?6:12),cnt=(chapter==0?6:chapter==1?6:8);int at=0;
 for(;;){char b[8][72];const char*opts[8];for(int i=0;i<cnt;i++){snprintf(b[i],72,"EXO %02d : %s",i+1,exercises[start+i].ques);b[i][37]=0;opts[i]=b[i];}
 int k=menu(v[chapter],opts,cnt,at);if(k<0||EXIT_APP)return;at=k;const Exercise*ex=&exercises[start+k];
 reset_steps();add("ENONCE",ex->subject,ex->ques);add("INDICE","CHOISIR LA REGLE",ex->hint);add("FORMULE",ex->rule,"Reperer exactement la formule utilisee.");add("CALCUL",ex->calc,"Recopier et verifier chaque transformation.");add("CONCLUSION",ex->end,"Terminer avec une phrase en francais.");display_steps("CORRIGE ETAPE PAR ETAPE");}}

static void home(void){const char*names[]={"AUTOMATISMES","FONCTION INVERSE","LOGARITHME ln","ENTRAINEMENT GUIDÉ"};int chosen=0;eadk_color_t colors[]={GREEN,BLUE,PURPLE,AMBER};
 for(;;){clear();txt("MATHS STI2D",14,8,1,WHITE,BG);txt("CHAPITRE",250,14,0,PURPLE,BG);
 txt("1 formule. Les etapes. Le sens.",14,29,0,DIM,BG);
 for(int i=0;i<4;i++){int y=48+i*40;eadk_color_t bg=i==chosen?CARD2:CARD;rr(11,y,298,35,11,bg);
 rr(19,y+6,25,24,8,colors[i]);char b[6];snprintf(b,6,"%d",i+1);txt(b,27,y+9,0,BG,colors[i]);
 txt(names[i],53,y+10,0,i==chosen?WHITE:DIM,bg);}
 foot("HAUT/BAS   OK OUVRIR    HOME SORTIR");int k=key();if(k==1)chosen=(chosen+3)%4;else if(k==2)chosen=(chosen+1)%4;
 else if(k==5){if(chosen==3)practice();else{CUR_CHAPTER=chosen;guides(chosen);if(chosen==0){}else if(chosen==1){}else{}}}
 else if(k==7||k==6)return;if(EXIT_APP)return;}}
int main(void){home();return 0;}