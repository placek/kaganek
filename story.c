// KAGANEK — słownik znaków, notatki i mapy ekspedycji (włączane do core.c).
// Fabuła jest zagadką. Z ziarna powstaje czwórka z imionami i płcią; każdy nosi co innego (rylec, kompas, flakoniki, młotek).
// Jedna osoba zawróciła, trzy leżą w jaskini (geolog i ten z kompasem zawsze), każda w innym miejscu, i ktoś z czwórki zawalił przejście.
// Przy ciałach nie ma imion: widać tylko przedmiot i miejsce. Imiona łączą z nimi kartki, po jednym zdaniu na kartce,
// z których dokładnie jedna kłamie. Przed zawałem na drodze leży złamany stempel: ślad na nim mówi, jakim przedmiotem posłużył się sprawca.
// makePuzzle() dobiera kartki tak, że razem ze śladem rozwiązanie jest jedno, a bez niego nie. Notatka przy wejściu podaje tylko powód wyprawy.
// Znaki nigdy nie kłamią: stare, ryte mówią o miejscach, świeże, ochrą, o zapasach. Notatki o przejściach też są prawdziwe.
// Mapy czwórki są wierne w pierwszej połowie drogi; głębsze rysowano z pamięci i rysunek jest odbity albo obrócony.
// Północ każdej jaskini wypada gdzie indziej na ekranie (north). Napisy i kartki mówią o prawdziwych stronach świata, znaki tylko je nazywają,
// a w którą stronę to jest, pokazuje dopiero kompas.
enum {Z_MAN,Z_FIRE,Z_FLINT,Z_OIL,Z_SHROOM,Z_ART,Z_WATER,Z_GRASS,Z_ROOTS,Z_HALL,Z_CRYSTAL,Z_ROOF,Z_DOOR,Z_N,Z_S,Z_E,Z_W,ZN_};
// Notatki o znakach nie wymieniają imion ani nie są podpisane, żeby nie zdradzać zagadki. [m|f]: końcówka wg płci piszącego.
static const struct {const char*g,*nom,*at,*note,*alt;} SG[ZN_]={
  {"Ψ","człowiek","","Ψ to człowiek. Najpierw myśla[łem|łam], że świecznik.","Ψ to człowiek, nie drzewo. Drzewa tu nie rosną."},
  {"△","ogień","","△ znaczy ogień. Przy każdym leżała pochodnia albo popiół.","△ to ogień. Szukaj go tam, gdzie ktoś już raz rozpalił."},
  {"ϟ","krzemień","","Krzemienie idą do zapasu, a ja rysuję ϟ. Umowa jest prosta.","ϟ to krzemień. Wciąż mamy ich za mało."},
  {"▽","oliwa","","▽ to oliwa. Znak wygląda jak przechylony dzbanek, jeśli się uprzeć.","▽ to oliwa. Liczona co wieczór, za każdym razem wychodzi inaczej."},
  {"∩","grzyb","","∩ to grzyb, nie brama. Straci[łem|łam] na to pół dnia.","∩ to grzyb. Podobno jadalny. Nikt nie sprawdza."},
  {"◉","Artefakt","","◉ jest wszędzie i nikt go nie objaśnia. Zaczęliśmy mówić na to Artefakt.","◉ to Artefakt. Nie ma na to dowodu, ale tak mówimy."},
  {"∿","woda","przy wodzie","∿ to woda. Trzy razy sprawdzi[łem|łam], trzy razy zmoczy[łem|łam] buty.","∿ to woda. Widać ją na mapie, a buty i tak mokre."},
  {"⋮","porosty","przy porostach","⋮ rysowano tam, gdzie skałę obsiadły porosty. Także tam, gdzie już się spaliły.","⋮ to porosty. Suche jak papier, rosną chyba z samej ciemności."},
  {"⋔","korzenie","za korzeniami","⋔ to korzenie. Widzę ten znak tam, gdzie dalej trzeba było coś spalić.","⋔ to korzenie. Gdzie one, tam trzeba ognia albo cierpliwości."},
  {"⊙","komnata","w komnacie","⊙ to komnata. Prawdziwa, z równą podłogą.","⊙ to komnata. Poziomica na podłodze pokazuje zero. Nie wierzę."},
  {"◇","kryształ","przy krysztale","◇ to kryształ. Nie odłupuj. Próbowano.","◇ to kryształ. Nie dał się wynieść, nawet nie drgnął."},
  {"∴","kruchy strop","za kruchym stropem","Pod ∴ się nie stoi. Strop nad nim sypie się przy każdym kroku.","∴ to kruchy strop. Na mapie zaznaczony dwa razy, żeby nikt nie zapomniał."},
  {"⋈","tajne przejście","za tajnym przejściem","⋈ nie znaczy ściana. Znaczy: to nie jest ściana.","⋈ to tajne przejście. Pchnij skałę, której nie chcesz pchać."},
  {"☆","północ","na północ","☆ to północ, ☼ południe. Znak nazywa stronę, ale jej nie pokazuje. Pokazuje ją igła.","☆ to północ, ☼ południe. Gwiazda i słońce, jak na niebie. Tutaj bez igły na nic się nie zdadzą."},
  {"☼","południe","na południe",0,0},
  {"◓","wschód","na wschód","◓ to wschód, ◒ zachód. Słońce wstaje, słońce siada. Którędy, powie tylko igła.","◓ to wschód, ◒ zachód. Powtarzam, bo ktoś znów poszedł za znakiem zamiast za igłą."},
  {"◒","zachód","na zachód",0,0}};
