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
// Notatki o znakach nie wymieniają imion. Pisze je zawsze ten, kto nosi rylec: [m|f] to końcówka wg jego płci.
static const struct {const char*g,*nom,*at,*note,*alt;} SG[ZN_]={
  {"Ψ","człowiek","","Ψ to nie świecznik ani drzewo. To człowiek, który podnosi ręce. Nie wiadomo, czy wita, czy ostrzega.","Pokaza[łem|łam] Ψ reszcie, bez słowa wyjaśnienia. Człowiek, powiedzieli wszyscy naraz."},
  {"△","ogień","","Pod każdym △ jest sadza. Ktoś znaczył ogień, żeby następni nie marzli.","△ to ogień. Szukaj go tam, gdzie ktoś już raz rozpalił."},
  {"ϟ","krzemień","","Krzemienie idą do zapasu, a ja rysuję ϟ. Umowa jest prosta.","ϟ znaczy krzemień. Rysuję go staranniej, odkąd raz siedzieliśmy bez światła."},
  {"▽","oliwa","","▽ to oliwa. Wygląda jak przechylony dzbanek, jeśli ktoś bardzo chce.","Gdzie zostaje zapas oliwy, maluję ▽. Na wypadek, gdybyśmy wracali osobno."},
  {"∩","grzyb","","∩ to grzyb, nie brama. Szuka[łem|łam] tej bramy pół dnia.","∩ to grzyb. Podobno jadalny. Nikt się nie zgłosił, żeby to sprawdzić."},
  {"◉","Artefakt","","◉ ryto głębiej niż inne znaki i chyba częściej. To Artefakt. Nikomu nie musia[łem|łam] tłumaczyć.","Wszystkie drogi na tych ścianach prowadzą do ◉, czyli do Artefaktu. Nasza też."},
  {"∿","woda","przy wodzie","∿ to woda. Trzy razy sprawdzi[łem|łam] i trzy razy suszy[łem|łam] buty.","Przy ∿ zwalniamy. To woda, a po ciemku poznaje się ją dopiero nogą."},
  {"⋮","porosty","przy porostach","Długo myśla[łem|łam], że ⋮ to deszcz. To porosty. Skąd tu deszcz.","⋮ rysowano przy porostach. Czasem zostały po nich tylko czarne plamy."},
  {"⋔","korzenie","za korzeniami","⋔ to korzenie. Kto rysował ten znak, też musiał je najpierw przepalić.","Znak ⋔ stoi tam, gdzie drogę zamykają korzenie. Las nad nami jest głębszy, niż wygląda."},
  {"⊙","komnata","w komnacie","⊙ to komnata: równa podłoga i proste kąty. W środku wszyscy zaczynają szeptać.","⊙ oznacza komnatę. Położy[łem|łam] na podłodze kamyk, okrągły jak groch. Ani drgnął."},
  {"◇","kryształ","przy krysztale","◇ to kryształ. Próbowaliśmy go odłupać gołymi rękami. Wygrał.","Gdzie ◇, tam kryształ i trochę zimnego światła. Lepiej nie patrzeć wtedy na twarze."},
  {"∴","kruchy strop","za kruchym stropem","Pod ∴ się nie staje. To kruchy strop, sypie się przy każdym kroku.","∴ to kruchy strop. Od dzisiaj rysuję ten znak większy niż pozostałe."},
  {"⋈","tajne przejście","za tajnym przejściem","⋈ nie znaczy ściana. Znaczy: to nie jest ściana.","Długo mijaliśmy ⋈ bez namysłu. To tajne przejście. Pchnij skałę, której nie chcesz pchać."},
  {"☆","północ","na północ","☆ to północ, ☼ południe. Znak nazywa stronę świata, ale jej nie pokazuje. Od tego jest igła.","Gwiazda ☆ to północ, słońce ☼ południe. Kto tu rysował niebo, dawno go nie widział. Którędy to jest, powie igła."},
  {"☼","południe","na południe",0,0},
  {"◓","wschód","na wschód","◓ to wschód, ◒ zachód: słońce wstaje i siada. Kierunku szukaj na igle, nie na ścianie.","Ktoś znów poszedł za znakiem zamiast za igłą. Przypominam: ◓ to wschód, ◒ zachód. Którędy, wie tylko igła."},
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
// Dwa powody wiążą kartki jednej jaskini: po co tu zeszli (why) i dlaczego ktoś zawalił przejście (aim).
enum {WHY_SOCIETY,WHY_DEBT,WHY_LEGEND,WHY_BET};
enum {AIM_KEEP,AIM_ALONE,AIM_FEAR,AIM_NOBACK};     // Artefakt ma zostać na dole; nikt nie ma przyjść za nimi; coś szło z tyłu; nikt nie ma zawrócić
// Prawda jaskini. Osoba numer r nosi przedmiot numer r (0 rylec, 1 kompas, 2 flakoniki, 3 młotek).
// gone: kto zawrócił (nigdy geolog ani ten z kompasem), fell: kto zawalił przejście, place[r]: przy czym leży r (0 ognisko, 1 kryształ, 2 woda).
// liar: kto napisał kłamliwą kartkę, sam sprawca zawału albo ktoś, kto go kryje; late[r]: jak długo pisał r (kto zawrócił, pisał najdłużej).
static struct {u8 nm[4],why,aim,gone,fell,liar,late[4],place[4]; u32 var;} tale;
static int fem(int n){ return NAMES[tale.nm[n&3]].f; }
static const char*nameOf(int n){ return NAMES[tale.nm[n&3]].n; }
static const char*fSide,*fRoom[2];               // dla kartek o przejściach: {s} strona świata, {m} komnata, {M} komnata na początku zdania
static int fmt(char*b,int k,const char*t,int who,int place){   // {X} imię, {p} miejsce, {t} przedmiot (biernik), [m|f] i <m|f> końcówka wg płci `who`
  static const char*const P[3]={"przy wypalonym ognisku","przy krysztale","nad wodą"},*const T_[4]={"rylec","kompas","flakoniki","młotek"};
  while(*t&&k<290){
    if(*t=='{'){ char q=t[1]; k=cat(b,k,q=='X'?nameOf(who):q=='t'?T_[place&3]:q=='s'?fSide:q=='m'?fRoom[0]:q=='M'?fRoom[1]:P[place%3]); t+=3; }
    else if(*t=='['||*t=='<'){ char cl=*t=='['?']':'>'; const char*m=t+1,*p=m; while(*p!='|') p++; const char*f=p+1,*e=f; while(*e!=cl) e++;
      const char*a=fem(who)?f:m,*z=fem(who)?e:p; while(a<z) b[k++]=*a++; t=e+1; }
    else b[k++]=*t++; }
  b[k]=0; return k; }
static void makeTale(void){
  int p[4],n=0; while(n<4){ int c=rnd()%NNAME,ok=1; for(int k=0;k<n;k++) ok&=NAMES[p[k]].n[0]!=NAMES[c].n[0]; if(ok) p[n++]=c; }
  for(int k=0;k<4;k++) tale.nm[k]=p[k];
  tale.why=rnd()%4; tale.gone=rnd()%2*2; tale.fell=rnd()%4; tale.var=rnd(); tale.aim=tale.var>>20&3; north=rnd()%4;
  int q[3]={0,1,2}; for(int k=2;k>0;k--){ int j=rnd()%(k+1),t=q[k]; q[k]=q[j]; q[j]=t; }
  for(int r=0,k=0;r<4;r++) tale.place[r]=r==tale.gone?3:q[k++]; }
static u8 past_[N];                                  // czy droga do tego pola wiedzie przez zawał
static int inside(int r){ return r==tale.gone||(crew[r].at>=0&&past_[crew[r].at]); }      // kto był za zawałem: leży tam albo stamtąd zawrócił
static void whoLied(void){                       // gdy ciała już leżą: kłamie ktoś, kto był za zawałem, a kto leży przed nim, ten umarł wcześniej
  for(int r=0;r<4;r++){ int k=0; for(int o=0;o<4;o++) k+=o!=tale.gone&&o!=r&&hf(o,tale.var,67)+inside(o)<hf(r,tale.var,67)+inside(r); tale.late[r]=r==tale.gone?3:k; }
  int w[4],n=0; for(int r=0;r<4;r++) if(r!=tale.fell&&inside(r)) w[n++]=r; tale.liar=inside(tale.fell)&&(!n||hash(tale.var,1,66)%5<2)?tale.fell:n?w[hash(tale.var,2,66)%n]:tale.gone; }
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
    for(int t=0;t<600&&found<0;t++){ int i=spot(0,t<300?want:-1),in=r==tale.fell&&t<560; if(in&&t>=100){ int a=rnd()%N; for(int k=0;k<N;k++){ i=(a+k)%N; if(past_[i]&&plainAt(i)) break; } }      // sprawca zostaje po tej stronie zawału co reszta
      if(i>=0&&r==1&&t<590&&(i%W-goalAt%W)*(i%W-goalAt%W)+(i/W-goalAt/W)*(i/W-goalAt/W)<=(PULL_R+2)*(PULL_R+2)) continue;      // a kompas nie leży tam, gdzie Artefakt odciąga igłę
      if(i<0||(in&&!past_[i])||!plainAt(i)||depth(i)||veil[i]>1||!lonely(i,t<200?4:t<450?2:1)) continue;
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
static int onProp(void){ return splintAt<0?-1:tale.fell; }                  // przedmiot, którego ślad został na stemplu
static int together(const Clue*s,int n){ int one; return count(s,n,&one,onProp())>one; }      // czy wszystkie te zdania mogą być prawdą naraz
static int fits(const Clue*s,int n,Clue c){      // bez powtórek i bez zbyt wielu zdań wprost
  int is=0,at=0,gone=0,fell=0,same=0; for(int i=0;i<n;i++){ if(s[i].q==c.q&&s[i].n==c.n&&s[i].a==c.a) return 0;
    is+=s[i].q==Q_IS; at+=s[i].q==Q_AT; gone+=s[i].q==Q_GONE; fell+=s[i].q==Q_FELL||s[i].q==Q_FELLR; same+=s[i].q==c.q; }
  return !(c.q==Q_IS&&is>=1)&&!(c.q==Q_AT&&at>=2)&&!(c.q==Q_GONE&&gone>=1)&&!((c.q==Q_FELL||c.q==Q_FELLR)&&fell>=2)&&same<3; }
static int covers(const Clue*s,int n){ int m=0; for(int i=0;i<n;i++) if(s[i].q<Q_FELLR) m|=1<<s[i].n; return m==15; }
// Kłamstwo ma powód: zawsze osłania sprawcę. Mówi, że to nie jego robota albo że cudza, przypisuje komu innemu jego przedmiot (ten, którego ślad został
// na stemplu) albo daje mu alibi: że zawrócił wcześniej, a jeśli naprawdę uciekł, że został na dole.
static int shields(Clue c){
  int f=tale.fell,own_=tale.liar!=f&&c.n==tale.liar;                              // kto kryje sprawcę, nie bierze winy na siebie
  switch(c.q){ case Q_NOTFELL: case Q_STAYED: case Q_GONE: case Q_AT: return c.n==f; case Q_NOT: return c.n==f&&c.a==f; case Q_FELL: return c.n!=f&&!own_; case Q_IS: return c.n!=f&&c.a==f&&!own_; } return 0; }
static int spare(const Clue*s,int n,int ev){     // prawdziwe zdanie, bez którego rozwiązanie i tak jest jedno; 0: każde jest potrzebne (kłamliwe stoi pierwsze)
  int from=rnd()%n; for(int k=0;k<n;k++){ int i=(from+k)%n,m=0,o; if(!i) continue; Clue r[CLUE_MAX]; for(int j=0;j<n;j++) if(j!=i) r[m++]=s[j]; count(r,m,&o,ev); if(o==1) return i; } return 0; }
// Szuka, aż zagadka spełni wszystkie warunki z DOWOD.md; że zawsze jest co znaleźć, sprawdza proof-test.mjs dla każdego układu fabuły.
static int makePuzzle(void){                     // zwraca liczbę prób
  static Clue yes_[128],no_[128]; int ny=0,nn_=0,ev=onProp(); static const u8 SELF[4]={0,1,2,3};
  for(int q=Q_IS;q<QN;q++){ int na=q==Q_IS||q==Q_NOT||q>=Q_FELLR?4:q==Q_AT||q==Q_NOTAT?3:1;
    for(int n=0;n<(q>=Q_FELLR?1:4);n++)for(int a=0;a<na;a++){ Clue c={q,n,a}; if(holds(c,SELF,tale.fell)){ if(ev<0||q<Q_FELLR) yes_[ny++]=c; } else if(shields(c)) no_[nn_++]=c; } }
  for(int t=1;;t++){
    Clue s[CLUE_MAX]; int n=1,one=0; { int q,j,has=0; do{ q=1+rnd()%(QN-1); for(j=0;j<nn_;j++) has|=no_[j].q==q; }while(!has); do j=rnd()%nn_; while(no_[j].q!=q); s[0]=no_[j]; }      // każdy sposób osłaniania równie częsty
    while(n<CLUE_MAX){ int best=-1,bs=1<<30; for(int k=0,seen_=0;k<60&&seen_<5;k++){ int j=rnd()%ny; if(!fits(s,n,yes_[j])) continue; seen_++; s[n]=yes_[j]; int o,m=count(s,n+1,&o,ev); if(m<bs){ bs=m; best=j; } }
      if(best<0) break; s[n++]=yes_[best]; count(s,n,&one,ev); if(one==1&&n>=CLUE_MIN&&covers(s,n)) break; }
    count(s,n,&one,ev); if(one!=1||n<CLUE_MIN||!covers(s,n)) continue;
    for(int i;(i=spare(s,n,ev));n--) for(int j=i;j<n-1;j++) s[j]=s[j+1]; if(n<CLUE_MIN||!covers(s,n)) continue;     // żadnej zbędnej kartki
    if(ev>=0){ count(s,n,&one,-1); if(one<2) continue; }                    // ślad ma być potrzebny
    nclue=n; clueLie=0; for(int i=0;i<n;i++) clue[i]=s[i]; return t; }
}
// Każda kartka o ludziach niesie jedno zdanie zagadki, wplecione w coś, co ktoś naprawdę mógł zanotować. Reszta kartki nie mówi o przedmiotach,
// miejscach ani zawale niczego ponad to zdanie. Imię stoi zawsze w mianowniku, pierwsza osoba tylko bez końcówki rodzaju.
#define SAYN 5
static const char*const SAY[QN][4][SAYN]={
  [Q_IS]={
    {"{X} nie odłoży rylca, dopóki nie przerysuje wszystkiego. Czekamy, a oliwa się pali.","Rylec nosi {X} i nikomu go nie pożycza, nawet na chwilę.","Do późna słychać skrobanie. To {X} i rylec, bez którego nigdzie się nie rusza."},
    {"{X} co chwila wyjmuje z kieszeni kompas, patrzy i nic nie mówi. Wolelibyśmy, żeby mówi<ł|ła>.","Kompas mamy jeden i nosi go {X}. Na rozstajach robi się wtedy bardzo cicho.","{X} śpi z kompasem w zaciśniętej dłoni. Rano szkiełko jest zaparowane."},
    {"{X} niesie flakoniki i idzie na końcu, powoli. Słychać, jak dzwonią.","Oliwę wydziela {X}, po trochu, jak lekarstwo. Wszystkie flakoniki nosi w swojej torbie.","{X} owija flakoniki w koszule, a potem marznie. Nikomu innemu ich nie powierzy."},
    {"{X} stuka młotkiem w każdą ścianę i nasłuchuje. Prosiliśmy, żeby chociaż nie w nocy.","Młotek nosi {X}. Kiedy stukanie cichnie, wszyscy się odwracają.","{X} zabiera młotek nawet po wodę. Mówi, że skała lubi, jak się ją o coś pyta."}},
  [Q_NOT]={
    {"{X} prosi<ł|ła> o rylec i usłysza<ł|ła>, że to nie zabawka. Kto go nosi, ten nie pożycza.","{X} wydrapa<ł|ła> na skale swoje imię. Paznokciem, bo rylec nosi ktoś inny.","{X} nie nosi rylca i nie chce go nosić. Ktoś musi przecież patrzeć pod nogi.","{X} pyta, po co nam w ogóle rylec. Łatwo tak mówić, kiedy nosi go ktoś inny."},
    {"{X} pyta o północ częściej niż o kolację. Własnego kompasu nie ma.","Kompasu {X} nie nosi. Raz potrzyma<ł|ła> go przez godzinę i zrobiliśmy piękne koło.","Gdyby kompas nosi<ł|ła> {X}, szlibyśmy szybciej i nie tam. Dobrze, że nosi go ktoś inny.","{X} chcia<ł|ła> dostać kompas do ręki. Nie dosta<ł|ła> i do wieczora nie odezwa<ł|ła> się słowem."},
    {"{X} idzie lekko i nic przy tym nie dzwoni. Flakoniki niesie kto inny.","Flakoników {X} nie nosi. Po tym, co się stało z kubkami, nikt nie nalegał.","Lampka zgasła i {X} nie mia<ł|ła> czego dolać. Flakoniki były w cudzej torbie.","{X} dostaje oliwę tak jak wszyscy, po trochu i z przymówką. Flakoniki nosi ktoś inny."},
    {"Młotka {X} nie nosi. Stuka w skałę palcem i udaje, że to to samo.","{X} rozłupa<ł|ła> kamień kamieniem, bo młotek nosi ktoś inny. Długo to trwało.","To nie {X} stuka po nocach. Młotek nosi kto inny.","{X} siada najdalej od stukania. Mówi, że osoba z młotkiem działa <mu|jej> na nerwy."}},
  [Q_AT]={{"{X} usiad<ł|ła> {p}, tylko na chwilę. Tam już zosta<ł|ła>.","Postój {p}. Rano wstali wszyscy, a {X} już nie.","Kto pójdzie tędy po nas: {p} leży {X}. Prosimy mówić ciszej.","{X} zosta<ł|ła> {p} i dalej nie pójdzie. Idziemy wolniej, jakby to coś zmieniało.","{X} leży {p}. Nikt nie umiał powiedzieć nic mądrego, więc posiedzieliśmy w ciszy."}},
  [Q_NOTAT]={{"Ktoś leży {p}, ale to nie {X}. Podeszliśmy z lampką, żeby mieć pewność.","Z daleka wyglądało, że {p} leży {X}. Z bliska już nie. Ulga trwała krótko.","{X} nie zosta<ł|ła> {p}. Płaszcz był podobny, nic więcej.","Szukaliśmy {p}. Leżał tam kto inny, nie {X}.","To nie {X} leży {p}. Piszę to, bo już zaczęło się opowiadać inaczej."}},
  [Q_GONE]={{"{X} zawróci<ł|ła> ku wyjściu. Długo było widać światło, potem już tylko miejsce, w którym było.","{X} posz<edł|ła> na powierzchnię po pomoc. Swoją porcję zostawi<ł|ła> nam, jak ktoś, kto nie zamierza wracać.","Rano brakowało jednej osoby i jednej lampki. To {X} ruszy<ł|ła> z powrotem na powierzchnię.","{X} ma dość i wraca na powierzchnię. Zazdrościmy po kolei, każdy trochę inaczej."}},
  [Q_STAYED]={{"{X} nie zawróci<ł|ła>. Nawet nie spojrza<ł|ła> w stronę wyjścia.","Na powierzchni niech nie czekają. {X} stąd nie wysz<edł|ła>.","{X} m<ógł|ogła> zawrócić i tego nie zrobi<ł|ła>. Nie rozmawiamy o tym.","Ktoś zawrócił, ale nie {X}. Tego jednego jesteśmy pewni.","Było jeszcze którędy wracać, a {X} i tak zosta<ł|ła> na dole."}},
  // zawał: pierwsze cztery zdania podają powód, każde swój (aim), ostatnie dwa pasują zawsze
  [Q_FELL]={{"{X} zawali<ł|ła> przejście. Powiedzia<ł|ła> tylko, że Artefakt ma zostać na dole."},{"{X} zawali<ł|ła> za nami przejście, żeby nikt tu po nas nie przyszedł. Pytania zadaliśmy dopiero potem."},
    {"{X} zawali<ł|ła> przejście, bo coś za nami szło. Nikt poza tym niczego nie słyszał."},{"Była mowa o powrocie. {X} wsta<ł|ła>, wysz<edł|ła> i zawali<ł|ła> przejście. Więcej o powrocie nie mówimy."}},
  [Q_NOTFELL]={{"To nie {X} zwali<ł|ła> strop. Staliśmy obok siebie, kiedy huknęło.","{X} nie ruszy<ł|ła> stempli. Siedzia<ł|ła> z nami i liczy<ł|ła> suchary.","Gdy runęło przejście, {X} spa<ł|ła>. Trzeba było budzić.","O zawał pytaliśmy po kolei. {X} nie ma z nim nic wspólnego.","Pył na rękach mieli wszyscy, ale przejścia {X} nie zawali<ł|ła>."}},
  [Q_FELLR]={{"Imienia nie napiszę. Przejście zawalił ktoś, kto nosi {t}.","Kto nosi {t}, ten zawalił przejście. Teraz każdy patrzy sąsiadowi na ręce.","Strop nie runął sam. Pomogła mu osoba, która nosi {t}."}},
  [Q_NOTFELLR]={{"Kto nosi {t}, ten przejścia nie zawalił. Prosimy przestać szeptać.","Podejrzenie padło na osobę, która nosi {t}. Niesłusznie. Zawał zrobił kto inny.","Osoba, która nosi {t}, siedziała z nami, gdy runęło przejście."}}};
static const char*const FELL_ANY[2]={"Strop w przejściu nie runął sam. Stemple puściły, bo pomóg<ł|ła> im {X}.","Huk, pył, a potem spokój. {X} zwali<ł|ła> strop i otrzepa<ł|ła> ręce, jak po zwykłej robocie."};
static u8 told_[QN][4];                          // ile zdań danego rodzaju już padło: w jednej jaskini żadne sformułowanie się nie powtarza
static void clueText(char*b,Clue c){
  int by=c.q==Q_IS||c.q==Q_NOT?c.a:0,k=told_[c.q][by]++; const char*t;
  if(c.q==Q_FELL) t=k?FELL_ANY[(tale.var+k)&1]:SAY[Q_FELL][tale.aim][0];
  else { int n=0; while(n<SAYN&&SAY[c.q][by][n]) n++; t=SAY[c.q][by][(hash(tale.var,c.q,by)+k)%n]; }
  fmt(b,0,t,c.n,c.a); }

// Na papierze zostaje ślad po tym, co autor nosił. Ślady są zawsze prawdziwe, także na kłamliwej kartce.
static const char*const HAND[4][2]={
  {"Litery są wydrapane rylcem i natarte sadzą.","Litery wciśnięto w papier rylcem, czuć je pod palcem."},
  {"W rogu odcisnęła się okrągła koperta kompasu.","Na odwrocie jest odrysowany kompas i drobna róża wiatrów."},
  {"Papier jest tłusty i pachnie oliwą.","Tłusta plama oliwy przeszła na drugą stronę kartki."},
  {"W zgięciach siedzi skalny pył, a brzeg zgniótł obuch młotka.","Na odwrocie widać okrągły ślad po młotku."}};
static int mayWrite(Clue c,int r,int goneToo,int far){   // czy osoba r mogła uczciwie napisać takie zdanie; far: kartka leży za zawałem
  if(far&&!inside(r)) return 0;
  if(c.q<Q_FELLR&&r==c.n) return 0;              // o sobie nikt nie pisze jak o kimś obcym
  if((c.q==Q_IS||c.q==Q_NOT||c.q>=Q_FELLR)&&r==c.a) return 0;
  if(c.q>=Q_FELL&&r==tale.fell) return 0;        // sprawca o zawale milczy albo kłamie
  if(c.q==Q_STAYED&&!far) return r==tale.gone;   // kto zawrócił, ten zostawiał kartki także po drodze do wyjścia
  if(c.q==Q_GONE) return far&&tale.late[r]==2;        // zawrócenie widział ten, kto pisał najdłużej z pozostałych
  if(c.q==Q_AT||c.q==Q_NOTAT){ int d=0; while(d<4&&(d==tale.gone||tale.place[d]!=c.a)) d++; if(!far&&inside(d&3)) return r==tale.gone; return tale.late[r]>tale.late[d&3]&&!(goneToo&&tale.late[d&3]==2); }      // kto leży, już nie pisze
  return 1; }
// Kartka, która zdradza, kto ma powód kłamać. Pisze ją ktoś trzeci, zawsze prawdę, bez imion.
static const char*const BOND[6]={
  "Osoba, która nosi {t}, wie, kto zasypał przejście, i nie powie. Mówi tylko, że ten ktoś wyciągnął ją kiedyś z wody i że teraz są kwita.",
  "Pytaliśmy osobę, która nosi {t}, kogo widziała przy stemplach. Odpowiedziała, że rodziny się nie wydaje. Więcej nie pytaliśmy.",
  "Osoba, która nosi {t}, czyta nasze kartki pod światło. Boi się, że ktoś napisał prawdę o zawale. Nie o siebie się boi.",
  "Po zawale osoba, która nosi {t}, długo z kimś szeptała. Potem poprosiła o papier. Nikt nie zapytał, co chce napisać.",
  "Osoba, która nosi {t}, dała komuś słowo jeszcze na górze: cokolwiek się stanie, jedno drugiego nie wyda. No i się stało.",
  "Osoba, która nosi {t}, wie o zawale więcej, niż mówi. Zapytana wprost, zaczyna wypytywać o zdrowie."},
*const GUILT[2]={"Osoba, która nosi {t}, najgłośniej szuka winnego zawału. Szuka wszędzie, tylko nie u siebie.","Osoba, która nosi {t}, myje ręce trzeci raz. Pył z zawału dawno zszedł, a wody mamy tyle, co w kałużach."},
*const GUILT_AIM[4]={"Osoba, która nosi {t}, powtarza, że Artefakt musi zostać na dole. O zawał nikt jej nie pyta, a ona i tak odpowiada.","Osoba, która nosi {t}, prosi, żeby nie pisać o zawale. Mówi, że przejrzy kartki i sama wszystko przepisze na czysto.",
  "Osoba, która nosi {t}, odkąd runął strop, przeprasza kogoś przez sen. Rano mówi, że nic jej się nie śniło.","Osoba, która nosi {t}, pisze drugą noc z rzędu. Gdy ktoś podejdzie, zasłania kartkę ręką i mówi o pogodzie."};
static const char*bondText(void){ int h=hash(tale.var,3,66); return tale.liar!=tale.fell?BOND[(h&0xffff)%6]:(h&0xffff)%3?GUILT[h&1]:GUILT_AIM[tale.aim]; }

// ── notatki ──
enum {K_NONE,K_SIGN,K_DOOR,K_CLUE,K_TALE,K_ENT,K_GAS,K_BOND};
static struct {char s[304]; u32 learn; int read; u8 kind,ck,cn,ca,hand;} paper[NOTES];      // glife leżącej notatki lub mapy = numer (od 1); hand: czyj ślad jest na papierze (przedmiot + 1, 0: nie widać)
static int entId,lieId;                           // entId: notatka przy wejściu; lieId: kartka, która kłamie
static u8 sketch[N],anySketch,chartOn[8];         // chartOn: mapy obejrzane i niespalone
// Zapiski: pisze je jedna osoba, ta, która zawróciła, więc końcówki zawsze zgadzają się z jej płcią. Nie wymieniają imion i nie kłamią.
// Układają się od wejścia w głąb w trzy części: zejście i spór przed zawałem, koniec za nim. Wracają w nich powód wyprawy i powód zawału.
static const char*const BY_WHY[4][3][2]={
  [WHY_SOCIETY]={{"W zleceniu Towarzystwa stoi: teren łatwy, trzy dni. Podpisał to ktoś w suchych butach.","Towarzystwo prosiło, żeby rysować wszystko. Rysujemy. Papieru ubywa szybciej niż drogi."},
    {"Piszę raport dla Towarzystwa już trzeci raz. Za każdym razem wychodzi krótszy.","Rysunki dla Towarzystwa będą bez podpisów. Nikt nie chce, żeby go potem pytano, co widział."},
    {"Raport dla Towarzystwa: jaskinia jest, Artefakt jest, nas nie ma.","Towarzystwo wyśle następnych. Zostawiam te kartki dla nich, nie dla Towarzystwa."}},
  [WHY_DEBT]={{"Dług został na górze. Pierwszy raz od roku nikt z nas nie nasłuchuje pukania do drzwi.","Przy ognisku dzieliliśmy pieniądze, których jeszcze nie ma. Starczyło na dług i na dom z ogrodem."},
    {"Nikt już nie wspomina o długu. Rozmawiamy o oliwie, a to jest ta sama rozmowa.","Wierzyciel przynajmniej mówił, ile jesteśmy winni. Tutaj nikt nie podaje sumy."},
    {"Policzy[łem|łam] jeszcze raz. Za ten dług nie warto było tu schodzić. Za żaden nie warto.","Dług przejdzie na rodziny. Niech im ktoś powie, że próbowaliśmy."}},
  [WHY_LEGEND]={{"Babka mówiła: idź, aż przestaniesz słyszeć ptaki. Przestaliśmy je słyszeć dawno temu.","W opowieści za progiem miały być schody i studnia. Jest błoto. Opowieści też się starzeją."},
    {"W legendzie skarbu pilnuje ktoś z rodziny. Zawsze myśla[łem|łam], że to miało nas zachęcić.","Przypomnia[łem|łam] sobie, jak babka kończyła tę historię. Mówiła: i dlatego tam nie chodzimy."},
    {"Teraz wiem, skąd się biorą takie legendy. Ktoś wraca, a ludzie pytają o resztę.","Nie opowiem tego dzieciom. Dzieci zawsze pytają, gdzie to jest."}},
  [WHY_BET]={{"Zakład był głupi, to wiemy wszyscy. Wrócić z niczym byłoby jeszcze głupiej.","Na górze pewnie już liczą, ile stracą. My liczymy krople, bo jest co liczyć."},
    {"Można było po prostu zapłacić. Powiedzia[łem|łam] to na głos i nikt się nie zaśmiał.","Ci, którzy założyli się z nami, siedzą teraz w cieple. Zaczynam rozumieć, kto wygrał."},
    {"Zakład wygrany. Nie ma z kim podzielić się wygraną.","Nikt mi nie uwierzy. O to właśnie był ten zakład."}}};
static const char*const BY_AIM[4][2]={             // przed zawałem i po nim
  [AIM_KEEP]={"Przy ognisku padło pytanie, czy Artefakt w ogóle wolno stąd wynosić. Do rana nikt nie odpowiedział.","Przejście zasypano po to, żeby Artefakt został na dole. Rozumiem powód. Nie rozumiem, dlaczego razem z nami."},
  [AIM_ALONE]={"Ktoś pyta co wieczór, ile osób wie o tej jaskini. To już nie brzmi jak ciekawość.","Przejście zasypano, żeby nikt tu po nas nie przyszedł. Nikt nie przyszedł."},
  [AIM_FEAR]={"Idziemy szybciej, niż trzeba. Echo kroków milknie chwilę po nas zamiast razem z nami.","Przejście zasypano, żeby zatrzymać to, co szło z tyłu. Obejrza[łem|łam] ślady. Były tylko nasze."},
  [AIM_NOBACK]={"Połowa chce wracać, połowa iść dalej. Nikt nie powiedział głośno, kto o tym decyduje.","Przejście zasypano, żeby nikt nie zawrócił. Głazy da się odgarnąć, jeśli komuś bardzo zależy."}};
static const char*const BY_TRAIT[TRAITS]={         // przy Artefakcie: ta sama cecha, o której kartka przy wejściu wie tylko ze słyszenia
  "Artefakt podnieśliśmy we dwójkę i odłożyliśmy bez słowa. Ręce bolą do dziś.","Przy Artefakcie igła zapomina, czego szuka. Kręci się jak pies, zanim się położy.","Skała wokół Artefaktu jest sucha i ciepła. Ognia nikt tam nie palił.",
  "Zgasiliśmy lampki, a cienie zostały na ścianie. Nikt się nie odwrócił, żeby sprawdzić, skąd pada światło.","Owijaliśmy Artefakt w koc na trzy sposoby. Za każdym razem coś wystawało."};
#define ANYN 7
static const char*const ANY[3][ANYN]={
  {"Wejście wygląda stąd jak moneta na dnie studni. Za następnym zakrętem zniknie.","Ktoś zagwizdał. Jaskinia oddała melodię o ton niżej i nikt już nie gwiżdże.","Zapamiętaj, którędy idziesz. Wejście i wyjście to tutaj te same drzwi.",
   "Śniadanie po ciemku, dla oszczędności. Smakowało lepiej, niż wyglądało.","Rzucamy kamyki w ciemność i słuchamy. Ostatniego nie było słychać wcale.","Grzyby przygasają, gdy przechodzimy. Światło lampek je onieśmiela, rzecz jasna.","Kłócimy się o to, kto idzie pierwszy. Każdy chce być drugi."},
  {"Ten sam korytarz narysowany cztery razy. Każdy rysunek staranny i każdy inny.","Płomień się chyli. Przeciąg, oczywiście. Szkoda, że nie ma skąd wiać.","Ogniki idą za ruchem powietrza, a powietrze za nami. To proste. Proszę już o to nie pytać.",
   "Zapyta[łem|łam] wszystkich, jaki kształt ma Artefakt. Każdy odpowiedział od razu i każdy inaczej.","Flakoników wychodzi o jeden więcej, niż wnieśliśmy. Nikt się nie przyznaje.","Komnaty wykuto od środka. Nie rozumiem, dlaczego nikt inny się tym nie martwi.","Ktoś liczy przez sen krople. Ja nie słyszę żadnych kropli."},
  {"Kartki leżą po całej jaskini i jedna z nich kłamie. Kto ją pisał, ten wie po co.","Mówię do nich jak zwykle i jak zwykle nikt nie odpowiada. Dawniej to był nasz żart.","Powietrze pachnie deszczem. Nie wiem, czy to pamięć, czy wyjście.","Jeśli wyjdę, powiem, że zabłądziliśmy. To brzmi lepiej niż prawda i mieści się w jednym zdaniu.",
   "Słyszę, jak ktoś czyta na głos do ściany. Potem poznaję, że to ja.","Znam już tę ciemność na pamięć. Obawiam się, że ona mnie też.","Zostawiam tę kartkę, żeby lżej się szło. Nie pomogło."}};
static const char*const GAS_[4]={"Płomień zsiniał i zadrżał, choć nic nie wiało. Zasłoniliśmy lampki, zanim ktokolwiek zapytał dlaczego.","Gdzie płomień robi się siny, tam idziemy z osłoniętą lampką. Kto nie osłania, wraca bez rękawów.",
  "W bocznej odnodze powietrze było ciężkie i mdłe, a płomień siny. Zawróciliśmy. Nie wszystko trzeba wiedzieć.","Brwi odrosną. Od dzisiaj, gdy płomień sinieje, najpierw zasłaniamy lampkę, a dopiero potem rozmawiamy."};
#define DOORN 4
static const char*const DOOR_[2][DOORN]={         // tajne przejście: gdy nie ma się czego uchwycić i gdy w pobliżu jest coś, po czym poznać miejsce
  {"Nie wszystkie ściany tu są ścianami. Skała od {s} oddaje chłód. Pchnęliśmy ją razem i ustąpiła.","Oparliśmy się o skałę od {s}, żeby odpocząć. Ustąpiła. Tyle było odpoczynku.","Kurz pod skałą od {s} leży łukiem, jak pod drzwiami. Drzwi nie widać.","Korytarz kończy się za wcześnie. Skała od {s} jest zimniejsza niż reszta. Takie trzeba pchać."},
  {"{M} skała od {s} oddaje chłód. Pchnęliśmy ją razem i ustąpiła.","{M} opukaliśmy wszystkie ściany po kolei. Ta od {s} odpowiedziała pusto.","Ciągnie po kostkach, choć {m} nie widać żadnego otworu. Wieje spod skały od {s}.","{M} skała od {s} jest wytarta na wysokości dłoni. Tyle rąk się nie myli."}};
static const char*const ENTRY[4][2]={              // notatka przy wejściu: tylko powód wyprawy, a {h} to jedno zdanie o cesze Artefaktu
  [WHY_SOCIETY]={"Towarzystwo naukowe zapłaciło z góry i czeka na Artefakt, nie na wymówki. {h} Schodzimy dzisiaj. Gdybyśmy nie wrócili, proszę odesłać im tę kartkę.","Zlecenie Towarzystwa mieści się w jednym zdaniu: przynieść Artefakt. {h} O tym w zleceniu nie ma ani słowa. Schodzimy dzisiaj."},
  [WHY_DEBT]={"Artefakt z dna tej jaskini jest wart tyle co nasz dług. Innego sposobu nie ma, szukaliśmy. {h} Schodzimy dzisiaj. Kto to znajdzie, niech nie mówi wierzycielom.","Kto wróci stąd z Artefaktem, spłaci każdy dług. Tak to sobie policzyliśmy. {h} Tego policzyć nie umiemy. Schodzimy dzisiaj."},
  [WHY_LEGEND]={"W naszej rodzinie opowiada się o Artefakcie, którego nikt nie wyniósł na światło. {h} Schodzimy sprawdzić, czy to tylko legenda. Jeśli nie wrócimy, to nie była.","Dziadek powtarzał legendę o Artefakcie jak pacierz, a rodzina kiwała głowami. {h} To też kazał zapamiętać. Schodzimy dzisiaj."},
  [WHY_BET]={"Poszło o zakład, że ta jaskinia istnieje i że leży w niej Artefakt. Połowa zakładu już wygrana. {h} Po drugą połowę schodzimy dzisiaj.","Zakład stanął przy świadkach: wracamy z Artefaktem albo stawiamy kolacje do końca życia. {h} O tym przy stole nikt nie wspomniał. Schodzimy dzisiaj."}};
static const char*const HINT[TRAITS]={               // cecha Artefaktu, między wierszami; wejściowa notatka nigdy nie kłamie
  "Ci, którzy nieśli Artefakt, szli podobno brzegiem i omijali wodę.","Było tu już kilka wypraw i każda zapisała północ gdzie indziej.","Śnieg podobno nigdy nie leży nad tą jaskinią.",
  "Stary przewodnik mówił, że wracał stąd bez lampy, i nie chciał powiedzieć jak.","Skrzynię na Artefakt stolarz robił dwa razy i dwa razy na nic."};
static u16 deep_[N];                                 // jak daleko od wejścia, licząc krokami (za tajnym przejściem najdalej)
static int spread(int*id,int n,const int*pos){       // porządkuje kartki od wejścia w głąb, z odrobiną przypadku
  float d[NOTES]; for(int k=0;k<n;k++) d[k]=deep_[pos[id[k]]]*(.85f+.3f*hf(id[k],tale.var,63));
  for(int a=1;a<n;a++) for(int b=a;b>0&&d[b]<d[b-1];b--){ float t=d[b]; d[b]=d[b-1]; d[b-1]=t; int u=id[b]; id[b]=id[b-1]; id[b-1]=u; } return n; }
static const char*taleText(int part,int k){          // k-ty zapisek danej części; pierwsze dwa niosą wątki, dalsze to drobiazgi
  u32 v=tale.var>>(part*3); const char*why=BY_WHY[tale.why][part][v&1],*why2=BY_WHY[tale.why][part][~v&1]; int any=hash(tale.var,part,64)%ANYN;
  if(!part) return k==0?why:k==2?why2:ANY[0][(any+k)%ANYN];
  int first=v>>1&1; if(k<2) return k==first?BY_AIM[tale.aim][part-1]:why;
  if(part==2){ if(k==2) return BY_TRAIT[trait]; k--; } return ANY[part][(any+k)%ANYN]; }
static void pickTrait(void){                         // ze skrótu ziarna, poza strumieniem losowym generatora: cecha nie zmienia jaskini
  trait=hash(seedHash,length_,61)%TRAITS; if(trait==TR_HEAVY&&!heavyOk) trait=1+hash(seedHash,length_,62)%(TRAITS-1); }
static void fillStory(void){                       // po wygenerowaniu jaskini: treść napisów, ciała i notatek
  static u8 keep[N]; int home=AT(px,py); anySketch=0; for(int i=0;i<N;i++) sketch[i]=veil[i]=0;
  makeTale();
  for(int i=0;i<N;i++){ deep_[i]=T[i]; if(T[i]==THICKET) T[i]=CAVE+50; else if(T[i]==CAVE) T[i]=WALL; } bfs(home,0,0); for(int i=0;i<N;i++){ T[i]=deep_[i]; past_[i]=dist[i]<0; }
  bfs(home,0,0); for(int i=0;i<N;i++) keep[i]=dist[i]>=0;
  for(int i=0;i<N;i++) if(T[i]==THICKET) T[i]=CAVE+50; bfs(home,0,0);     // korzenie przepuszczają, tajne przejścia nie
  for(int i=0;i<N;i++){ if(T[i]==CAVE+50) T[i]=THICKET; veil[i]=keep[i]?0:dist[i]>=0?1:2; deep_[i]=dist[i]>=0?dist[i]:65535; past_[i]&=veil[i]<2; }
  { int n=0,d=-1; for(int i=0;i<N;i++){ n+=past_[i]; if(T[i]==CAVE&&veil[i]<2&&(d<0||deep_[i]<d)) d=deep_[i]; }          // zawał, który da się obejść, niczego nie zamyka: liczy się wtedy odległość
    if(n<30&&d>=0) for(int i=0;i<N;i++) past_[i]=veil[i]<2&&deep_[i]>d; }
  for(int k=0;k<nroute;k++) if(T[route[k]]==THICKET) veil[route[k]]=3;
  placeCrew(); whoLied();
  usedSigns=0; for(int id=1;id<nins;id++){ if(!ins[id].n) continue; int k=0; for(int f=0;f<ins[id].n;f+=2){ int a,c; if(!ins[id].cold||!coldDoor(ins[id].at,f,&a,&c)) fact(ins[id].at+f,ins[id].col!=B6,&a,&c); if(f&&a==ins[id].sg[0]){ a=Z_ART; c=dirOf(ins[id].at,goalAt); usedSigns|=1u<<c; } ins[id].sg[f]=a; ins[id].sg[f+1]=c; }
    for(int f=0;f<ins[id].n;f++) k=cat(ins[id].buf,k,SG[ins[id].sg[f]].g); ins[id].sign=ins[id].buf; }
  int door[8],nd_=0; for(int i=0;i<N&&nd_<8;i++) if(T[i]==DOOR) door[nd_++]=i;
  // notatka tuż przy wejściu: nie wchodzi w rachubę zwykłych notatek (te mają numery 1..nreg)
  entId=0; for(int r=1;r<=5&&!entId;r++) for(int b=-r;b<=r&&!entId;b++) for(int a=-r;a<=r&&!entId;a++){ int j=home+b*W+a; if((ab(a)!=r&&ab(b)!=r)||j<=W||j>=N-W||!bare(j)||crack[j]||nnote>=NOTES-1) continue; item(j,I_NOTE); glife[j]=++nnote; entId=nnote; }
  // kartki z ludźmi leżą tam, dokąd da się dojść bez tajemnych przejść; w razie potrzeby dokładamy kartek
  makePuzzle();
  int nreg=nnote-(entId?1:0),pos[NOTES]; for(int i=0;i<NOTES;i++) pos[i]=-1; for(int i=0;i<N;i++) if(G[i]==I_NOTE) pos[glife[i]]=i;
  int extra=4+ci(realLen/150,0,5),nf=0,np=0,el[NOTES],ne=0,late=clue[clueLie].q<Q_FELL;       // late: kłamstwo o czymś innym niż zawał, ale napisane po nim; extra: tyle kartek zostaje na powód kłamstwa, zapiski, znaki, przejścia i gaz; nf: zdania o zawale; np: kartki za zawałem
  for(int k=0;k<nclue;k++) nf+=clue[k].q>=Q_FELL;
  nf+=late;
  for(int id=1;id<=nreg;id++) if(pos[id]>=0&&veil[pos[id]]<2){ el[ne++]=id; np+=past_[pos[id]]; }
  if(entId&&nnote>nreg){ for(int i=0;i<N;i++) if(G[i]==I_NOTE&&glife[i]==entId) glife[i]=NOTES-1; }                 // wejściowa na koniec numeracji, po dołożeniu
  for(int t=0;t<600&&(ne<nclue+2||nreg<nclue+extra||(np<nf+3&&t<300))&&nreg<NOTES-2;t++){ int over=np<nf+3&&t<300; int i=spot(rf()<.5f?1:2,(int)(rf()*realLen*.85f)); if(i<0) i=spot(0,-1);
    if(over&&t>=200){ int a=rnd()%N; for(int k=0;k<N;k++){ i=(a+k)%N; if(past_[i]&&bare(i)&&!crack[i]) break; } }      // za zawałem bywa ciasno
    if(i<0||veil[i]>1||!bare(i)||(over&&!past_[i])) continue; np+=past_[i]; item(i,I_NOTE); glife[i]=++nreg; pos[nreg]=i; el[ne++]=nreg; }
  for(int i=0;i<N&&ne<nclue&&nreg<NOTES-2;i++) if(veil[i]<2&&bare(i)&&!crack[i]){ item(i,I_NOTE); glife[i]=++nreg; pos[nreg]=i; el[ne++]=nreg; }      // żadna kartka zagadki nie może przepaść
  if(entId){ for(int i=0;i<N;i++) if(G[i]==I_NOTE&&glife[i]==NOTES-1) glife[i]=nreg+1; entId=nreg+1; }
  nnote=nreg+(entId?1:0);
  for(int id=1;id<=nnote;id++){ paper[id].learn=0; paper[id].read=0; paper[id].kind=K_NONE; paper[id].ck=paper[id].cn=paper[id].ca=paper[id].hand=0; }
  if(entId){ paper[entId].kind=K_ENT; const char*t=ENTRY[tale.why][tale.var>>9&1],*h=t; while(h[0]!='{') h++; char*b=paper[entId].s; int k=0; for(;t<h;t++) b[k++]=*t; k=cat(b,k,HINT[trait]); cat(b,k,h+3); }
  for(int k=ne-1;k>0;k--){ int j=rnd()%(k+1),t=el[k]; el[k]=el[j]; el[j]=t; }
  // o zawale pisano już za nim, a kłamać też nie było przedtem po co; resztę po kolei: kto co nosi, dalej kto został, a kto zawrócił
  for(int q=0;q<QN;q++) for(int k=0;k<4;k++) told_[q][k]=0;
  int ord[CLUE_MAX],m_=nclue<ne?nclue:ne,o_=0; if(nf>m_) nf=m_;
  for(int q=0;q<3;q++) for(int k=0;k<nclue;k++) if((clue[k].q>=Q_FELL||(late&&k==clueLie)?0:clue[k].q<=Q_NOT?1:2)==q) ord[o_++]=k;
  for(int k=0;k<nf;k++) for(int j=k;j<ne;j++) if(past_[pos[el[j]]]){ int t=el[k]; el[k]=el[j]; el[j]=t; break; }
  for(int a=0;a<2;a++){ int left=0,j=nf,z=m_; for(int k=m_;k<ne;k++) left+=past_[pos[el[k]]]; while(j<m_&&!past_[pos[el[j]]]) j++; while(z<ne&&past_[pos[el[z]]]) z++; if(left<2&&j<m_&&z<ne){ int t=el[j]; el[j]=el[z]; el[z]=t; } }     // za zawałem zostają dwie kartki: na zapisek i na tę o powodzie kłamstwa
  spread(el+nf,m_-nf,pos);
  lieId=0; for(int k=0;k<m_;k++){ int id=el[k]; Clue c=clue[ord[k]]; paper[id].kind=K_CLUE; paper[id].ck=c.q; paper[id].cn=c.n; paper[id].ca=c.a; clueText(paper[id].s,c); if(ord[k]==clueLie) lieId=id; }
  { Clue his[CLUE_MAX]; int hn=0,goneToo=0,twin=0; for(int k=0;k<nclue;k++) goneToo|=clue[k].q==Q_GONE&&k!=clueLie;                       // ślady autorów; kto skłamał, ten napisał też choć jedną prawdziwą kartkę, jeśli się da
    if(lieId){ paper[lieId].hand=tale.liar+1; his[hn++]=clue[clueLie]; }                                         // his: kartki kłamcy; razem z kłamstwem muszą brzmieć jak prawda
    for(int a=0;a<2;a++) for(int k=0;k<m_;k++){ int id=el[k],c_=0,w[4]; if(id==lieId||paper[id].hand) continue; Clue c=clue[ord[k]]; int far=past_[pos[id]],own_=mayWrite(c,tale.liar,goneToo,far); his[hn]=c; own_=own_&&together(his,hn+1);
      if(!a){ if(!twin&&own_){ twin=1; hn++; paper[id].hand=tale.liar+1; } continue; }
      for(int r=0;r<4;r++) if(r==tale.liar?own_:mayWrite(c,r,goneToo,far)) w[c_++]=r;
      if(c_){ int r=w[hash(tale.var,id,68)%c_]; paper[id].hand=r+1; hn+=r==tale.liar; } } }
  int gasN=0; for(int i=0;i<N;i++) gasN+=gas[i];
  u32 want=usedSigns&~lex; int dk=0,dn[2]={0,0},rest[NOTES],nr=0,tales[NOTES],nt=0;
  for(int id=1;id<=nreg;id++) if(paper[id].kind!=K_CLUE&&pos[id]>=0) rest[nr++]=id;
  spread(rest,nr,pos); int keepT=nr>5?3:nr>2?2:nr>1; for(int k=0;k<keepT;k++){ int j=keepT>1?k*(nr-1)/(keepT-1):nr/2; paper[rest[j]].kind=K_TALE; }     // pierwsza, ostatnia i środkowa kartka to zawsze zapiski
  { int b=-1; for(int k=0;k<nr;k++) if(past_[pos[rest[k]]]&&(b<0||paper[rest[k]].kind!=K_TALE||paper[b].kind==K_TALE)) b=rest[k]; if(b<0&&nr) b=rest[nr-1];
    if(b>=0&&lieId){ int w[4],n=0; for(int r=0;r<4;r++) if(r!=tale.liar&&r!=tale.fell&&(inside(r)||!past_[pos[b]])) w[n++]=r; paper[b].kind=K_BOND; paper[b].hand=n?w[hash(tale.var,4,66)%n]+1:0; fmt(paper[b].s,0,bondText(),0,tale.liar); } }
  for(int side=0;side<2;side++){ int have=0,c=-1; for(int k=0;k<nr;k++) if(past_[pos[rest[k]]]==side&&paper[rest[k]].kind!=K_BOND){ c=rest[k]; have|=paper[c].kind==K_TALE; } if(!have&&c>=0) paper[c].kind=K_TALE; }     // i po obu stronach zawału
  for(int k=nr-1;k>0;k--){ int j=rnd()%(k+1),t=rest[k]; rest[k]=rest[j]; rest[j]=t; }
  for(int q=0;q<nr;q++){ int id=rest[q]; float luck=rf(); if(paper[id].kind==K_BOND) continue; if(paper[id].kind==K_TALE){ tales[nt++]=id; continue; }
    if(gasN){ gasN=0; paper[id].kind=K_GAS; cat(paper[id].s,0,GAS_[tale.var>>13&3]); continue; }          // gdzie zalega gaz, tam ktoś zdążył o nim napisać
    if(want){ int z; do z=rnd()%ZN_; while(!(want>>z&1)); if(!SG[z].note) z--; paper[id].learn=pairOf(z); want&=~pairOf(z); paper[id].kind=K_SIGN;
      fmt(paper[id].s,0,SG[z].alt&&(tale.var>>z&1)?SG[z].alt:SG[z].note,0,0); continue; }
    if(dk<nd_&&luck<.80f){ int d=door[dk++],in=-1; for(int k=0;k<4;k++){ int j=d+N4[k]; if(T[j]!=WALL&&veil[j]<2) in=j; } if(in>=0){
      int w=0; for(int b=-5;b<=5;b++)for(int a=-8;a<=8;a++){ int j=in+b*W+a; if(j<0||j>=N||own[j]!=own[in]) continue; if(O[j]==O_PIT) w=w>4?w:4; else if(O[j]==O_CRYSTAL) w=w>3?w:3; else if(depth(j)) w=w>2?w:2; else if(T[j]==PAVE) w=w>1?w:1; }
      static const char*const R[5][2]={{"",""},{"w komnacie z równą podłogą","W komnacie z równą podłogą"},{"w komnacie z wodą","W komnacie z wodą"},{"w komnacie z kryształem","W komnacie z kryształem"},{"tam, gdzie jest palenisko,","Tam, gdzie jest palenisko,"}};
      static const char*const S[]={"północy","południa","wschodu","zachodu"}; fSide=S[worldDir(d-in==-W?0:d-in==W?2:d-in==1?1:3)-Z_N]; fRoom[0]=R[w][0]; fRoom[1]=R[w][1];
      fmt(paper[id].s,0,DOOR_[w>0][(hash(tale.var,w>0,65)+dn[w>0]++)%DOORN],0,0); paper[id].kind=K_DOOR; continue; } }
    paper[id].kind=K_TALE; tales[nt++]=id; }
  spread(tales,nt,pos); int num[3]={0,0,0},nb=0,b_=0; for(int k=0;k<nt;k++) nb+=!past_[pos[tales[k]]];
  for(int k=0;k<nt;k++){ int part=past_[pos[tales[k]]]?2:b_++*2>=nb-1&&nb>1?1:0; fmt(paper[tales[k]].s,0,taleText(part,num[part]++),tale.gone,0); }     // zejście, spór, a za zawałem koniec
  heard=0; for(int r=0;r<5;r++) ans[r]=-1; for(int k=0;k<8;k++) chartOn[k]=0;
}
static void readNote(int id){
  if(id<1||id>nnote) return; char b[320]; int k=cat(b,0,"„"); k=cat(b,k,paper[id].s); k=cat(b,k,"”"); if(paper[id].hand){ k=cat(b,k," "); cat(b,k,HAND[paper[id].hand-1][hash(tale.var,id,69)&1]); } say(b,3);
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
