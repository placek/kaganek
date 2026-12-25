// KAGANEK — sterowanie palcem i układy na telefon (włączane do core.c).
// touchUI: 0 komputer, 1 pionowo, 2 poziomo. Gra się na mapie: przesunięcie to krok, stuknięcie w znane pole to marsz,
// a jeden duży przycisk zmienia się zależnie od miejsca. Plecak i dziennik wysuwają się na mapę.
static void pane(int*x,int*y,int*w,int*h){          // prostokąt mapy w polach interfejsu
  if(!touchUI){ *x=0;*y=1;*w=paneW();*h=paneH(); }
  else if(touchUI==1){ *x=0;*y=2;*w=cols;*h=ci(rows-12-(arrows_?6:0),5,rows); }
  else { int L_=arrows_?22:12; *x=L_;*y=0;*w=ci(cols-L_-14,10,cols);*h=ci(rows-4,5,rows); }
  *w=ci(*w,1,cols-*x);*h=ci(*h,1,rows-*y); }      // w maleńkim oknie: nigdy poza siatkę

// ── co można zrobić tu i teraz ──
typedef struct {const char*a;char b[40];int code;} Act;
static void label(Act*o,const char*a,const char*b,int code){ o->a=a; cat(o->b,0,b); o->code=code; }
static int actions(Act*o){
  int n=0,me=AT(px,py),dead; if(phase>1){ label(o,"Zacznij kolejną","przygodę",20); return 1; }
  const char*u; if(G[me]&&!onfire[me]&&!burn[me]){ const char*s=depth(me)>1?"z dna":name(G[me],me,1,&u); label(&o[n++],"Podnieś",s,5); }
  else if(O[me]==O_BODY&&loot(me)) label(&o[n++],"Przeszukaj","",5);
  const int D[4]={-W,-1,W,1}; for(int k=0;k<4&&n<2;k++) if(gap(me+D[k])){ label(&o[n++],"Przesuń","kamień",8); break; }
  if((!n||o[0].code!=8)&&n<2&&!lampOn&&fuel>0&&depth(me)<2) for(int k=0;k<5;k++){ int i=k<4?me+D[k]:me; if(burn[i]||onfire[i]||paperT){ label(&o[n++],"Odpal","lampkę",8); break; } }
  for(int k=0;k<4&&n<2;k++) if(T[me+D[k]]==CAVE&&(lum(L[me+D[k]])>.02f||felt==me+D[k])){ label(&o[n++],"Odgarnij","głazy",k); break; }
  if(n<2&&lampOn&&fuel>FIRE_COST&&(n==0||o[0].code!=8)){ int t=tinder(&dead); if(t>=0) label(&o[n++],T[t]==THICKET&&G[t]!=I_TORCH?"Spal":"Zapal",G[t]==I_TORCH?"pochodnię":O[t]==O_PIT?"ognisko":T[t]==THICKET?"korzenie":T[t]==OIL?"olej":"trawę",8); }
  if(!n||(n==1&&o[0].code==8)) label(&o[n++],"Czekaj","turę",4);
  return n; }

// ── ryzyko: palec nie wchodzi w nic groźnego za jednym gestem ──
static int armedAt; static char tip[120];
static void setTip(const char*s){ cat(tip,0,s); tipAt=now; }
static const char*risky(int i){
  int me=AT(px,py); if(T[i]==EXIT) return hasSeal()?0:"Za progiem jest dzień, a Artefakt został w głębi.";
  if(burn[i]||(onfire[i]&&O[i]==O_PIT)) return "Tam jest ogień."; if(crack[i]&&crack[i]!=crack[me]) return "Strop jest tam spękany.";
  if(depth(i)>1&&lampOn) return "Woda po pas zgasi lampkę."; if(depth(i)==3&&depth(me)<3) return "Tam jest głęboko."; return 0; }
static const int GO[4]={-W,-1,W,1};
static void doAct(int a){ int o=inTouch; inTouch=1; act(a); inTouch=o; }
EXPORT(swipe) int swipe(int d,int first){           // 1: przytrzymany palec może iść dalej
  if(phase>1){ doAct(d); return 1; } if(phase!=1||help||bagOpen||logOpen) return 0; if(mode==4) arrange(11); mode=0;
  int me=AT(px,py),i=me+GO[d&3],l=lgn; const char*why=risky(i);
  if(why){ if(!first||armed!=i||armedAt!=me){ armed=i;armedAt=me; char b[200]; int n=cat(b,0,why); cat(b,n," Zrób to jeszcze raz, jeśli chcesz wejść."); say(b,2); return 0; }
    warnW=warnF=warned=1; warnR=turns; armed=-1; doAct(d); return 0; }
  armed=-1; doAct(d); for(;l<lgn;l++) if(lg[l%LOGN].tone) return 0; return phase==1&&(AT(px,py)!=me||T[i]==CAVE); }

