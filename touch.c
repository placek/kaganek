// KAGANEK — marsz i gesty, wspólne dla palca i myszy, oraz układy na telefon i wąskie okno (włączane do core.c).
// touchUI: 0 szeroki ekran, 1 pionowo, 2 poziomo. Gra się na mapie: przesunięcie to krok, stuknięcie w pole to marsz.
// Pod kciukiem są dwa rzędy: wyżej to, co da się zrobić tutaj (każda czynność zawsze w tym samym miejscu), niżej to, co jest zawsze.
static void pane(int*x,int*y,int*w,int*h){          // prostokąt mapy w polach interfejsu
  if(!touchUI){ *x=0;*y=1;*w=paneW();*h=paneH(); }
  else if(touchUI==1){ *x=0;*y=2;*w=cols;*h=ci(rows-15-(arrows_?2:0),5,rows); }
  else { int L_=arrows_?22:12; *x=L_;*y=0;*w=ci(cols-L_-14,10,cols);*h=ci(rows-5,5,rows); }
  *w=ci(*w,1,cols-*x);*h=ci(*h,1,rows-*y); }      // w maleńkim oknie: nigdy poza siatkę

static void setTip(const char*s){ cat(tip,0,s); tipAt=now; }
static void doAct(int a){ int o=inTouch; inTouch=1; act(a); inTouch=o; }
static void closeAll(void){ if(mode==4) arrange(11); bagOpen=logOpen=0; }
static int uneasy(int i){ return gas[i]&&(flame()||sealOut(TR_WARM))&&!gas[AT(px,py)]; }      // płomień drży: gra nie mówi, z której strony, ale sama tam nie poprowadzi
// Krok gestem albo klawiszem. first: świeży gest zawsze wykonuje krok. Przytrzymany (first=0) sam staje przed groźnym polem. 1: można iść dalej.
EXPORT(swipe) int swipe(int d,int first){
  if(phase>1){ doAct(d); return 1; } if(phase!=1||help||riddle) return 0; d&=3; int me=AT(px,py),i=me+go(d),l=lgn; closeAll();
  if(!first&&(danger(i)||uneasy(i))) return 0; doAct(d); for(;l<lgn;l++) if(lg[l%LOGN].tone) return 0; return phase==1&&AT(px,py)!=me; }

// ── marsz do wskazanego pola: tylko przez miejsca, które gracz widzi lub pamięta, i nigdy przez nic groźnego ──
static int seenCell(int i){ return mem[i]&&(vis[i]||(remember&&!hideMem&&sure[i])); }
static int mayWalk(int i){ return seenCell(i)&&(!opaque(i)||(T[i]==TALL&&i==walkTo))&&depth(i)<2&&!danger(i)&&T[i]!=EXIT; }
static int nextStep(void){                           // kierunek pierwszego kroku najkrótszej drogi albo -1
  static int d[N],q[N]; int me=AT(px,py),a=0,b=0; if(!mayWalk(walkTo)) return -1;      /* cel mógł się po drodze zapalić */ for(int i=0;i<N;i++) d[i]=0; q[b++]=walkTo; d[walkTo]=1;
  while(a<b){ int i=q[a++]; for(int k=0;k<4;k++){ int j=i+go(k); if(j==me) return (k+2)&3; if(!d[j]&&mayWalk(j)){ d[j]=1; q[b++]=j; } } } return -1; }
static int nearest(int to){                          // dokąd da się dojść najbliżej wskazanego pola; to samo pole, gdy nigdzie bliżej
  static u8 d[N]; static int q[N]; int me=AT(px,py),a=0,b=0,best=me,bd=1<<30; for(int i=0;i<N;i++) d[i]=0; q[b++]=me; d[me]=1;
  while(a<b){ int i=q[a++],dx=i%W-to%W,dy=i/W-to/W,s=dx*dx+dy*dy; if(s<bd){ bd=s; best=i; } for(int k=0;k<4;k++){ int j=i+go(k); if(!d[j]&&mayWalk(j)){ d[j]=1; q[b++]=j; } } } return best; }
