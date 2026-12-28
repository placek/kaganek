// KAGANEK — zagadka (arkusz odpowiedzi), rozstrzygnięcie po wyjściu i Trofea (włączane do core.c).

// ── Trofea: każdy wyniesiony Artefakt znaczy jedną wyprawę i ma własny wygląd, wyliczony z ziarna i długości ──
#define TRN 4000               // nic stąd nie znika; to granica pamięci, nie listy
static int trin[TRN*6]; static int trof[1+TRN*6];   // [0] liczba; dalej po 6: ziarno (3 × 4 znaki), długość, tury, wynik (trafne w zagadce | kłamca<<4: 0 nie wskazany, 1 trafnie, 2 mylnie | cecha + 1 <<8 | które trafne <<16 | na które odpowiedziano <<21 | TR_FULL)
EXPORT(trophy_ptr) int*trophy_ptr(void){ return trof; }
EXPORT(trophy_in) int*trophy_in(void){ return trin; }
static int trophAt(const int*e){ for(int i=0;i<trof[0];i++){ const int*t=trof+1+i*6; if(t[0]==e[0]&&t[1]==e[1]&&t[2]==e[2]&&t[3]==e[3]) return i; } return -1; }
static int riddleRank(int res){ return (res&15)*2+((res>>4&3)==1); }
#define TR_FULL (1<<26)        // wiadomo, które odpowiedzi były trafne (od wersji 1.9)
static int better(int a,int b){ int d=riddleRank(b)-riddleRank(a),q=d>0||(d==0&&!(a&TR_FULL))?b:a,t=a>>8&255?a>>8&255:b>>8&255; return (q&~0xff00)|t<<8; }     // lepszy wynik zagadki, a cecha z tego, który ją zna
EXPORT(trophy_max) int trophy_max(void){ return TRN; }
// Dopisuje do listy to, czego na niej nie ma (z przeglądarki, także z drugiej karty). Niczego nie usuwa, a z dwóch wyników tej samej wyprawy zostawia lepszy.
EXPORT(trophy_merge) void trophy_merge(int n){ for(int k=0;k<n&&k<TRN;k++){ const int*e=trin+k*6; int at=trophAt(e); if(at>=0) trof[1+at*6+5]=better(trof[1+at*6+5],e[5]); else if(trof[0]<TRN){ for(int q=0;q<6;q++) trof[1+trof[0]*6+q]=e[q]; trof[0]++; } } }
static const u8 ART_COL[8]={B4,ORANGE,YELLOW,B6,PURPLE,B5,BROWN,RED};
// Wynik: zagadka w czterech bitach, kłamca w dwóch, od ósmego cecha Artefaktu + 1 (0: trofeum sprzed wersji 1.7).
static u32 artHash(const int*e){ u32 h=2166136261u; const u8*s=(const u8*)e; for(int i=0;i<12&&s[i];i++) h=(h^s[i])*16777619u; return hash(h,e[3],91); }
static int artName(char*b,int k,const int*e){
  static const char*const MAT[8]={"bazaltow","miedzian","bursztynow","kościan","obsydianow","cynow","glinian","jaspisow"},
    *const FORM[8]={"dysk","dzwonek","klucz","pierścień","kula","obręcz","tabliczka","czarka"},    // od czwartej: rodzaj żeński
    *const SIGN[8]={"z trzema nacięciami","o siedmiu bokach","z okiem pośrodku","bez żadnego szwu","ze śladem po łańcuchu","w spiralne rowki","z dziurą na wylot","o podwójnym dnie"};
  u32 h=artHash(e); int f=(h>>3)&7; k=cat(b,k,MAT[h&7]); k=cat(b,k,f>=4?"a ":"y "); k=cat(b,k,FORM[f]); k=cat(b,k," "); k=cat(b,k,SIGN[(h>>6)&7]);
  static const char*const TRT[TRAITS]={"ciężk","magnetyczn","ciepł","świecąc","nieforemn"}; int t=(e[5]>>8&255)-1; if(t<0||t>=TRAITS) return k;
  k=cat(b,k,", "); k=cat(b,k,TRT[t]); return cat(b,k,f>=4?"a":t==TR_HEAVY||t==TR_GLOW?"i":"y"); }
static void thisRun(int*e){ u8*s=(u8*)e; for(int i=0;i<12;i++) s[i]=0; for(int i=0;i<12&&seedS[i];i++) s[i]=seedS[i]; e[3]=length_; }
static void addTrophy(int res){               // ta sama wyprawa drugi raz tylko odświeża swoje trofeum: lepszy wynik zagadki zostaje
  int e[6]={0}; thisRun(e); e[4]=turns; e[5]=res; int at=trophAt(e); if(at<0){ if(trof[0]>=TRN) return; at=trof[0]++; } else e[5]=better(res,trof[1+at*6+5]);
  for(int i=at;i>0;i--) for(int k=0;k<6;k++) trof[1+i*6+k]=trof[1+(i-1)*6+k]; for(int k=0;k<6;k++) trof[1+k]=e[k]; trophNew=1; }      // najnowsze na górze