// ── marsz do wskazanego pola: tylko przez miejsca, które gracz widzi lub pamięta, i nigdy przez nic groźnego ──
static int seenCell(int i){ return mem[i]&&(vis[i]||(remember&&!hideMem&&sure[i])); }
static int mayWalk(int i){ return seenCell(i)&&(!opaque(i)||(T[i]==TALL&&i==walkTo))&&depth(i)<2&&!risky(i)&&T[i]!=EXIT; }
static int nextStep(void){                           // kierunek pierwszego kroku najkrótszej drogi albo -1
  static int d[N],q[N]; int me=AT(px,py),a=0,b=0; for(int i=0;i<N;i++) d[i]=0; q[b++]=walkTo; d[walkTo]=1;
  while(a<b){ int i=q[a++]; for(int k=0;k<4;k++){ int j=i+GO[k]; if(j==me) return (k+2)&3; if(!d[j]&&mayWalk(j)){ d[j]=1; q[b++]=j; } } } return -1; }
static int knownN(void){ int n=0; for(int i=0;i<N;i++) n+=known[i]&&(G[i]||O[i]); return n; }
EXPORT(walk) int walk(void){                         // jeden krok marszu; 0: stop
  if(walkTo<0||phase!=1||help||bagOpen||logOpen) return 0; int d=nextStep(); if(d<0){ walkTo=-1; return 0; }
  int me=AT(px,py),l=lgn,k=knownN(); doAct(d); if(AT(px,py)==me||AT(px,py)==walkTo||lgn!=l||knownN()>k||phase!=1){ walkTo=-1; return 0; } return 1; }
static int cellAt(int x,int y){ if(x<mx0||y<my0||x>=mx0+mpw||y>=my0+mph) return -1; int c=camx+(int)fl((x-mx0-mox)/(float)mcw),r=camy+(int)fl((y-my0-moy)/(float)mch); return IN(c,r)?AT(c,r):-1; }
EXPORT(tap) int tap(int x,int y){                    // 1: ruszył marsz
  walkTo=-1; int i=cellAt(x,y),me=AT(px,py); if(i<0||phase!=1||help) return 0; if(i==me){ doAct(4); return 0; }
  for(int k=0;k<4;k++) if(i==me+GO[k]){ swipe(k,1); return 0; }
  if(i<W||i>=N-W) return 0; walkTo=i; if((opaque(i)&&T[i]!=TALL)||!mayWalk(i)||nextStep()<0){ walkTo=-1; setTip(seenCell(i)&&risky(i)?"Tam nie idzie się samo. Podejdź krokami.":"Nie widzisz tam drogi."); return 0; } return 1; }
EXPORT(stop) void stop(void){ walkTo=-1; }

// ── plecak: przeciąganie klocków ──
static int dragOn,dragMoved,dragAgain,dox,dcx,dcy;
static int gridCell(int x,int y,int*cx,int*cy){ int c=(x-ox)/cw-gx0,r=(y-oy)/ch-gy0; *cx=(int)fl(c/(float)BCW); *cy=(int)fl(r/(float)BCH); return c>=0&&r>=0&&*cx<BAG_W&&*cy<BAG_H; }
static void turnPiece(void){ if(!nbag) return; if(mode!=4) grab(sel); if(mode==4) arrange(15); }
EXPORT(bag_down) int bag_down(int x,int y){
  int cx,cy; dragOn=0; if(!bagOpen||help||!nbag||!gridCell(x,y,&cx,&cy)) return 0; u32 bit=1u<<(cy*BAG_W+cx); int e=-1;
  if(mode==4) e=sel; else for(int i=0;i<nbag;i++) if(maskOf(bag[i].k,bag[i].rot,bag[i].x,bag[i].y)&bit) e=i; if(e<0) return 1;
  int hit=(maskOf(bag[e].k,bag[e].rot,bag[e].x,bag[e].y)&bit)!=0; dragAgain=e==sel; sel=e; dragOn=1; dragMoved=0; dcx=cx;dcy=cy; dox=hit?cx-bag[e].x:0; if(!hit){ bag[e].x=cx;clampHeld();dragMoved=1; } return 1; }