static int knownN(void){ int n=0; for(int i=0;i<N;i++) n+=known[i]&&(G[i]||O[i]); return n; }
static int trod[N],trodN;                          // pola przebyte w tym marszu: widok zmienia się z każdym krokiem, więc bez tego droga potrafi zawracać w kółko
EXPORT(walk) int walk(void){                         // jeden krok marszu; 0: stop
  if(walkTo<0||phase!=1||help||riddle||mode) return 0; int d=nextStep(),me=AT(px,py); if(d<0||trod[me+go(d)]==trodN){ walkTo=-1; return 0; } if(uneasy(me+go(d))){ walkTo=-1; setTip(flame()?"Płomień drży. Dalej tylko ostrożnie.":"Powietrze jest tu ciężkie. Dalej tylko ostrożnie."); return 0; } trod[me]=trodN;
  int l=lgn,k=knownN(); found=0; doAct(d); if(AT(px,py)==me||AT(px,py)==walkTo||lgn!=l||found||knownN()>k||phase!=1){ if(phase==1&&lgn==l&&!found&&knownN()>k&&AT(px,py)!=walkTo){ int g=0; for(int i=0;i<4;i++) g|=danger(AT(px,py)+go(i))!=0; if(!g) setTip("Widać coś nowego."); } walkTo=-1; return 0; } return 1; }
static int cellAt(int x,int y){ if(x<mx0||y<my0||x>=mx0+mpw||y>=my0+mph) return -1; int c=camx+(int)fl((x-mx0-mox)/(float)mcw),r=camy+(int)fl((y-my0-moy)/(float)mch); return c>=0&&r>=0&&c<VW()&&r<VH()?AT(WX(c,r),WY(c,r)):-1; }
EXPORT(tap) int tap(int x,int y){                    // 1: ruszył marsz. Obok: krok. W siebie: to, co leży pod nogami, albo czekanie. Dalej: marsz najbliżej, jak się da.
  walkTo=-1; int i=cellAt(x,y),me=AT(px,py); if(i<0||phase!=1||help||riddle) return 0; closeAll(); if(i==me){ Act o[ACTS]; actions(o); doAct(o[A_HAND].code>=0?5:4); return 0; }
  for(int k=0;k<4;k++) if(i==me+go(k)){ swipe(k,1); return 0; }
  if(i<W||i>=N-W) return 0; walkTo=i; walkTo=nearest(i); if(walkTo==me||nextStep()<0){ walkTo=-1; setTip("Bliżej się stąd nie podejdzie."); return 0; } trodN++; return 1; }
EXPORT(stop) void stop(void){ walkTo=-1; }

// ── plecak: przeciąganie klocków ──
static int dragOn,dragMoved,dox,dcx,dcy;
static int gridCell(int x,int y,int*cx,int*cy){ int c=(x-ox)/cw-gx0,r=(y-oy)/ch-gy0; *cx=(int)fl(c/(float)BCW); *cy=(int)fl(r/(float)BCH); return c>=0&&r>=0&&*cx<BAG_W&&*cy<BAG_H; }
EXPORT(bag_down) int bag_down(int x,int y){
  int cx,cy; dragOn=0; if((touchUI&&!bagOpen)||phase!=1||help||riddle||!nbag||!gridCell(x,y,&cx,&cy)) return 0; u32 bit=1u<<(cy*BAG_W+cx); int e=-1;
  if(mode==4) e=sel; else for(int i=0;i<nbag;i++) if(maskOf(bag[i].k,bag[i].rot,bag[i].x,bag[i].y)&bit) e=i; if(e<0) return 1;
  int hit=(maskOf(bag[e].k,bag[e].rot,bag[e].x,bag[e].y)&bit)!=0; sel=e; dragOn=1; dragMoved=0; dcx=cx;dcy=cy; dox=hit?cx-bag[e].x:0; if(!hit){ bag[e].x=cx;clampHeld();dragMoved=1; } return 2; }
EXPORT(bag_move) void bag_move(int x,int y){
  int cx,cy; if(!dragOn||sel>=nbag) return; gridCell(x,y,&cx,&cy); if(cx==dcx&&cy==dcy&&!dragMoved) return; dragMoved=1; if(mode!=4) grab(sel); if(mode!=4){ dragOn=0; return; } bag[sel].x=cx-dox; clampHeld(); }
EXPORT(bag_up) void bag_up(void){ dragOn=0; }   // puszczenie palca nie wrzuca: można jeszcze obrócić

