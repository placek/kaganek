// KAGANEK — słownik znaków, notatki i mapy ekspedycji (włączane do core.c).
// Fabuła jest proceduralna: z ziarna powstaje czwórka z imionami, płcią i rolami (Z: znaki, M: mapy, P: zapasy, G: geolog, sceptyk),
// powód wyprawy, kto prowadzi, na ile dni zeszli i kto zniknął pierwszy (ten leży w jaskini). To jest prawda tej jaskini.
// Przy wejściu leży notatka prowadzącego, dalej kolejne notatki opowiadają tę samą historię w porządku od płytkich do głębokich.
// Kłamie dokładnie jedna notatka (tale.fact kontra paper[].cv, albo kartka przy ciele); wszystkie inne zgadzają się z prawdą i z notatką przy wejściu.
// Znaki nigdy nie kłamią: stare, ryte mówią o miejscach, świeże, ochrą, o zapasach. Notatki o przejściach też są prawdziwe.
// Mapy czwórki są wierne w pierwszej połowie drogi; głębiej igła krążyła i rysunek jest odbity albo obrócony.
enum {Z_MAN,Z_FIRE,Z_FLINT,Z_OIL,Z_SHROOM,Z_ART,Z_WATER,Z_GRASS,Z_ROOTS,Z_HALL,Z_CRYSTAL,Z_ROOF,Z_DOOR,Z_N,Z_S,Z_E,Z_W,ZN_};
// Teksty notatek: {0}-{3} imię osoby w roli, {s} podpis autora (inicjał), {v} wartość twierdzenia, {w} powód, {d} dni, {L} prowadzący;
// [m|f] końcówka wg płci autora, <k|m|f> wg płci osoby k (0-3, v: wartość twierdzenia). Przykład: „zmoczy<1|ł|ła>”.
static const struct {const char*g,*nom,*at,*note,*alt;} SG[ZN_]={
  {"Ψ","człowiek","","Ψ to człowiek. Najpierw myśla[łem|łam], że świecznik. {s}","Ψ to człowiek. {3} twierdzi<3|ł|ła>, że to drzewo. Drzewa tu nie rosną. {s}"},
  {"△","ogień","","△ znaczy ogień. Przy każdym leżała pochodnia albo popiół. {s}","△ to ogień. Szukaj go tam, gdzie ktoś już raz rozpalił. {s}"},
  {"ϟ","krzemień","","{2} chowa krzemienie, ja rysuję ϟ. Umowa jest prosta. {s}","ϟ to krzemień. {2} wciąż mówi, że ma ich za mało. {s}"},
  {"▽","oliwa","","▽ to oliwa. Znak wygląda jak przechylony dzbanek, jeśli się uprzeć. {s}","▽ to oliwa. {2} liczy ją co wieczór, za każdym razem inaczej. {s}"},
  {"∩","grzyb","","∩ to grzyb, nie brama. Straci[łem|łam] na to pół dnia. {s}","∩ to grzyb. {3} twierdzi, że jadalny. Nikt nie sprawdza. {s}"},
  {"◉","Artefakt","","◉ jest wszędzie i nikt go nie objaśnia. Zaczęliśmy mówić na to Artefakt. {s}","◉ to Artefakt. Nie ma na to dowodu, ale tak mówimy. {s}"},
  {"∿","woda","przy wodzie","∿ to woda. Trzy razy sprawdzi[łem|łam], trzy razy zmoczy[łem|łam] buty. {s}","∿ to woda. {1} narysowa<1|ł|ła> ją na mapie i też zmoczy<1|ł|ła> buty. {s}"},
  {"⋮","trawa","przy trawie","⋮ rysowano tam, gdzie rośnie trawa. Także tam, gdzie już nie rośnie. {s}","⋮ to trawa. Jak w ogrodzie, tylko bez ogrodnika. {s}"},
  {"⋔","korzenie","za korzeniami","⋔ to korzenie. Widzę ten znak tam, gdzie dalej trzeba było coś spalić. {s}","⋔ to korzenie. Gdzie one, tam trzeba ognia albo cierpliwości. {s}"},
  {"⊙","komnata","w komnacie","⊙ to komnata. Prawdziwa, z równą podłogą. {s}","⊙ to komnata. {3} przyłoży<3|ł|ła> poziomicę do podłogi i nie uwierzy<3|ł|ła> własnym oczom. {s}"},
  {"◇","kryształ","przy krysztale","◇ to kryształ. Nie odłupuj. {2} próbowa<2|ł|ła>. {s}","◇ to kryształ. {2} chcia<2|ł|ła> go wynieść, ale go nie ruszy<2|ł|ła>. {s}"},
  {"∴","kruchy strop","za kruchym stropem","Pod ∴ się nie stoi. Strop nad nim sypie się przy każdym kroku. {s}","∴ to kruchy strop. {1} narysowa<1|ł|ła> go na mapie dwa razy, żeby nikt nie zapomniał. {s}"},
  {"⋈","tajne przejście","za tajnym przejściem","⋈ nie znaczy ściana. Znaczy: to nie jest ściana. {s}","⋈ to tajne przejście. Pchnij skałę, której nie chcesz pchać. {s}"},
  {"⊤","północ","na północ","⊤ jest od strony północy, ⊥ od południa. Tak twierdzi<1|ł|ła> {1}, dopóki ufa<1|ł|ła> igle. {s}","⊤ to północ, ⊥ południe. Zapisuję, żeby nikt potem nie zaprzeczał. {s}"},
  {"⊥","południe","na południe",0,0},
  {"⊢","wschód","na wschód","⊢ na wschód, ⊣ na zachód. Kreska pokazuje, dokąd iść, a nie skąd. {s}","⊢ to wschód, ⊣ zachód. Kreska wskazuje cel, nie początek. Powtarzam, bo ktoś znów spytał. {s}"},
  {"⊣","zachód","na zachód",0,0}};