static u32 lex,lexAll; static int lexNew;       // znaki poznane w tej wyprawie; wszystkie poznane kiedykolwiek na tym urządzeniu (JS przechowuje, nic ich nie usuwa)
EXPORT(set_lex) void set_lex(u32 v){ lexAll=v&((1u<<ZN_)-1); }
static u32 pairOf(int z){ return z>=Z_E?3u<<Z_E:z>=Z_N?3u<<Z_N:1u<<z; }
static void learn(u32 m){
  u32 n=m&~lex; if(!n) return; lex|=m; if(m&~lexAll){ lexAll|=m; lexNew=1; } char b[200]; int k=cat(b,0,"Znasz teraz: "),c=0;
  for(int z=0;z<ZN_;z++) if(n>>z&1){ if(c++) k=cat(b,k,", "); k=cat(b,k,SG[z].g); k=cat(b,k," "); k=cat(b,k,SG[z].nom); } cat(b,k,"."); say(b,0); }

// ── napisy ──
static int north;                                 // gdzie na ekranie jest północ: 0 góra, 1 prawo, 2 dół, 3 lewo; z ziarna, stałe przez całą wyprawę
static int worldDir(int s){ static const u8 Z[4]={Z_N,Z_E,Z_S,Z_W}; return Z[(s-north)&3]; }       // strona ekranu → strona świata
static int dirOf(int from,int to){ float dx=(to%W-from%W)*.6f; int dy=to/W-from/W; return worldDir(ab(dx)>ab(dy)?(dx>0?1:3):(dy>0?2:0)); }
static int phrase(char*b,int k,int a,int c){      // „krzemień przy wodzie”, a nieznane znaki jako …
  int ka=lex>>a&1,kc=lex>>c&1; k=cat(b,k,ka?SG[a].nom:"…"); k=cat(b,k," "); return cat(b,k,kc?SG[c].at:"…"); }
static const char*insHow(int id,int full){ return ins[id].cold?(full?"Świeci w skale: ":"świeci: "):ins[id].col==ORANGE?(full?"Ochrą, świeżo: ":"ochrą: "):full?"Ryte dawno: ":"ryte: "; }
static const char*insText(int id,int full){
  static char b[320]; if(!ins[id].n) return ins[id].text; int k=0,miss=0,any=0; for(int f=0;f<ins[id].n;f++) any|=lex>>ins[id].sg[f]&1;
  if(!any){ k=cat(b,0,insHow(id,1)); k=cat(b,k,ins[id].sign); if(full){ k=cat(b,k,". "); cat(b,k,ins[id].text); } else cat(b,k,", nie znasz tych znaków"); return b; }
  if(full){ k=cat(b,k,insHow(id,1)); k=cat(b,k,ins[id].sign); k=cat(b,k,"  „"); } else k=cat(b,k,insHow(id,0));
  for(int f=0;f<ins[id].n;f+=2){ if(f) k=cat(b,k,", "); k=phrase(b,k,ins[id].sg[f],ins[id].sg[f+1]); miss|=!(lex>>ins[id].sg[f]&lex>>ins[id].sg[f+1]&1); }
  if(full){ k=cat(b,k,"”."); if(miss){ k=cat(b,k," "); cat(b,k,ins[id].text); } } return b; }
static u8 veil[N];                                // 0 dostępne od razu, 1 za korzeniami, 2 za tajnym przejściem
static int nearT(int i,int r,int what){ for(int b=-r;b<=r;b++)for(int a=-r-1;a<=r+1;a++){ int j=i+b*W+a; if(j<0||j>=N) continue; if(what==Z_WATER?depth(j)>0:what==Z_GRASS?T[j]==GRASS||T[j]==TALL:what==Z_CRYSTAL?O[j]==O_CRYSTAL:0) return 1; } return 0; }
static int placeOf(int from,int i){
  int here=2; for(int k=0;k<8;k++){ int j=from+N8[k]; if(!ROCK(T[j])&&veil[j]<here) here=veil[j]; }                 // skąd czytamy: po której stronie przeszkód
  if(veil[i]==2&&here<2) return Z_DOOR; if(veil[i]==1&&!here) return Z_ROOTS;
  if(nearT(i,2,Z_CRYSTAL)) return Z_CRYSTAL; if(nearT(i,2,Z_WATER)) return Z_WATER; if(T[i]==PAVE) return Z_HALL; if(nearT(i,1,Z_GRASS)) return Z_GRASS; return dirOf(from,i); }