static int touchAct(int a){                          // 1: obsłużone tutaj
  if(a>=0&&a<4&&phase==1&&mode!=4){ swipe(a,1); return 1; }
  if(a==56){ int o=bagOpen; closeAll(); bagOpen=!o&&phase==1; return 1; }
  if(a==58){ int o=logOpen; closeAll(); logOpen=!o; logUp=0; return 1; }
  if(a==11&&mode!=4){ bagOpen=logOpen=0; return 1; }
  return 0; }

// ── rysowanie ──
static void key(int x,int y,int w,int h,const char*a,const char*b,int code,int on){      // przycisk pod palec, do dwóch wierszy; on −1: teraz nie zadziała
  fill(x,y,w,h,over(x,y,w,h)?P[B3]:mix(P[B1],P[B2],on>0?.9f:on<0?0:.35f)); frame_(x,y,w,h);
  int la=slen(a),lb=0; const char*p=b; while(*p&&lb<w-2){ if(*p==' '&&slen(b)>w-2) break; utf(&p); lb++; } int two=lb>0&&h>1; if(two&&((h&1)||h==2)&&la+1+slen(b)<=w-3){ int X=text(x+(w-la-1-slen(b))/2,y+h/2,a,on<0?P[B3]:on?P[YELLOW]:P[B6]); text(X+1,y+h/2,b,on<0?P[B3]:on?P[B7]:P[B4]); hot(x,y,w,h,code); return; }   // w nieparzystej wysokości lepiej jeden wiersz
  int ty=y+(h-1-two)/2; text(x+(w-la)/2,ty,a,on<0?P[B3]:on?P[YELLOW]:P[B6]);
  if(two){ int X=x+(w-lb)/2; const char*q=b; for(int i=0;i<lb;i++) setc(X+i,ty+1,utf(&q),on<0?P[B3]:on?P[B7]:P[B4]); } hot(x,y,w,h,code); }
static void actKey(int x,int y,int w,int h,const Act*o){ if(o->code>=0) key(x,y,w,h,o->a,o->b,o->code,o->on); }
static void dpad(int x,int y,int w,int h){ int c=w/3,r=h/2; key(x+c,y,c,r,"▲","",0,0); key(x,y+r,c,h-r,"◄","",1,0); key(x+c,y+r,c,h-r,"▼","",2,0); key(x+2*c,y+r,c,h-r,"►","",3,0); }
int over_map(int x,int y);
static void aim(void){ int c=cellAt(hmx,hmy); if(hmx<0||c<0||!over_map(hmx,hmy)) return; int k=(VY(c%W,c/W)-camy)*mw+VX(c%W,c/W)-camx; if(k>=0&&k<mw*mh) mscr[k].bg=mix(mscr[k].bg,P[B4],.45f); }     // pole pod kursorem albo palcem
static void underLine(int x,int y,int w){            // dwa wiersze: na czym się stoi i co grozi obok; albo opis pola pod palcem
  char b[320]; int c=cellAt(hmx,hmy),n; clip0=y;clip1=y+2;
  if(hmx>=0&&c>=0&&over_map(hmx,hmy)){ n=cat(b,0,"Wskazujesz: "); cat(b,n,look(c%W,c/W)); wrap(x,y,w,b,P[B7],1,999); }
  else if(phase>1) wrap(x,y,w,"Przesuwaj mapę palcem. Stuknij dziennik, by go rozwinąć.",P[B4],1,999);
  else { n=cat(b,0,"Pod stopami: "); int some=feetLine(b+n); text(x,y,b,some>1?P[YELLOW]:some?P[B7]:P[B5]); clip0=y+1; if(now-tipAt<3) text(x,y+1,tip,P[ORANGE]); else { dangerLine(b); wrap(x,y+1,w,b,P[ORANGE],1,999); } }
  clip0=0;clip1=1<<20; }
static void bagKeys(int e,int*n,Act*o){              // czynności wybranej rzeczy: pierwsza główna, dalej kartki
  int on; const char*v=verb(e,&on),*b=v; while(*b&&*b!=' ') b++; char a[24]; int k=0; for(const char*p=v;p<b&&k<23;) a[k++]=*p++; a[k]=0; static char A_[24]; cat(A_,0,a); label(o,"",A_,*b?b+1:"",6,on); *n=1;
  if(isPaper(bag[e].k)&&sees()==2){ if(bag[e].k==I_READ&&bag[e].life) label(o+(*n)++,"",accused==bag[e].life?"Nie":"Kłamie!",accused==bag[e].life?"kłamie":"",14,accused==bag[e].life); label(o+(*n)++,"","Spal","",13,reach(e)?0:-1); } }