static u32 lex; static int lexNew;              // poznane znaki; przechodzą do następnych wypraw (JS przechowuje)
EXPORT(set_lex) void set_lex(u32 v){ lex=v&((1u<<ZN_)-1); }
static u32 pairOf(int z){ return z>=Z_E?3u<<Z_E:z>=Z_N?3u<<Z_N:1u<<z; }
static void learn(u32 m){
  u32 n=m&~lex; if(!n) return; lex|=m; lexNew=1; char b[200]; int k=cat(b,0,"Znasz teraz: "),c=0;
  for(int z=0;z<ZN_;z++) if(n>>z&1){ if(c++) k=cat(b,k,", "); k=cat(b,k,SG[z].g); k=cat(b,k," "); k=cat(b,k,SG[z].nom); } cat(b,k,"."); say(b,0); }

// ── napisy ──
static int dirOf(int from,int to){ float dx=(to%W-from%W)*.6f; int dy=to/W-from/W; return ab(dx)>ab(dy)?(dx>0?Z_E:Z_W):(dy>0?Z_S:Z_N); }
static int phrase(char*b,int k,int a,int c){      // „krzemień przy wodzie”, a nieznane znaki jako …
  int ka=lex>>a&1,kc=lex>>c&1; k=cat(b,k,ka?SG[a].nom:"…"); k=cat(b,k," "); return cat(b,k,kc?SG[c].at:"…"); }
static const char*insText(int id,int full){
  static char b[320]; if(!ins[id].n) return ins[id].text; int k=0,miss=0,any=0; for(int f=0;f<ins[id].n;f++) any|=lex>>ins[id].sg[f]&1;
  if(!any){ k=cat(b,0,ins[id].col==ORANGE?"Ochrą, świeżo: ":"Ryte dawno: "); k=cat(b,k,ins[id].sign); if(full){ k=cat(b,k,". "); cat(b,k,ins[id].text); } else cat(b,k,", nie znasz tych znaków"); return b; }
  if(full){ k=cat(b,k,ins[id].col==ORANGE?"Ochrą, świeżo: ":"Ryte dawno: "); k=cat(b,k,ins[id].sign); k=cat(b,k,"  „"); } else k=cat(b,k,ins[id].col==ORANGE?"ochrą: ":"ryte: ");
  for(int f=0;f<ins[id].n;f+=2){ if(f) k=cat(b,k,", "); k=phrase(b,k,ins[id].sg[f],ins[id].sg[f+1]); miss|=!(lex>>ins[id].sg[f]&lex>>ins[id].sg[f+1]&1); }
  if(full){ k=cat(b,k,"”."); if(miss){ k=cat(b,k," "); cat(b,k,ins[id].text); } } return b; }