static int thingAt(int i){ switch(G[i]){ case I_FLINT:return Z_FLINT; case I_FLASK:return Z_OIL; case I_SHROOM:return Z_SHROOM; case I_TORCH:return Z_FIRE; } return O[i]==O_BODY?Z_MAN:O[i]==O_PIT?Z_FIRE:-1; }
static int propped(int i){ for(int b=-5;b<=5;b++)for(int a=-5;a<=5;a++){ int j=i+b*W+a; if(j>=0&&j<N&&T[j]==PROP&&crack[j]==crack[i]) return 1; } return 0; }
static int landmark(int i){ return T[i]==DOOR?Z_DOOR:O[i]==O_CRYSTAL?Z_CRYSTAL:crack[i]&&T[i]!=PROP&&!propped(i)?Z_ROOF:T[i]==WAIST||T[i]==DEEP?Z_WATER:T[i]==PAVE&&own[i]!=code(&nd[nk])?Z_HALL:T[i]==THICKET&&veil[i]==3?Z_ROOTS:-1; }
static u32 usedSigns;
static void fact(int at,int fresh,int*a,int*c){   // prawdziwe zdanie o czymś w pobliżu pola at
  int best=-1,bz=-1; float bs=1e9f; static const float RARE[ZN_]={.6f,1.5f,.5f,1,.8f,1,1.3f,1,.8f,1.2f,.9f,.8f,.4f};
  for(int y=-26;y<=26;y++)for(int x=-40;x<=40;x++){ int i=at+y*W+x; if(i<0||i>=N||at%W+x<0||at%W+x>=W||T[i]==WALL) continue; int z=fresh?thingAt(i):landmark(i); if(z<0) continue;
    float d=sq(x*x*.36f+y*y); if(d<4) continue; d=(d+6)*RARE[z]*(.75f+.5f*hf(i,at,51))*(usedSigns>>z&1?1.5f:1); if(d<bs){bs=d;best=i;bz=z;} }
  if(best<0||(!fresh&&hf(at,7,52)<.30f)){ *a=Z_ART; *c=dirOf(at,goalAt); } else { *a=bz; *c=fresh?placeOf(at,best):dirOf(at,best); }
  usedSigns|=1u<<*a|1u<<*c; }

static int coldDoor(int at,int f,int*a,int*c){    // napisy z zimnego światła: najbliższe tajne przejście, potem to, co za nim leży
  int d=-1,t=-1; float bs=60*60; for(int i=0;i<N;i++) if(T[i]==DOOR){ float x=(i%W-at%W)*.6f,y=i/W-at/W,q=x*x+y*y; if(q<bs){ bs=q; d=i; } }
  if(d<0) return 0; if(!f){ *a=Z_DOOR; *c=dirOf(at,d); }
  else { bs=20*20; for(int i=0;i<N;i++) if(veil[i]==2&&thingAt(i)>=0){ float x=(i%W-d%W)*.6f,y=i/W-d/W,q=x*x+y*y; if(q<bs){ bs=q; t=i; } } if(t<0) return 0; *a=thingAt(t); *c=Z_DOOR; }
  usedSigns|=1u<<*a|1u<<*c; return 1; }

// ── fabuła ──
// Pula imion: płeć decyduje o końcówkach w zdaniach (w jednej czwórce inicjały się nie powtarzają).
static const struct {const char*n; u8 f;} NAMES[]={
  {"Halina",1},{"Irena",1},{"Zofia",1},{"Wanda",1},{"Marta",1},{"Agata",1},{"Natalia",1},{"Dorota",1},{"Róża",1},{"Lena",1},{"Celina",1},{"Janina",1},
  {"Tadeusz",0},{"Jakub",0},{"Emil",0},{"Bronisław",0},{"Kazimierz",0},{"Ludwik",0},{"Stefan",0},{"Oskar",0},{"Henryk",0},{"Roman",0},{"Feliks",0},{"Gustaw",0}};
#define NNAME ((int)(sizeof NAMES/sizeof*NAMES))
static const char*const WHY[4]={"zlecenie towarzystwa naukowego","dług, który trzeba spłacić","rodzinna legenda o skarbie","zakład, że ta jaskinia istnieje"};
// Prawda jaskini. Osoba numer r nosi przedmiot numer r (0 rylec, 1 kompas, 2 flakoniki, 3 młotek).
// gone: kto zawrócił (nigdy geolog ani ten z kompasem), fell: kto zawalił przejście, place[r]: przy czym leży r (0 ognisko, 1 kryształ, 2 woda).
static struct {u8 nm[4],why,gone,fell,place[4]; u32 var;} tale;
static int fem(int n){ return NAMES[tale.nm[n&3]].f; }
static const char*nameOf(int n){ return NAMES[tale.nm[n&3]].n; }
static int fmt(char*b,int k,const char*t,int who,int place){   // {X} imię, {p} miejsce, [m|f] i <m|f> końcówka wg płci `who`
  static const char*const P[3]={"przy wypalonym ognisku","przy krysztale","nad wodą"};
  while(*t&&k<290){
    if(*t=='{'){ k=cat(b,k,t[1]=='X'?nameOf(who):P[place%3]); t+=3; }
    else if(*t=='['||*t=='<'){ char cl=*t=='['?']':'>'; const char*m=t+1,*p=m; while(*p!='|') p++; const char*f=p+1,*e=f; while(*e!=cl) e++;
      const char*a=fem(who)?f:m,*z=fem(who)?e:p; while(a<z) b[k++]=*a++; t=e+1; }
    else b[k++]=*t++; }
  b[k]=0; return k; }
