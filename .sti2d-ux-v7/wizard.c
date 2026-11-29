/* Guided fraction entry: write the numerator and denominator separately. */
static bool guided_part(const char *title,char *out,size_t cap){
  char b[76]={0};int len=0,cursor=0;
  while(!app_exit){
    base();box_header(title,"ETAPE");
    rounded(10,48,300,108,13,CARD);
    text_at("Ecris comme sur l'enonce :",18,58,false,MUTED,CARD);
    int start=cursor>26?cursor-26:0;
    char view[34];snprintf(view,sizeof(view),"%.28s",b+start);
    text_at(len?view:"ex: 2x+3",18,92,false,len?WHITE:MUTED,CARD);
    footer("EXE VALIDER     BACK ANNULER");
    eadk_key_t k=wait_key();
    if(k==eadk_key_home){app_exit=true;return false;}
    if(k==eadk_key_back)return false;
    if(k==eadk_key_left&&cursor>0){cursor--;continue;}
    if(k==eadk_key_right&&cursor<len){cursor++;continue;}
    if(k==eadk_key_backspace){if(cursor>0){memmove(b+cursor-1,b+cursor,len-cursor+1);cursor--;len--;}continue;}
    if(k==eadk_key_exe||k==eadk_key_ok){if(!len){info("ENTREE VIDE","Entre une expression comme 2x+3.");continue;}snprintf(out,cap,"%s",b);return true;}
    int dig=k_is_digit(k);char add[8]={0};
    if(dig>=0)add[0]='0'+dig;
    else if(k==eadk_key_xnt)strcpy(add,"x");
    else if(k==eadk_key_plus)strcpy(add,"+");
    else if(k==eadk_key_minus)strcpy(add,"-");
    else if(k==eadk_key_multiplication)strcpy(add,"*");
    else if(k==eadk_key_division)strcpy(add,"/");
    else if(k==eadk_key_power)strcpy(add,"^");
    else if(k==eadk_key_square)strcpy(add,"^2");
    else if(k==eadk_key_left_parenthesis)strcpy(add,"(");
    else if(k==eadk_key_right_parenthesis)strcpy(add,")");
    else if(k==eadk_key_dot||k==eadk_key_comma)strcpy(add,".");
    if(add[0])field_insert(b,&len,&cursor,add,60);
  }
  return false;
}
static bool guided_fraction(char *out,size_t cap){
  char n[68],d[68];
  info("FRACTION GUIDEE","Ecris d'abord le NUMERATEUR (en haut), puis le DENOMINATEUR (en bas). Je rajoute toutes les parentheses.");
  if(app_exit||!guided_part("NUMERATEUR EN HAUT",n,sizeof(n)))return false;
  if(!guided_part("DENOMINATEUR EN BAS",d,sizeof(d)))return false;
  size_t nl=strlen(n),dl=strlen(d);
  if(nl+dl+6>=cap){info("FORMULE LONGUE","Les parties du quotient sont trop longues.");return false;}
  out[0]='(';memcpy(out+1,n,nl);out[nl+1]=')';out[nl+2]='/';
  out[nl+3]='(';memcpy(out+nl+4,d,dl);out[nl+4+dl]=')';out[nl+5+dl]=0;
  return true;
}