static u8 veil[N];                                // 0 dostępne od razu, 1 za korzeniami, 2 za tajnym przejściem
static int nearT(int i,int r,int what){ for(int b=-r;b<=r;b++)for(int a=-r-1;a<=r+1;a++){ int j=i+b*W+a; if(j<0||j>=N) continue; if(what==Z_WATER?depth(j)>0:what==Z_GRASS?T[j]==GRASS||T[j]==TALL:what==Z_CRYSTAL?O[j]==O_CRYSTAL:0) return 1; } return 0; }
static int placeOf(int from,int i){
  int here=2; for(int k=0;k<8;k++){ int j=from+N8[k]; if(!ROCK(T[j])&&veil[j]<here) here=veil[j]; }                 // skąd czytamy: po której stronie przeszkód
  if(veil[i]==2&&here<2) return Z_DOOR; if(veil[i]==1&&!here) return Z_ROOTS;
  if(nearT(i,2,Z_CRYSTAL)) return Z_CRYSTAL; if(nearT(i,2,Z_WATER)) return Z_WATER; if(T[i]==PAVE) return Z_HALL; if(nearT(i,1,Z_GRASS)) return Z_GRASS; return dirOf(from,i); }
static int thingAt(int i){ switch(G[i]){ case I_FLINT:return Z_FLINT; case I_FLASK:return Z_OIL; case I_SHROOM:return Z_SHROOM; case I_TORCH:return Z_FIRE; } return O[i]==O_BODY?Z_MAN:O[i]==O_PIT?Z_FIRE:-1; }
static int landmark(int i){ return T[i]==DOOR?Z_DOOR:O[i]==O_CRYSTAL?Z_CRYSTAL:crack[i]?Z_ROOF:T[i]==WAIST||T[i]==DEEP?Z_WATER:T[i]==PAVE&&own[i]!=code(&nd[nk])?Z_HALL:T[i]==THICKET&&veil[i]==3?Z_ROOTS:-1; }
static u32 usedSigns;
static void fact(int at,int fresh,int*a,int*c){   // prawdziwe zdanie o czymś w pobliżu pola at
  int best=-1,bz=-1; float bs=1e9f; static const float RARE[ZN_]={.6f,1.5f,.5f,1,.8f,1,1.3f,1,.8f,1.2f,.9f,.8f,.4f};
  for(int y=-26;y<=26;y++)for(int x=-40;x<=40;x++){ int i=at+y*W+x; if(i<0||i>=N||at%W+x<0||at%W+x>=W||T[i]==WALL) continue; int z=fresh?thingAt(i):landmark(i); if(z<0) continue;
    float d=sq(x*x*.36f+y*y); if(d<4) continue; d=(d+6)*RARE[z]*(.75f+.5f*hf(i,at,51))*(usedSigns>>z&1?1.5f:1); if(d<bs){bs=d;best=i;bz=z;} }
  if(best<0||(!fresh&&hf(at,7,52)<.30f)){ *a=Z_ART; *c=dirOf(at,goalAt); } else { *a=bz; *c=fresh?placeOf(at,best):dirOf(at,best); }
  usedSigns|=1u<<*a|1u<<*c; }


// ── fabuła ──
// Pula imion: płeć decyduje o końcówkach w notatkach, inicjał o podpisie (w jednej czwórce inicjały się nie powtarzają).
static const struct {const char*n; u8 f;} NAMES[]={
  {"Halina",1},{"Irena",1},{"Zofia",1},{"Wanda",1},{"Marta",1},{"Agata",1},{"Natalia",1},{"Dorota",1},{"Róża",1},{"Lena",1},{"Celina",1},{"Janina",1},
  {"Tadeusz",0},{"Jakub",0},{"Emil",0},{"Bronisław",0},{"Kazimierz",0},{"Ludwik",0},{"Stefan",0},{"Oskar",0},{"Henryk",0},{"Roman",0},{"Feliks",0},{"Gustaw",0}};