static void sheet(void){                             // plecak: siatka, pod nią dziennik, żeby było widać skutek, i czynności wybranej rzeczy
  int land=touchUI==2,Lw=land?ci(arrows_?22:12,0,cols-1):0,x=Lw,w=cols-x,logh=0; BCW=ci((cols-2)/BAG_W,4,6); BCH=land?(rows<20?2:3):rows<46?2:3;
  if(!land){ logh=lgn?wrap(0,0,w-2,lg[(lgn-1)%LOGN].s,P[B5],0,0):0; logh=ci(logh,4,ci(rows-BCH*BAG_H-14,4,8)); }      // świeżo przeczytana kartka mieści się cała
  int gw=BCW*BAG_W,gh=BCH*BAG_H,h=land?rows:2+gh+logh+6,y=land?0:ci(rows-h,0,rows); shY=y; frames(x,y,w,h); hot(x,y,w,h,-1); panel(x,y,w,h); bagHead(x,y,land?w-14:w);
  int fits=mode!=4||heldFits(); if(!nbag) text(x+1,y+1,"pusty",P[B3]); else { const char*u; int s_,e=text(x+1,y+1,bagName(sel,taken(-1),&s_,&u),P[YELLOW]); text(e,y+1,u,P[YELLOW]); if(!fits) text(land?x+gw+3:x+w-18,y+(land?3:1),"tu się nie mieści",P[RED]); }
  bagGrid(land?x+1:x+(w-gw)/2,y+2); Act o[4]; int n=0; if(nbag&&mode!=4) bagKeys(sel,&n,o); int r=nbag&&reach(sel)?0:-1; const char*back=hand&&hand<4?"Zostaw":"Cofnij";
  if(!land&&(w-gw)/2>=7) oilJar(x+(w+gw)/2+1,y+2,6,gh);
  if(land){ int R=cols-14,k=rows/5; oilJar(R-6,1,5,5); logPane(x+gw+3,6,R-x-gw-4,rows-7);
    if(mode==4){ key(R,0,14,k,"Wrzuć","",12,fits?1:-1); key(R,k,14,k,"Obróć","",15,0); key(R,2*k,7,k,"◄","",1,0); key(R+7,2*k,7,k,"►","",3,0); key(R,3*k,14,rows-3*k,back,"",11,0); }
    else { if(n) key(R,0,14,k,o[0].a,o[0].b,o[0].code,o[0].on); for(int i=1;i<n;i++) key(i==2?R+8:R,k,n==2?14:i==1?8:6,k,o[i].a,o[i].b,o[i].code,o[i].on); if(nbag){ key(R,2*k,14,k,"Upuść","",7,r); key(R,3*k,14,k,"Przełóż","",9,r); } key(R,4*k,14,rows-4*k,"Zamknij","",56,0); } return; }
  int by=y+2+gh,c=w/3; logPane(1,by,w-2,logh); by+=logh;
  if(mode==4){ key(0,by,c,3,"◄","",1,0); key(c,by,c,3,"Obróć","",15,0); key(2*c,by,w-2*c,3,"►","",3,0); key(0,by+3,2*c,3,"Wrzuć","",12,fits?1:-1); key(2*c,by+3,w-2*c,3,back,"",11,0); return; }
  for(int i=0;i<n;i++) key(i*w/n,by,(i+1)*w/n-i*w/n,3,o[i].a,o[i].b,o[i].code,o[i].on);
  if(nbag){ key(0,by+3,c,3,"Upuść","",7,r); key(c,by+3,c,3,"Przełóż","",9,r); key(2*c,by+3,w-2*c,3,"Zamknij","",56,0); } else key(0,by+3,w,3,"Zamknij","",56,0); }
