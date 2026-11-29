from pathlib import Path
import sys

app = Path(sys.argv[1])
p = app/"main.c"
s = p.read_text()
e = app/"engine.c"
t = e.read_text()

# g(x)=..., gx=..., g x =... (with optional spaces)
old = """ /* Recognise any letter-labelled function name such as f(x)=, g(x)=, h(x)=, p(x)= */
 if(isalpha((unsigned char)s[0]) && s[1]=='(' && (s[2]=='x'||s[2]=='X') && s[3]==')'){
   s+=4;while(*s==' ')s++;if(*s=='=')s++;else {if(err)snprintf(err->message,sizeof(err->message),"Il manque '=' apres g(x)");return 0;}
 }
"""
new = """ /* Accept f(x)=..., g(x)=..., gx=..., g x =... (any letter). */
 if(isalpha((unsigned char)s[0])){
   const char *q=s+1;
   while(*q==' '||*q=='\\t')q++;
   if(*q=='('){
     q++;while(*q==' '||*q=='\\t')q++;
     if(*q=='x'||*q=='X'){
       q++;while(*q==' '||*q=='\\t')q++;
       if(*q==')')q++;
       else q=s;
     }else q=s;
   }else if(*q=='x'||*q=='X')q++;
   else q=s;
   if(q!=s){
     while(*q==' '||*q=='\\t')q++;
     if(*q=='=')s=q+1;
     else{if(err)snprintf(err->message,sizeof(err->message),"Il faut '=' apres le nom");return 0;}
   }
 }
"""
# Correct Python raw string escaping to produce actual C backslash-t escape, not backslash-backslash.
new = new.replace("'\\\\t'", "'\\t'")
assert old in t, "Parser base differs"
t = t.replace(old,new)
e.write_text(t)

assert '#define MAX_PAGE 32' in s
s=s.replace('#define MAX_PAGE 32','#define MAX_PAGE 60')
s=s.replace('= "STI2D MATHS UX";','= "STI2D MATHS V7";')
s=s.replace('static bool edit_formula(void){','#include "wizard.c"\nstatic bool edit_formula(void){',1)
old_tool='''  if(k==eadk_key_toolbox){const char*const ex[]={"1/x","(2x+3)/(x-1)","ln(2x-4)","x^2-5x+6","2ln(x)-x+1","exp(2x-1)"};int q=key_menu("EXEMPLES RAPIDES",ex,6,0);if(q>=0){snprintf(b,sizeof(b),"%s",ex[q]);len=(int)strlen(b);cursor=len;}continue;}'''
new_tool='''  if(k==eadk_key_toolbox){
    const char*const tools[]={"FRACTION (NUM / DEN)","EXEMPLES IMMEDIATS","EFFACER LA FORMULE"};
    int tool=key_menu("SAISIE FACILE",tools,3,0);
    if(tool==0){char guided[128];if(guided_fraction(guided,sizeof(guided))){snprintf(b,sizeof(b),"%s",guided);len=(int)strlen(b);cursor=len;}}
    else if(tool==1){const char*const ex[]={"1/x","(2x+3)/(x-1)","ln(2x-4)","x^2-5x+6","2ln(x)-x+1","exp(2x-1)"};int q=key_menu("EXEMPLES RAPIDES",ex,6,0);if(q>=0){snprintf(b,sizeof(b),"%s",ex[q]);len=(int)strlen(b);cursor=len;}}
    else if(tool==2){b[0]=0;len=0;cursor=0;}
    continue;
  }'''
assert old_tool in s,"Toolbox fragment differs"
s=s.replace(old_tool,new_tool,1)
s=s.replace('"SAISIR LA FONCTION","ETAPE 1"','"SAISIR LA FONCTION","1 FOIS"')
s=s.replace('"(tape la formule)"','"ex: (2x+3)/(x-1)"')
s=s.replace('"ALPHA : changer f/g/h/p"','"ALPHA : choisir f/g/h/p"')
s=s.replace('"EXE OK   TOOLS EXEMPLES   BACK"','"EXE OK  TOOLBOX GUIDAGE  BACK"')
s=s.replace('static void solve_menu(void){','#include "autopilot.c"\nstatic void solve_menu(void){',1)
start=s.index('static void solve_menu(void){')
end=s.index('\n/* Automatismes:',start)
s=s[:start]+'''static void solve_menu(void){if(!has_current){if(!edit_formula())return;}
 const char *const actions[]={
 "TOUT CALCULER (EXPLIQUE)","TABLEAU DE SIGNES","TABLEAU DE VARIATIONS",
 "DERIVEE (JUSTIFIEE)","DOMAINE DE DEFINITION","CALCULER UNE IMAGE",
 "RESOUDRE f(x)=k","RESOUDRE INEQUATION","EQUATION DE TANGENTE",
 "CALCULER UNE LIMITE","CHANGER LA FONCTION","COMMENT FAIRE UN TABLEAU ?"};
 int last_choice=0;while(!app_exit){
   int k=key_menu("RESOUDRE EXERCICE",actions,12,last_choice);
   if(k<0)return;last_choice=k;
   if(k==0)auto_study();
   if(k==1)sign_exercise();
   if(k==2)variation_exercise();
   if(k==3)derivative_exercise();
   if(k==4)domain_exercise();
   if(k==5)image_exercise();
   if(k==6)equation_exercise();
   if(k==7)inequality_exercise();
   if(k==8)tangent_exercise();
   if(k==9)show_limit_exercise();
   if(k==10){if(!edit_formula())return;}
   if(k==11)lesson_help();
 }
}
'''+s[end:]
s=s.replace('"RESOUDRE EXERCICE", "TABLEAU DE SIGNES"', '"TOUT CALCULER / EXERCICE", "TABLEAU DE SIGNES"')
assert '#include "wizard.c"' in s
assert '#include "autopilot.c"' in s
assert 'auto_study();' in s
p.write_text(s)
print("V7 patch applied successfully",len(s),len(t))