#define NNAME ((int)(sizeof NAMES/sizeof*NAMES))
static const char*const WHY[4]={"zlecenie towarzystwa naukowego","dług, który trzeba spłacić","rodzinna legenda o skarbie","zakład, że ta jaskinia istnieje"};
enum {CL_NONE,CL_LEAD,CL_WHY,CL_DAYS,CL_FIRST,CL_DIR,CL_WATER,CL_DOOR,CL_SIGNS,CL_N};    // o czym notatka coś twierdzi (prawdę trzyma tale.fact)
// nm: imię w roli 0 Z, 1 M, 2 P, 3 G; first: kto zniknął pierwszy (1-3, to on leży w jaskini); wait: kto został i pisze „czekam”.
static struct {u8 nm[4],lead,why,days,first,wait; u32 var; int fact[CL_N];} tale;
static int fem(int r){ return NAMES[tale.nm[r&3]].f; }
static const char*nameOf(int r){ return NAMES[tale.nm[r&3]].n; }
static int sig(char*b,int k,int r){ b[k++]=nameOf(r)[0]; b[k++]='.'; b[k]=0; return k; }
typedef struct {int au,v,ck;} Cx;                // au: autor (rola), v: wartość twierdzenia, ck: jego rodzaj
static int claimStr(char*b,int k,int ck,int v){ return ck==CL_DAYS?catn(b,k,v):ck==CL_WHY?cat(b,k,WHY[v&3]):cat(b,k,nameOf(v)); }
static int fmt(char*b,int k,const char*t,Cx c){   // rozwija {..}, [m|f], <k|m|f>
  while(*t&&k<290){
    if(*t=='{'){ char x=t[1]; t+=3;
      if(x>='0'&&x<='3') k=cat(b,k,nameOf(x-'0')); else if(x=='s') k=sig(b,k,c.au); else if(x=='v') k=claimStr(b,k,c.ck,c.v);
      else if(x=='d') k=catn(b,k,tale.days); else if(x=='w') k=cat(b,k,WHY[tale.why]); else if(x=='L') k=cat(b,k,nameOf(tale.lead)); }
    else if(*t=='['||*t=='<'){ char cl=*t=='['?']':'>'; int r=c.au; if(cl=='>'){ r=t[1]=='v'?c.v:t[1]-'0'; t+=2; } const char*m=t+1,*p=m; while(*p!='|') p++; const char*f=p+1,*e=f; while(*e!=cl) e++;
      const char*s=fem(r)?f:m,*se=fem(r)?e:p; while(s<se) b[k++]=*s++; t=e+1; }
    else b[k++]=*t++; }
  b[k]=0; return k; }
static void makeTale(void){                      // po ułożeniu ciała: bodyName to ten, kto zniknął pierwszy
  int p[4],n=0; while(n<4){ int c=rnd()%NNAME,ok=1; for(int k=0;k<n;k++) ok&=NAMES[p[k]].n[0]!=NAMES[c].n[0]; if(ok) p[n++]=c; }
  for(int k=0;k<4;k++) tale.nm[k]=p[k];
  tale.lead=rnd()%4; tale.why=rnd()%4; tale.days=5+rnd()%5; tale.first=bodyName; tale.wait=tale.first==2?0:2; tale.var=rnd();
  for(int k=0;k<CL_N;k++) tale.fact[k]=-1; tale.fact[CL_LEAD]=tale.lead; tale.fact[CL_WHY]=tale.why; tale.fact[CL_DAYS]=tale.days; tale.fact[CL_FIRST]=tale.first; }
static const char*bodyDesc(int r){               // co widać przy ciele jednego z czwórki
  static char b[200]; static const char*const AT[4]={"z rylcem w dłoni","z kompasem w dłoni","przy pustych flakonikach","z młotkiem geologa"};
  int k=cat(b,0,"Leży tu "); k=cat(b,k,fem(r)?"kobieta ":"mężczyzna "); k=cat(b,k,AT[r&3]); k=cat(b,k,". Na lampce wydrapane: "); k=cat(b,k,nameOf(r)); cat(b,k,"."); return b; }

