from pathlib import Path
import sys,re
app=Path(sys.argv[1])
main=app/"main.c"
cards=app/"v9_ui.c"
flow=app/"flow.c"

# Keep all maths implementations: change only presentation/navigation.
s=main.read_text(encoding="utf-8")
assert '= "Log Magic";' in s
palette={"BG":"0xF7BE","CARD":"0xFFFF","CARD2":"0xEEDF",
         "BORDER":"0xD6DB","WHITE":"0x18C6","MUTED":"0x6B6D",
         "BLUE":"0x347C","CYAN":"0x2459","GREEN":"0x242A",
         "AMBER":"0xC322","RED":"0xB948"}
for name,val in palette.items():
    s,n=re.subn(r'#define '+name+r' 0x[0-9A-Fa-f]+',
                '#define '+name+' '+val,s)
    assert n==1,(name,n)

start=s.index("static void box_header(")
end=s.index("\nstatic void footer(",start)
s=s[:start]+r'''static void box_header(const char*heading,const char*section){
 /* A real, consistent top navigation bar: app brand + step context. */
 fill(0,0,320,43,BG);
 rounded(13,8,30,29,9,BLUE);
 text_at("L",23,12,true,0xFFFF,BLUE);
 text_at("Log Magic",52,8,true,WHITE,BG);
 if(section&&*section){
   char badge[12];snprintf(badge,sizeof(badge),"%.7s",section);
   text_at(badge,248,14,false,BLUE,BG);
 }
 hline(14,42,292,BORDER);
 (void)heading;
}'''+s[end:]

start=s.index("static void footer(")
end=s.index("\nstatic void text_wrap(",start)
s=s[:start]+r'''static void footer(const char*s){
 fill(0,212,320,28,BG);
 hline(14,211,292,BORDER);
 if(s){
   char msg[40];snprintf(msg,sizeof(msg),"%.32s",s);
   text_at(msg,15,217,false,MUTED,BG);
 }
}'''+s[end:]

# The previous input field looked like a compiler prompt. Make it a single,
# big maths card and reveal the exact key the student should press.
fstart=s.index("static bool edit_formula(void)")
a=s.index(" while(!app_exit){base();box_header(",fstart)
b=s.index("  eadk_key_t k=wait_key();",a)
s=s[:a]+r''' while(!app_exit){
  base();box_header("FONCTION","ENTRER");
  text_at("Recopie ta fonction",16,50,true,WHITE,BG);
  text_at("Ecris ce qui est apres =",16,73,false,MUTED,BG);
  rounded(12,98,296,85,13,CARD);
  char lab[20];snprintf(lab,sizeof(lab),"%c(x) =",function_name);
  text_at(lab,23,106,false,BLUE,CARD);
  int start=cursor>24?cursor-24:0;if(start>len)start=len;
  char visible[31]={0};strncpy(visible,b+start,27);
  if(!visible[0])
    text_at("Ex: (2x+3)/(x-1)",23,138,false,MUTED,CARD);
  else
    math_write(visible,23,strchr(visible,'/')?124:139,WHITE,CARD);
  text_at("XNT = x     TOOLS = fraction",15,187,false,BLUE,BG);
  footer("EXE : valider    BACK : retour");
'''+s[b:]

main.write_text(s,encoding="utf-8")

# A single consistent menu component, no more tiny stacked lists.
s=cards.read_text(encoding="utf-8")
a=s.index("static int v9_cards(")
b=s.index("\nstatic bool v9_store(",a)
s=s[:a]+r'''static int v9_cards(const char*title,const char*intro,
                   const char*const*labels,const char*const*help,int count){
 if(count<=0)return -1;
 int selected=0;
 while(!app_exit){
  base();box_header("Log Magic","CHOIX");
  char heading[31];snprintf(heading,sizeof(heading),"%.25s",title);
  text_at(heading,15,46,false,WHITE,BG);
  char hint[33];snprintf(hint,sizeof(hint),"%.29s",intro?intro:"Choisis avec les fleches");
  text_at(hint,15,63,false,MUTED,BG);
  int top=selected-1;
  if(count<=3)top=0;
  else{if(top<0)top=0;if(top>count-3)top=count-3;}
  for(int j=0;j<3&&top+j<count;j++){
    int i=top+j,y=82+j*42;
    bool chosen=(i==selected);
    eadk_color_t bg=chosen?CARD2:CARD;
    rounded(13,y,294,39,12,bg);
    if(chosen)rounded(14,y+5,4,29,2,BLUE);
    rounded(23,y+8,23,23,7,chosen?BLUE:BG);
    char number[5];snprintf(number,sizeof(number),"%d",i+1);
    text_at(number,30,y+10,false,chosen?0xFFFF:MUTED,chosen?BLUE:BG);
    char l[28];snprintf(l,sizeof(l),"%.25s",labels[i]);
    text_at(l,56,y+3,false,WHITE,bg);
    if(help&&help[i]&&*help[i]){
      char h[30];snprintf(h,sizeof(h),"%.26s",help[i]);
      text_at(h,56,y+20,false,MUTED,bg);
    }
    if(chosen){line(291,y+12,298,y+19,BLUE);line(298,y+19,291,y+26,BLUE);}
  }
  footer("UP/DOWN choisir    OK ouvrir");
  eadk_key_t k=wait_key();
  if(k==eadk_key_home){app_exit=true;return -1;}
  if(k==eadk_key_back||k==eadk_key_left)return -1;
  if(k==eadk_key_up)selected=(selected+count-1)%count;
  if(k==eadk_key_down)selected=(selected+1)%count;
  int digit=k_is_digit(k);if(digit>0&&digit<=count)return digit-1;
  if(k==eadk_key_ok||k==eadk_key_exe||k==eadk_key_right)return selected;
 }
 return -1;
}'''+s[b:]
cards.write_text(s,encoding="utf-8")