EXPORT(bag_move) void bag_move(int x,int y){
  int cx,cy; if(!dragOn||sel>=nbag) return; gridCell(x,y,&cx,&cy); if(cx==dcx&&cy==dcy&&!dragMoved) return; dragMoved=1; if(mode!=4) grab(sel); if(mode!=4){ dragOn=0; return; } bag[sel].x=cx-dox; clampHeld(); }
EXPORT(bag_up) void bag_up(void){ if(!dragOn) return; dragOn=0; if(!dragMoved&&dragAgain) turnPiece(); }   // puszczenie palca nie wrzuca: można jeszcze obrócić

static int touchAct(int a){                          // 1: obsłużone tutaj
  if(a>=0&&a<4&&phase==1&&!help){ swipe(a,1); return 1; }
  if(a==56){ if(mode==4){ arrange(11); bagOpen=logOpen=0; return 1; } mode=0; bagOpen=!bagOpen&&phase==1; logOpen=0; if(sel>=nbag) sel=0; return 1; }
  if(a==58){ logOpen=!logOpen; logUp=0; if(mode==4) arrange(11); mode=0; bagOpen=0; return 1; }
  if(!bagOpen) return 0;
  if(a==15){ turnPiece(); return 1; } if(a==11){ if(mode==4) arrange(11); else mode=0; return 1; }
  if(a==62&&mode!=4){ if(nbag){ int n=nbag; burnPaper(sel); if(nbag<n) bagOpen=0; } if(sel>=nbag) sel=nbag?nbag-1:0; return 1; }
  if((a==60||a==61)&&mode!=4){ if(!nbag) return 1; if(a==60){ int k=bag[sel].k; use(sel); if(isPaper(k)||!nbag) bagOpen=0; } else leave(sel); if(sel>=nbag) sel=nbag?nbag-1:0; return 1; }
  return 0; }

// ── rysowanie ──
static void key(int x,int y,int w,int h,const char*a,const char*b,int code,int on){      // przycisk pod palec, do dwóch wierszy
  C3 bg=over(x,y,w,h)?P[B3]:mix(P[B1],P[B2],on?.8f:.35f); fill(x,y,w,h,bg); for(int j=0;j<h;j++) setc(x+w-1,y+j,0x2595,sc(P[B0],.6f));
  if(h>2||(h==2&&!*b)) for(int i=0;i<w;i++) setc(x+i,y+h-1,0x2581,sc(P[B0],.6f));
  int la=slen(a),lb=0; const char*p=b; while(*p&&lb<w-1){ if(*p==' '&&slen(b)>w-2) break; utf(&p); lb++; } int two=lb>0&&h>1,ty=y+(h-1-two)/2; text(x+(w-la)/2,ty,a,on?P[YELLOW]:P[B5]);
  if(two){ int X=x+(w-lb)/2; const char*q=b; for(int i=0;i<lb;i++) setc(X+i,ty+1,utf(&q),on?P[B6]:P[B4]); } hot(x,y,w,h,code); }
