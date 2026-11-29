from pathlib import Path
import sys,re
p=Path(sys.argv[1])
s=p.read_text()
assert 'static void home(void)' in s and 'static void solve_menu(void)' in s
s=s.replace('= "STI2D MATHS V7";','= "STI2D MATHS LIGHT";')
colors={"BG":"0xF7BE","CARD":"0xFFFF","CARD2":"0xEF5F","BORDER":"0xCEBA","WHITE":"0x18C6","MUTED":"0x6B6D","BLUE":"0x337C","CYAN":"0x2479","GREEN":"0x242A","AMBER":"0xC322","RED":"0xB948"}
for name,val in colors.items():
 s,n=re.subn(r'#define '+name+r' 0x[0-9A-Fa-f]+','#define '+name+' '+val,s)
 assert n==1,(name,n)
def between(start,end,code):
 global s
 a=s.index(start);b=s.index(end,a);s=s[:a]+code+s[b:]
between('static void box_header(', '\nstatic void text_wrap(','''
static void box_header(const char*heading,const char*section){
 char title[31];snprintf(title,sizeof(title),"%.25s",heading);
 text_at(title,15,strlen(title)<16?8:13,strlen(title)<16,WHITE,BG);
 if(section&&strlen(title)<16){char tag[14];snprintf(tag,sizeof(tag),"%.8s",section);text_at(tag,242,14,false,BLUE,BG);}
 hline(15,38,290,BORDER);
}
static void footer(const char*s){
 fill(0,211,320,29,BG);hline(15,211,290,BORDER);
 if(s){char msg[44];snprintf(msg,sizeof(msg),"%.36s",s);text_at(msg,13,218,false,MUTED,BG);}
}
''')
between('static int key_menu(', '\nstatic void info(','''
static int key_menu(const char*title,const char* const*choices,int n,int first){
 int selected=(first>=0&&first<n)?first:0;
 while(!app_exit){
  base();box_header(title,"CHOIX");
  int top=selected-1;if(top<0)top=0;if(top>n-4)top=n-4;if(top<0)top=0;
  for(int j=0;j<4&&top+j<n;j++){
   int i=top+j,y=48+j*40;bool on=i==selected;
   eadk_color_t bg=on?CARD2:CARD;
   rounded(13,y,294,37,11,bg);
   if(on)rounded(14,y+8,4,21,2,BLUE);
   char label[32];snprintf(label,sizeof(label),"%.26s",choices[i]);
   text_at(label,27,y+10,false,WHITE,bg);
   if(on){line(291,y+15,297,y+19,BLUE);line(297,y+19,291,y+23,BLUE);}
  }
  char foot[46];snprintf(foot,sizeof(foot),"%d/%d HAUT/BAS   EXE OUVRIR",selected+1,n);
  footer(foot);
  eadk_key_t k=wait_key();
  if(k==eadk_key_home){app_exit=true;return -1;}
  if(k==eadk_key_back||k==eadk_key_left)return -1;
  if(k==eadk_key_down)selected=(selected+1)%n;
  if(k==eadk_key_up)selected=(selected+n-1)%n;
  if(k==eadk_key_exe||k==eadk_key_ok||k==eadk_key_right)return selected;
 }
 return -1;
}
''')
between('static void info(', '\nstatic void field_insert(','''
static void info(const char*title,const char*msg){
 base();box_header(title,"AIDE");rounded(12,48,296,151,14,CARD);
 rounded(22,59,38,24,12,CARD2);text_at("i",37,63,false,BLUE,CARD2);
 text_wrap(msg,23,95,27,0,5,WHITE,CARD);
 footer("EXE OU BACK = RETOUR");
 while(!app_exit){eadk_key_t k=wait_key();if(k==eadk_key_home){app_exit=true;return;}
  if(k==eadk_key_back||k==eadk_key_exe||k==eadk_key_ok)return;}
}
''')
# Redesign input while retaining keys, parser and V7 fraction wizard.
a=s.index('while(!app_exit){base();box_header("SAISIR LA FONCTION"')
b=s.index('  eadk_key_t k=wait_key();',a)
s=s[:a]+'''while(!app_exit){base();box_header("1. MA FONCTION","SAISIR");
  rounded(12,48,296,117,15,CARD);
  text_at("Recopie ce qui suit le signe =",22,58,false,MUTED,CARD);
  char label[22];snprintf(label,sizeof(label),"%c(x) =",function_name);
  text_at(label,22,82,true,BLUE,CARD);
  int start=cursor>25?cursor-25:0;if(start>len)start=len;char visible[32]={0};strncpy(visible,b+start,27);
  text_at(visible[0]?visible:"ex : (2x+3)/(x-1)",22,121,false,visible[0]?WHITE:MUTED,CARD);
  int caret=cursor-start;if(caret>27)caret=27;fill(22+10*caret,146,8,2,BLUE);
  text_at("ALPHA = f,g,h,p    XNT = x",15,174,false,MUTED,BG);
  text_at("TOOLBOX = saisir la fraction",15,191,false,BLUE,BG);
  footer("EXE = CALCULER   BACK = RETOUR");
'''+s[b:]
# Better progress indicators in solution cards, without changing computational logic.
old='''char counter[28];snprintf(counter,sizeof(counter),"ETAPE %02d / %02d",pos+1,page_n);
 rounded(9,43,302,26,8,CARD2);text_at(p->title,17,50,false,WHITE,CARD2);text_at(counter,218,50,false,CYAN,CARD2);
 rounded(9,77,302,129,12,CARD);'''