static void touchScreen(void){
  int X,Y,Wd,Ht; pane(&X,&Y,&Wd,&Ht); nbtn=0; for(int y=Y;y<Y+Ht;y++)for(int x=X;x<X+Wd;x++) scr[y*cols+x].g=HOLE; aim(); northMark(X,Y,Wd);
  Act o[ACTS]; actions(o); int lk=lampOn?0:-1; const char*wk=wick?"podkręć":"skręć",*hd=hood?"Odsłoń":"Zasłoń",*bm=beam?"Szerzej":"Skup"; int bl=lk<0?lk:beam;
  if(touchUI==1){
    panel(0,0,cols,2); text(1,0,"Kaganek",P[YELLOW]); int e=text(1,1,"Lampka: ",P[B3]); text(e,1,lampText(),lampOn&&fuel>=30?P[B4]:P[ORANGE]); key(cols-6,0,6,2,"?","",16,0);
    int y=Y+Ht; panel(0,y,cols,rows-y); int L=cols-8; logPane(1,y,L-1,4); hot(0,y,L,4,58); underLine(1,y+4,L-1); oilJar(L+1,y,6,6); y=ci(rows-(arrows_?9:7),y+6,rows);
    if(phase>1){ key(0,y,cols,rows-y,"Zacznij kolejną przygodę","",20,1); }
    else { if(arrows_){ dpad(0,y,21,6); for(int i=0;i<ACTS;i++) actKey(21,y+i*2,cols-21,2,o+i); y+=6; } else { for(int i=0;i<ACTS;i++) actKey(i*cols/ACTS,y,(i+1)*cols/ACTS-i*cols/ACTS,4,o+i); y+=4; }
      int s=cols/5,h=rows-y; key(0,y,s,h,wick?"Knot ▲":"Knot ▼","",10,lk); key(s,y,s,h,bm,"",55,bl); key(2*s,y,s,h,hd,"",54,lk<0?lk:hood); key(3*s,y,s,h,"Czekaj","",4,0); key(4*s,y,cols-4*s,h,"Plecak","",56,0); }
  } else {
    int R=X+Wd,y=Y+Ht; panel(0,0,X,rows); panel(R,0,cols-R,rows); panel(X,y,Wd,rows-y); int L=Wd-8; logPane(X+1,y,L-1,3); hot(X,y,L,3,58); underLine(X+1,y+3,L-1); oilJar(X+L+1,y,6,5);
    int k=ci(rows/4,3,8),u=X-7; key(0,0,arrows_?6:u,k,"?","",16,0); key(arrows_?6:u,0,arrows_?8:7,k,"Knot",wk,10,lk);
    if(arrows_){ key(14,0,X-14,k,hd,"",54,lk<0?lk:hood); key(0,k,10,rows-3*k,bm,"",55,bl); key(10,k,X-10,rows-3*k,"Plecak","",56,0); dpad(0,rows-2*k,X-1,2*k); } else { key(0,k,X,k,hd,"lampkę",54,lk<0?lk:hood); key(0,2*k,X,k,bm,beam?"":"światło",55,bl); key(0,3*k,X,rows-3*k,"Plecak","",56,0); }
    if(phase>1) key(R,0,cols-R,rows,"Nowa","przygoda",20,1); else { key(R,0,cols-R,k,"Czekaj","turę",4,0); for(int i=0;i<ACTS;i++) actKey(R,rows-(i+1)*k,cols-R,k,o+i); } }
  if(logOpen){ frames(X,0,Wd,Y+Ht); hot(X,0,Wd,Y+Ht,-1); panel(X,0,Wd,Y+Ht); rule(X,0,Wd,"Dziennik"); logPane(X+1,1,Wd-2,Y+Ht-5); int id=suspect(),c_=id&&phase==1?Wd/3:0,d_=c_?c_:Wd/2; if(c_) key(X,Y+Ht-4,c_,4,accused==id?"Nie kłamie":"Kłamie!",id==lastRead?"ostatnia kartka":"wybrana kartka",14,0); key(X+c_,Y+Ht-4,d_,4,"Zagadka","",57,0); key(X+c_+d_,Y+Ht-4,Wd-c_-d_,4,"Zamknij","",58,0); }
  if(bagOpen) sheet(); }