static void verdict(int ph){                  // po wyjściu: czy kłamca i zagadka się zgadzają; z Artefaktem — trofeum
  if(accused) say(accused==lieId?"Oznaczona notatka rzeczywiście kłamała.":"Oznaczona notatka mówiła prawdę. Skłamała inna.",3);
  int ok=0,asked=0,hit=0; for(int r=0;r<5;r++){ int h=ans[r]==(r<4?r:tale.fell); asked|=(ans[r]>=0)<<r; hit|=h<<r; ok+=h; }
  char b[240]; int k;
  if(asked)say(ok==5?"Zagadka: wszystkie odpowiedzi są trafne.":ok>2?"Zagadka: większość odpowiedzi jest trafna.":ok?"Zagadka: niewiele odpowiedzi jest trafnych.":"Zagadka: żadna odpowiedź nie jest trafna.",3);
  if(ph!=2) return;
  int e[6]; thisRun(e); e[5]=(trait+1)<<8; k=cat(b,0,"W świetle dnia Artefakt to "); k=artName(b,k,e); cat(b,k,"."); say(b,3);
  addTrophy(ok|(accused?accused==lieId?1:2:0)<<4|(trait+1)<<8|hit<<16|asked<<21|TR_FULL); }

static void trophLabel(char*b){ cat(b,0,trof[0]>0||lexAll?"pokaż":"jeszcze żadnych"); }
static void trophKey(int a){ if(a==11||a==12||a==90||a==16){ trophOpen=0; if(phase) help=trophHelp; } else if(a==1||a==3) trophTab=!trophTab; else if(a==93||a==94) trophTab=a-93;
  else if(!trophTab){ if(a==0) trophPage--; else if(a==2||a==4) trophPage++; } trophPage=ci(trophPage,0,ci(trof[0],1,TRN)-1); }
static void window(int x,int y,int w,int h){ frames(x,y,w,h); for(int i=0;i<cols*rows;i++) if(scr[i].g!=HOLE){ scr[i].bg=sc(scr[i].bg,.45f); scr[i].fg=sc(scr[i].fg,.35f); scr[i].ink=sc(scr[i].ink,.35f); } nbtn=0; box(x,y,w,h); }      // okno na przyciemnionym ekranie
// Zagadka w trofeum: przy każdym pytaniu, czy odpowiedź była trafna. Samych odpowiedzi nie zdradza, bo do tej jaskini można wrócić.
static int marks(int x,int y,int w,int res){
  static const char*const Q[6]={"rylec","kompas","flakoniki","młotek","kto zawalił","kłamstwo"}; int full=res&TR_FULL,hit=res>>16&31,ask=res>>21&31,l=res>>4&3,X=x,Y=y; if(!full) hit=ask=31;      // starszy wynik z kompletem trafień
  if(l) ask|=32; if(l==1) hit|=32;
  for(int r=0;r<6;r++){ int n=slen(Q[r])+2,a=ask>>r&1,h=hit>>r&1; if(X>x&&(r==4||X+n>x+w)){ X=x; Y++; } setc(X,Y,a?h?0x2713:0x2717:0x2013,P[a?h?AQUA:RED:B3]); X=text(X+2,Y,Q[r],P[a?B5:B3])+2; }
  return Y-y+1; }
