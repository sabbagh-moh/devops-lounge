/* Log Magic: teacher-question-first navigation.
   The same math routines are reused, so entering data twice is avoided. */
static void lm_do(int lesson,int q) {
 const char*const opts[]={"GUIDE : JE DONNE LES NOMBRES","LIBRE : COURS ET EXEMPLES"};
 const char*const help[]={"Questions simples, 1 par 1","Voir la formule avant de calculer"};
 int m=v9_cards("COMMENT FAIRE ?","2 choix, un seul bouton",opts,help,2);
 if(m<0)return;
 if(m==0)v10_apply_question(lesson,q);
 else v10_free_flow(lesson,q);
}
static void lm_study(void){
 const char*const verbs[]={
  "CALCULER","DETERMINER","RESOUDRE","DRESSER UN TABLEAU",
  "DERIVER","SIMPLIFIER ln","TOUT CALCULER"};
 const char*const hints[]={
  "Une image, un taux, un nombre","Domaine, signes ou variations",
  "Equation ou inequation","Signes ou variations",
  "Une fonction f'(x)","Les regles de ln","Etude complete d'une fonction"};
 int verb=v9_cards("LE PROF DEMANDE QUOI ?","Choisis le mot sur ta copie",verbs,hints,7);
 if(verb<0)return;
 if(verb==0){
   const char*const ops[]={"CALCULER f(a)","CALCULER p% DE V","CALCULER VALEUR FINALE","CALCULER UNE LIMITE"};
   const char*const h[]={"On donne f(x) et x=a","On connait le total et %","Prix + taux d'evolution","Calcul en a ou l'infini"};
   int k=v9_cards("CALCULER QUOI ?","Lis les informations donnees",ops,h,4);
   if(k==0)lm_do(1,0);else if(k==1)lm_do(0,1);else if(k==2)lm_do(0,2);else if(k==3)lm_do(1,8);
 }else if(verb==1){
   const char*const ops[]={"DOMAINE DE f","TAUX D'EVOLUTION","VALEUR INITIALE","SIGNE DE f","VARIATIONS DE f"};
   const char*const h[]={"Valeurs permises pour x","Vi et Vf sont donnes","Vf et le taux sont connus","Quand f(x) est + ou -","Quand f monte ou descend"};
   int k=v9_cards("DETERMINER QUOI ?","Selectionne ce que tu vois",ops,h,5);
   if(k==0)lm_do(1,1);else if(k==1)lm_do(0,4);else if(k==2)lm_do(0,3);else if(k==3)lm_do(1,3);else if(k==4)lm_do(1,4);
 }else if(verb==2){
   const char*const ops[]={"f(x)=k","f(x)>k OU f(x)<k","ln(...)=k","e^(...)=k","ln(...)=ln(...)"};
   const char*const h[]={"Equation avec une fonction","Inequation, signes","Equation logarithmique","Equation exponentielle","Deux logarithmes"};
   int k=v9_cards("QUELLE EQUATION ?","Choisis les symboles vus",ops,h,5);
   if(k==0)lm_do(1,5);else if(k==1)lm_do(1,6);else if(k==2)lm_do(2,0);else if(k==3)lm_do(2,1);else if(k==4)lm_do(2,2);
 }else if(verb==3){
   const char*const ops[]={"TABLEAU DE SIGNES","TABLEAU DE VARIATIONS","EXEMPLE x(x-a)^2"};
   const char*const h[]={"+ / 0 / - et valeurs interdites","Signe de f' et fleches","Un produit comme sur ta copie"};
   int k=v9_cards("QUEL TABLEAU ?","Identifie signes ou fleches",ops,h,3);
   if(k==0)lm_do(1,3);else if(k==1)lm_do(1,4);else if(k==2)lm_do(3,2);
 }else if(verb==4){
   const char*const ops[]={"DERIVEE SIMPLE","DERIVEE PRODUIT","DERIVEE QUOTIENT","DERIVEE AVEC ln"};
   const char*const h[]={"Une seule expression","Deux facteurs u et v","Une fraction u/v","Un logarithme dans f(x)"};
   int k=v9_cards("QUELLE DERIVEE ?","La structure est dans la copie",ops,h,4);
   if(k==0)lm_do(3,3);else if(k==1)lm_do(3,0);else if(k==2)lm_do(3,1);else if(k==3)lm_do(2,7);
 }else if(verb==5){
   const char*const ops[]={"ln(A)+ln(B)","ln(A)-ln(B)","ln(2) ET ln(3)","ln ET INEQUATION"};
   const char*const hints[]={"Somme de logarithmes","Difference de logarithmes","Decomposer le nombre","Comparaison avec k"};
   int k=v9_cards("QUEL LOGARITHME ?","Une regle + une verification",ops,hints,4);
   if(k==0||k==1)lm_do(2,5);else if(k==2)lm_do(2,6);else if(k==3)lm_do(2,4);
 }else{
   if(!has_current&&!v9_guided_entry(1))return;
   if(has_current)auto_study();
 }
}
static void lm_home(void){
 const char*const labels[]={"RESOUDRE UN EXERCICE","COURS ET EXEMPLES","MA DERNIERE FONCTION"};
 const char*const help[]={
  "Choisir Calculer / Resoudre / ...",
  "Comprendre avant de calculer",
  "Reprendre sans tout retaper"};
 while(!app_exit){
  int c=v9_cards("Log Magic","La question est le point de depart",labels,help,3);
  if(c<0){app_exit=true;return;}
  if(c==0)lm_study();
  else if(c==1){
   const char*const subjects[]={"POURCENTAGES","FONCTION INVERSE","LOGARITHME ln","DERIVATION"};
   const char*const details[]={"CM, taux, proportion","1/x et quotients","ln, exp, domaines","Produit et quotient"};
   int k=v9_cards("J'APPRENDS","Exemple avant formule",subjects,details,4);
   if(k>=0)v10_question_notes(k,0,true);
  }else if(!has_current)info("PAS ENCORE DE f(x)","Commence par RESOUDRE UN EXERCICE. La fonction sera conservee pendant la session.");
  else solve_menu();
 }
}