static void ctx(int x,int y,int w,int h,int vertical){ Act o[3]; int n=actions(o); for(int i=0;i<n;i++){ if(vertical) key(x,y+i*(h/n),w,i==n-1?h-i*(h/n):h/n-1,o[i].a,o[i].b,o[i].code,i==0&&o[i].code!=4); else key(x+i*(w/n),y,i==n-1?w-i*(w/n):w/n,h,o[i].a,o[i].b,o[i].code,i==0&&o[i].code!=4); } }
static void dpad(int x,int y,int w,int h){ int c=w/3,r=h/2; key(x+c,y,c,r,"▲","",0,0); key(x,y+r,c,h-r,"◄","",1,0); key(x+c,y+r,c,h-r,"▼","",2,0); key(x+2*c,y+r,c,h-r,"►","",3,0); }
static void underLine(int x,int y,int w,int h){      // opis pod palcem, wskazówka albo to, na czym się stoi
  char b[320]; const char*u=""; int i=AT(px,py),c=cellAt(hmx,hmy),n; C3 f=P[B5];
  if(hmx>=0&&c>=0&&!bagOpen&&!logOpen){ n=cat(b,0,"Pod palcem: "); cat(b,n,look(c%W,c/W)); f=P[B7]; }
  else if(now-tipAt<3){ cat(b,0,tip); f=P[ORANGE]; }
  else if(phase>1) cat(b,0,"Przesuwaj mapę palcem. Stuknij dziennik, by go rozwinąć.");
  else { n=cat(b,0,"Pod stopami: "); n=cat(b,n,G[i]?(depth(i)>1?"coś na dnie":onfire[i]?"płonąca pochodnia":name(G[i],i,0,&u)):O[i]?(O[i]==O_BODY?"ktoś tu leży":O[i]==O_CRYSTAL?"kryształ w skale":"palenisko"):crack[i]&&sees()?"świeży gruz, spękany strop":T[i]==OIL&&!sees()?"coś śliskiego":TD[T[i]]); cat(b,n,u);
    const char*q=last(); int m=0; while(b[m]&&q[m]==b[m]) m++; if(!b[m]&&!logOpen) b[0]=0; }      // dopiero co stoi to w dzienniku, wiersz wyżej
  clip0=y;clip1=y+h; wrap(x,y,w,b,f,1,999); clip0=0;clip1=1<<20; }