// ── kartka przy ciele: jedno zdanie, prawdziwe albo (gdy to jej kolej na kłamstwo) nie ──
static void bodyNoteBuild(int lie){
  static const char*const DIR_[4]={"na północ","na wschód","na południe","na zachód"};
  int at=bodyAt,dx=goalAt%W-at%W,dy=goalAt/W-at/W,q=ab(dx)>ab(dy)?(dx>0?1:3):(dy>0?2:0),d=0; for(int i=0;i<N;i++) d|=T[i]==DOOR;
  int n=cat(bodyNote,0,"Na kartce jest jedno zdanie: „");
  switch(bodyCase){
    case 0: case 1: bodyCk=CL_DIR; bodyCv=lie?(q+1+bodyQ)&3:q; tale.fact[CL_DIR]=q; n=cat(bodyNote,n,"On leży "); n=cat(bodyNote,n,DIR_[bodyCv]); n=cat(bodyNote,n," stąd."); break;
    case 2: bodyCk=CL_WATER; bodyCv=(crossing!=0)^lie; tale.fact[CL_WATER]=crossing!=0; n=cat(bodyNote,n,bodyCv?"Dalej nie przejdziesz suchą nogą.":"Wody się nie bój, wszędzie da się ją obejść."); break;
    case 3: bodyCk=CL_DOOR; bodyCv=d^lie; tale.fact[CL_DOOR]=d; n=cat(bodyNote,n,bodyCv?"Jedna ze ścian nie jest ścianą.":"Nie trać oliwy na obmacywanie ścian, nic w nich nie ma."); break;
    default: bodyCk=CL_SIGNS; bodyCv=!lie; tale.fact[CL_SIGNS]=1; n=cat(bodyNote,n,bodyCv?"Idź tam, gdzie są znaki.":"Nie idź za znakami, prowadzą donikąd."); }
  cat(bodyNote,n,"”"); }

// ── notatki ──
enum {K_NONE,K_SIGN,K_DOOR,K_WENT,K_STORY,K_DOUBT,K_ENT};
static struct {char s[304]; u32 learn; int read; u8 kind,ck,cv,fr;} paper[NOTES];      // glife leżącej notatki lub mapy = numer (od 1)
static int entId,lieId;                           // entId: notatka przy wejściu; lieId: która kłamie (−1: kartka przy ciele, 0: żadna)
static u8 sketch[N],anySketch;
static void put(int id,const char*t,Cx c){ fmt(paper[id].s,0,t,c); }
static const struct {u8 r; const char*t;} DOUBT[]={            // r: kto to pisze
  {3,"Płomień się chyli. Przeciąg, oczywiście. Szkoda, że nie ma skąd wiać. {s}"},
  {3,"Ogniki idą za ruchem powietrza, a powietrze za nami. To proste. {s}"},
  {0,"Znaki czytam dziś inaczej niż wczoraj. Kąt światła albo zmęczenie. {s}"},
  {3,"Zapyta[łem|łam] wszystkich, jaki ma kształt. Więcej nie pytam. {s}"},
  {2,"{3} nie śpi. Mówi, że liczy krople. Ja nie słyszę żadnych kropli. {s}"},
  {2,"{1} narysowa<1|ł|ła> ten korytarz cztery razy. Każdy rysunek jest staranny. {s}"},
  {3,"Grzyby gasną, gdy przechodzimy. Światło lampek je onieśmiela, rzecz jasna. {s}"},
  {2,"Policzy[łem|łam] flakoniki. Wyszło o jeden więcej, niż wnios[łem|łam]. Policzę jutro. {s}"},
  {1,"Igła wskazuje w dół. Tak się nie dzieje, więc zapisuję, że wskazuje północ. {s}"},
  {2,"{0} mówi do ściany. Twierdzi, że czyta na głos. {s}"},
  {1,"Jeśli ktoś to znajdzie: wejście jest wyjściem. Pilnuj, którędy szedłeś. {s}"},
  {3,"Komnaty wykuto od środka. Nie rozumiem, dlaczego nikt inny się tym nie martwi. {s}"}};