static void makeTale(void){
  int p[4],n=0; while(n<4){ int c=rnd()%NNAME,ok=1; for(int k=0;k<n;k++) ok&=NAMES[p[k]].n[0]!=NAMES[c].n[0]; if(ok) p[n++]=c; }
  for(int k=0;k<4;k++) tale.nm[k]=p[k];
  tale.why=rnd()%4; tale.gone=rnd()%2*2; tale.fell=rnd()%4; tale.var=rnd(); north=rnd()%4;
  int q[3]={0,1,2}; for(int k=2;k>0;k--){ int j=rnd()%(k+1),t=q[k]; q[k]=q[j]; q[j]=t; }
  for(int r=0,k=0;r<4;r++) tale.place[r]=r==tale.gone?3:q[k++]; }
static const char*bodyDesc(int r){               // co widać przy ciele: przedmiot i miejsce, żadnego imienia
  static char b[200]; static const char*const AT[4]={"z rylcem w dłoni","z kompasem w dłoni","przy pustych flakonikach","z młotkiem w dłoni"},
    *const BY[3]={", obok wypalonego ogniska",", tuż przy krysztale",", nad samą wodą"};
  int k=cat(b,0,"Leży tu ktoś "); k=cat(b,k,r==1&&!needle?"z pustym futerałem po kompasie":AT[r&3]); k=cat(b,k,BY[tale.place[r&3]%3]); cat(b,k,"."); return b; }

static const char*splintDesc(void){              // ślad na drewnie: zawsze prawdziwy
  static const char*const D[4]={"Złamany stempel. Drewno nacięto wąskim ostrzem, tak równo jak znaki na skale.","Złamany stempel. W drzazgach tkwi odprysk grubego szkła, wypukłego jak w kompasie.",
    "Złamany stempel. Pęknięcie jest nadpalone i czuć od niego oliwę.","Złamany stempel. Drewno jest zmiażdżone, widać okrągłe ślady po młotku."}; return D[tale.fell]; }

// ── ciała czwórki ──
static int plainAt(int j){ return (T[j]==FLOOR||T[j]==PAVE||T[j]==RUBBLE||T[j]==GRASS)&&!G[j]&&!O[j]&&!crack[j]; }
static int lonely(int i,int r){                  // w pobliżu nie ma niczego, co myliłoby opis miejsca
  for(int b=-r;b<=r;b++)for(int a=-r-1;a<=r+1;a++){ int j=i+b*W+a; if(j<0||j>=N) continue; if(O[j]||depth(j)) return 0; } return 1; }
static int onRoute(int j){ for(int k=0;k<nroute;k++) if(route[k]==j) return 1; return 0; }
static void placeCrew(void){                     // po obliczeniu veil: ciała leżą tam, dokąd da się dojść bez tajemnych przejść
  static const float AT[3]={.3f,.52f,.74f}; int order[3]={0,1,2},k=0;
  for(int a=2;a>0;a--){ int j=rnd()%(a+1),t=order[a]; order[a]=order[j]; order[j]=t; }
  for(int r=0;r<4;r++){ crew[r].at=-1; crew[r].item=crew[r].life=crew[r].read=0; }
  geoPick=needle=1;
  { int c=tale.gone?1:0; if(order[c]==2){ int j=(c+1+rnd()%2)%3; order[c]=order[j]; order[j]=2; } }                // kompas nigdy przy najgłębszym z ciał: ma się jeszcze przydać
  for(int r=0;r<4;r++){ if(r==tale.gone) continue; int want=(int)(realLen*(AT[order[k++]]+.1f*rf())),found=-1,side=-1;
    for(int t=0;t<600&&found<0;t++){ int i=spot(0,t<300?want:-1); if(i<0||!plainAt(i)||depth(i)||veil[i]>1||!lonely(i,t<200?4:t<450?2:1)) continue;
      int c[8],m=0; for(int q=0;q<8;q++){ int j=i+N8[q]; if(plainAt(j)&&!onRoute(j)) c[m++]=j; } if(!m) continue;
      found=i; side=c[rnd()%m];
      if(tale.place[r]==2){ int done=0; for(int q=0;q<m&&done<3;q++){ T[c[q]]=WATER; done++; } } }
    if(found<0) continue;
    if(tale.place[r]==0){ O[side]=O_PIT; life[side]=0; } else if(tale.place[r]==1) O[side]=O_CRYSTAL;
    if(T[found]==TALL) T[found]=GRASS; O[found]=O_BODY; crew[r].at=found; }
  static const u8 HAD[5]={I_FLINT,I_STUB,I_PEBBLE,I_BONE,I_TORCH};
  for(int r=0;r<3;r++){ if(crew[r].at<0||rf()<.4f) continue; int it=r==2?I_FLINT:HAD[rnd()%5]; crew[r].item=it; crew[r].life=it==I_TORCH?TORCH_TURNS:it==I_FLINT?(int)(rnd()%2):0; }
}

// ── zagadka ──
// Zdanie o człowieku n; a: przedmiot (0-3) albo miejsce (0-2). „R”: zdanie wskazuje przedmiot zamiast imienia.
enum {Q_NONE,Q_IS,Q_NOT,Q_AT,Q_NOTAT,Q_GONE,Q_STAYED,Q_FELL,Q_NOTFELL,Q_FELLR,Q_NOTFELLR,QN};
typedef struct {u8 q,n,a;} Clue;
#define CLUE_MIN 5
#define CLUE_MAX 9
static Clue clue[CLUE_MAX]; static int nclue,clueLie;
static const u8 PERM[24][4]={{0,1,2,3},{0,1,3,2},{0,2,1,3},{0,2,3,1},{0,3,1,2},{0,3,2,1},{1,0,2,3},{1,0,3,2},{1,2,0,3},{1,2,3,0},{1,3,0,2},{1,3,2,0},
  {2,0,1,3},{2,0,3,1},{2,1,0,3},{2,1,3,0},{2,3,0,1},{2,3,1,0},{3,0,1,2},{3,0,2,1},{3,1,0,2},{3,1,2,0},{3,2,0,1},{3,2,1,0}};