static void sheet(void){                             // plecak wysunięty na mapę
  int land=touchUI==2,gw,x,y,w; BCW=ci((cols-2)/BAG_W,4,6); BCH=3; if(land&&rows<20) BCH=2; gw=BCW*BAG_W; w=land?ci(cols-(arrows_?22:12)-14,gw+18,cols):cols; x=land?ci(arrows_?22:12,0,cols-w):0; int h=1+1+BCH*BAG_H+(land?1:4); y=land?0:rows-h; if(y<0) y=0; if(land) h=rows;
  fill(x,y,w,h,sc(P[B0],.85f)); for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++) if(i>=0&&i<cols&&j<rows) scr[j*cols+i].bg=sc(P[B0],.8f+.1f*hf(i,j,9)); bagHead(x,y,w);
  const char*u="",*n="pusty"; int s_; if(nbag) n=bagName(sel,taken(-1),&s_,&u); if(now-tipAt<3) text(x+1,y+1,tip,P[ORANGE]); else { int e=text(x+1,y+1,n,P[YELLOW]); e=text(e,y+1,u,P[YELLOW]); if(nbag&&w-e>17) text(x+w-17,y+1,mode==4?"przesuń palcem":"stuknij: obrót",P[B4]); }
  int m=mode; if(!mode&&nbag) mode=3; bagGrid(land?x+1:x+(w-gw)/2,y+2); if(!m) mode=0;
  int by=y+2+BCH*BAG_H; if(land){ int X=x+gw+3,H_=(BCH*BAG_H+1)/3; if(mode==4){ key(X,y+2,14,H_-1,"Wrzuć","",12,heldFits()); key(X,y+2+H_,14,H_-1,"Obróć","",15,0); key(X,y+2+2*H_,14,H_-1,hand&&hand<4?"Zostaw":"Cofnij","",11,0); } else { key(X,y+2,14,H_-1,"Użyj","",60,nbag&&reach(sel)); key(X,y+2+H_,14,H_-1,"Upuść","",61,0); int p_=nbag&&isPaper(bag[sel].k)?6:0; if(p_) key(X,y+2+2*H_,p_,H_-1,"Spal","",62,0); key(X+p_,y+2+2*H_,p_?8:14,H_-1,"Zamknij","",56,0); } }
  else { int c=w/3; if(mode==4){ key(0,by+1,c,3,"Wrzuć","",12,heldFits()); key(c,by+1,c,3,"Obróć","",15,0); key(2*c,by+1,w-2*c,3,hand&&hand<4?"Zostaw":"Cofnij","",11,0); } else { int p_=nbag&&isPaper(bag[sel].k); if(p_) c=w/4; key(0,by+1,c,3,"Użyj","",60,nbag&&reach(sel)); key(c,by+1,c,3,"Upuść","",61,0); if(p_) key(2*c,by+1,c,3,"Spal","",62,0); int z_=(2+p_)*c; key(z_,by+1,w-z_,3,"Zamknij","",56,0); } }
}
static void touchScreen(void){
  int X,Y,Wd,Ht; pane(&X,&Y,&Wd,&Ht); nbtn=0; for(int y=0;y<rows;y++)for(int x=0;x<cols;x++){ int in=x>=X&&y>=Y&&x<X+Wd&&y<Y+Ht; if(in) scr[y*cols+x].g=HOLE; }
  if(hmx>=0&&!bagOpen&&!logOpen&&!help){ int c=cellAt(hmx,hmy); if(c>=0){ int k=(c/W-camy)*mw+c%W-camx; if(k>=0&&k<mw*mh) mscr[k].bg=mix(mscr[k].bg,P[B4],.45f); } }
  char b[24]; digits(turns,b);
  if(touchUI==1){
    panel(0,0,cols,2); int e=text(1,0,"Kaganek",P[YELLOW]); e=text(e+2,0,"tura ",P[B3]); text(e,0,b,P[B4]); e=text(1,1,"ziarno ",P[B3]); e=text(e,1,seedS,P[B4]); char l[8]; digits(length_,l); e=text(e+2,1,"długość ",P[B3]); text(e,1,l,P[B4]); key(cols-6,0,6,2,"?","",16,0);
    int y=Y+Ht; panel(0,y,cols,rows-y); lampRow(1,y,cols-2); y++; logPane(1,y,cols-2,3); hot(0,y,cols,3,58); y+=3; underLine(1,y,cols-2,2); y+=2;
    int s=ci(cols/4,8,14); if(arrows_){ dpad(0,y,21,6); ctx(21,y,cols-21,6,1); y+=6; s=cols/2; int h_=(cols-s)/2; key(0,y,h_,rows-y,"Knot",wick?"podkręć":"skręć",10,0); key(h_,y,cols-s-h_,rows-y,hood?"Odsłoń":"Zasłoń","lampkę",54,hood); }
    else { int h_=(rows-y)/2; key(0,y,s,h_,wick?"Knot ▲":"Knot ▼","",10,0); key(0,y+h_,s,rows-y-h_,hood?"Odsłoń":"Zasłoń","",54,hood); ctx(s,y,cols-2*s,rows-y,0); }
    key(cols-s,y,s,rows-y,"Plecak","",56,0);
  } else {
    int R=X+Wd,y=Ht; panel(0,0,X,rows); panel(R,0,cols-R,rows); panel(X,y,Wd,rows-y); lampRow(X+1,y,Wd-2); logPane(X+1,y+1,Wd-2,2); hot(X,y+1,Wd,2,58); underLine(X+1,y+3,Wd-2,1);
    int k=ci(rows/4,3,5); int q=X-8; key(0,0,arrows_?6:q,k,"?","",16,0); if(arrows_) key(6,0,8,k,hood?"Odsłoń":"Zasłoń","",54,hood); else key(0,k,X,ci(rows-3*k,3,k),hood?"Odsłoń":"Zasłoń","lampkę",54,hood); key(q,0,8,k,"Knot",wick?"podkręć":"skręć",10,0);
    if(arrows_){ key(0,k,X,k,"Plecak","",56,0); dpad(0,rows-2*k,X-1,2*k); } else key(0,rows-2*k,X,2*k,"Plecak","",56,0);
    Act o[3]; actions(o); if(o[0].code==4) ctx(R,0,cols-R,rows,1); else { key(R,0,cols-R,k,"Czekaj","turę",4,0); ctx(R,k+1,cols-R,rows-k-1,1); } }
  if(logOpen){ fill(X,0,Wd,Y+Ht,sc(P[B0],.8f)); nbtn=0; rule(X,0,Wd,"Dziennik"); logPane(X+1,1,Wd-2,Y+Ht-4); int c_=lastRead&&phase==1?Wd/3:0,d_=c_?c_:Wd/2; if(c_) key(X,Y+Ht-3,c_,3,accused==lastRead?"Cofnij":"Kłamie!","ostatnia kartka",14,0); key(X+c_,Y+Ht-3,d_,3,"Zagadka","",57,0); key(X+c_+d_,Y+Ht-3,Wd-c_-d_,3,"Zamknij","",58,0); }
  if(bagOpen){ nbtn=0; sheet(); } }