# A short question-first flow: one question selection, then Guided/Free.
f=flow.read_text(encoding="utf-8")
a=f.index("static void lm_study(void)")
b=f.index("static void lm_home(void)",a)
f=f[:a]+r'''static void lm_study(void){
 const char*const tasks[]={
  "Calculer f(a)","Deriver f(x)","Tableau de signes",
  "Tableau de variations","Resoudre f(x)=k","Calculer une limite",
  "Pourcentages","Logarithme ln / exp","Simplifier ln",
  "Tout calculer"
 };
 const char*const helps[]={
  "On donne x=a","Trouver f'(x)","Ou f(x) est + ou -",
  "Quand f monte/descend","Chercher x","Quand x va vers a ou infini",
  "Taux, prix, proportions","Equations avec ln ou exp","Regles de logarithmes",
  "Domaine, derivee, tableaux"
 };
 int i=v9_cards("QUE DEMANDE LE PROF ?","Choisis les mots de l'enonce",tasks,helps,10);
 if(i<0)return;
 if(i==0)lm_do(1,0);
 else if(i==1)lm_do(1,2);
 else if(i==2)lm_do(1,3);
 else if(i==3)lm_do(1,4);
 else if(i==4)lm_do(1,5);
 else if(i==5)lm_do(1,8);
 else if(i==6){
   const char*const labels[]={"Proportion","Calculer p% de V","Valeur finale",
    "Valeur initiale","Taux d'evolution","Deux evolutions","Taux reciproque"};
   const char*const hints[]={"Partie / total","Ex: 15% de 200","Apres hausse ou baisse",
    "Retrouver prix avant","Vi et Vf","Deux taux successifs","Retour au prix initial"};
   int k=v9_cards("POURCENTAGES","Que dit l'exercice ?",labels,hints,7);
   if(k>=0)lm_do(0,k);
 }else if(i==7){
   const char*const labels[]={"ln(ax+b)=k","exp(ax+b)=k",
     "ln(u)=ln(v)","ln(ax^2+bx+c)=k","Inequation avec ln"};
   const char*const hints[]={"Logarithme = nombre","Exponentielle = nombre",
     "Deux logarithmes","Logarithme d'un polynome","Comparer avec un nombre"};
   int k=v9_cards("LOGARITHME","Choisis la forme du sujet",labels,hints,5);
   if(k>=0)lm_do(2,k);
 }else if(i==8){
   const char*const labels[]={"ln(A)+ln(B)","ln(A)-ln(B)","Avec ln(2) et ln(3)"};
   const char*const hints[]={"Somme de logarithmes","Difference","Decomposition en facteurs"};
   int k=v9_cards("SIMPLIFIER ln","Recopie les donnees ensuite",labels,hints,3);
   if(k>=0)lm_do(2,k==2?6:5);
 }else lm_do(1,9);
}
'''+f[b:]
a=f.index("static void lm_home(void)")
f=f[:a]+r'''static void lm_home(void){
 int sel=0;
 while(!app_exit){
  base();box_header("Log Magic","STI2D");
  text_at("Ton exercice, sans stress.",15,50,false,MUTED,BG);
  const char*const titles[]={"Resoudre mon exercice","Cours et exemples","Reprendre ma fonction"};
  const char*const hints[]={
    "Choisir la question du prof",
    "Regles et corriges pas a pas",
    "Sans retaper la formule"
  };
  for(int i=0;i<3;i++){
    int y=79+i*43;bool chosen=(i==sel);
    eadk_color_t bg=chosen?CARD2:CARD;
    rounded(13,y,294,40,12,bg);
    if(chosen)rounded(14,y+6,4,28,2,BLUE);
    rounded(24,y+9,23,23,7,chosen?BLUE:BG);
    char num[5];snprintf(num,sizeof(num),"%d",i+1);
    text_at(num,31,y+10,false,chosen?0xFFFF:MUTED,chosen?BLUE:BG);
    text_at(titles[i],56,y+3,false,WHITE,bg);
    text_at(hints[i],56,y+21,false,MUTED,bg);
    if(chosen){line(291,y+13,297,y+19,BLUE);line(297,y+19,291,y+25,BLUE);}
  }
  footer("UP/DOWN choisir    OK ouvrir");
  eadk_key_t k=wait_key();
  if(k==eadk_key_home||k==eadk_key_back){app_exit=true;return;}
  if(k==eadk_key_up)sel=(sel+2)%3;
  if(k==eadk_key_down)sel=(sel+1)%3;
  int digit=k_is_digit(k);if(digit>=1&&digit<=3)sel=digit-1;
  else if(k!=eadk_key_ok&&k!=eadk_key_exe&&k!=eadk_key_right)continue;
  if(sel==0)lm_study();
  else if(sel==1){
   const char*const subjects[]={"Pourcentages","Fonction inverse",
     "Logarithme ln","Derivees"};
   const char*const details[]={"CM, taux, proportions","1/x et fractions",
     "ln, exp, domaine","Produit, quotient"};
   int v=v9_cards("QUEL COURS ?","Pour apprendre sans calculer",subjects,details,4);
   if(v>=0)v10_question_notes(v,0,true);
  }else if(!has_current)info("PAS DE FONCTION",
      "Ouvre Resoudre mon exercice. La fonction sera gardee pour les autres questions.");
  else solve_menu();
 }
}
''';
flow.write_text(f,encoding="utf-8")
print("V12 UI ready:",len(s),len(f),"characters")
