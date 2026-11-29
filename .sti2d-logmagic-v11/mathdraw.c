/* Log Magic: 2D mathematical typography for NumWorks 320x240.
   Internal formulas remain ASCII for exact parsing; OUTPUT uses raised
   exponents, proper fraction bars, real root signs and maths symbols. */
static const unsigned char lm_digits[][7] = {
 {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14},
 {14,17,1,2,4,8,31}, {30,1,1,14,1,1,30},
 {2,6,10,18,31,2,2}, {31,16,30,1,1,17,14},
 {6,8,16,30,17,17,14}, {31,1,2,4,8,8,8},
 {14,17,17,14,17,17,14}, {14,17,17,15,1,2,12},
 {0,0,0,31,0,0,0}, {0,4,4,31,4,4,0},
 {0,0,0,0,0,12,12}, {0,0,17,10,4,10,17}
};
static int lm_small_index(char c){
 if(c>='0'&&c<='9')return c-'0';
 if(c=='-')return 10;if(c=='+')return 11;
 if(c=='.')return 12;if(c=='x'||c=='X')return 13;
 return -1;
}
static void lm_sup(char c,int x,int y,eadk_color_t fg){
 int z=lm_small_index(c);if(z<0){char q[]={c,0};text_at(q,x,y,false,fg,CARD);return;}
 for(int j=0;j<7;j++)for(int k=0;k<5;k++)if((lm_digits[z][j]>>(4-k))&1)fill(x+k,y+j*2,1,2,fg);
}
static int lm_meas(const char*s){
 int w=0;
 for(int i=0;s[i];i++){
  if(s[i]=='^'&&s[i+1]){
   int j=i+1;if(s[j]=='('){j++;for(;s[j]&&s[j]!=')'&&j<i+11;j++)w+=7;if(s[j]==')')i=j;else i=j-1;}
   else{i=j;w+=7;}continue;
  }
  if(s[i]=='\'' ){w+=6;continue;}
  if(s[i]=='~'){w+=18;continue;}
  if(s[i]=='*'){w+=10;continue;}
  if(s[i]=='-'&&s[i+1]=='>'){i++;w+=17;continue;}
  if((s[i]=='<'||s[i]=='>')&&s[i+1]=='='){i++;w+=15;continue;}
  if(!strncmp(s+i,"Delta",5)){i+=4;w+=18;continue;}
  w+=10;
 }
 return w;
}
static int lm_flat(const char*s,int x,int y,eadk_color_t fg,eadk_color_t bg){
 int xx=x;
 for(int i=0;s[i]&&xx<316;i++){
  char c=s[i];
  if(c=='^'&&s[i+1]){
   int j=i+1;
   if(s[j]=='('){j++;int count=0;while(s[j]&&s[j]!=')'&&count++<9){lm_sup(s[j],xx,y-10,fg);xx+=7;j++;}if(s[j]==')')j++;}
   else{lm_sup(s[j],xx,y-10,fg);xx+=7;j++;}
   i=j-1;continue;
  }
  if(c=='*'){line(xx+2,y+5,xx+7,y+10,fg);line(xx+2,y+10,xx+7,y+5,fg);xx+=10;continue;}
  if(c=='\''){line(xx+3,y+1,xx+1,y+6,fg);xx+=6;continue;}
  if(c=='~'){infinity_draw(xx,y+2,fg);xx+=18;continue;}
  if(c=='-'&&s[i+1]=='>'){line(xx+2,y+9,xx+15,y+9,fg);line(xx+11,y+5,xx+15,y+9,fg);line(xx+11,y+13,xx+15,y+9,fg);xx+=17;i++;continue;}
  if((c=='<'||c=='>')&&s[i+1]=='='){relation_glyph(xx,y,c,fg);xx+=15;i++;continue;}
  if(!strncmp(s+i,"Delta",5)){
   line(xx+8,y+1,xx+1,y+15,fg);line(xx+8,y+1,xx+15,y+15,fg);hline(xx+1,y+15,15,fg);
   xx+=18;i+=4;continue;
  }
  if(c=='/'&&x>0){hline(xx+2,y+8,7,fg);xx+=10;continue;}
  char q[]={c,0};text_at(q,xx,y,false,fg,bg);xx+=10;
 }
 return xx;
}
static void lm_strip(char*s){
 size_t n=strlen(s);if(n<2||s[0]!='('||s[n-1]!=')')return;
 int dep=0;for(size_t i=0;i<n;i++){if(s[i]=='(')dep++;if(s[i]==')')dep--;if(dep==0&&i<n-1)return;}
 memmove(s,s+1,n-2);s[n-2]=0;
}
static int lm_fraction(const char*s,int x,int y,eadk_color_t fg,eadk_color_t bg,int split){
 const char*eq=strchr(s,'=');const char*rhs=eq?eq+1:s;
 while(*rhs==' ')rhs++;
 const char*slash=NULL;int dep=0,count=0;
 for(const char*p=rhs;*p;p++){
  if(*p=='(')dep++;
  else if(*p==')')dep--;
  else if(*p=='/'&&dep==0){slash=p;count++;}
 }
 if(count!=1||!slash)return 0;
 char prefix[60]={0},num[140]={0},den[140]={0};
 if(eq){size_t n=(size_t)(eq-s+1);if(n>=sizeof(prefix))return 0;memcpy(prefix,s,n);}
 size_t a=(size_t)(slash-rhs),b=strlen(slash+1);
 if(!a||!b||a>=sizeof(num)||b>=sizeof(den))return 0;
 memcpy(num,rhs,a);memcpy(den,slash+1,b);
 lm_strip(num);lm_strip(den);
 int nw=lm_meas(num),dw=lm_meas(den),pw=lm_meas(prefix);
 int fw=(nw>dw?nw:dw)+12;bool stacked=(pw+fw>280||split);
 if(fw>280)return 0;
 int fx=x;
 if(pw&&!stacked){lm_flat(prefix,x,y+13,fg,bg);fx=x+pw+5;}
 else if(pw&&stacked){lm_flat(prefix,x,y-2,fg,bg);fx=x+3;}
 int yy=y+(stacked?15:0);
 lm_flat(num,fx+(fw-nw)/2,yy-5,fg,bg);
 hline(fx,yy+15,fw,fg);
 lm_flat(den,fx+(fw-dw)/2,yy+20,fg,bg);
 return fx+fw;
}
static int v10_mathwrite(const char*s,int x,int y,eadk_color_t fg,eadk_color_t bg){
 if(!s||!*s)return x;
 int v=lm_fraction(s,x,y,fg,bg,0);
 if(v)return v;
 return lm_flat(s,x,y,fg,bg);
}
static bool lm_tall_math(const char*s){
 const char*eq=strchr(s,'=');const char*p=eq?eq+1:s;
 int dep=0;for(;*p;p++){if(*p=='(')dep++;else if(*p==')')dep--;else if(*p=='/'&&dep==0)return true;}
 return false;
}