#define ND ((int)(sizeof DOUBT/sizeof*DOUBT))
// Historia w kolejności zdarzeń; głębsza notatka opowiada późniejszy kawałek. ck: co notatka twierdzi (jedno z tych twierdzeń bywa fałszywe), ar: kto woli to pisać (4: ktokolwiek).
static const struct {u8 ck,ar; const char*t;} HIST[]={
  {CL_NONE,0,"Ryte znaki są dawne, starsze od nas o wieki. Ochrą dopisujemy własne: {2} chowa zapasy, a ja zaznaczam gdzie. {s}"},
  {CL_DAYS,2,"{v} dni miało to trwać. Oliwy starczy na tyle i ani godziny dłużej. {s}"},
  {CL_LEAD,4,"Prowadzi nas {v}. Reszta idzie krok w krok i nie pyta. {s}"},
  {CL_WHY,3,"Pytają, po co tu zeszliśmy. Odpowiadam: {v}. {s}"},
  {CL_FIRST,4,"{v} nie wróci<v|ł|ła> z rozpoznania. Czekamy do rana. {s}"},
  {CL_NONE,4,"Zostaliśmy we troje. Nikt już nie mówi głośno. {s}"},
  {CL_NONE,4,"Znaki prowadzą dalej. Idziemy za nimi, bo nic innego nam nie zostało. {s}"}};
#define HN ((int)(sizeof HIST/sizeof*HIST))
static const char ENTRY[]="Schodzimy we czworo: {0} (znaki), {1} (mapy), {2} (zapasy), {3} (skały). Powód: {w}. Prowadzę ja, {L}. Wracamy za {d} dni. Jeśli nie wrócimy, szukajcie nas głębiej. {s}";
static int falseVal(int ck,int tv,int au){          // wartość różna od prawdziwej (i, gdy mowa o osobie, od autora)
  if(ck==CL_DAYS){ int off=2+(int)(rnd()%2); return rnd()&1?tv+off:tv-off; }
  int v; do v=rnd()%4; while(v==tv||(ck!=CL_WHY&&v==au)); return v; }