static int holds(Clue c,const u8*P,int fell){    // czy zdanie jest prawdą, gdy osoba n nosi przedmiot P[n], a zawalił fell
  int r=P[c.n]; switch(c.q){
    case Q_IS: return r==c.a; case Q_NOT: return r!=c.a; case Q_AT: return r!=tale.gone&&tale.place[r]==c.a; case Q_NOTAT: return r==tale.gone||tale.place[r]!=c.a;
    case Q_GONE: return r==tale.gone; case Q_STAYED: return r!=tale.gone; case Q_FELL: return fell==c.n; case Q_NOTFELL: return fell!=c.n;
    case Q_FELLR: return P[fell]==c.a; default: return P[fell]!=c.a; } }
static int count(const Clue*s,int n,int*one,int ev){    // ev: przedmiot, którego ślad został na stemplu (−1: brak); ile stanów ma co najwyżej jedno fałszywe zdanie; one: ile ma dokładnie jedno
  int m=0; *one=0; for(int p=0;p<24;p++)for(int f=0;f<4;f++){ if(ev>=0&&PERM[p][f]!=ev) continue; int bad=0; for(int i=0;i<n&&bad<2;i++) bad+=!holds(s[i],PERM[p],f); if(bad<2){ m++; *one+=bad==1; } } return m; }
static int fits(const Clue*s,int n,Clue c){      // bez powtórek i bez zbyt wielu zdań wprost
  int is=0,at=0,gone=0,fell=0,same=0; for(int i=0;i<n;i++){ if(s[i].q==c.q&&s[i].n==c.n&&s[i].a==c.a) return 0;
    is+=s[i].q==Q_IS; at+=s[i].q==Q_AT; gone+=s[i].q==Q_GONE; fell+=s[i].q==Q_FELL||s[i].q==Q_FELLR; same+=s[i].q==c.q; }
  return !(c.q==Q_IS&&is>=1)&&!(c.q==Q_AT&&at>=2)&&!(c.q==Q_GONE&&gone>=1)&&!((c.q==Q_FELL||c.q==Q_FELLR)&&fell>=2)&&same<3; }
static int covers(const Clue*s,int n){ int m=0; for(int i=0;i<n;i++) if(s[i].q<Q_FELLR) m|=1<<s[i].n; return m==15; }
static void makePuzzle(void){
  static Clue yes_[128],no_[128]; int ny=0,nn_=0,ev=splintAt<0?-1:tale.fell; static const u8 SELF[4]={0,1,2,3};
  for(int q=Q_IS;q<QN;q++){ int na=q==Q_IS||q==Q_NOT||q>=Q_FELLR?4:q==Q_AT||q==Q_NOTAT?3:1;
    for(int n=0;n<(q>=Q_FELLR?1:4);n++)for(int a=0;a<na;a++){ Clue c={q,n,a}; if(holds(c,SELF,tale.fell)){ if(ev<0||q<Q_FELLR) yes_[ny++]=c; } else no_[nn_++]=c; } }
  for(int t=0;t<400;t++){
    Clue s[CLUE_MAX]; int n=1,one=0; s[0]=no_[rnd()%nn_];
    while(n<CLUE_MAX){ int best=-1,bs=1<<30; for(int k=0,seen_=0;k<60&&seen_<5;k++){ int j=rnd()%ny; if(!fits(s,n,yes_[j])) continue; seen_++; s[n]=yes_[j]; int o,m=count(s,n+1,&o,ev); if(m<bs){ bs=m; best=j; } }
      if(best<0) break; s[n++]=yes_[best]; count(s,n,&one,ev); if(one==1&&n>=CLUE_MIN&&covers(s,n)) break; }
    count(s,n,&one,ev); if(one!=1||n<CLUE_MIN||!covers(s,n)) continue;
    for(int i=n-1;i>0&&n>CLUE_MIN;i--){ Clue r[CLUE_MAX]; int m=0,o; for(int j=0;j<n;j++) if(j!=i) r[m++]=s[j]; count(r,m,&o,ev); if(o==1&&covers(r,m)){ for(int j=0;j<m;j++) s[j]=r[j]; n=m; } }
    if(ev>=0&&t<360){ count(s,n,&one,-1); if(one<2) continue; }                    // ślad ma być potrzebny
    nclue=n; clueLie=0; for(int i=0;i<n;i++) clue[i]=s[i]; return; }
  nclue=0; clueLie=-1;
}
static const char*const SAY[QN][4][2]={
  [Q_IS]={{"{X} nie rozstaje się z rylcem.","Rylec nosi {X}. Nikomu go nie pożycza."},{"Kompas nosi {X}.","{X} nie wypuszcza z ręki kompasu."},
    {"Flakoniki z oliwą liczy {X}.","Oliwę niesie {X}, wszystkie flakoniki w jednej torbie."},{"Młotek nosi {X}.","{X} opukuje młotkiem każdą ścianę."}},
  [Q_NOT]={{"Rylca {X} nie nosi.","{X} nigdy nie trzyma<ł|ła> rylca."},{"Kompasu {X} nie nosi.","{X} nie zna się na igle i kompasu nie dosta<ł|ła>."},
    {"Flakoników {X} nie nosi.","{X} nie pilnuje oliwy, to nie jej<go|> rzecz."},{"Młotka {X} nie nosi.","{X} nie mia<ł|ła> młotka w ręku."}},
  [Q_AT]={{"{X} zosta<ł|ła> {p} i dalej nie pójdzie.","{X} leży {p}. Nie by<ł|ła> w stanie wstać."}},
  [Q_NOTAT]={{"To nie {X} leży {p}.","{X} nie zosta<ł|ła> {p}."}},
  [Q_GONE]={{"{X} zawróci<ł|ła> ku wyjściu.","{X} posz<edł|ła> na powierzchnię po pomoc."}},
  [Q_STAYED]={{"{X} nie zawróci<ł|ła>.","{X} nie wysz<edł|ła> na powierzchnię."}},
  [Q_FELL]={{"Strop w przejściu nie runął sam. {X} podważy<ł|ła> stemple.","{X} zawali<ł|ła> za nami przejście. Umyślnie."}},
  [Q_NOTFELL]={{"{X} nie rusza<ł|ła> stempli.","Zawału nie zrobi<ł|ła> {X}."}},
  [Q_FELLR]={{"Przejście zawaliła osoba z rylcem."},{"Przejście zawaliła osoba z kompasem."},{"Przejście zawaliła osoba od flakoników."},{"Przejście zawaliła osoba z młotkiem."}},
  [Q_NOTFELLR]={{"Osoba z rylcem niczego nie zawaliła."},{"Osoba z kompasem niczego nie zawaliła."},{"Osoba od flakoników niczego nie zawaliła."},{"Osoba z młotkiem niczego nie zawaliła."}}};
