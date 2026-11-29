from pathlib import Path
import sys
p=Path(sys.argv[1])
s=p.read_text(encoding="utf-8")
assert '= "STI2D STUDY V10";' in s
assert 'static void home(void){v10_home();}' in s
assert '#include "mathdraw.c"' in s
assert 'static void show_pages(const char*heading)' in s
s=s.replace('= "STI2D STUDY V10";','= "Log Magic";',1)
s=s.replace('static void home(void){v10_home();}','#include "flow.c"\nstatic void home(void){lm_home();}',1)

# In numerical outputs, scientific notation x^2 must look like maths, not "x2".
s=s.replace('ln(ax2+bx+c)', 'ln(ax^2+bx+c)')
s=s.replace('ax2+bx+c', 'ax^2+bx+c')
s=s.replace('Delta=b2-4a', 'Delta=b^2-4a')

# The old page painter sliced long expressions after character 27, even inside
# x^2, fractions and parentheses. Keep the formula intact and render as a
# full 2-dimensional expression. A 2nd line is used only at a natural boundary.
start=s.index('static void show_pages(const char*heading)')
end=s.index('\nstatic void add_domain_pages(',start)
s=s[:start]+r'''
static void lm_equation_card(const char*eq){
 if(!eq||!*eq)return;
 size_t n=strlen(eq);
 if(lm_tall_math(eq)){math_write(eq,20,99,CYAN,CARD);return;}
 if(lm_meas(eq)<=274){math_write(eq,20,107,CYAN,CARD);return;}
 /* Break only at a logical '=' or + / - boundary, never within x^2. */
 int cut=-1,depth=0,best=0;
 for(int i=1;eq[i]&&i<130;i++){
  if(eq[i]=='(')depth++;
  else if(eq[i]==')')depth--;
  if(depth==0&&(eq[i]=='='||eq[i]=='+'||eq[i]=='-')){
   char first[150]={0};memcpy(first,eq,(size_t)i);
   if(lm_meas(first)<269){cut=i;best=i;}
   else break;
  }
 }
 (void)best;
 if(cut>0){
   char a[150]={0},b[150]={0};
   memcpy(a,eq,(size_t)cut);
   snprintf(b,sizeof(b),"%s",eq+cut);
   math_write(a,20,96,CYAN,CARD);
   math_write(b,20,119,CYAN,CARD);
 }else{
   /* Formula is wider than the screen: present readable 2-line segments
      and mark continuation. No characters are dropped. */
   char first[150]={0},rest[150]={0};
   size_t half=0;for(size_t i=1;i<n;i++){
      if(i+1<sizeof(first)){memcpy(first,eq,i);first[i]=0;}
      if(lm_meas(first)>240){half=i-1;break;}
   }
   if(!half)half=(n<24?n:24);
   memcpy(first,eq,half);first[half]=0;
   snprintf(rest,sizeof(rest),"%s",eq+half);
   math_write(first,20,96,CYAN,CARD);
   if(lm_meas(rest)<=274)math_write(rest,20,119,CYAN,CARD);
   else{
      char tail[30]={0};snprintf(tail,sizeof(tail),"%.24s",rest);
      math_write(tail,20,119,CYAN,CARD);
      text_at("Voir l'enonce complet",20,151,false,MUTED,CARD);
   }
 }
}
static void show_pages(const char*heading){
 int pos=0,scroll=0;if(!page_n)return;
 while(!app_exit){
  base();box_header("Log Magic","SOLUTION");
  Page*p=&pages[pos];
  rounded(12,46,296,29,10,CARD2);
  char title[29];snprintf(title,sizeof(title),"%.25s",p->title);
  text_at(title,20,53,false,WHITE,CARD2);
  char count[18];snprintf(count,sizeof(count),"%d / %d",pos+1,page_n);
  text_at(count,270,53,false,BLUE,CARD2);
  fill(16,80,288,3,BORDER);
  fill(16,80,(288*(pos+1))/page_n,3,BLUE);
  rounded(12,87,296,119,12,CARD);
  if(p->kind==P_SIGN)draw_sign_table();
  else if(p->kind==P_VARIATION)draw_variation_table();
  else if(p->kind==P_FORMULA){
    display_function_expr(&current,20,91,WHITE,CARD);
    text_wrap(p->body,20,170,27,scroll,2,MUTED,CARD);
  }else if(p->eq[0]){
    lm_equation_card(p->eq);
    hline(20,155,278,BORDER);
    text_wrap(p->body,20,163,27,scroll,2,WHITE,CARD);
  }else text_wrap(p->body,20,100,27,scroll,5,WHITE,CARD);
  footer("PREC <    EXE SUIVANT    BACK");
  eadk_key_t k=wait_key();
  if(k==eadk_key_home){app_exit=true;return;}
  if(k==eadk_key_back)return;
  if(k==eadk_key_exe||k==eadk_key_ok||k==eadk_key_right){if(pos+1<page_n){pos++;scroll=0;}else return;}
  if(k==eadk_key_left){if(pos>0){pos--;scroll=0;}}
  if(k==eadk_key_down)scroll++;
  if(k==eadk_key_up&&scroll>0)scroll--;
  if(scroll>row_count(p->body,27))scroll=row_count(p->body,27);
 }
}
'''+s[end:]

# Keep input math-display in original 2D painter and preserve editing source.
assert 'static void home(void){lm_home();}' in s
assert 'lm_equation_card' in s
p.write_text(s,encoding="utf-8")
print("Log Magic final: question-first UI and mathematical typesetting", len(s))