static void fillStory(void){                       // po wygenerowaniu jaskini i ułożeniu ciała: treść napisów i notatek
  static u8 keep[N]; int home=AT(px,py); anySketch=0; for(int i=0;i<N;i++) sketch[i]=veil[i]=0;
  makeTale();
  bfs(home,0,0); for(int i=0;i<N;i++) keep[i]=dist[i]>=0;
  for(int i=0;i<N;i++) if(T[i]==THICKET) T[i]=CAVE+50; bfs(home,0,0);     // korzenie przepuszczają, tajne przejścia nie
  for(int i=0;i<N;i++){ if(T[i]==CAVE+50) T[i]=THICKET; veil[i]=keep[i]?0:dist[i]>=0?1:2; }
  for(int k=0;k<nroute;k++) if(T[route[k]]==THICKET) veil[route[k]]=3;
  usedSigns=0; for(int id=1;id<nins;id++){ if(!ins[id].n) continue; int k=0; for(int f=0;f<ins[id].n;f+=2){ int a,c; fact(ins[id].at+f,ins[id].col==ORANGE,&a,&c); if(f&&a==ins[id].sg[0]){ a=Z_ART; c=dirOf(ins[id].at,goalAt); usedSigns|=1u<<c; } ins[id].sg[f]=a; ins[id].sg[f+1]=c; }
    for(int f=0;f<ins[id].n;f++) k=cat(ins[id].buf,k,SG[ins[id].sg[f]].g); ins[id].sign=ins[id].buf; }
  int door[8],nd_=0; for(int i=0;i<N&&nd_<8;i++) if(T[i]==DOOR) door[nd_++]=i;
  // notatka prowadzącego tuż przy wejściu: nie wchodzi w rachubę zwykłych notatek (te mają numery 1..nreg)
  entId=0; for(int r=1;r<=5&&!entId;r++) for(int b=-r;b<=r&&!entId;b++) for(int a=-r;a<=r&&!entId;a++){ int j=home+b*W+a; if((ab(a)!=r&&ab(b)!=r)||j<=W||j>=N-W||!bare(j)||crack[j]||nnote>=NOTES-1) continue; item(j,I_NOTE); glife[j]=++nnote; entId=nnote; }
  int nreg=nnote-(entId?1:0);
  for(int id=1;id<=nnote;id++){ paper[id].learn=0; paper[id].read=0; paper[id].kind=K_NONE; paper[id].ck=paper[id].cv=0; }
  if(entId){ paper[entId].kind=K_ENT; put(entId,ENTRY,(Cx){tale.lead,0,0}); }
  u32 want=usedSigns&~lex; int doubt=rnd()%ND,saidBody=0,dk=0;
  for(int id=1;id<=nreg;id++){ float q=rf();
    if(id==nreg){ paper[id].kind=K_STORY; continue; }                          // ostatnia zwykła notatka zawsze niesie kawałek historii
    if(want&&(id<3||q<.6f)){ int z; do z=rnd()%ZN_; while(!(want>>z&1)); if(!SG[z].note) z--; paper[id].learn=pairOf(z); want&=~pairOf(z); paper[id].kind=K_SIGN;
      put(id,SG[z].alt&&(tale.var>>z&1)?SG[z].alt:SG[z].note,(Cx){0,0,0}); continue; }
    if(dk<nd_&&q<.80f){ int d=door[dk++],in=-1; for(int k=0;k<4;k++){ int j=d+N4[k]; if(T[j]!=WALL&&veil[j]<2) in=j; } if(in>=0){
      int w=0; for(int b=-5;b<=5;b++)for(int a=-8;a<=8;a++){ int j=in+b*W+a; if(j<0||j>=N||own[j]!=own[in]) continue; if(O[j]==O_PIT) w=w>4?w:4; else if(O[j]==O_CRYSTAL) w=w>3?w:3; else if(depth(j)) w=w>2?w:2; else if(T[j]==PAVE) w=w>1?w:1; }
      static const char*const R[]={"Nie wszystkie ściany tu są ścianami. ","W komnacie z równą podłogą szukaj uważniej. ","W komnacie z wodą szukaj uważniej. ","W komnacie z kryształem szukaj uważniej. ","Tam, gdzie jest palenisko, szukaj uważniej. "};
      static const char*const S[]={"Skała od północy","Skała od południa","Skała od wschodu","Skała od zachodu"}; int s=d-in==-W?0:d-in==W?1:d-in==1?2:3;
      int k=cat(paper[id].s,0,R[w]); k=cat(paper[id].s,k,S[s]); k=cat(paper[id].s,k," oddaje chłód. Pchnęliśmy ją we dwóch. "); sig(paper[id].s,k,tale.wait); paper[id].kind=K_DOOR; continue; } }
    if(!saidBody&&bodyAt>=0&&!bodyWho&&q<.92f){ saidBody=1; int at=home; for(int i=0;i<N;i++) if(G[i]==I_NOTE&&glife[i]==id) at=i;
      static const char*const GO[4]={"","{v} posz<v|edł|ła> mierzyć korytarz ","{v} posz<v|edł|ła> po oliwę ","{v} posz<v|edł|ła> się przejść, sam<v||a>, "};
      int k=fmt(paper[id].s,0,GO[tale.first],(Cx){tale.wait,tale.first,CL_FIRST}); k=cat(paper[id].s,k,SG[dirOf(at,bodyAt)].at); k=cat(paper[id].s,k," stąd. Czekam. "); sig(paper[id].s,k,tale.wait);
      paper[id].kind=K_WENT; paper[id].ck=CL_FIRST; paper[id].cv=tale.first; continue; }
    paper[id].kind=rf()<.7f?K_STORY:K_DOUBT; }
  // kawałki historii: tyle, ile jest notatek na nie przeznaczonych, w kolejności zdarzeń, i przynajmniej jeden, który coś twierdzi
  int sid[NOTES],m=0; for(int id=1;id<=nreg;id++) if(paper[id].kind==K_STORY) sid[m++]=id;
  int ord[HN],pick[HN],np=m<HN?m:HN; for(int f=0;f<HN;f++) ord[f]=f; for(int f=HN-1;f>0;f--){ int j=rnd()%(f+1),t=ord[f]; ord[f]=ord[j]; ord[j]=t; }
  for(int f=0;f<np;f++) pick[f]=ord[f];
  int has=0; for(int f=0;f<np;f++) has|=HIST[pick[f]].ck!=CL_NONE; if(!has&&np) for(int f=0;f<HN;f++) if(HIST[ord[f]].ck){ pick[0]=ord[f]; break; }
  for(int a=1;a<np;a++) for(int b=a;b>0&&pick[b]<pick[b-1];b--){ int t=pick[b]; pick[b]=pick[b-1]; pick[b-1]=t; }
  for(int k=np;k<m;k++) paper[sid[k]].kind=K_DOUBT;
  // dokładnie jedno kłamstwo, wśród tego, co coś twierdzi
  int el[NOTES+1],ne=0; for(int k=0;k<np;k++) if(HIST[pick[k]].ck) el[ne++]=sid[k]; if(bodyAt>=0&&!bodyWho) el[ne++]=-1;
  lieId=ne?el[rnd()%ne]:0;
  for(int k=0;k<np;k++){ int id=sid[k],ck=HIST[pick[k]].ck,au=HIST[pick[k]].ar,tv=ck==CL_LEAD?tale.lead:ck==CL_WHY?tale.why:ck==CL_DAYS?tale.days:tale.first;
    if(au>3||au==tale.first||(ck==CL_LEAD&&au==tale.lead)) do au=rnd()%4; while(au==tale.first||(ck==CL_LEAD&&au==tale.lead));
    int v=id==lieId?falseVal(ck,tv,au):tv; paper[id].fr=pick[k]; paper[id].ck=ck; paper[id].cv=v; put(id,HIST[pick[k]].t,(Cx){au,v,ck}); }
  for(int id=1;id<=nreg;id++) if(paper[id].kind==K_DOUBT){ int g=0; while(DOUBT[doubt%ND].r==tale.first&&g++<ND) doubt++; put(id,DOUBT[doubt%ND].t,(Cx){DOUBT[doubt%ND].r,0,0}); doubt++; }
  if(bodyAt>=0&&!bodyWho) bodyNoteBuild(lieId==-1);
}
static void readNote(int id){
  if(id<1||id>nnote) return; char b[320]; int k=cat(b,0,"„"); k=cat(b,k,paper[id].s); cat(b,k,"”"); say(b,3);
  lastRead=id; learn(paper[id].learn); paper[id].read=1; }