static void clueText(char*b,Clue c,u32 var){
  int by=c.q==Q_IS||c.q==Q_NOT||c.q==Q_FELLR||c.q==Q_NOTFELLR?c.a:0; const char*t=SAY[c.q][by][var&1]; if(!t) t=SAY[c.q][by][0];
  fmt(b,0,t,c.n,c.a); }

// ── notatki ──
enum {K_NONE,K_SIGN,K_DOOR,K_CLUE,K_DOUBT,K_ENT,K_GAS};
static struct {char s[304]; u32 learn; int read; u8 kind,ck,cn,ca;} paper[NOTES];      // glife leżącej notatki lub mapy = numer (od 1)
static int entId,lieId;                           // entId: notatka przy wejściu; lieId: kartka, która kłamie
static u8 sketch[N],anySketch,chartOn[8];         // chartOn: mapy obejrzane i niespalone
static const char*const DOUBT[]={
  "Płomień się chyli. Przeciąg, oczywiście. Szkoda, że nie ma skąd wiać.",
  "Ogniki idą za ruchem powietrza, a powietrze za nami. To proste.",
  "Znaki czytam dziś inaczej niż wczoraj. Kąt światła albo zmęczenie.",
  "Zapyta[łem|łam] wszystkich, jaki ma kształt. Więcej nie pytam.",
  "Ktoś liczy przez sen krople. Ja nie słyszę żadnych kropli.",
  "Ten sam korytarz narysowany cztery razy. Każdy rysunek staranny i inny.",
  "Grzyby gasną, gdy przechodzimy. Światło lampek je onieśmiela, rzecz jasna.",
  "Policzy[łem|łam] flakoniki. Wyszło o jeden więcej, niż wnios[łem|łam]. Policzę jutro.",
  "Igła wskazuje północ także wtedy, gdy nikt na nią nie patrzy. Sprawdzi[łem|łam].",
  "Słyszę, jak ktoś czyta na głos do ściany.",
  "Jeśli ktoś to znajdzie: wejście jest wyjściem. Pilnuj, którędy szedłeś.",
  "Komnaty wykuto od środka. Nie rozumiem, dlaczego nikt inny się tym nie martwi."};
#define ND ((int)(sizeof DOUBT/sizeof*DOUBT))
static const char ENTRY[]="Powód wyprawy: ";
static const char*const HINT[TRAITS]={               // cecha Artefaktu, między wierszami; wejściowa notatka nigdy nie kłamie
  "Ci, którzy go nieśli, szli brzegiem i omijali wodę.","Było tu już kilka wypraw i każda miała północ gdzie indziej.","Podobno śnieg nad tą jaskinią nigdy nie leży.",
  "Stary przewodnik mówił, że wracał bez lampy, i nie chciał powiedzieć dlaczego.","Skrzynię na niego robiono dwa razy i dwa razy na nic."};
static void pickTrait(void){                         // ze skrótu ziarna, poza strumieniem losowym generatora: cecha nie zmienia jaskini
  trait=hash(seedHash,length_,61)%TRAITS; if(trait==TR_HEAVY&&!heavyOk) trait=1+hash(seedHash,length_,62)%(TRAITS-1); }