static void trophScreen(void){                 // dwie karty: wyniesione Artefakty i znaki. W trakcie wyprawy widać znaki, które rozumie się w niej, poza nią wszystkie poznane.
  int w=ci(cols-2,34,68),x=(cols-w)/2,h=ci(rows-2,12,34),y=ci((rows-h)/2,0,99),n=trof[0],end=y+h-5,th=touchUI?3:1,hw=(w-5)/2; window(x,y,w,h);
  button(x+2,y+1,hw,th,"Artefakty",93,!trophTab); button(x+3+hw,y+1,w-5-hw,th,"Znaki",94,trophTab); int line=y+2+th;
  if(trophTab){ u32 m=phase==1?lex:lexAll; int per=w>=56?3:2,q=0; for(int z=0;z<ZN_;z++) if(m>>z&1){ int X=x+2+q%per*((w-2)/per),Y=line+q/per; q++; if(Y>=end) break; text(X,Y,SG[z].g,P[ORANGE]); text(X+2,Y,SG[z].nom,P[B5]); }
    if(!q) wrap(x+2,line,w-4,phase==1?"W tej wyprawie nie rozumiesz jeszcze żadnego.":"Jeszcze żadnego. Sens znaków zdradzają notatki.",P[B4],1,999); button(x+2,y+h-4,12,3,"wróć",11,1); return; }
  if(!n) wrap(x+2,line,w-4,"Jeszcze żadnego. Trofeum to Artefakt wyniesiony na światło.",P[B4],1,999);
  clip1=end;
  for(int i=trophPage;i<n&&line+1<end;i++){ const int*e=trof+1+i*6; char b[200]; int k=0;
    u32 ah=artHash(e); setc(x+2,line,0x3A9,P[ART_COL[ah&7]]); artName(b,0,e); line+=wrap(x+4,line,w-6,b,P[B6],1,999);
    char s[13]; const u8*p=(const u8*)e; for(int j=0;j<12;j++) s[j]=p[j]; s[12]=0;
    k=cat(b,0,s); k=cat(b,k,"-"); k=catn(b,k,e[3]); int ok=e[5]&15,full=e[5]&TR_FULL,some=full?(e[5]>>21&31)||(e[5]>>4&3):ok==5;
    if(full||some){ if(!some) cat(b,k,", zagadka nietknięta"); line+=wrap(x+4,line,w-6,b,P[B4],1,999); if(some) line+=marks(x+4,line,w-6,e[5]); line++; continue; }
    k=cat(b,k,ok==5?", zagadka rozwiązana":ok>2?", zagadka prawie rozwiązana":ok?", zagadka ledwie ruszona":", zagadka nierozwiązana");
    if(e[5]>>4&3) cat(b,k,(e[5]>>4&3)==1?", kłamca wskazany":", kłamca chybiony");
    line+=wrap(x+4,line,w-6,b,P[B4],1,999)+1; }
  clip1=1<<20;
  button(x+2,y+h-4,12,3,"wróć",11,1); if(n>1){ button(x+w-13,y+h-4,5,3,"▲",0,0); button(x+w-7,y+h-4,5,3,"▼",2,0); } }

// ── zagadka: kto nosił który przedmiot i kto zawalił przejście; imiona do wyboru to te, które padły w przeczytanych kartkach ──
static int riddleRow;
static int nextName(int cur){                 // kolejne poznane imię wg listy imion (nie wg przedmiotów), po ostatnim: brak
  int at=cur<0?-1:tale.nm[cur],best=-1,bv=NNAME; for(int n=0;n<4;n++) if(heard>>n&1&&tale.nm[n]>at&&tale.nm[n]<bv){ bv=tale.nm[n]; best=n; } return best; }
static void riddleKey(int a){
  if(a==57||a==11||a==12||a==16){ riddle=0; return; }
  if(a==0) riddleRow=(riddleRow+4)%5; else if(a==2) riddleRow=(riddleRow+1)%5;
  if(a>=80&&a<85) riddleRow=a-80; else if(a!=1&&a!=3&&a!=4) return;
  if(phase==1) ans[riddleRow]=nextName(ans[riddleRow]); }
static void riddleScreen(void){
  static const char*const Q[5]={"Rylec nosi","Kompas nosi","Flakoniki nosi","Młotek nosi","Kto zawalił"};
  int tall=touchUI&&rows<30?2:touchUI?3:2,bh=touchUI?tall:1,w=ci(cols-2,34,56),x=(cols-w)/2,h=ci(12+5*tall,12,rows),y=ci((rows-h)/2,0,99),got,all;
  window(x,y,w,h); text(x+2,y+1,"Zagadka",P[YELLOW]); int line=y+2; line+=wrap(x+2,line,w-4,"Dokładnie jedna kartka o ludziach kłamie. Ślady w jaskini nie kłamią nigdy.",P[B5],1,999);
  cluesRead(&got,&all); line+=wrap(x+2,line,w-4,got==0?"Nie znasz jeszcze żadnej z nich.":got<all?"Nie wszystkie są już przeczytane.":"Znasz już wszystkie.",P[B4],1,999)+1;
  for(int r=0;r<5;r++,line+=tall){ const char*v=ans[r]<0?"wybierz":nameOf(ans[r]); text(x+2,line+(bh-1)/2,Q[r],r==riddleRow&&!touchUI?P[YELLOW]:P[B4]); button(x+18,line,w-20,bh,v,80+r,r==riddleRow&&!touchUI); }
  button(x+2,y+h-4,12,3,"wróć",11,1); if(!touchUI) text(x+16,y+h-3,"W S wiersz, A D imię",P[B4]); }