static void bigField(int x,int y,int w,const char*s,int on,int a){ fill(x,y,w,3,mix(P[B1],P[B2],on?.9f:.25f)); int e=text(x+1,y+1,s,on?P[B7]:P[B5]); if(on&&(calm||vn(now*2.2f,60)>.35f)) setc(e,y+1,0x258F,P[YELLOW]); hot(x,y,w,3,a); frame_(x,y,w,3); }
static void startTouch(void){
  char b[8]; digits(length_,b); nbtn=0; int two=touchUI==2,cwid=36,ty=two?0:ci((rows-34)/2,0,6),y0=ty+(two?8:9),x0=two?ci((cols-2*cwid-3)/2,0,40):ci((cols-cwid)/2,0,40); titleScene(ty); panel(0,y0-1,cols,rows-y0+1);
  int sp=two&&rows<24?3:4;
  static const char*const NM[5]={"Ziarno","Długość","Barwy","Pamięć","Ruch"};
  for(int i=0;i<6;i++){ int x=x0+(two&&i>2?cwid+3:0),y=y0+(two?i%3:i)*sp; if(y+3>rows) break; if(i<5) text(x,y+1,NM[i],P[B4]); int c=x+12;
    if(i==0){ bigField(c,y,15,seedS,focus==F_SEED,70); key(c+16,y,8,3,"losuj","",71,0); }
    else if(i==1){ key(c,y,6,3,"−","",72,0); bigField(c+6,y,12,b,focus==F_LEN,75); key(c+18,y,6,3,"+","",73,0); }
    else if(i==2){ key(c,y,6,3,"◄","",76,0); key(c+6,y,12,3,palName,"",77,0); key(c+18,y,6,3,"►","",77,0); }
    else if(i==3){ key(c,y,12,3,memOn?"mapa: tak":"mapa: nie","",78,memOn); key(c+12,y,12,3,lexOn?"znaki: tak":"znaki: nie","",91,lexOn); } else if(i==4) key(c,y,24,3,arrows_?"strzałki i gesty":"gesty","",79,0); else { key(x,y,12,3,"Instrukcja","",92,0); key(c,y,24,3,"WEJDŹ","",74,1); } }
  { int y=y0+(two?3:6)*sp,W_=two?2*cwid+3:cwid,n=1+(slots&1)+(slots>>1),k=0;      // najpierw to, co można wznowić
    int h=y+4<=rows?4:3; if(y+3<=rows){ if(slots&1) key(x0,y,W_/n,h,"Wróć",n>2?"do swojej":"do wyprawy",96,1),k++; if(slots&2) key(x0+k*(W_/n),y,W_/n,h,"Podejmij",n>2?"przekazaną":"przekazaną wyprawę",97,1),k++; key(x0+k*(W_/n),y,W_-k*(W_/n),h,"Trofea","i znaki",90,0); } }
  version_(cols-1,0); if(!note_[0]) repo(1,0); if(note_[0]){ clip1=ty?ty+1:2; fill(0,0,cols-12,ci(wrap(1,0,cols-14,note_,P[B5],0,999),0,clip1),VOID); wrap(1,0,cols-14,note_,P[B5],1,999); clip1=1<<20; } }
static void helpTouch(void){
  static const char*Q[][2]={{"przesuń","krok, przytrzymaj: idź"},{"stuknij pole","idź tam, głazy ustąpią"},{"stuknij @","podnieś albo czekaj"},{"przytrzymaj","opis pola"},{"dwa palce","powiększ, przesuń mapę"},{"stuknij wpis","dziennik i zagadka"}};
  int w=ci(cols-2,36,66),x=(cols-w)/2,one=w>=62&&rows<17,h=one?13:16,y=ci((rows-h)/2,0,99),B=y+h-4,go=phase==1?0:-1; window(x,y,w,h); version_(x+w-2,y+1);
  for(int i=0;i<6;i++){ text(x+2,y+2+i,Q[i][0],P[YELLOW]); text(x+15,y+2+i,Q[i][1],P[B5]); }
  int c=one?(w-2)/6:(w-2)/3,U=one?B:B-3,e=one?x+1+3*c:x+1; key(e,U,c,3,"Przekaż",one||c<17?"wyprawę":"wyprawę dalej",95,go); key(e+c,U,c,3,"Znaki","i trofea",90,0); key(e+2*c,U,x+w-1-e-2*c,3,"Instrukcja","",92,0);
  key(x+1,B,c,3,"Wróć","",11,1); key(x+1+c,B,c,3,hideMem?"Mapa: nie":"Mapa: tak","",53,0); key(x+1+2*c,B,one?c:w-2-2*c,3,"Od nowa","",20,0); }
EXPORT(set_touch) void set_touch(int mode_,int arr){ if(mode==4&&!mode_!=!touchUI) arrange(11); touchUI=mode_; arrows_=arr; if(!mode_){ bagOpen=logOpen=0;BCW=4;BCH=2; } }
