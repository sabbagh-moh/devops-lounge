/* Guided automatic review of all supported exercise calculations.
 * Included by main.c after the existing explanation, drawing and math helpers.
 */
static void auto_study(void){
  const char*const choices[]={"ETUDE COMPLETE","AVEC UNE VALEUR x=a","ANNULER"};
  int choice=key_menu("TOUT CALCULER",choices,3,0);
  if(choice<0||choice==2)return;
  double a=0;
  if(choice==1&&!input_value("Abscisse a dans l'enonce",&a))return;
  pages_reset();
  page_add(P_FORMULA,"FONCTION DE L'ENONCE","","Fonction entree une seule fois. DROITE: calcul suivant. GAUCHE: revoir l'etape.");
  add_domain_pages();
  if(current.kind==EK_RATIONAL){
    char num[64],den[64];
    Expr nu={.kind=EK_POLY,.p={current.n[0],current.n[1],0}};
    Expr de={.kind=EK_POLY,.p={current.d[0],current.d[1],0}};
    expr_text(&nu,num,sizeof(num));expr_text(&de,den,sizeof(den));
    page_format(P_TEXT,"NUMERATEUR u(x)","Pour une fraction, ecrire u(x) au-dessus du trait puis v(x) en dessous.","u(x)=%s",num);
    page_format(P_TEXT,"DENOMINATEUR v(x)","D'abord resoudre v(x)=0. La valeur obtenue est interdite.","v(x)=%s",den);
    if(!zero(current.d[1]))page_format(P_TEXT,"VALEUR INTERDITE","On resout cx+d=0, soit x=-d/c. Cette valeur est exclue du domaine.","x=%.7g",-current.d[0]/current.d[1]);
    if(!zero(current.n[1])){
      double root=-current.n[0]/current.n[1];
      if(expr_domain(&current,root))page_format(P_TEXT,"ANTECEDENT DE 0","Resoudre u(x)=0 et verifier que v(x) est non nul.","x=%.7g",root);
      else page_add(P_TEXT,"FAUSSE RACINE","","Le zero du numerateur annule aussi le denominateur. Ce nombre est interdit.");
    }else if(zero(current.n[0]))page_add(P_TEXT,"NOMBRE DE ZEROS","","La fonction vaut zero partout sur son domaine.");
    else page_add(P_TEXT,"PAS DE ZERO","","Le numerateur est une constante non nulle.");
  }else if(current.kind==EK_POLY){
    double A=current.p[2],B=current.p[1],C=current.p[0];
    if(!zero(A)){
      double delta=B*B-4*A*C;
      page_format(P_TEXT,"COEFFICIENTS","Ecrire f(x)=ax^2+bx+c et identifier a, b et c.","a=%.5g b=%.5g c=%.5g",A,B,C);
      page_format(P_TEXT,"DISCRIMINANT","Calculer Delta=b^2-4ac avant de chercher les racines.","Delta=%.7g",delta);
      if(delta>1e-10){
        page_format(P_TEXT,"RACINE x1","Pour Delta>0: x1=(-b-racine(Delta))/(2a).","x1=%.8g",(-B-sqrt(delta))/(2*A));
        page_format(P_TEXT,"RACINE x2","Pour Delta>0: x2=(-b+racine(Delta))/(2a).","x2=%.8g",(-B+sqrt(delta))/(2*A));
      }else if(fabs(delta)<1e-10)page_format(P_TEXT,"RACINE DOUBLE","Pour Delta=0: x0=-b/(2a).","x0=%.8g",-B/(2*A));
      else page_add(P_TEXT,"AUCUNE RACINE","S=vide","Delta est negatif. Pas de racine reelle.");
      double xx=-B/(2*A),yy=0;
      if(expr_eval(&current,xx,&yy))page_format(P_TEXT,"SOMMET","Pour une fonction quadratique, xS=-b/(2a).","S=(%.7g;%.7g)",xx,yy);
    }else if(!zero(B))page_format(P_TEXT,"ZERO DE LA DROITE","Pour bx+c=0, isoler x=-c/b.","x=%.8g",-C/B);
    else page_add(P_TEXT,"CONSTANTE","f'(x)=0","La fonction est constante et sa derivee est nulle.");
  }else if(current.kind==EK_LOG){
    page_add(P_TEXT,"REGLE DU ln","ln(u) : u>0","Le logarithme existe seulement si son argument est STRICTEMENT positif.");
    if(!zero(current.arg[1]))page_format(P_TEXT,"BORNE DU DOMAINE","Resoudre ax+b>0; inverser le signe de comparaison si a<0.","ax+b=0: x=%.8g",-current.arg[0]/current.arg[1]);
    if(zero(current.p[1])&&!zero(current.w)&&!zero(current.arg[1])){
      double k=exp(-current.p[0]/current.w);
      page_format(P_TEXT,"EQUATION ln","ln(u)=k implique u=exp(k).","u=%.8g",k);
      page_format(P_TEXT,"RACINE","Resoudre ax+b=exp(k), puis verifier le domaine.","x=%.8g",(k-current.arg[0])/current.arg[1]);
    }
  }else if(current.kind==EK_EXP){
    page_add(P_TEXT,"REGLE DE exp","exp(u)>0","L'exponentielle reste strictement positive.");
  }
  derivative_pages();
  VariationTable vt;
  if(expr_variation_table(&current,&vt)){
    page_add(P_VARIATION,"TABLEAU DE VARIATIONS","","Etudier le signe de la derivee : positive = croissante, negative = decroissante.");
    for(int i=0;i<vt.n;i++){
      if(vt.excluded[i])page_format(P_TEXT,"COUPURE DU DOMAINE","On ne relie pas deux branches separees par une valeur interdite.","x=%.7g interdit",vt.x[i]);
      else{
        double y;
        if(expr_eval(&current,vt.x[i],&y))page_format(P_TEXT,"VALEUR CRITIQUE","Calculer f(x) au point ou f' peut changer de signe.","%c(%.7g)=%.8g",function_name,vt.x[i],y);
      }
    }
  }else page_add(P_TEXT,"VARIATIONS INCONNUES","","Etude non disponible pour cette forme : pas de conclusion automatique.");
  SignTable st;
  if(expr_sign_table(&current,&st)){
    use_table_expr=false;
    page_add(P_SIGN,"TABLEAU DE SIGNES","","Marquer les racines par 0 et les valeurs interdites par deux barres.");
    for(int i=0;i<st.n;i++){
      if(st.excluded[i])page_format(P_TEXT,"INTERDIT","Le nombre n'appartient jamais au domaine.","x=%.7g exclu",st.x[i]);
      else if(st.zeros[i])page_format(P_TEXT,"ZERO","Le nombre annule la fonction et appartient au domaine.","%c(%.7g)=0",function_name,st.x[i]);
    }
  }else page_add(P_TEXT,"SIGNES NON RESOLUS","","Le moteur refuse de dessiner un tableau non exact.");
  char lm[40],lp[40];limit_at_infty(&current,-1,lm,sizeof(lm));limit_at_infty(&current,1,lp,sizeof(lp));
  if(strcmp(lm,"N.D.")!=0&&strcmp(lm,"?")!=0)page_format(P_TEXT,"LIMITE A -INFINI","Verifier que le domaine permet d'approcher cet infini.","lim %c(x)=%s",function_name,lm);
  if(strcmp(lp,"N.D.")!=0&&strcmp(lp,"?")!=0)page_format(P_TEXT,"LIMITE A +INFINI","Pour une fraction affine, diviser les coefficients directeurs.","lim %c(x)=%s",function_name,lp);
  if(current.kind==EK_RATIONAL&&!zero(current.d[1])){
    double pole=-current.d[0]/current.d[1];
    double num=current.n[0]+current.n[1]*pole;
    if(zero(num))page_add(P_TEXT,"TROU, PAS ASYMPTOTE","","Numerateur et denominateur nuls : simplifier; la valeur reste interdite.");
    else{
      int sign=num*current.d[1]<0?1:-1;
      page_format(P_TEXT,"LIMITE A GAUCHE","Le denominateur tend vers 0 en changeant de signe.","x->%.5g- : %s infini",pole,sign>0?"+":"-");
      page_format(P_TEXT,"LIMITE A DROITE","Le quotient diverge de l'autre cote.","x->%.5g+ : %s infini",pole,sign>0?"-":"+");
      page_format(P_TEXT,"ASYMPTOTE VERTICALE","Le domaine exclut cette valeur et la limite est infinie.","x=%.7g",pole);
    }
    page_format(P_TEXT,"ASYMPTOTE HORIZONTALE","Pour (ax+b)/(cx+d) avec c non nul, la limite vaut a/c.","y=%.7g",current.n[1]/current.d[1]);
  }
  if(choice==1){
    double y,m;
    page_format(P_TEXT,"DONNEE x=a","Remplacer x par a dans tous les calculs suivants.","a=%.7g",a);
    if(!expr_eval(&current,a,&y)||!expr_derivative(&current,a,&m)){
      page_add(P_TEXT,"HORS DOMAINE","","La fonction n'est pas definie au point donne : ni image ni tangente.");
    }else{
      if(current.kind==EK_RATIONAL){
        page_format(P_TEXT,"NUMERATEUR EN a","Remplacer x par a dans u(x).","u(a)=%.7g",current.n[0]+current.n[1]*a);
        page_format(P_TEXT,"DENOMINATEUR EN a","Remplacer x par a dans v(x), et verifier qu'il est non nul.","v(a)=%.7g",current.d[0]+current.d[1]*a);
      }
      page_format(P_TEXT,"IMAGE A RECOPIER","Ecrire le nom de la fonction et l'image obtenue.","%c(%.7g)=%.8g",function_name,a,y);
      page_format(P_TEXT,"NOMBRE DERIVE","Evaluer la derivee au point a.","%c'(%.7g)=%.8g",function_name,a,m);
      page_add(P_TEXT,"TANGENTE : FORMULE","y=f'(a)(x-a)+f(a)","Remplacer f(a) et f'(a) dans la formule du cours.");
      page_format(P_TEXT,"TANGENTE : REMPLACER","Faire le produit et la somme, sans oublier les signes.","y=%.6g(x-(%.6g))%+.6g",m,a,y);
      page_format(P_TEXT,"TANGENTE : FIN","Ecrire sous la forme y=mx+p.","y=%.7gx%+.7g",m,y-m*a);
    }
  }
  page_add(P_TEXT,"AUTRES DEMANDES","","Pour f(x)=k ou f(x)>k, indique k avec l'action Equation ou Inequation. Ce nombre est demande, jamais invente.");
  show_pages("TOUT CALCULER");
}
