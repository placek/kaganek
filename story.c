// KAGANEK — słownik znaków, notatki i mapy ekspedycji (włączane do core.c).
// Rok temu zeszły tu cztery osoby: Halina (znaki), Tadeusz (mapy), Jakub (zapasy), Emil (geolog, sceptyk).
// Znaki nigdy nie kłamią: stare, ryte mówią o miejscach, świeże, ochrą, o zapasach. Notatki o ciele i przejściach też są prawdziwe.
// Mapy Tadeusza są wierne w pierwszej połowie drogi; głębiej igła mu krążyła i rysunek jest odbity albo obrócony.
enum {Z_MAN,Z_FIRE,Z_FLINT,Z_OIL,Z_SHROOM,Z_ART,Z_WATER,Z_GRASS,Z_ROOTS,Z_HALL,Z_CRYSTAL,Z_ROOF,Z_DOOR,Z_N,Z_S,Z_E,Z_W,ZN_};
static const struct {const char*g,*nom,*at,*note;} SG[ZN_]={
  {"Ψ","człowiek","","Ψ to człowiek. Najpierw myślałam, że świecznik. H."},
  {"△","ogień","","△ znaczy ogień. Przy każdym leżała pochodnia albo popiół. H."},
  {"ϟ","krzemień","","Jakub chowa krzemienie, ja rysuję ϟ. Umowa jest prosta. H."},
  {"▽","oliwa","","▽ to oliwa. Znak wygląda jak przechylony dzbanek, jeśli się uprzeć. H."},
  {"∩","grzyb","","∩ to grzyb, nie brama. Straciłam na to pół dnia. H."},
  {"◉","Artefakt","","◉ jest wszędzie i nikt go nie objaśnia. Zaczęliśmy mówić na to Artefakt. H."},
  {"∿","woda","przy wodzie","∿ to woda. Trzy razy sprawdziłam, trzy razy zmoczyłam buty. H."},
  {"⋮","trawa","przy trawie","⋮ rysowano tam, gdzie rośnie trawa. Także tam, gdzie już nie rośnie. H."},
  {"⋔","korzenie","za korzeniami","⋔ to korzenie. Widzę ten znak tam, gdzie dalej trzeba było coś spalić. H."},
  {"⊙","komnata","w komnacie","⊙ to komnata. Prawdziwa, z równą podłogą. H."},
  {"◇","kryształ","przy krysztale","◇ to kryształ. Nie odłupuj. Jakub próbował. H."},
  {"∴","kruchy strop","za kruchym stropem","Pod ∴ się nie stoi. Strop nad nim sypie się przy każdym kroku. H."},
  {"⋈","tajne przejście","za tajnym przejściem","⋈ nie znaczy ściana. Znaczy: to nie jest ściana. H."},
  {"⊤","północ","na północ","⊤ jest od strony północy, ⊥ od południa. Tak twierdził Tadeusz, dopóki ufał igle. H."},
  {"⊥","południe","na południe",0},
  {"⊢","wschód","na wschód","⊢ na wschód, ⊣ na zachód. Kreska pokazuje, dokąd iść, a nie skąd. H."},
  {"⊣","zachód","na zachód",0}};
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

// ── notatki ──
static struct {char s[280]; u32 learn; int read;} paper[NOTES];      // glife leżącej notatki lub mapy = numer (od 1)
static u8 sketch[N],anySketch;
static const char*const WHO[4]={"Halina","Tadeusz","Jakub","Emil"}; 
static const char*const DOUBT[]={
  "Płomień się chyli. Przeciąg, oczywiście. Szkoda, że nie ma skąd wiać. E.",
  "Ogniki idą za ruchem powietrza, a powietrze za nami. To proste. E.",
  "Znaki czytam dziś inaczej niż wczoraj. Kąt światła albo zmęczenie. H.",
  "Zapytałem wszystkich, jaki ma kształt. Więcej nie pytam. E.",
  "Emil nie śpi. Mówi, że liczy krople. Ja nie słyszę żadnych kropli. J.",
  "Tadeusz narysował ten korytarz cztery razy. Każdy rysunek jest staranny. J.",
  "Grzyby gasną, gdy przechodzimy. Światło lampek je onieśmiela, rzecz jasna. E.",
  "Policzyłem flaszki. Wyszło o jedną więcej, niż wniosłem. Policzę jutro. J.",
  "Igła wskazuje w dół. Tak się nie dzieje, więc zapisuję, że wskazuje północ. T.",
  "Halina mówi do ściany. Twierdzi, że czyta na głos. J.",
  "Jeśli ktoś to znajdzie: wejście jest wyjściem. Pilnuj, którędy szedłeś. T.",
  "Komnaty wykuto od środka. Nie rozumiem, dlaczego nikt inny się tym nie martwi. E."};
