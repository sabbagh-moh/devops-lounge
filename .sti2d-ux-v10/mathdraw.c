/* Native two-dimensional mathematical typography for NumWorks.
   Superscripts are actual 4x6 pixel glyphs, fractions have a real bar.
   ASCII storage is intentionally retained to keep parser and keyboard robust. */
static const unsigned char v10_digits[13][7]={
 {7,5,5,5,5,5,7}, /* 0 */
 {2,6,2,2,2,2,7}, /* 1 */
 {7,1,1,7,4,4,7}, /* 2 */
 {7,1,1,7,1,1,7}, /* 3 */
 {5,5,5,7,1,1,1}, /* 4 */
 {7,4,4,7,1,1,7}, /* 5 */
 {7,4,4,7,5,5,7}, /* 6 */
 {7,1,1,2,2,2,2}, /* 7 */
 {7,5,5,7,5,5,7}, /* 8 */
 {7,5,5,7,1,1,7}, /* 9 */
 {0,0,0,7,0,0,0}, /* - */
 {0,2,2,7,2,2,0}, /* + */
 {0,0,0,0,0,6,6}, /* . */
};
static void v10_small_glyph(char c,int x,int y,eadk_color_t color){
 int i=(c>='0'&&c<='9')?c-'0':c=='-'?10:c=='+'?11:c=='.'?12:-1;
 if(i<0){if(c=='n'){fill(x,y+3,1,4,color);fill(x+2,y+3,1,4,color);fill(x+1,y+2,1,1,color);}return;}
 for(int row=0;row<7;row++)for(int col=0;col<3;col++)if(v10_digits[i][row]&(1<<(2-col)))
  if(x+col>=0&&x+col<320&&y+row>=0&&y+row<240)fill(x+col,y+row,1,1,color);
}
static int v10_flat_math(const char*s,int x,int y,eadk_color_t fg,eadk_color_t bg){
 int xx=x;int n=(int)strlen(s);
 for(int i=0;i<n&&xx<303;i++){
  char c=s[i];
  if(c=='^'&&i+1<n){int j=i+1;if(s[j]=='('){j++;while(s[j]&&s[j]!=')'&&j-i<5){v10_small_glyph(s[j],xx,y-8,fg);xx+=5;j++;}if(s[j]==')')j++;}
     else {v10_small_glyph(s[j],xx,y-8,fg);xx+=5;j++;}
    i=j-1;continue;}
  if(c=='*'){line(xx+1,y+5,xx+7,y+11,fg);line(xx+1,y+11,xx+7,y+5,fg);xx+=10;continue;}
  if((c=='<'||c=='>')&&s[i+1]=='='){relation_glyph(xx,y,c,fg);xx+=15;i++;continue;}
  if(c=='~'){infinity_draw(xx,y+2,fg);xx+=20;continue;}
  if(c=='\''){line(xx+3,y+1,xx+1,y+5,fg);xx+=5;continue;}
  char b[]={c,0};text_at(b,xx,y,false,fg,bg);xx+=10;
 }
 return xx;
}
static int v10_measure(const char*s){int x=0;for(int i=0;s[i];i++){
 if(s[i]=='^'&&s[i+1]){i++;if(s[i]=='('){while(s[i+1]&&s[i+1]!=')'){x+=5;i++;}if(s[i+1]==')')i++;}x+=5;}
 else if(s[i]=='\'')x+=5;
 else if(s[i]=='~')x+=20;
 else if((s[i]=='<'||s[i]=='>')&&s[i+1]=='='){x+=15;i++;}
 else x+=10;
 }return x;}
/* Detect an entire quotient on the right-hand side of an equation.
   E.g. g'(x)=(-5)/(x-1)^2, or f'=ln(x)/x.
   Always leaves other formulas as safely laid-out inline text. */
static int v10_mathwrite(const char*s,int x,int y,eadk_color_t fg,eadk_color_t bg){
 if(!s||!*s)return x;
 const char *eq=strchr(s,'=');const char *rhs=eq?eq+1:s;
 while(*rhs==' ')rhs++;
 int depth=0;const char *slash=NULL;int extra=0;
 for(const char*p=rhs;*p;p++){
  if(*p=='(')depth++;
  else if(*p==')')depth--;
  else if(*p=='/'&&depth==0){slash=p;extra++;}
 }
 if(extra!=1||!slash)return v10_flat_math(s,x,y,fg,bg);
 char head[40]={0},num[75]={0},den[75]={0};
 if(eq){size_t h=(size_t)(eq-s+1);if(h>=sizeof(head))return v10_flat_math(s,x,y,fg,bg);memcpy(head,s,h);}
 size_t nlen=(size_t)(slash-rhs),dlen=strlen(slash+1);
 if(nlen==0||dlen==0||nlen>=sizeof(num)||dlen>=sizeof(den))return v10_flat_math(s,x,y,fg,bg);
 memcpy(num,rhs,nlen);memcpy(den,slash+1,dlen);
 /* Remove redundant whole outer brackets; do not strip '(x-1)^2'. */
 if(num[0]=='('&&num[nlen-1]==')'){memmove(num,num+1,nlen-2);num[nlen-2]=0;}
 if(den[0]=='('&&den[dlen-1]==')'){memmove(den,den+1,dlen-2);den[dlen-2]=0;}
 int headw=v10_measure(head);int fracw=v10_measure(num)>v10_measure(den)?v10_measure(num):v10_measure(den);
 if(fracw+headw+20>286)return v10_flat_math(s,x,y,fg,bg);
 v10_flat_math(head,x,y+12,fg,bg);
 int fx=x+headw+7,fw=fracw+14;
 v10_flat_math(num,fx+(fw-v10_measure(num))/2,y,fg,bg);
 hline(fx,y+18,fw,fg);
 v10_flat_math(den,fx+(fw-v10_measure(den))/2,y+23,fg,bg);
 return fx+fw;
}