static void accuse(void){                          // gracz wskazuje, która z przeczytanych kartek kłamie; rozstrzyga się po wyjściu
  if(!lastRead){ say("Nie ma czego oznaczyć: najpierw przeczytaj notatkę.",0); return; }
  if(accused==lastRead){ accused=0; say("Cofasz znak z ostatnio przeczytanej kartki.",0); return; }
  accused=lastRead; if(lastRead<0) say("Znaczysz jako kłamstwo kartkę przy ciele.",3); else say3("Znaczysz jako kłamstwo: „",paper[lastRead].s,"”",3); }
static void readMap(int id){
  if(id<1||id>nchart) return; int c=chart[id].at,f=chart[id].flip,cx=c%W,cy=c/W; anySketch=1;
  for(int y=-13;y<=13;y++)for(int x=-24;x<=24;x++){ if(x*x*.3f+y*y>172) continue; int sx=cx+(f&1?-x:x),sy=cy+(f&2?-y:y),X=cx+x,Y=cy+y; if(sx<1||sy<1||sx>=W-1||sy>=H-1||X<1||Y<1||X>=W-1||Y>=H-1) continue;
    int i=AT(sx,sy),v=0; if(!ROCK(T[i])&&T[i]!=THICKET) v=2; else for(int q=0;q<8;q++) if(!ROCK(T[i+N8[q]])) v=1; if(v) sketch[AT(X,Y)]=v; }
  char b[240]; fmt(b,0,f?"{1} narysowa<1|ł|ła> okolicę. Na marginesie dopisek: „igła znów krąży”.":"{1} narysowa<1|ł|ła> okolicę. Na marginesie dopisek: „igła spokojna”.",(Cx){1,0,0}); say(b,3); hideMem=0; }