new='''char counter[16];snprintf(counter,sizeof(counter),"%d/%d",pos+1,page_n);
 rounded(9,43,302,26,9,CARD2);
 char step_name[24];snprintf(step_name,sizeof(step_name),"%.20s",p->title);
 text_at(step_name,17,50,false,WHITE,CARD2);text_at(counter,262,50,false,CYAN,CARD2);
 fill(13,73,294,3,BORDER);fill(13,73,(294*(pos+1))/page_n,3,BLUE);
 rounded(9,80,302,126,12,CARD);'''
assert old in s,"show_pages header differs"
s=s.replace(old,new,1)
between('static void home(void)', '\nint main(void)', '''
static void home(void){
 const char*names[]={"RESOUDRE MON EXERCICE","DESSINER UN TABLEAU","AUTOMATISMES / %","TOUS LES OUTILS"};
 const char*desc[]={"Je donne ma fonction; tout calculer","Signes et variations","Taux, proportion, evolution","Limites, images, derivation"};
 int selected=0;
 while(!app_exit){
  base();text_at("Maths.",16,6,true,WHITE,BG);
  if(has_current){char status[34];snprintf(status,sizeof(status),"Fonction %c(x) memorisee",function_name);text_at(status,17,31,false,MUTED,BG);}
  else text_at("Votre exercice, simplifie.",17,31,false,MUTED,BG);
  for(int i=0;i<4;i++){
   int y=53+i*39;bool on=i==selected;eadk_color_t bg=on?CARD2:CARD;
   rounded(13,y,294,37,10,bg);if(on)rounded(14,y+7,4,23,2,BLUE);
   text_at(names[i],26,y+4,false,WHITE,bg);
   text_at(desc[i],26,y+20,false,MUTED,bg);
   if(on){line(293,y+13,299,y+18,BLUE);line(299,y+18,293,y+23,BLUE);}
  }
  footer("HAUT/BAS CHOISIR  EXE OUVRIR");
  eadk_key_t k=wait_key();
  if(k==eadk_key_home||k==eadk_key_back){app_exit=true;return;}
  if(k==eadk_key_up)selected=(selected+3)%4;
  if(k==eadk_key_down)selected=(selected+1)%4;
  if(k!=eadk_key_ok&&k!=eadk_key_exe&&k!=eadk_key_right)continue;
  if(selected==0){if(!has_current&&!edit_formula())continue;if(!app_exit)auto_study();}
  else if(selected==1){
   if(!has_current&&!edit_formula())continue;
   const char*const table[]={"TABLEAU DE SIGNES","TABLEAU DE VARIATIONS","JE VEUX COMPRENDRE"};
   int q=key_menu("QUEL TABLEAU ?",table,3,0);
   if(q==0)sign_exercise();else if(q==1)variation_exercise();else if(q==2)lesson_help();
  }else if(selected==2)percent_exercise();
  else{
   const char*const tools[]={"CALCULS POUR MA FONCTION","CHANGER DE FONCTION","COURS ET EXEMPLES"};
   int q=key_menu("TOUS LES OUTILS",tools,3,0);
   if(q==0){if(!has_current&&!edit_formula())continue;solve_menu();}
   else if(q==1){if(edit_formula())solve_menu();}
   else if(q==2)course_menu();
  }
 }
}
''')
assert 'Votre exercice, simplifie.' in s
p.write_text(s)
print("V8 light patch applied:",len(s),"bytes")