static void bigField(int x,int y,int w,const char*s,int on,int a){ fill(x,y,w,3,mix(P[B1],P[B2],on?.9f:.25f)); int e=text(x+1,y+1,s,on?P[B7]:P[B5]); if(on&&(calm||vn(now*2.2f,60)>.35f)) setc(e,y+1,0x258F,P[YELLOW]); hot(x,y,w,3,a); }
static void startTouch(void){
  char b[8]; digits(length_,b); nbtn=0; int two=touchUI==2,cwid=36,ty=two?0:ci((rows-34)/2,0,6),y0=ty+(two?8:9),x0=two?ci((cols-2*cwid-3)/2,0,40):ci((cols-cwid)/2,0,40); titleScene(ty);
  int sp=two&&rows<24?3:4;
  static const char*const NM[5]={"Ziarno","Długość","Barwy","Pamięć mapy","Ruch"};
  for(int i=0;i<6;i++){ int x=x0+(two&&i>2?cwid+3:0),y=y0+(two?i%3:i)*sp; if(y+3>rows) break; if(i<5) text(x,y+1,NM[i],P[B4]); int c=x+12;
    if(i==0){ bigField(c,y,15,seedS,focus==F_SEED,70); key(c+16,y,8,3,"losuj","",71,0); }
    else if(i==1){ key(c,y,6,3,"−","",72,0); bigField(c+6,y,12,b,focus==F_LEN,75); key(c+18,y,6,3,"+","",73,0); }
    else if(i==2){ key(c,y,6,3,"◄","",76,0); key(c+6,y,12,3,palName,"",77,0); key(c+18,y,6,3,"►","",77,0); }
    else if(i==3) key(c,y,24,3,remember?"tak":"nie","",78,0); else if(i==4) key(c,y,24,3,arrows_?"strzałki i gesty":"gesty","",79,0); else { key(x,y,11,3,"Instrukcja","",92,0); key(c,y,24,3,"WEJDŹ","",74,1); } }
  { int y=y0+(two?3:6)*sp,W_=two?2*cwid+3:cwid; char s[40],t[40]; signsLabel(s); trophLabel(t);
    if(y+3<=rows){ key(x0,y,W_/2,3,"Znaki",s,91,forgetArm); key(x0+W_/2+1,y,W_-W_/2-1,3,"Trofea",t,90,0); } } }
static void helpTouch(void){
  static const char*Q[][2]={{"przesuń","krok, przytrzymaj: idź"},{"stuknij pole","idź tam"},{"stuknij @","czekaj turę"},{"przytrzymaj","opis pola"},{"dwa palce","powiększ, rozejrzyj się"},{"stuknij wpis","cały dziennik"}};
  int w=ci(cols-2,36,66),x=(cols-w)/2,kn=__builtin_popcount(lex),per=w>=56?3:2,dr=kn?(kn+per-1)/per:1,h=1+6+1+1+dr+1+3+1,more=h+3<=rows; h+=3*more; int y=ci((rows-h)/2,0,99);
  for(int i=0;i<cols*rows;i++) if(scr[i].g!=HOLE){ scr[i].bg=sc(scr[i].bg,.45f); scr[i].fg=sc(scr[i].fg,.35f); } nbtn=0; box(x,y,w,h);
  for(int i=0;i<6;i++){ text(x+2,y+1+i,Q[i][0],P[YELLOW]); text(x+15,y+1+i,Q[i][1],P[B5]); } text(x+2,y+8,"Znaki",P[YELLOW]);
  int q=0; for(int z=0;z<ZN_;z++) if(lex>>z&1){ int X=x+2+q%per*((w-4)/per),Y=y+9+q/per; q++; text(X,Y,SG[z].g,P[ORANGE]); text(X+2,Y,SG[z].nom,P[B5]); } if(!q) text(x+2,y+9,"żadnego jeszcze nie rozumiesz",P[B3]);
  if(more) key(x+1,y+h-7,w-2,3,"Instrukcja","",92,0);
  int c=(w-2)/3; key(x+1,y+h-4,c,3,"Wróć","",11,1); key(x+1+c,y+h-4,c,3,hideMem?"Mapa: nie":"Mapa: tak","",53,0); key(x+1+2*c,y+h-4,w-2-2*c,3,"Od nowa","",20,0); }
EXPORT(set_touch) void set_touch(int mode_,int arr){ if(mode==4&&!mode_!=!touchUI) arrange(11); touchUI=mode_; arrows_=arr; if(!mode_){ bagOpen=logOpen=0;BCW=4;BCH=2; } }