#define ND ((int)(sizeof DOUBT/sizeof*DOUBT))
static void quote(int id,const char*t){ cat(paper[id].s,0,t); }
static void fillStory(void){                       // po wygenerowaniu jaskini i ułożeniu ciała: treść napisów i notatek
  static u8 keep[N]; int home=AT(px,py); anySketch=0; for(int i=0;i<N;i++) sketch[i]=veil[i]=0;
  bfs(home,0,0); for(int i=0;i<N;i++) keep[i]=dist[i]>=0;
  for(int i=0;i<N;i++) if(T[i]==THICKET) T[i]=CAVE+50; bfs(home,0,0);     // korzenie przepuszczają, tajne przejścia nie
  for(int i=0;i<N;i++){ if(T[i]==CAVE+50) T[i]=THICKET; veil[i]=keep[i]?0:dist[i]>=0?1:2; }
  for(int k=0;k<nroute;k++) if(T[route[k]]==THICKET) veil[route[k]]=3;
  usedSigns=0; for(int id=1;id<nins;id++){ if(!ins[id].n) continue; int k=0; for(int f=0;f<ins[id].n;f+=2){ int a,c; fact(ins[id].at+f,ins[id].col==ORANGE,&a,&c); if(f&&a==ins[id].sg[0]){ a=Z_ART; c=dirOf(ins[id].at,goalAt); usedSigns|=1u<<c; } ins[id].sg[f]=a; ins[id].sg[f+1]=c; }
    for(int f=0;f<ins[id].n;f++) k=cat(ins[id].buf,k,SG[ins[id].sg[f]].g); ins[id].sign=ins[id].buf; }
  int door[8],nd_=0; for(int i=0;i<N&&nd_<8;i++) if(T[i]==DOOR) door[nd_++]=i;
  u32 want=usedSigns&~lex; int doubt=rnd()%ND,saidBody=0,dk=0;
  for(int id=1;id<=nnote;id++){ paper[id].learn=0; paper[id].read=0; float q=rf();
    if(want&&(id<3||q<.6f)){ int z; do z=rnd()%ZN_; while(!(want>>z&1)); if(!SG[z].note) z--; paper[id].learn=pairOf(z); want&=~pairOf(z); quote(id,SG[z].note); continue; }
    if(dk<nd_&&q<.80f){ int d=door[dk++],in=-1; for(int k=0;k<4;k++){ int j=d+N4[k]; if(T[j]!=WALL&&veil[j]<2) in=j; } if(in>=0){
      int w=0; for(int b=-5;b<=5;b++)for(int a=-8;a<=8;a++){ int j=in+b*W+a; if(j<0||j>=N||own[j]!=own[in]) continue; if(O[j]==O_PIT) w=w>4?w:4; else if(O[j]==O_CRYSTAL) w=w>3?w:3; else if(depth(j)) w=w>2?w:2; else if(T[j]==PAVE) w=w>1?w:1; }
      static const char*const R[]={"Nie wszystkie ściany tu są ścianami. ","W komnacie z równą podłogą szukaj uważniej. ","W komnacie z wodą szukaj uważniej. ","W komnacie z kryształem szukaj uważniej. ","Tam, gdzie jest palenisko, szukaj uważniej. "};
      static const char*const S[]={"Skała od północy","Skała od południa","Skała od wschodu","Skała od zachodu"}; int s=d-in==-W?0:d-in==W?1:d-in==1?2:3;
      int k=cat(paper[id].s,0,R[w]); k=cat(paper[id].s,k,S[s]); cat(paper[id].s,k," oddaje chłód. Pchnęliśmy ją we dwóch. J."); continue; } }
    if(!saidBody&&bodyAt>=0&&!bodyWho&&q<.92f){ saidBody=1; int k=cat(paper[id].s,0,WHO[bodyName]); k=cat(paper[id].s,k," poszedł"); if(!bodyName) k=cat(paper[id].s,0,"Halina poszła"); int at=home; for(int i=0;i<N;i++) if(G[i]==I_NOTE&&glife[i]==id) at=i;
      k=cat(paper[id].s,k,bodyName==2?" po oliwę ":bodyName==1?" mierzyć korytarz ":bodyName==0?" obejrzeć jeszcze jeden napis ":" się przejść, sam, "); k=cat(paper[id].s,k,SG[dirOf(at,bodyAt)].at); cat(paper[id].s,k,bodyName==2?" stąd. Czekam. H.":" stąd. Czekam. J."); continue; }
    quote(id,DOUBT[doubt++%ND]); }
}
static void readNote(int id){
  if(id<1||id>nnote) return; char b[320]; int k=cat(b,0,"„"); k=cat(b,k,paper[id].s); cat(b,k,"”"); say(b,3); learn(paper[id].learn); paper[id].read=1; }
static void readMap(int id){
  if(id<1||id>nchart) return; int c=chart[id].at,f=chart[id].flip,cx=c%W,cy=c/W; anySketch=1;
  for(int y=-13;y<=13;y++)for(int x=-24;x<=24;x++){ if(x*x*.3f+y*y>172) continue; int sx=cx+(f&1?-x:x),sy=cy+(f&2?-y:y),X=cx+x,Y=cy+y; if(sx<1||sy<1||sx>=W-1||sy>=H-1||X<1||Y<1||X>=W-1||Y>=H-1) continue;
    int i=AT(sx,sy),v=0; if(!ROCK(T[i])&&T[i]!=THICKET) v=2; else for(int q=0;q<8;q++) if(!ROCK(T[i+N8[q]])) v=1; if(v) sketch[AT(X,Y)]=v; }
  say(f?"Tadeusz narysował okolicę. Na marginesie dopisek: „igła znów krąży”.":"Tadeusz narysował okolicę. Na marginesie dopisek: „igła spokojna”.",3); hideMem=0; }