static void fillStory(void){                       // po wygenerowaniu jaskini: treść napisów, ciała i notatek
  static u8 keep[N]; int home=AT(px,py); anySketch=0; for(int i=0;i<N;i++) sketch[i]=veil[i]=0;
  makeTale();
  bfs(home,0,0); for(int i=0;i<N;i++) keep[i]=dist[i]>=0;
  for(int i=0;i<N;i++) if(T[i]==THICKET) T[i]=CAVE+50; bfs(home,0,0);     // korzenie przepuszczają, tajne przejścia nie
  for(int i=0;i<N;i++){ if(T[i]==CAVE+50) T[i]=THICKET; veil[i]=keep[i]?0:dist[i]>=0?1:2; }
  for(int k=0;k<nroute;k++) if(T[route[k]]==THICKET) veil[route[k]]=3;
  placeCrew();
  usedSigns=0; for(int id=1;id<nins;id++){ if(!ins[id].n) continue; int k=0; for(int f=0;f<ins[id].n;f+=2){ int a,c; if(!ins[id].cold||!coldDoor(ins[id].at,f,&a,&c)) fact(ins[id].at+f,ins[id].col!=B6,&a,&c); if(f&&a==ins[id].sg[0]){ a=Z_ART; c=dirOf(ins[id].at,goalAt); usedSigns|=1u<<c; } ins[id].sg[f]=a; ins[id].sg[f+1]=c; }
    for(int f=0;f<ins[id].n;f++) k=cat(ins[id].buf,k,SG[ins[id].sg[f]].g); ins[id].sign=ins[id].buf; }
  int door[8],nd_=0; for(int i=0;i<N&&nd_<8;i++) if(T[i]==DOOR) door[nd_++]=i;
  // notatka tuż przy wejściu: nie wchodzi w rachubę zwykłych notatek (te mają numery 1..nreg)
  entId=0; for(int r=1;r<=5&&!entId;r++) for(int b=-r;b<=r&&!entId;b++) for(int a=-r;a<=r&&!entId;a++){ int j=home+b*W+a; if((ab(a)!=r&&ab(b)!=r)||j<=W||j>=N-W||!bare(j)||crack[j]||nnote>=NOTES-1) continue; item(j,I_NOTE); glife[j]=++nnote; entId=nnote; }
  // kartki z ludźmi leżą tam, dokąd da się dojść bez tajemnych przejść; w razie potrzeby dokładamy kartek
  makePuzzle();
  int nreg=nnote-(entId?1:0),pos[NOTES]; for(int i=0;i<NOTES;i++) pos[i]=-1; for(int i=0;i<N;i++) if(G[i]==I_NOTE) pos[glife[i]]=i;
  int el[NOTES],ne=0; for(int id=1;id<=nreg;id++) if(pos[id]>=0&&veil[pos[id]]<2) el[ne++]=id;
  if(entId&&nnote>nreg){ for(int i=0;i<N;i++) if(G[i]==I_NOTE&&glife[i]==entId) glife[i]=NOTES-1; }                 // wejściowa na koniec numeracji, po dołożeniu
  for(int t=0;t<400&&(ne<nclue||nreg<nclue+2)&&nreg<NOTES-2;t++){ int i=spot(rf()<.5f?1:2,(int)(rf()*realLen*.85f)); if(i<0) i=spot(0,-1); if(i<0||veil[i]>1||!bare(i)) continue; item(i,I_NOTE); glife[i]=++nreg; pos[nreg]=i; el[ne++]=nreg; }
  if(entId){ for(int i=0;i<N;i++) if(G[i]==I_NOTE&&glife[i]==NOTES-1) glife[i]=nreg+1; entId=nreg+1; }
  nnote=nreg+(entId?1:0);
  for(int id=1;id<=nnote;id++){ paper[id].learn=0; paper[id].read=0; paper[id].kind=K_NONE; paper[id].ck=paper[id].cn=paper[id].ca=0; }
  if(entId){ paper[entId].kind=K_ENT; int k=cat(paper[entId].s,0,ENTRY); k=cat(paper[entId].s,k,WHY[tale.why]); k=cat(paper[entId].s,k,". "); k=cat(paper[entId].s,k,HINT[trait]); cat(paper[entId].s,k," Schodzimy dzisiaj. Jeśli nie wrócimy, niech ktoś wie, po co tu byliśmy."); }
  for(int k=ne-1;k>0;k--){ int j=rnd()%(k+1),t=el[k]; el[k]=el[j]; el[j]=t; }
  lieId=0; for(int k=0;k<nclue&&k<ne;k++){ int id=el[k]; paper[id].kind=K_CLUE; paper[id].ck=clue[k].q; paper[id].cn=clue[k].n; paper[id].ca=clue[k].a; clueText(paper[id].s,clue[k],tale.var>>k); if(k==clueLie) lieId=id; }
  int gasN=0; for(int i=0;i<N;i++) gasN+=gas[i];
  u32 want=usedSigns&~lex; int doubt=rnd()%ND,dk=0;
  for(int id=1;id<=nreg;id++){ float q=rf(); if(paper[id].kind==K_CLUE) continue;
    if(gasN){ gasN=0; paper[id].kind=K_GAS;           // gdzie zalega gaz, tam ktoś zdążył o nim napisać
      cat(paper[id].s,0,tale.var>>13&1?"Płomień zsiniał i zadrżał, choć nic nie wiało. Zasłoniliśmy lampki, zanim ktokolwiek zapytał dlaczego.":"Gdzie płomień robi się siny, tam idziemy z osłoniętą lampką. Kto nie osłania, wraca bez rękawów."); continue; }
    if(want){ int z; do z=rnd()%ZN_; while(!(want>>z&1)); if(!SG[z].note) z--; paper[id].learn=pairOf(z); want&=~pairOf(z); paper[id].kind=K_SIGN;
      fmt(paper[id].s,0,SG[z].alt&&(tale.var>>z&1)?SG[z].alt:SG[z].note,rnd()%4,0); continue; }
    if(dk<nd_&&q<.80f){ int d=door[dk++],in=-1; for(int k=0;k<4;k++){ int j=d+N4[k]; if(T[j]!=WALL&&veil[j]<2) in=j; } if(in>=0){
      int w=0; for(int b=-5;b<=5;b++)for(int a=-8;a<=8;a++){ int j=in+b*W+a; if(j<0||j>=N||own[j]!=own[in]) continue; if(O[j]==O_PIT) w=w>4?w:4; else if(O[j]==O_CRYSTAL) w=w>3?w:3; else if(depth(j)) w=w>2?w:2; else if(T[j]==PAVE) w=w>1?w:1; }
      static const char*const R[]={"Nie wszystkie ściany tu są ścianami. ","W komnacie z równą podłogą szukaj uważniej. ","W komnacie z wodą szukaj uważniej. ","W komnacie z kryształem szukaj uważniej. ","Tam, gdzie jest palenisko, szukaj uważniej. "};
      static const char*const S[]={"Skała od północy","Skała od południa","Skała od wschodu","Skała od zachodu"}; int s=worldDir(d-in==-W?0:d-in==W?2:d-in==1?1:3)-Z_N;
      int k=cat(paper[id].s,0,R[w]); k=cat(paper[id].s,k,S[s]); cat(paper[id].s,k," oddaje chłód. Pchnęliśmy ją razem."); paper[id].kind=K_DOOR; continue; } }
    paper[id].kind=K_DOUBT; fmt(paper[id].s,0,DOUBT[doubt++%ND],rnd()%4,0); }
  heard=0; for(int r=0;r<5;r++) ans[r]=-1; for(int k=0;k<8;k++) chartOn[k]=0;
}
static void readNote(int id){
  if(id<1||id>nnote) return; char b[320]; int k=cat(b,0,"„"); k=cat(b,k,paper[id].s); cat(b,k,"”"); say(b,3);
  if(paper[id].kind==K_CLUE&&paper[id].ck<Q_FELLR) heard|=1<<paper[id].cn;
  lastRead=id; learn(paper[id].learn); paper[id].read=1; }
static int suspect(void){ return nbag&&sel<nbag&&bag[sel].k==I_READ&&reach(sel)?bag[sel].life:lastRead; }   // wybrana w plecaku, a gdy to nie kartka, ostatnio przeczytana
static void accuse(void){                          // gracz wskazuje, która z przeczytanych kartek kłamie; rozstrzyga się po wyjściu
  int id=suspect(); if(!id){ say("Nie ma czego oznaczyć: najpierw przeczytaj notatkę.",0); return; }
  if(accused==id){ accused=0; say("Cofasz znak z tej kartki.",0); return; }
  accused=id; say3("Znaczysz jako kłamstwo: „",paper[id].s,"”",3); }
static void cluesRead(int*got,int*all){ *got=*all=0; for(int i=1;i<=nnote;i++) if(paper[i].kind==K_CLUE){ (*all)++; *got+=paper[i].read; } }
static void drawChart(int id){ int c=chart[id].at,f=chart[id].flip,cx=c%W,cy=c/W; anySketch=1;
  for(int y=-13;y<=13;y++)for(int x=-24;x<=24;x++){ if(x*x*.3f+y*y>172) continue; int sx=cx+(f&1?-x:x),sy=cy+(f&2?-y:y),X=cx+x,Y=cy+y; if(sx<1||sy<1||sx>=W-1||sy>=H-1||X<1||Y<1||X>=W-1||Y>=H-1) continue;
    int i=AT(sx,sy),v=0; if(!ROCK(T[i])&&T[i]!=THICKET) v=2; else for(int q=0;q<8;q++) if(!ROCK(T[i+N8[q]])) v=1; if(v) sketch[AT(X,Y)]=v; }
}
static int burnMap(int id){                         // zwraca, czy rysunek był już obejrzany; zostają tylko te z pozostałych map
  if(id<1||id>nchart) return 0; int was=chartOn[id]; chartOn[id]=0; anySketch=0; for(int i=0;i<N;i++) sketch[i]=0;
  for(int k=1;k<=nchart;k++) if(chartOn[k]) drawChart(k); return was; }
static void readMap(int id){
  if(id<1||id>nchart) return; int f=chart[id].flip; chartOn[id]=1; drawChart(id);
  say(f?"Rysunek okolicy. Na marginesie dopisek: „rysowane z pamięci”.":"Rysunek okolicy. Na marginesie dopisek: „rysowane przy kompasie”.",3); hideMem=0; }
