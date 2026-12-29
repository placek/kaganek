// KAGANEK — rdzeń gry w WebAssembly (C, bez libc, bez importów).
// Cały ekran — jaskinia, plecak, paski, dziennik, okna — to jedna siatka znaków rysowana tutaj.
// JavaScript podaje klawisze, atlas znaków i paletę, a potem kopiuje bufor pikseli na canvas.
//
// ZASADA CZASU: stan świata zmienia wyłącznie endTurn() (ruch gracza albo czekanie).
// frame(dt) rusza tylko tym, co kosmetyczne: migotaniem płomieni, falą na wodzie, płynnym ściemnianiem.

typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
#define EXPORT(n) __attribute__((export_name(#n)))
#define W 288               // plansza, na której generator rzeźbi jaskinię
#define H 220
#define N (W*H)
#define AT(x,y) ((y)*W+(x))
#define IN(x,y) ((x)>=0&&(y)>=0&&(x)<W&&(y)<H)

// ───────── strojenie ─────────
#define FUEL_MAX   300     // pełny zbiornik, w turach
#define FUEL_FLASK 130     // tyle daje jeden flakonik
#define FUEL_LOW    90     // powyżej jasność jest stała, poniżej lampka przygasa
#define LAMP_R      9.5f   // zasięg przy pełnej jasności
#define BEAM_R     16.5f   // lampka osłonięta z trzech stron: świeci wąsko, za to daleko
#define TORCH_TURNS 260    // jak długo pali się pochodnia od chwili odpalenia
#define PIT_TURNS  380     // ognisko
#define FIRE_COST   8      // oliwa zużyta na podpalenie
#define SHROOM_TURNS (3*FUEL_MAX)  // zerwany grzyb świeci trzy razy dłużej niż pełna lampka
#define FAINT_R     2.6f   // grzyby i kryształy: światło sięga najwyżej dwóch pól
#define BAG_W 4            // plecak: szerokość i wysokość; liczbę sztuk ogranicza tylko miejsce
#define BAG_H 5
#define BAG_MAX (BAG_W*BAG_H)
#define BURY 3             // tyle warstw nad rzeczą i już się do niej nie sięgnie
#define HEAT_R      3      // z tylu pól ciepły Artefakt narusza spękany strop
#define GLOW_R      6.5f   // zasięg świecącego Artefaktu
#define PULL_R      8      // z tylu pól magnetyczny Artefakt odciąga igłę kompasu
#define FLINT_USES 2       // tyle razy krzemień da iskrę, potem się rozsypuje; gra tego nie zdradza
#define SUNK_SEEN  .50f   // tyle światła musi paść na wodę po pas i głębszą, żeby było widać, że coś leży na dnie
#define SUNK_N     11      // ile rzeczy leży w wodzie
#define WISP_STEP  .5f     // o tyle pól na turę ognik może najwyżej zmienić swój blask
#define SEE_CLEAR  .95f    // jasność, od której w plecaku widać wyraźnie
#define SEE_DIM    .045f   // poniżej: tylko dotyk

#define BURN_MAX    5      // tyle tur w ogniu w ciągu całej wyprawy kończy grę; licznik się nie zeruje
#define BURN_LEN  250      // na tyle kroków drogi do Artefaktu przypada jedno poparzenie więcej, żeby długa jaskinia nie była przez sam ogień dużo groźniejsza
#define AIR_MAX     8      // tyle tur z rzędu pod wodą kończy grę; licznik zeruje się po wynurzeniu
#define DIG_TURNS   4      // tyle tur trwa odgarnięcie jednego pola zawału
#define SHARD_R     2.0f   // odłamek kryształu: nie gaśnie, ale sięga ledwie o pole
#define ADAPT_T     15     // tyle tur bez płomienia przyzwyczaja oczy do ciemności
#define NIGHT_R     2.9f   // tak daleko widzą wtedy oczy, szaro i niewyraźnie
#define BRIGHT      .25f   // blask płomienia, który oślepia przyzwyczajone oczy
#define BLIND_T     4      // na tyle tur
#define SHAKE_FAR   30     // z tylu pól zawał jest już ledwie wstrząsem
#define NOTE_TURNS  8      // tyle pali się w dłoni kartka
#define MAP_TURNS   20     // i mapa
#define PAPER_R     6.5f
#define MICA_R      7.5f   // tafla miki: zasięg odbitego światła
#define MIRROR_R    14     // tak daleko od tafli widać jeszcze to, co się w niej odbija
#define MICA_FAR    24     // z tylu pól tafla łapie światło niesione przez gracza
#define GAS_NEAR    2      // z tylu pól płomień zdradza gaz
#define GAS_WICK    .10f   // szansa na turę, że krótki knot podpali gaz; pełny płomień podpala go od razu, osłonięty nigdy
#define GUIDE_R     60     // z tylu pól po ciemku przypływa ognik, żeby prowadzić
#define WISPS      12
#define MARKS      96      // najwięcej napisów w jednej jaskini
#define LEN_MIN    60      // długość jaskini: tyle mniej więcej kroków od wejścia do Artefaktu
#define LEN_MAX  2000

// ───────── drobna matematyka ─────────
static u32 rs=0x9E3779B9;
static u32 rnd(void){ rs^=rs<<13; rs^=rs>>17; rs^=rs<<5; return rs; }
static float rf(void){ return (rnd()>>8)*(1.f/16777216.f); }
static u32 hash(u32 x,u32 y,u32 z){ u32 h=x*374761393u+y*668265263u+z*2147483647u+1274126177u; h=(h^(h>>13))*1274126177u; return h^(h>>16); }
static float hf(u32 x,u32 y,u32 z){ return (hash(x,y,z)&0xffff)*(1.f/65535.f); }
static float fl(float v){ return __builtin_floorf(v); }
static float cl(float v,float a,float b){ return v<a?a:v>b?b:v; }
static int ci(int v,int a,int b){ return v<a?a:v>b?b:v; }
static float ab(float v){ return __builtin_fabsf(v); }
static float sq(float v){ return __builtin_sqrtf(v); }
static float vn(float t,u32 seed){ float f=fl(t),k=t-f; k=k*k*(3-2*k); u32 i=(u32)(int)f; float a=hf(i,seed,7); return a+(hf(i+1,seed,7)-a)*k; }
typedef struct {float r,g,b;} C3;
static C3 rgb(u32 h){ float r=(h>>16&255)/255.f,g=(h>>8&255)/255.f,b=(h&255)/255.f; return (C3){r*r,g*g,b*b}; }   // sRGB → ~liniowe
static C3 mul(C3 a,C3 b){ return (C3){a.r*b.r,a.g*b.g,a.b*b.b}; }
static C3 sc(C3 a,float k){ return (C3){a.r*k,a.g*k,a.b*k}; }
static C3 add(C3 a,C3 b){ return (C3){a.r+b.r,a.g+b.g,a.b+b.b}; }
static C3 mix(C3 a,C3 b,float k){ return add(sc(a,1-k),sc(b,k)); }
static float mx3(C3 c){ float m=c.r>c.g?c.r:c.g; return m>c.b?m:c.b; }
static float lum(C3 c){ return c.r*.3f+c.g*.55f+c.b*.15f; }

// ───────── barwy ─────────
// Jedyne źródło kolorów: schemat base16. Wszystko niżej to mieszanki tych szesnastu.
// B0..B7: tło → najjaśniejszy tekst; RED ORANGE YELLOW GREEN AQUA BLUE PURPLE BROWN: akcenty 08–0F.
enum {B0,B1,B2,B3,B4,B5,B6,B7,RED,ORANGE,YELLOW,GREEN,AQUA,BLUE,PURPLE,BROWN};
static u32 pal[16]={0x1d2021,0x3c3836,0x504945,0x665c54,0xbdae93,0xd5c4a1,0xebdbb2,0xfbf1c7,
                    0xfb4934,0xfe8019,0xfabd2f,0xb8bb26,0x8ec07c,0x83a598,0xd3869b,0xd65d0e};
static C3 P[16],VOID;
static C3 LT_LAMP,LT_FIRE,LT_TORCH,LT_SHROOM,LT_CRYSTAL,LT_DAY,LT_WISP,LT_ART;   // barwy świateł, znormalizowane do 1
static C3 sat(C3 c,float k){ float m=lum(c); return (C3){cl(m+(c.r-m)*k,0,1),cl(m+(c.g-m)*k,0,1),cl(m+(c.b-m)*k,0,1)}; }   // odcień nasycony wokół barwy z palety
static C3 norm(C3 c){ return sc(c,1/(mx3(c)+1e-4f)); }
enum {WALL,FLOOR,GRASS,WATER,DEEP,RUBBLE,THICKET,OIL,ASH,EXIT,WAIST,PAVE,TALL,DOOR,CAVE,PROP,TN};   // GRASS: suche porosty, TALL: pnącza, CAVE: zawał, można go odgarnąć, DOOR: tajemne przejście, z daleka zwykła skała, PROP: stempel, trzyma strop
#define ROCK(t) ((t)==WALL||(t)==DOOR)   // WATER do kostek, WAIST do pasa, DEEP głęboka
static C3 BG[TN],FG[TN];
static void recolorTerrain(void);
EXPORT(pal_ptr) u32*pal_ptr(void){ return pal; }
EXPORT(recolor) void recolor(void){
  for(int i=0;i<16;i++) P[i]=rgb(pal[i]);
  VOID=sc(P[B0],.22f);
  LT_LAMP=norm(mix(P[YELLOW],P[B6],.66f)); LT_TORCH=norm(mix(mix(P[ORANGE],P[YELLOW],.55f),P[B6],.25f)); LT_FIRE=norm(mix(P[ORANGE],P[RED],.25f));
  LT_SHROOM=norm(P[AQUA]); LT_CRYSTAL=norm(P[PURPLE]); LT_DAY=norm(mix(P[BLUE],P[B7],.2f)); LT_WISP=norm(P[BLUE]); LT_ART=norm(mix(P[BLUE],P[B7],.4f));
  BG[WALL]=P[B3];                      FG[WALL]=mix(P[B3],P[B4],.75f);
  BG[FLOOR]=mix(P[B1],P[B2],.35f);     FG[FLOOR]=P[B4];
  BG[GRASS]=mix(P[B1],mix(P[B4],P[AQUA],.6f),.12f);  FG[GRASS]=mix(P[B4],P[AQUA],.6f);   // porosty: blady nalot na skale
  C3 sea=sat(P[BLUE],2.2f);            // trzy głębokości: od jasnej do prawie czarnej
  BG[WATER]=mix(P[B1],sea,.45f);       FG[WATER]=mix(P[BLUE],P[B6],.3f);
  BG[WAIST]=mix(sc(P[B0],.8f),sea,.24f); FG[WAIST]=mix(P[BLUE],sea,.5f);
  BG[DEEP]=mix(sc(P[B0],.45f),sea,.07f); FG[DEEP]=sc(sea,.45f);
  BG[CAVE]=mix(P[B2],P[B3],.6f); FG[CAVE]=P[B5];
  BG[DOOR]=BG[WALL]; FG[DOOR]=FG[WALL];
  BG[TALL]=mix(P[B1],mix(P[GREEN],P[AQUA],.5f),.2f);   FG[TALL]=mix(P[GREEN],P[AQUA],.4f);
  BG[PROP]=mix(P[B1],P[BROWN],.16f);   FG[PROP]=mix(P[B5],P[BROWN],.35f);
  BG[PAVE]=mix(P[B2],P[B3],.35f);      FG[PAVE]=mix(P[B3],P[B4],.6f);
  BG[RUBBLE]=mix(P[B1],P[B2],.6f);     FG[RUBBLE]=P[B5];
  BG[THICKET]=mix(P[B2],P[BROWN],.25f);FG[THICKET]=mix(P[YELLOW],P[BROWN],.4f);
  BG[OIL]=sc(P[B0],.8f);               FG[OIL]=mix(P[BROWN],P[B3],.4f);
  BG[ASH]=mix(P[B0],P[B1],.5f);        FG[ASH]=P[B3];
  BG[EXIT]=P[B6];                      FG[EXIT]=P[B0];
  recolorTerrain();
}

// ───────── siatka ekranu ─────────
#define FBMAX (2880*1800)
#define MAXC 240
#define MAXR 110
#define MINC 40               // tyle układ potrzebuje zawsze; w mniejszym oknie siatka wystaje poza ekran i jest przycinana
#define MINR 20
#define GW 40
#define GH 64
#define GLYPHS 224
#define HOLE 255              // pole interfejsu, przez które widać mapę
#define MGW 72                // największe pole mapy po powiększeniu
#define MGH 128
#define MMC 300
#define MMR 150
// Kreski szkicu: obrys i kreskowanie dla jednej ćwiartki pola. Każdy kształt ma 4 odmiany, w dwóch rękach: gracza (kreda) i autora znalezionej mapy (cienki ołówek).
enum {SK_NONE,SK_IN,SK_OUT,SK_HATCH,SK_V,SK_H,SK_SHAPES};          // IN: łuk na polu dna, OUT: łuk na polu skały, HATCH: samo kreskowanie, V i H: prosta przy brzegu skały
#define SK_N ((SK_SHAPES-1)*4*2)
// Kolejność znaków w atlasie; JS czyta ten napis i rysuje maski w tej kolejności.
static const char CHARSET[]=" !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~"
  "ąćęłńóśźżĄĆĘŁŃÓŚŹŻ–„”·×▲►▼◄─│┌┐└┘├┤┬┴█▏▎▍▌▋▊▉▕▁▂▃▄▅▆▇⌟…⊙∴⋔⋈Ψ△◉◇∿ϟ⊚∩▽◈Ω⋮−☆☼◓◒∽╥╨°§≈≡¤♠♦•■ƒ‼┼✓✗▒░═║┃‖⁙∷⁘╳╲≀⌇∫▚▞⁖∵ʼ“ʃ≬ξ¥";
static u16 cps[GLYPHS]; static int ncp;
typedef struct {C3 bg,fg,ink; u8 g; u16 q;} Cell;          // q, ink: kreski szkicu na polu mapy i ich barwa, a na polu interfejsu brzegi przycisków (E_*)
typedef struct {u32 bg,fg,ink; u8 g; u16 q;} Out;
static Cell scr[MAXC*MAXR],mscr[MMC*MMR]; static Out prev[MAXC*MAXR],mprev[MMC*MMR];
static u32 fb[FBMAX]; static u8 atlas[GLYPHS*GW*GH],matlas[GLYPHS*MGW*MGH],satlas[SK_N*MGW*MGH];
static int fw,fh,cw=11,ch=20,cols,rows,ox,oy;          // interfejs: stała siatka
static int mcw=11,mch=20,mx0,my0,mpw,mph,mox,moy;      // mapa: rozmiar pola, prostokąt w pikselach, przesunięcie siatki

static u32 utf(const char**s){ const u8*p=(const u8*)*s; u32 c=*p++; if(c>=0xE0){c=(c&15)<<12|(p[0]&63)<<6|(p[1]&63);p+=2;} else if(c>=0xC0){c=(c&31)<<6|(p[0]&63);p++;} *s=(const char*)p; return c; }
static int gi(u32 c){ if(c>=32&&c<127) return c-32; for(int i=95;i<ncp;i++) if(cps[i]==c) return i; return '?'-32; }
static int slen(const char*s){ int n=0; while(*s){utf(&s);n++;} return n; }
static int clip0,clip1=1<<20;   // wiersze, poza które dziennik nie może wyjść
static void setc(int x,int y,u32 c,C3 fg){ if(x<0||y<0||x>=cols||y>=rows||y<clip0||y>=clip1) return; Cell*k=&scr[y*cols+x]; k->g=gi(c); k->fg=fg; }
static void setb(int x,int y,C3 bg){ if(x<0||y<0||x>=cols||y>=rows) return; scr[y*cols+x].bg=bg; }
static int text(int x,int y,const char*s,C3 fg){ while(*s) setc(x++,y,utf(&s),fg); return x; }

// Łamie tekst po słowach. draw=0 tylko liczy wiersze. reveal: ile znaków już „wypisano”.
static int wrap(int x,int y,int w,const char*s,C3 fg,int draw,int reveal){
  int line=0,col=0;
  while(*s){ const char*e=s; int n=0; while(*e&&*e!=' '){utf(&e);n++;}
    if(col&&col+n>w){line++;col=0;}
    while(s<e){ u32 c=utf(&s); if(draw&&reveal-->0) setc(x+col,y+line,c,fg); col++; }
    while(*s==' '){s++;if(col)col++;reveal--;} }
  return line+1;
}

// ───────── świat ─────────
enum {O_NONE,O_PIT,O_CRYSTAL,O_BODY,O_SPLINT};                             // stałe elementy; O_SPLINT: złamany stempel przy zawale
enum {I_NONE,I_FLASK,I_SHROOM,I_FLINT,I_PEBBLE,I_BONE,I_SEAL,I_TORCH,I_STUB,I_STONE,I_PICK,I_SHARD,I_NOTE,I_READ,I_MAP,I_GLINT,I_COMPASS,IN_};   // to, co można nieść
// Kształty w plecaku. Przedmioty o tym samym kształcie bywają w półmroku mylone.
enum {S_DOT,S_BAR,S_ELL,S_TEE,S_BOX,S_SQ,S_PICK,S_HOOK,S_CROSS,SN};
#define CELLS 14           // największy klocek: kilof
static const struct {u8 n,x[CELLS],y[CELLS];const char*feel;} SH[SN]={
  {1,{0},{0},"coś małego"},{3,{0,0,0},{0,1,2},"coś podłużnego"},{4,{0,0,0,1},{0,1,2,2},"coś kanciastego"},{4,{0,1,2,1},{0,0,0,1},"coś miękkiego"},{6,{0,1,0,1,0,1},{0,0,1,1,2,2},"coś ciężkiego"},{4,{0,1,0,1},{0,0,1,1},"coś cienkiego"},{14,{0,1,2,3,0,1,2,3,1,2,1,2,1,2},{0,0,0,0,1,1,1,1,2,2,3,3,4,4},"coś wielkiego i ciężkiego"},
  {6,{0,0,0,0,1,2},{0,1,2,3,3,3},"coś nieforemnego"},{5,{1,0,1,2,1},{0,1,1,1,2},"coś nieforemnego"}};
typedef struct {const char*nom,*acc; u16 g; u8 sh,col; const char*desc;} Kind;
static const Kind K[IN_]={{"","",' ',0,B4,""},
  {"flakonik oliwy","flakonik oliwy",'!',S_ELL,YELLOW,"flakonik oliwy"},
  {"świecący grzyb","świecącego grzyba",0x2660,S_TEE,AQUA,"świecący grzyb"},
  {"krzemień","krzemień",'^',S_DOT,B7,"krzemień, skrzesze ogień"},
  {"kamyk","kamyk",'o',S_DOT,B4,"zwykły kamyk"},
  {"kość","kość",'/',S_BAR,B6,"kość"},
  {"Artefakt","Artefakt",0x3A9,S_BOX,ORANGE,"Artefakt. Patrzysz na niego i nie umiesz powiedzieć, jaki ma kształt"},
  {"pochodnia","pochodnię",0x192,S_BAR,BROWN,"pochodnia, zapalisz ją klawiszem F"},
  {"ogarek","ogarek",'i',S_BAR,B4,"wypalona pochodnia"},
  {"kamień","kamień",0x2022,S_ELL,B4,"kamień"},
  {"kilof","kilof",'T',S_PICK,B4,"kilof, odłupuje kryształ ze skały"},
  {"odłamek kryształu","odłamek kryształu",'*',S_DOT,PURPLE,"odłamek kryształu, świeci słabo i nie gaśnie"},
  {"notatka","notatkę",0x2261,S_DOT,B7,"notatka, przeczytasz ją klawiszem R"},
  {"stara kartka","starą kartkę",'=',S_DOT,B4,"przeczytana kartka"},
  {"kawałek mapy","kawałek mapy",0x25A0,S_SQ,B7,"kawałek mapy, obejrzysz go klawiszem R"},
  {"odblaskowy kamyk","odblaskowy kamyk",'o',S_DOT,B7,"kamyk, który odbija światło; widać go z daleka"},
  {"kompas","kompas",0xA4,S_DOT,B7,"kompas, igła pokazuje północ"}};
// Każdy Artefakt ma jedną cechę, wyznaczoną ziarnem tak jak jego wygląd. Zapowiada ją zdanie w notatce przy wejściu.
enum {TR_HEAVY,TR_MAG,TR_WARM,TR_GLOW,TR_ODD,TRAITS};
static int trait; static u32 seedHash;        // skrót ziarna
static int shOf(int k){ return k==I_SEAL&&trait==TR_ODD?S_HOOK+(int)(seedHash&1):K[k].sh; }
// Napisy i rysunki na skale tworzy generator: mark[i] wskazuje wiersz, mpos[i] numer znaku w napisie.
static struct {const char*sign,*text;int col,at,n;u8 sg[6],cold;char buf[28];} ins[MARKS];   // n: liczba znaków ze słownika (0: rysunek lub ozdoba); cold: widać go tylko w świetle, które nie jest ogniem
 static int nins=1;
static u8 T[N],O[N],G[N],odd[N],sure[N],crack[N],mark[N],mpos[N],vis[N],mem[N],known[N],burn[N],onfire[N];
static u8 gas[N];                  // gaz zalegający w odnogach: gra nigdy go nie rysuje, zdradza go tylko płomień i oddech
static short life[N],glife[N];     // zapas światła: ogniska oraz leżącego przedmiotu (pochodnia; grzyb: 0 = jeszcze rośnie)
static u8 told[N];                 // jak dobrze gracz poznał już rzecz, na której stał: rodzaj i pewność (0 dotyk, 1 domysł, 2 pewne)
static int found;                  // ten krok trafił na rzecz nową albo lepiej widoczną niż dotąd
static u8 wasT[N],wasG[N];         // co gracz widział na polu ostatnio, gdy zmieniło się ono poza jego wzrokiem: rodzaj terenu + 1 i rzecz (0 w wasT: pamięć zgadza się z jaskinią)
static u8 mica[N],shown[N],glint[N];   // tafla miki w skale; czy napis widać w tym świetle; czy kamyk odbija teraz światło gracza
static float trans[N];
static float CL[N];                // ile z L daje światło inne niż ogień i dzień: grzyby, kryształy, ogniki
static u8 whiff;                   // 1 płomień czuje gaz, 2 po ciemku czuje go gracz
static int beam,face;              // światło skupione w snop; strona ostatniego kroku: 0 góra, 1 prawo, 2 dół, 3 lewo
static int hood,paperT,adapt,blind,eyeTick; static float ambient,coldHere,nightLvl,blindLvl;   // zasłona lampki, płonąca kartka, oczy
static C3 L[N],S[N];               // światło policzone / wygładzone w czasie (tylko dla oka)
static struct {float x,y,lv,will,eye;int cx,cy,px,py;} wisp[WISPS];   // lv: blask (promień w polach), will: do czego dąży, eye: wygładzony dla oka
 static int wisps;
typedef struct {u8 k,rot;signed char x,y;short life;} Item;
static Item bag[BAG_MAX]; static int nbag;
static int px,py,turns,used,phase,lampOn,fuel,remember,dirty,calm,fuelStage,burns,air,felt=-1,mode,sel,still,hx=-1,hy=-1,gx0,gy0; static Item bag0[BAG_MAX]; static int hand;   // plecak sprzed chwycenia klocka; skąd jest klocek w ręku: 0 z plecaka, 1 kilof geologa, 2 rzecz zmarłego, 3 z ziemi, 4 odłamek

#define ZONES 40
static int zoneT[ZONES],nzone,goalAt,alarm_;   // spękany strop: ile tur do zawału (0 cisza, -1 już runął)
static u8 held[ZONES];                          // czy strop trzyma się jeszcze na stemplach: wynika z planszy, liczy to observe()
static int loose(int i){ return crack[i]&&(!held[crack[i]]||zoneT[crack[i]]>0); }      // strop, który runie pod krokiem
static int memOn,lexOn=1;                       // ustawienia z ekranu początkowego: czy wyprawa pamięta mapę i czy zaczyna się ze znakami z poprzednich (remember i lex dotyczą trwającej)
static int touchUI,arrows_,bagOpen,logOpen,BCW=4,BCH=2;   // układ dotykowy (touch.c) i rozmiar pola plecaka
static int hideMem;                            // pamięć mapy włączona na starcie, ale schowana klawiszem M
static int wick,wickN;                         // skręcony knot: połowa zasięgu, dwie trzecie zużycia
static u8 seen[MARKS],hall[256];   // które napisy i komnaty gracz już zauważył
static float shake;            // wstrząs po zawale: 1 tuż przy graczu, gaśnie w ułamku sekundy
static float now,lampLvl,see,flash;  // see: jasność na rękach gracza, ustalana raz na turę
static float step_;                   // czas od poprzedniej klatki: tempo ma nie zależeć od odświeżania ekranu
static int shY;                       // od tego wiersza ekran zasłania wysunięty plecak
static float tipAt=-99; static int walkTo=-1;   // sterowanie (touch.c): kiedy pokazano wskazówkę, cel marszu
static int vx0,vy0,vx1,vy1,camx,camy,mw=60,mh=30;   // widok mapy: prostokąt mapy, kamera i rozmiar okna (w polach mapy)

// Widok bywa obrócony względem planszy o spin ćwierci obrotu (tak działa magnetyczny Artefakt). Plansza, notatki i strony świata zostają, jakie były:
// obracają się tylko kamera, rysunek i sterowanie. VX, VY: pole planszy → pole widoku; WX, WY: z powrotem; go(): krok na planszy w stronę ekranu (0 góra, 1 lewo, 2 dół, 3 prawo).
static int spin;
static int VX(int x,int y){ return spin==0?x:spin==1?H-1-y:spin==2?W-1-x:y; }
static int VY(int x,int y){ return spin==0?y:spin==1?x:spin==2?H-1-y:W-1-x; }
static int WX(int u,int v){ return spin==0?u:spin==1?v:spin==2?W-1-u:W-1-v; }
static int WY(int u,int v){ return spin==0?v:spin==1?H-1-u:spin==2?H-1-v:u; }
static int VW(void){ return spin&1?H:W; }
static int VH(void){ return spin&1?W:H; }
static int go(int d){ static const int A[4]={-W,-1,W,1}; return A[(d+spin)&3]; }
// Pola są węższe niż wyższe. AX, AY: odległość na planszy w proporcjach obrazu, więc światło i wzrok zataczają na ekranie koło także po obrocie.
static float AX(float dx){ return spin&1?dx:dx*.74f; }
static float AY(float dy){ return spin&1?dy*.74f:dy; }
static void center(void){ camx=VX(px,py)-mw/2; camy=VY(px,py)-mh/2; dirty=1; }

static int opaque(int i){ return ROCK(T[i])||T[i]==THICKET||T[i]==TALL||T[i]==CAVE; }
static int flammable(int i){ return T[i]==GRASS||T[i]==TALL||T[i]==THICKET||T[i]==OIL||T[i]==PROP; }
static int depth(int i){ return T[i]==WATER?1:T[i]==WAIST?2:T[i]==DEEP?3:0; }
static short*fuse(int i){ return O[i]==O_PIT?&life[i]:&glife[i]; }   // ile jeszcze będzie się palić to, co leży na polu i
// Szczelinę widać z sąsiedniego pola w każdym świetle: lampki, ognia, grzyba, kryształu, ognika czy dnia. doorLit ustala observe().
static u8 doorLit[N];
static int gap(int i){ int d=i-AT(px,py); return T[i]==DOOR&&doorLit[i]&&(d==1||d==-1||d==W||d==-W); }
static int isPaper(int k){ return k==I_NOTE||k==I_READ||k==I_MAP; }
static int shines(void){ return lampOn&&!hood; }
static int flame(void){ return shines()||paperT>0; }                // czy gracz niesie odsłonięty ogień
static float sinceIn;                                                // ile trwa wyprawa na ekranie: na wejściu oczy nie są zaskoczone światłem
static int spark;                                                    // w tej turze skrzesano iskrę: podpala gaz i to, co suche, tak samo jak lampka
static int realLen;                                                   // gen.c: kroki od wejścia do Artefaktu
static int burnMax(void){ return BURN_MAX+realLen/BURN_LEN; }
static void unseen(int i){ if(mem[i]&&!wasT[i]&&!(vis[i]&&lum(L[i])>.035f)){ wasT[i]=T[i]+1; wasG[i]=G[i]; } }      // woła się tuż przed zmianą pola: szkic nie wie, czego gracz nie widział
static void lost(int i){ unseen(i); G[i]=0; glife[i]=0; if(!wasT[i]) known[i]=told[i]=0; }                          // rzecz przepada
static void setLamp(int v){ lampOn=v; hood=beam=0; }
static int glows(int k){ return k==I_SHROOM||k==I_SHARD; }          // świeci samo: widać, co to, także po ciemku
static int reach(int e);
static int hasShard(void){ for(int i=0;i<nbag-!!hand;i++) if(bag[i].k==I_SHARD&&reach(i)) return 1; return 0; }     // przysypany nie świeci na zewnątrz
static int hasSeal(void){ for(int i=0;i<nbag-!!hand;i++) if(bag[i].k==I_SEAL) return 1; return 0; }
static int seal(int t){ return trait==t&&hasSeal(); }               // niesie Artefakt o tej cesze
static int sealOut(int t){ if(trait==t) for(int i=0;i<nbag-!!hand;i++) if(bag[i].k==I_SEAL) return reach(i); return 0; }     // jw., a rzeczy nad nim go nie tłumią
static int bagShroom(void){ int b=-1; for(int i=0;i<nbag-!!hand;i++) if(bag[i].k==I_SHROOM&&bag[i].life>0&&reach(i)&&(b<0||bag[i].life>bag[b].life)) b=i; return b; }

// ───────── dziennik ─────────
#define LOGN 4096             // dziennik pamięta całą wyprawę
static struct {char s[320];int tone,turn;float at;} lg[LOGN]; static int lgn,logUp,lgx,lgy,lgw,lgh;   // logUp: o ile wierszy odsunięto widok od najnowszego wpisu
static void say3(const char*a,const char*b,const char*c,int tone){
  char t[320]; int n=0; if(phase<2) logUp=0; const char*p[3]={a,b,c}; for(int k=0;k<3;k++) for(const char*s=p[k];s&&*s&&n<318;) t[n++]=*s++; t[n]=0;
  if(lgn){ char*q=lg[(lgn-1)%LOGN].s; int i=0; while(q[i]&&q[i]==t[i])i++; if(q[i]==t[i]){ lg[(lgn-1)%LOGN].turn=turns; lg[(lgn-1)%LOGN].at=now; return; } }
  int e=lgn++%LOGN; for(int i=0;i<=n;i++) lg[e].s[i]=t[i]; lg[e].tone=tone;lg[e].turn=turns;lg[e].at=now;
}
static void say(const char*s,int tone){ say3(s,0,0,tone); }
EXPORT(last) const char*last(void){ return lgn?lg[(lgn-1)%LOGN].s:""; }
static char note_[200]; EXPORT(note_ptr) char*note_ptr(void){ return note_; }
EXPORT(note) void note(void){ note_[199]=0; if(phase) say(note_,0); }   // na ekranie początkowym note_ widać pod ustawieniami

#define NOTES 40
static int splintAt,splintRead;                    // złamany stempel przed zawałem na trasie głównej (−1: brak); czy gracz go obejrzał
static int nnote,nchart; static struct {int at,flip;} chart[8];
#include "gen.c"

// ───────── promienie ─────────
// Idzie przez siatkę od (x0,y0) do (x1,y1). Zwraca, ile światła przeszło (0..1).
// Pole startowe i docelowe nie zasłaniają. body: cień rzuca też sam gracz.
static float ray(float x0,float y0,float x1,float y1,int body){
  int x=(int)x0,y=(int)y0,ex=(int)x1,ey=(int)y1;
  float dx=x1-x0,dy=y1-y0; int ix=dx>0?1:-1,iy=dy>0?1:-1;
  float ddx=ab(dx)<1e-6f?1e9f:ab(1/dx),ddy=ab(dy)<1e-6f?1e9f:ab(1/dy);
  float tx=ddx*(dx>0?x+1-x0:x0-x),ty=ddy*(dy>0?y+1-y0:y0-y),t=1;
  for(int n=0;n<220;n++){
    if(x==ex&&y==ey) return t;
    if(tx<ty){tx+=ddx;x+=ix;} else {ty+=ddy;y+=iy;}
    if(x==ex&&y==ey) return t;
    if(!IN(x,y)) return 0;
    t*=trans[AT(x,y)];
    if(body&&x==px&&y==py) t*=.25f;
    if(t<.02f) return 0;
  }
  return 0;
}
static const float OX[5]={0,.32f,-.32f,.32f,-.32f}, OY[5]={0,.32f,.32f,-.32f,-.32f};

// Tafle miki są lustrami. Lico to jedna ściana jednego pola miki, na którą gracz ma widok; promień odbija się od niego jak od zwierciadła.
static struct {float x,y; int nx,ny;} lico[64]; static int nlico;
// Czy z (px,py) widać w licu m punkt (qx,qy); (*hx,*hy): miejsce na tafli, od którego promień się odbija.
static int bounce(int m,float qx,float qy,float*hx,float*hy){
  float X=px+.5f,Y=py+.5f,fx=lico[m].x,fy=lico[m].y; int nx=lico[m].nx,ny=lico[m].ny;
  if(ny){ if((qy-fy)*ny<=0) return 0; float my=2*fy-Y,h=X+(qx-X)*(fy-my)/(qy-my)-fx; if(ab(h)>.5f) return 0; *hx=fx+h*.98f; *hy=fy+ny*.02f; }
  else { if((qx-fx)*nx<=0) return 0; float mx=2*fx-X,h=Y+(qy-Y)*(fx-mx)/(qx-mx)-fy; if(ab(h)>.5f) return 0; *hy=fy+h*.98f; *hx=fx+nx*.02f; }
  return 1; }
static void mirrors(void){          // co gracz widzi w taflach: pola za załomem, których wprost nie widać
  static u8 img[N]; float ax=px+.5f,ay=py+.5f; nlico=0;
  for(int y=ci(vy0,1,H-2);y<=ci(vy1,1,H-2);y++)for(int x=ci(vx0,1,W-2);x<=ci(vx1,1,W-2);x++){ int i=AT(x,y); if(!mica[i]) continue;
    for(int k=0;k<4&&nlico<64;k++){ int j=i+N4[k]; if(opaque(j)||!vis[j]) continue; int nx=(k==1)-(k==3),ny=(k==2)-(k==0); float fx=x+.5f+nx*.5f,fy=y+.5f+ny*.5f;
      if((ax-fx)*nx+(ay-fy)*ny<=0||ray(ax,ay,fx+nx*.02f,fy+ny*.02f,0)<=0) continue; lico[nlico].x=fx; lico[nlico].y=fy; lico[nlico].nx=nx; lico[nlico++].ny=ny; } }
  if(!nlico) return; for(int i=0;i<N;i++) img[i]=0;
  for(int m=0;m<nlico;m++){ int cx=(int)(lico[m].x+lico[m].nx*.5f),cy=(int)(lico[m].y+lico[m].ny*.5f);
    for(int y=ci(cy-MIRROR_R,1,H-2);y<=ci(cy+MIRROR_R,1,H-2);y++)for(int x=ci(cx-MIRROR_R,1,W-2);x<=ci(cx+MIRROR_R,1,W-2);x++){ int i=AT(x,y); if(vis[i]||img[i]||opaque(i)||(x-cx)*(x-cx)+(y-cy)*(y-cy)>MIRROR_R*MIRROR_R) continue;
      float hx,hy; for(int k=0;k<5&&!img[i];k++) if(bounce(m,x+.5f+OX[k]*.7f,y+.5f+OY[k]*.7f,&hx,&hy)&&ray(hx,hy,x+.5f+OX[k]*.7f,y+.5f+OY[k]*.7f,0)>0) img[i]=1; } }
  for(int i=0;i<N;i++) vis[i]|=img[i]; }

// Pole widzenia gracza (bez względu na światło). Ściany widać, gdy widać sąsiednią podłogę.
static void fov(void){
  for(int i=0;i<N;i++) trans[i]=opaque(i)?0:1;
  float ax=px+.5f,ay=py+.5f;
  for(int i=0;i<N;i++) vis[i]=0;
  int X0=ci(vx0-3,1,W-2),X1=ci(vx1+3,1,W-2),Y0=ci(vy0-3,1,H-2),Y1=ci(vy1+3,1,H-2);   // dalej i tak nic nie widać na ekranie
  for(int y=Y0;y<=Y1;y++)for(int x=X0;x<=X1;x++){
    int i=AT(x,y); if(opaque(i)) continue;
    int h=0; for(int k=0;k<5&&h<2;k++) if(ray(ax,ay,x+.5f+OX[k],y+.5f+OY[k],0)>0) h+=k?1:2;
    vis[i]=h>=2;
  }
  mirrors();
  for(int y=Y0;y<=Y1;y++)for(int x=X0;x<=X1;x++){
    int i=AT(x,y); if(!opaque(i)) continue;
    for(int b=-1;b<2&&!vis[i];b++)for(int a=-1;a<2;a++){ int j=AT(x+a,y+b); if(!opaque(j)&&vis[j]){vis[i]=1;break;} }
  }
  for(int p=0;p<2;p++){ static u8 v[N]; for(int i=0;i<N;i++) v[i]=vis[i];      // rysunek może sięgać do dwóch pól w głąb skały
    for(int i=W+1;i<N-W-1;i++) if(mark[i]&&!v[i]) for(int b=-1;b<2;b++)for(int a=-1;a<2;a++){ int j=i+b*W+a; if(mark[j]==mark[i]&&v[j]) vis[i]=1; } }
  if(T[AT(px,py)]==DEEP) for(int i=0;i<N;i++) vis[i]=i==AT(px,py);   // głowa pod wodą: widać tylko własne pole
  for(int i=0;i<N;i++) if(T[i]==GRASS) trans[i]=.9f;   // porosty lekko przygaszają światło, ale nie zasłaniają widoku
  dirty=0;
}

// ───────── źródła światła ─────────
// still=1: bez migotania. Tak liczy się światło dla zasad gry, żeby los nie zależał od klatki.
static float jx(float a,u32 s){ return still?0:(vn(now*7,s)-.5f)*2*a*(calm?.15f:1); }
static float flick(float base,float amp,u32 s){ if(still)return base; if(calm)amp*=.15f; return base+amp*((vn(now*9,s)-.5f)*1.3f+(vn(now*23,s+91)-.5f)*.7f); }
static float fireK,fireHere;  // czy właśnie liczone światło pochodzi od ognia; ile takiego światła pada na gracza
static float coldK;           // jaka część właśnie liczonego światła jest zimna
static int coneOn; static float fallK=.035f;      // liczone właśnie światło jest snopem; jak szybko słabnie z odległością
static float cone(float dx,float dy){               // ile snopu dociera w stronę (dx,dy), w proporcjach obrazu
  static const signed char FX[4]={0,1,0,-1},FY[4]={-1,0,1,0}; float d=sq(dx*dx+dy*dy); return d<.3f?1:cl(((dx*FX[face]+dy*FY[face])/d-.80f)*8,0,1); }
static int beaming(void){ return beam&&shines(); }
static void light(float lx,float ly,float r,C3 c,int body){
  if(r<.5f) return; float cl_=coldK*lum(c);
  float ax=r>4?AX(1):1,ay=r>4?AY(1):1;   // małe światła liczą się w polach, duże sięgają na ekranie dalej w poziomie, żeby były okrągłe
  int x0=ci((int)fl(lx-r/ax),vx0,vx1),x1=ci((int)fl(lx+r/ax),vx0,vx1),y0=ci((int)fl(ly-r/ay),vy0,vy1),y1=ci((int)fl(ly+r/ay),vy0,vy1);
  int cx=(int)lx,cy=(int)ly,me=AT(px,py);
  for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
    int i=AT(x,y); if(!vis[i]||opaque(i)) continue;        // liczymy tylko to, co gracz i tak widzi
    float dx=(x+.5f-lx)*ax,dy=(y+.5f-ly)*ay,d2=dx*dx+dy*dy; if(d2>=r*r) continue; float q=coneOn?cone(dx,dy):1; if(q<=0) continue;
    float v; if(x==cx&&y==cy) v=1; else { v=0; for(int k=0;k<5;k++) v+=ray(lx-OX[k]*.4f,ly-OY[k]*.4f,x+.5f+OX[k],y+.5f+OY[k],body); v*=.2f; }  // 5 próbek → półcień
    if(v<=0) continue;
    float w=1-d2/(r*r); w=w*w*v*q/(1+d2*fallK);
    L[i]=add(L[i],sc(c,w)); CL[i]+=cl_*w; if(i==me) fireHere+=fireK*lum(c)*w;
  }
}
static float lampWant(void){ if(!shines()) return 0; float k=fuel>=FUEL_LOW?1:fuel/(float)FUEL_LOW; return .12f+.88f*k; }
// Artefakt niesiony w plecaku. Nic o tym nie mówi, można to tylko zauważyć:
// płomień chyli się ku miejscu, z którego go zabrano, grzyby przygasają w pobliżu, ogniki trzymają się bliżej, a znaki przestawiają się, gdy nikt nie patrzy.
static float shy(int x,int y){ if(!hasSeal()) return 1; int dx=x-px,dy=y-py,d=dx*dx+dy*dy; return d<20?.35f+.65f*d/20.f:1; }
static C3 carried;            // światło, które niesie gracz: tafle łapią je także poza jego zasięgiem
static float carriedCold;
static void reflect(int x0,int y0,int x1,int y1){     // tafle miki: najpierw liczymy, co na nie pada, potem świecą wszystkie naraz
  static struct {int i; C3 c; float k;} m[64]; int n=0;
  for(int y=y0;y<=y1&&n<64;y++)for(int x=x0;x<=x1&&n<64;x++){ int i=AT(x,y); if(!mica[i]) continue;
    C3 c={0,0,0}; float cold=0; int open=0;
    for(int k=0;k<4;k++){ int j=i+N4[k]; if(opaque(j)||!vis[j]) continue; open=1; if(x>vx0&&x<vx1&&y>vy0&&y<vy1&&lum(L[j])>lum(c)){ c=L[j]; cold=CL[j]; } }
    if(!open) continue;
    float dx=AX(x-px),dy=AY(y-py),d=sq(dx*dx+dy*dy)/MICA_FAR; if(d<1){ C3 b=sc(carried,.55f*(1-d)*(beaming()&&!paperT?cone(dx,dy):1)); if(lum(b)>lum(c)){ c=b; cold=carriedCold*lum(b); } }
    float v=lum(c); if(v<.03f) continue; m[n].i=i; m[n].k=cl(cold/v,0,1); m[n].c=v>.9f?sc(c,.9f/v):c; n++; }
  for(int k=0;k<n;k++){ coldK=m[k].k; light(m[k].i%W+.5f,m[k].i/W+.5f,MICA_R*(.3f+.7f*cl(sq(lum(m[k].c)),0,1)),sc(m[k].c,.24f),1); }
  // to, co mika rozprasza, już policzone; teraz odbicie: światło gracza biegnie dalej tak, jak od lustra
  int bm=beaming()&&!paperT; float R=bm?MIRROR_R:MICA_R+1.5f,cl_=lum(carried)>0?carriedCold:0; if(lum(carried)>.01f) for(int f=0;f<nlico;f++){
    float X=px+.5f,Y=py+.5f,dx=AX(lico[f].x-X),dy=AY(lico[f].y-Y),d=sq(dx*dx+dy*dy)/MICA_FAR; if(d>=1) continue; float in=bm?cone(dx,dy)*1.7f*(1-d*.6f):.95f*(1-d); if(in<=.02f) continue;
    int cx=(int)(lico[f].x+lico[f].nx*.5f),cy=(int)(lico[f].y+lico[f].ny*.5f),r=(int)(R/AY(1))+1,rx=(int)(R/AX(1))+1;
    for(int y=ci(cy-r,vy0,vy1);y<=ci(cy+r,vy0,vy1);y++)for(int x=ci(cx-rx,vx0,vx1);x<=ci(cx+rx,vx0,vx1);x++){ int i=AT(x,y); if(!vis[i]||opaque(i)) continue;
      float ex=AX(x+.5f-lico[f].x),ey=AY(y+.5f-lico[f].y),e=1-sq(ex*ex+ey*ey)/R; if(e<=0) continue; float v=0,hx,hy;
      for(int k=0;k<5;k++) if(bounce(f,x+.5f+OX[k],y+.5f+OY[k],&hx,&hy)) v+=.2f*ray(hx,hy,x+.5f+OX[k],y+.5f+OY[k],0); if(v<=0) continue;
      C3 c=sc(carried,in*v*e*sq(e)); L[i]=add(L[i],c); CL[i]+=cl_*lum(c); } }
  coldK=0; }
static void lights(void){
  int M=22,x0=ci(vx0-M,0,W-1),x1=ci(vx1+M,0,W-1),y0=ci(vy0-M,0,H-1),y1=ci(vy1+M,0,H-1);
  for(int y=vy0;y<=vy1;y++)for(int x=vx0;x<=vx1;x++){ L[AT(x,y)]=(C3){0,0,0}; CL[AT(x,y)]=0; }
  coldK=carriedCold=fireK=fireHere=0; carried=(C3){0,0,0};
  float X=px+.5f,Y=py+.5f,k=lampWant();
  if(!still){ if(k>0&&k<.55f&&!calm&&vn(now*5,3)>.72f) k*=.6f+.3f*vn(now*19,4); lampLvl+=(k-lampLvl)*cl(step_*7.2f,0,1); k=lampLvl; }
  float lxo=0,lyo=0; if(hasSeal()){ float gx=goalAt%W-px,gy=goalAt/W-py,g=sq(gx*gx+gy*gy); if(g>3){ lxo=gx/g*.27f; lyo=gy/g*.27f; } }
  static float low=1; if(!still) low+=((wick?.5f:1)-low)*cl(step_*8.4f,0,1); float lw=still?(wick?.5f:1):low;
  static float blue_; if(!still) blue_+=((whiff==1)-blue_)*cl(step_*6,0,1); float blue=still?whiff==1:blue_; C3 lamp=mix(LT_LAMP,LT_WISP,.62f*blue);      // przy gazie płomień sinieje
  if(k>.02f) carried=sc(lamp,k*lw);
  if(k>.02f&&beam){ float q=(.6f+1.9f*k)*(.45f+.55f*lw)*flick(1,.16f+.5f*blue,5); coneOn=1; fallK=.010f; light(X+lxo+jx(.13f,1),Y+lyo+jx(.13f,2),(1.2f+(BEAM_R-1.2f)*k)*lw,sc(lamp,q),0); coneOn=0; fallK=.035f;
    light(X,Y,2.6f,sc(lamp,.16f*q),0); }        // szpary w osłonie: ledwie widać, co jest tuż obok
  else if(k>.02f) light(X+lxo+jx(.13f,1),Y+lyo+jx(.13f,2),(1.2f+(LAMP_R-1.2f)*k)*lw,sc(lamp,(.6f+1.9f*k)*(.45f+.55f*lw)*flick(1,.16f+.5f*blue,5)),0);
  if(!still&&flash>.01f) light(X,Y,5,sc(LT_TORCH,flash*2.2f),0);
  fireK=1; if(paperT>0){ float q=.55f+.45f*cl(paperT/4.f,0,1); carried=add(carried,sc(LT_TORCH,.8f*q)); light(X+jx(.2f,21),Y+jx(.2f,22),PAPER_R*q,sc(LT_TORCH,1.9f*q*flick(1,.35f,23)),0); }
  fireK=0;
  coldK=1; int m=bagShroom(),dim=!flame(); if(m>=0&&dim){ carried=sc(LT_SHROOM,.35f); carriedCold=1; }
  if(dim&&hasShard()){ carried=sc(LT_CRYSTAL,.4f); carriedCold=1; }
  if(m>=0&&dim) light(X,Y,FAINT_R,sc(LT_SHROOM,(hasSeal()?.3f:.45f)*cl(bag[m].life/120.f,.25f,1)*flick(1,.08f,8)),0);
  if(sealOut(TR_GLOW)){ light(X,Y,GLOW_R,sc(LT_ART,1.25f),0); if(dim){ carried=sc(LT_ART,.8f); carriedCold=1; } }
  if(dim&&hasShard()) light(X,Y,SHARD_R,sc(LT_CRYSTAL,.6f),0);
  coldK=0;
  for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
    int i=AT(x,y); u32 s=i*3+11; X=x+.5f;Y=y+.5f;
    fireK=1; if(burn[i]) light(X+jx(.3f,s),Y+jx(.3f,s+1),6.5f,sc(flammable(i)?LT_FIRE:LT_WISP,(T[i]==OIL||!flammable(i)?1.2f:.85f)*flick(.75f,.5f,s+2)),1);
    if(onfire[i]){ float q=cl(*fuse(i)/70.f,.18f,1); int c=O[i]==O_PIT;
      light(X+jx(.16f,s),Y+jx(.16f,s+1),(c?11.f:9.5f)*(.35f+.65f*q),sc(LT_TORCH,(c?2.4f:2.f)*q*flick(1,.32f,s+2)),1); }
    fireK=0; coldK=1; if(O[i]==O_CRYSTAL) light(X,Y,FAINT_R,sc(LT_CRYSTAL,still?.42f:.32f+.2f*vn(now*.45f,s)),1);
    if(G[i]==I_SHROOM&&!burn[i]) light(X,Y,FAINT_R,sc(LT_SHROOM,.45f*shy(x,y)*(glife[i]?cl(glife[i]/120.f,.25f,1):1)*flick(1,.08f,s)),1);
    if(G[i]==I_SHARD) light(X,Y,SHARD_R,sc(LT_CRYSTAL,.5f),1);
    if(G[i]==I_SEAL&&trait==TR_GLOW) light(X,Y,GLOW_R,sc(LT_ART,1.1f),1);
    coldK=0; if(T[i]==EXIT) light(X,Y-.2f,9,sc(LT_DAY,2.1f),1);   // dzienne światło wpada przez wylot: stałe, nie migocze
  }
  coldK=1; for(int q=0;q<wisps;q++) light(still?wisp[q].cx+.5f:wisp[q].x,still?wisp[q].cy+.5f:wisp[q].y,(still?wisp[q].lv:wisp[q].eye)+.6f,sc(LT_WISP,(.30f+.11f*(still?wisp[q].lv:wisp[q].eye))*flick(1,.18f,500+q)),1);
  coldK=0; reflect(x0,y0,x1,y1);
  ambient=lum(L[AT(px,py)]); coldHere=CL[AT(px,py)];
  // oczy przyzwyczajone do ciemności: nie światło, tylko nikły, szary obraz najbliższych pól
  float nv=still?cl((adapt-5)/(ADAPT_T-5.f),0,1)*!blind:nightLvl; if(nv>0) light(px+.5f,py+.5f,NIGHT_R,sc((C3){.95f,1,1.05f},.115f*nv),0);
  // ściana bierze światło z podłogi po stronie, którą gracz widzi — nic nie przecieka przez skałę
  for(int y=vy0;y<=vy1;y++)for(int x=vx0;x<=vx1;x++){
    int i=AT(x,y); if(!vis[i]||!opaque(i)) continue; C3 t={0,0,0}; float tc=0;
    for(int b=-1;b<2;b++)for(int a=-1;a<2;a++){ if(!IN(x+a,y+b)) continue; int j=AT(x+a,y+b); if(opaque(j)||!vis[j]) continue;
      float ck=CL[j]*((a&&b)?.62f:.92f); if(ck>tc) tc=ck;
      C3 c=sc(L[j],(a&&b)?.62f:.92f); if(c.r>t.r)t.r=c.r; if(c.g>t.g)t.g=c.g; if(c.b>t.b)t.b=c.b; }
    if(burn[i]) t=add(t,sc(LT_FIRE,.6f));
    L[i]=t; CL[i]=tc;
  }
  for(int p=0;p<2;p++) for(int y=vy0;y<=vy1;y++)for(int x=vx0;x<=vx1;x++){ int i=AT(x,y); if(!mark[i]||!vis[i]||mx3(L[i])>0) continue;   // dalsze rzędy rysunku
    for(int b=-1;b<2;b++)for(int a=-1;a<2;a++) if(IN(x+a,y+b)){ int j=AT(x+a,y+b); C3 c=sc(L[j],.85f); if(mark[j]==mark[i]&&lum(c)>lum(L[i])) L[i]=c; } }
}

// ───────── rozpoznawanie ─────────
// 1 = widać wyraźnie, 0 = nie sposób odróżnić od tła. Zależy od odległości i od światła NA obiekcie.
static float clarity(int x,int y,float l){
  float dx=AX(x-px),dy=AY(y-py),d=sq(dx*dx+dy*dy);
  return cl(1.12f-(d-5)/12.f,0,1)*cl(sq(l)*2.1f,0,1)*(blind?.12f:1);
}
static int sees(void){ return blind?0:see>=SEE_CLEAR?2:see>=SEE_DIM?1:0; }     // co widać w rękach i w plecaku: 2 wszystko, 1 domysły, 0 dotyk
// W półmroku przedmiot bywa brany za inny o tych samych gabarytach; domysł zmienia się z turą.
static int guess(int k,int salt){
  static const u8 SM[4]={I_FLINT,I_PEBBLE,I_NOTE,I_PEBBLE},EL[2]={I_FLASK,I_STONE},BR[3]={I_TORCH,I_STUB,I_BONE};
  u32 h=hash(salt,turns/3,5); switch(k?shOf(k):SN){ case S_DOT:return SM[h%4]; case S_ELL:return EL[h%2]; case S_BAR:return BR[h%3]; } return k;
}
static const char*feel(int k){ return glows(k)?K[k].nom:SH[shOf(k)].feel; }
static const char*nameBy(int s,int k,int salt,int acc,const char**suf){
  *suf=""; if(s==0) return SH[shOf(k)].feel; int g=s==2?k:guess(k,salt); if(s==1) *suf="?"; return acc?K[g].acc:K[g].nom;
}
static const char*name(int k,int salt,int acc,const char**suf){ return nameBy(glows(k)?2:sees(),k,salt,acc,suf); }

// ───────── plecak ─────────
// Każdy przedmiot to klocek. Plecak sam niczego nie przekłada, rzeczy tylko osiadają: liczy się układ, który zostawił gracz.
static int cells(int k,int rot,int*X,int*Y,int*w,int*h){   // pola klocka po obrocie o rot·90°, od lewego górnego rogu
  int s=shOf(k),n=SH[s].n,mx=9,my=9; *w=*h=0;
  for(int i=0;i<n;i++){ int x=SH[s].x[i],y=SH[s].y[i]; for(int r=0;r<(rot&3);r++){int t=x;x=-y;y=t;} X[i]=x;Y[i]=y; if(x<mx)mx=x; if(y<my)my=y; }
  for(int i=0;i<n;i++){ X[i]-=mx;Y[i]-=my; if(X[i]>=*w)*w=X[i]+1; if(Y[i]>=*h)*h=Y[i]+1; } return n;
}
static u32 maskOf(int k,int rot,int x,int y){   // 0, gdy wystaje poza plecak
  int X[CELLS],Y[CELLS],w,h,n=cells(k,rot,X,Y,&w,&h); if(x<0||y<0||x+w>BAG_W||y+h>BAG_H) return 0;
  u32 m=0; for(int i=0;i<n;i++) m|=1u<<((y+Y[i])*BAG_W+x+X[i]); return m;
}
static u32 taken(int skip){ u32 m=0; for(int i=0;i<nbag;i++) if(i!=skip) m|=maskOf(bag[i].k,bag[i].rot,bag[i].x,bag[i].y); return m; }
// Wszystko leży na dnie albo na czymś, co leży na dnie. Rzecz wkłada się od góry i spada prosto, dopóki coś jej nie zatrzyma.
static int dropY(int k,int rot,int x,u32 occ){   // wiersz, w którym się zatrzyma; -1: nie wejdzie
  int y=-1; for(;;){ u32 m=maskOf(k,rot,x,y+1); if(!m) return y; m|=m>>BAG_W; m|=m>>2*BAG_W; m|=m>>4*BAG_W; if(m&occ) return y; y++; } }   // droga od otworu też musi być wolna
static void settle(int skip){                    // co straciło oparcie, osiada; zaczepione o siebie rzeczy osiadają razem
  for(;;){ u32 g=0; int up=1; u8 ok[BAG_MAX+1]={0};
    while(up){ up=0; for(int i=0;i<nbag;i++) if(i!=skip&&!ok[i]){ Item*b=&bag[i]; u32 d=maskOf(b->k,b->rot,b->x,b->y+1); if(!d||(d&g)){ ok[i]=1; up=1; g|=maskOf(b->k,b->rot,b->x,b->y); } } }
    int n=0; for(int i=0;i<nbag;i++) if(i!=skip&&!ok[i]){ bag[i].y++; n++; } if(!n) return; } }
static int cover(int e,u32 occ){                 // ile warstw leży nad rzeczą: rzędy, w których choć jedno pole zajmuje coś innego
  int c=0; occ&=~maskOf(bag[e].k,bag[e].rot,bag[e].x,bag[e].y); for(int r=0;r<bag[e].y;r++) c+=(occ>>r*BAG_W&((1u<<BAG_W)-1))!=0; return c; }
static int reach(int e){ return (mode==4&&e==sel)||cover(e,taken(mode==4?sel:-1))<BURY; }
static int place(Item*b,u32 occ){                // podpowiedź: nic nie zasypać, trzymać stos nisko, nie zostawiać dziur
  int best=-9999; for(int r=0;r<4;r++)for(int x=0;x<BAG_W;x++){ int y=dropY(b->k,r,x,occ); if(y<0) continue; u32 m=maskOf(b->k,r,x,y),a=m|occ; int s=y,top=0; while(!(a>>top*BAG_W&((1u<<BAG_W)-1))) top++; s+=top*10;
    for(int i=0;i<nbag;i++) if(cover(i,a)>=BURY) s-=100; if(b->k==I_SEAL&&trait==TR_HEAVY) for(int i=0;i<nbag;i++) if(&bag[i]!=b&&(bag[i].k==I_FLASK||bag[i].k==I_SHROOM)&&maskOf(bag[i].k,bag[i].rot,bag[i].x,bag[i].y)&m<<BAG_W) s-=60; for(int i=0;i<BAG_MAX-BAG_W;i++) if(m>>i&1&&!(a>>(i+BAG_W)&1)) s-=3;
    if(s>best){ best=s; b->x=x;b->y=y;b->rot=r; } }
  return best>-9999; }
static int tries;
static int solve(const u8*k,int n,u32 occ){    // czy klocki w ogóle dają się ułożyć (z nawrotami); każdy klocek jest w pionie bez dziur, więc taki układ da się też złożyć, wrzucając od góry
  if(!n||shOf(k[0])==S_DOT) return 1; if(--tries<0) return 0;
  for(int r=0;r<4;r++)for(int y=0;y<BAG_H;y++)for(int x=0;x<BAG_W;x++){ u32 m=maskOf(k[0],r,x,y); if(m&&!(m&occ)&&solve(k+1,n-1,occ|m)) return 1; } return 0;
}
static int stow(int k,int lf){           // 1 weszło, 0 trzeba przełożyć rzeczy, -1 nie da się upakować
  if(nbag>=BAG_MAX) return -1;
  bag[nbag].k=k;bag[nbag].life=lf; if(place(&bag[nbag],taken(-1))){nbag++;return 1;}
  u8 o[BAG_MAX]; int n=0,area=0; for(int a=CELLS;a>0;a--) for(int i=0;i<=nbag;i++) if(SH[shOf(bag[i].k)].n==a){ o[n++]=bag[i].k; area+=a; }
  tries=20000; return area<=BAG_W*BAG_H&&solve(o,n,0)?0:-1;
}
static void bagDel(int i){ int i0=i; for(;i<nbag-1;i++) bag[i]=bag[i+1]; nbag--; settle(-1); if(i0==sel||!nbag) mode=0; if(i0<sel) sel--; if(sel>=nbag) sel=nbag?nbag-1:0; }

// ───────── ogień, ogniki, koniec tury ─────────
static void ignite(int i){ if(burn[i]||!flammable(i)) return; burn[i]=T[i]==OIL?14+rnd()%8:T[i]==THICKET?9:T[i]==PROP?12+rnd()%4:4+rnd()%4; if(T[i]==PROP&&vis[i]) say("Stempel zajmuje się ogniem.",2); }
static void startZone(int z,int t);
static void flare(int i){                          // cała kieszeń gazu wypala się naraz, w dwie tury; to, co w niej suche, płonie dłużej
  static int q[N]; int a=0,b=0,seen_=0; if(!gas[i]) return; q[b++]=i; gas[i]=0;
  while(a<b){ int j=q[a++]; seen_|=vis[j]; ignite(j); if(!burn[j]) burn[j]=2; for(int k=0;k<4;k++){ int e=j+N4[k]; if(gas[e]){ gas[e]=0; q[b++]=e; } } }
  say(seen_?"Powietrze zajmuje się błękitnym płomieniem.":"Z głębi jaskini dobiega głuchy huk.",2); }
static int burnMap(int id);
static void paperTurn(void){                       // kartki i mapy spalają się od każdego ognia na własnym polu i na czterech sąsiednich; w wodzie są mokre
  for(int i=W;i<N-W;i++){ if(!isPaper(G[i])||depth(i)) continue; int h_=burn[i]||onfire[i]; for(int k=0;k<4;k++) h_|=burn[i+N4[k]]||onfire[i+N4[k]]; if(!h_) continue;
    int map=G[i]==I_MAP; if(vis[i]) say(!known[i]?"Coś, co leżało przy ogniu, zajmuje się i znika.":map?"Mapa leżąca przy ogniu zajmuje się. Zostaje z niej popiół.":"Kartka leżąca przy ogniu zajmuje się. Zostaje z niej popiół.",1);
    if(map) burnMap(glife[i]); lost(i); } }
static void fireTurn(void){
  static u8 nxt[N]; for(int i=0;i<N;i++) nxt[i]=0;
  for(int i=W;i<N-W;i++) if(gas[i]){ int h_=burn[i]||onfire[i]; for(int k=0;k<4;k++) h_|=burn[i+N4[k]]||onfire[i+N4[k]]; if(h_) flare(i); }
  paperTurn();
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){ int i=AT(x,y); if(!burn[i]) continue;
    int d[4]={i-1,i+1,i-W,i+W};
    for(int k=0;k<4;k++) if(flammable(d[k])&&rf()<(T[d[k]]==OIL?.75f:T[d[k]]==PROP?.2f:.5f)) nxt[d[k]]=1;
    if(!depth(i)){                                                             // nad wodą płonie tylko gaz: tego, co leży na dnie, ogień nie sięga
      if(G[i]==I_SHROOM||G[i]==I_BONE) lost(i);                                // przepada w ogniu
      if(G[i]==I_TORCH) onfire[i]=1;
      if(G[i]==I_FLASK&&burn[i]<=2){ lost(i); burn[i]=12; T[i]=OIL; if(vis[i]) say("Flakonik pęka w ogniu i oliwa bucha płomieniem.",1); } }
    if(--burn[i]==0){ if(T[i]==PROP&&crack[i]&&!zoneT[crack[i]]){ startZone(crack[i],6); if(vis[i]) say("Przepalony stempel łamie się. Strop nad nim zaczyna pękać.",2); } if(flammable(i)){ unseen(i); T[i]=ASH; } dirty=1; } }
  for(int i=0;i<N;i++) if(nxt[i]||(onfire[i]&&flammable(i))) ignite(i);        // płonąca pochodnia zajmuje porosty, na których leży
}
// Po ciemku najbliższy ognik podpływa do gracza, a potem prowadzi: do Artefaktu albo nad głęboką wodę. Czeka, gdy gracz zostaje w tyle.
static int guide=-1,guideMet,guideGo,guideTo;           // który prowadzi, czy już podpłynął, czy już ruszył, dokąd
static int wispWay(int from,int to){                    // następne pole najkrótszej drogi from→to albo −1
  static int d[N],q[N]; int a=0,b=0; if(from==to) return -1; for(int i=0;i<N;i++) d[i]=0; q[b++]=to; d[to]=1;
  while(a<b){ int i=q[a++]; for(int k=0;k<4;k++){ int j=i+N4[k]; if(j==from) return i; if(!d[j]&&!ROCK(T[j])&&T[j]!=EXIT){ d[j]=1; q[b++]=j; } } } return -1; }
static int wispGoal(int k){                             // co drugi wiedzie nad wodę (najbliższą głębię), reszta do Artefaktu, gdziekolwiek teraz leży
  int best=-1,bd=1<<30,art=goalAt; for(int i=0;i<N;i++) if(G[i]==I_SEAL) art=i; if(!(hash(goalAt,k,11)&1)) return art;
  for(int i=0;i<N;i++) if(T[i]==DEEP){ int a=i%W-wisp[k].cx,b=i/W-wisp[k].cy,d=a*a+b*b; if(d<bd){ bd=d; best=i; } } return best<0?art:best; }
static int gap2(int x,int y){ return (x-px)*(x-px)+(y-py)*(y-py); }
static void guideTurn(void){
  if(flame()||hasSeal()){ if(guide>=0&&flame()&&guideMet) say("Ognik cofa się od płomienia.",0); guide=-1; return; }
  if(guide>=0) return; int bd=GUIDE_R*GUIDE_R; for(int k=0;k<wisps;k++){ int d=gap2(wisp[k].cx,wisp[k].cy); if(d<bd){ bd=d; guide=k; } }
  if(guide>=0){ guideMet=guideGo=0; guideTo=wispGoal(guide); } }
static int leadWisp(int k){                             // ruch prowadzącego; 0: nie ma drogi, niech błądzi jak inne
  int cx=wisp[k].cx,cy=wisp[k].cy,c=AT(cx,cy),g=gap2(cx,cy),j; wisp[k].will=3;
  if(!guideMet){ if(g<=9){ guideMet=1; say("Ognik podpływa i zawisa obok.",3); j=c; } else if((j=wispWay(c,AT(px,py)))<0) return 0; }
  else if(g>100){ guideMet=guideGo=0; j=c; }
  else if(g<=16&&c!=guideTo){ if((j=wispWay(c,guideTo))<0) return 0; if(!guideGo){ guideGo=1; say("Ognik odpływa powoli i czeka.",0); } }
  else j=c;
  wisp[k].px=cx;wisp[k].py=cy; if(j!=AT(px,py)){ wisp[k].cx=j%W; wisp[k].cy=j/W; } return 1; }
static int scared(int x,int y){ int g=gap2(x,y); if(!flame()) return 0; return !beam||paperT>0||g<=4?g<100:g<BEAM_R*BEAM_R&&cone(AX(x-px),AY(y-py))>0; }
static void wispTurn(void){
  static const int D[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
  guideTurn();
  for(int k=0;k<wisps;k++){ int cx=wisp[k].cx,cy=wisp[k].cy,bx=cx,by=cy; float best=-9;
    if(k==guide&&leadWisp(k)){ float d=wisp[k].will-wisp[k].lv; wisp[k].lv+=cl(d,-WISP_STEP,WISP_STEP); continue; }
    for(int q=0;q<4;q++){ int nx=cx+D[q][0],ny=cy+D[q][1],i=AT(nx,ny); if(opaque(i)||T[i]==EXIT||(nx==px&&ny==py)) continue;
      float s=rf()+(nx==wisp[k].px&&ny==wisp[k].py?-.8f:0)+(nx-cx==cx-wisp[k].px&&ny-cy==cy-wisp[k].py?.45f:0); if(hasSeal()){ int a=(cx-px)*(cx-px)+(cy-py)*(cy-py),b=(nx-px)*(nx-px)+(ny-py)*(ny-py); int near_=sealOut(TR_GLOW)?12:30; if(a<900) s+=a>near_?(b<a?.38f:-.2f):(b>a?.3f:-.2f); }
      else if(scared(cx,cy)) s+=gap2(nx,ny)>gap2(cx,cy)?.6f:-.3f;                       // od płomienia uciekają, ale tylko gdy ich światło sięga
      if(s>best){best=s;bx=nx;by=ny;} }
    wisp[k].px=cx;wisp[k].py=cy;wisp[k].cx=bx;wisp[k].cy=by;
    // blask: ognik obiera sobie nowy cel i dochodzi do niego powoli
    float d=wisp[k].will-wisp[k].lv; wisp[k].lv+=cl(d,-WISP_STEP,WISP_STEP); if(ab(d)<.05f&&rf()<.25f) wisp[k].will=1+.25f*(int)(16*rf()); }
}
static void rect(void){ int a=ci(camx,0,VW()-1),b=ci(camy,0,VH()-1),c=ci(camx+mw-1,0,VW()-1),d=ci(camy+mh-1,0,VH()-1),x0=WX(a,b),y0=WY(a,b),x1=WX(c,d),y1=WY(c,d);
  vx0=x0<x1?x0:x1; vx1=x0<x1?x1:x0; vy0=y0<y1?y0:y1; vy1=y0<y1?y1:y0; }
static void view(void){
  int cx=mw*3/10,cy=mh*3/10;   // kamera przeskakuje całymi polami i rusza dopiero, gdy gracz zbliży się do brzegu
  int ax=camx,ay=camy,u=VX(px,py),v=VY(px,py); camx=ci(camx,u-mw+1+cx,u-cx); camy=ci(camy,v-mh+1+cy,v-cy); if(ax!=camx||ay!=camy) dirty=1;
  rect();
}
static int artShift;
static void props(void){ for(int z=0;z<ZONES;z++) held[z]=0; for(int i=0;i<N;i++) if(T[i]==PROP) held[crack[i]]=1; }
// Oczy. Bez płomienia (zimne światło jest za słabe, żeby przeszkadzać) przyzwyczajają się do ciemności; nagły blask oślepia je na parę tur.
static int eyes(void){
  int a0=adapt,b0=blind; float fire=ambient-coldHere; if(blind) blind--;
  if(fire>=BRIGHT){ if(adapt>=ADAPT_T){ blind=BLIND_T; say("Blask bije po oczach. Widać tylko jasne plamy.",1); } adapt=0; }
  else if(fire>.05f) adapt=adapt>3?adapt-3:0;
  else if(adapt<ADAPT_T&&++adapt==ADAPT_T&&T[AT(px,py)]!=DEEP) say("Oczy przywykły do ciemności. Najbliższe pola majaczą szaro.",3);
  return adapt!=a0||blind!=b0; }
static int lit(int i){ return !mark[i]||!ins[mark[i]].cold||(CL[i]>.015f&&CL[i]*2.2f>lum(L[i])); }   // napis z zimnego światła niknie przy płomieniu
static void observe(void){     // po każdej turze: co widać, co rozpoznano, ile światła pada na ręce
  view(); props(); wasT[AT(px,py)]=0; if(dirty) fov(); if(artShift!=hasSeal()){ int sees_=0; for(int i=0;i<N;i++) if(mark[i]&&vis[i]) sees_=1; if(!sees_) artShift=hasSeal(); }
  still=1; lights(); if(eyeTick){ eyeTick=0; if(eyes()) lights(); } still=0; see=lum(L[AT(px,py)]);
  for(int y=vy0;y<=vy1;y++)for(int x=vx0;x<=vx1;x++){ int i=AT(x,y); glint[i]=0; if(!vis[i]) continue; float l=lum(L[i]),q=clarity(x,y,l); doorLit[i]=l>.015f; if(l>.035f&&!blind){ mem[i]=1; wasT[i]=0; } shown[i]=lit(i);
    if(G[i]==I_GLINT&&ambient>.03f&&!blind&&depth(i)<2&&T[i]!=TALL&&!burn[i]) glint[i]=known[i]=mem[i]=1;       // odblask wraca do oka z każdej odległości
    odd[i]=q<.97f&&((G[i]&&!glint[i])||O[i]||(mark[i]&&shown[i])||crack[i]||T[i]==WATER||T[i]==DEEP||T[i]==WAIST||T[i]==GRASS||T[i]==TALL||T[i]==THICKET||T[i]==OIL||T[i]==CAVE||T[i]==PROP)&&!burn[i]&&!onfire[i]&&hf(x,y,900+turns/3)<.05f+.85f*(1-q/.97f);          // w słabym świetle pole bywa „nie wiadomo czym”
    if(!odd[i]) sure[i]=1;                              // raz rozpoznane pole w pamięci już nie jest zagadką
    int cm=mark[i]&&ins[mark[i]].cold; if(mark[i]&&!known[i]&&shown[i]&&clarity(x,y,l)>(cm?.3f:.62f)){ known[i]=1; if(!seen[mark[i]]){ seen[mark[i]]=1; say(cm?"W zimnym świetle na skale widać znaki.":"Na skale coś widnieje. To nie jest dzieło wody.",3); } }
    if((O[i]||(G[i]&&depth(i)<2&&T[i]!=TALL))&&(clarity(x,y,l)>.5f||(i==AT(px,py)&&sees()==2))) known[i]=1; }
}
static u8 gapSeen; static void noticeGap(void){ int c=AT(px,py),g=0; for(int k=0;k<4;k++) if(gap(c+(const int[]){-W,1,W,-1}[k])) g=1; if(g&&!gapSeen) say("W skale obok widać szczelinę. Kamień siedzi w niej luźno.",3); gapSeen=g; }
static int blen(const char*s){ int n=0; while(s[n]) n++; return n; }
static int cat(char*b,int n,const char*s){ while(*s&&n<300) b[n++]=*s++; b[n]=0; return n; }
static int catn(char*b,int n,int v){ char t[12]; int k=0; do{t[k++]='0'+v%10;v/=10;}while(v); while(k) b[n++]=t[--k]; b[n]=0; return n; }
static int riddle,trophOpen,trophPage,trophTab,trophHelp,trophNew;   // trophTab: 0 Artefakty, 1 znaki; trophHelp: czy pod Trofeami czeka pomoc
static void trophKey(int a),riddleKey(int a),trophLabel(char*b),trophScreen(void),riddleScreen(void);
// ── Poprzednik ── W jaskini może leżeć ktoś, kto był tu wcześniej: ktoś obcy albo gracz z poprzedniej, przegranej wyprawy.
// grave: [0] 7 = ważny, [1] rodzaj śmierci, [2] długość, [3] pole, [4] liczba rzeczy, [5..7] rzeczy, [8..10] ich stan, [11] skrót ziarna. JS przechowuje to między wyprawami.
static int grave[12],graveNew,first0[12]; static int bodyAt,bodyWho,bodyN,bodyHow,bodyRead,bodyK[3],bodyL[3]; static int length_;
static struct {int at,item,life,read;} crew[4];    // ciała czwórki wg przedmiotu (3: geolog); at −1: ten ktoś zawrócił
static int geoPick,needle;                         // kilof leży jeszcze przy geologu, a kompas przy tym, kto go nosił
static int toolAt(int r){ return r==3&&geoPick?I_PICK:r==1&&needle?I_COMPASS:0; }
static int lastRead,accused;                       // ostatnio przeczytana i oznaczona jako kłamliwa: numer notatki, 0 nic
static int heard; static signed char ans[5];       // imiona poznane z kartek; odpowiedzi: kto nosi przedmiot 0-3, kto zawalił (−1: brak)
static int crewAt(int i){ for(int r=0;r<4;r++) if(crew[r].at==i) return r; return -1; }
static int loot(int i){ int r=crewAt(i); return (i==bodyAt&&bodyN)||(r>=0&&(crew[r].item||toolAt(r))); }
EXPORT(grave_ptr) int*grave_ptr(void){ return grave; }
static void bury(int how){
  int n=0; for(int i=0;i<nbag&&n<3;i++){ int k=bag[i].k; if(k==I_SEAL||isPaper(k)||(how==4&&(k==I_FLASK||k==I_SHROOM||k==I_TORCH||k==I_BONE))||rf()<.35f) continue; grave[5+n]=k; grave[8+n]=bag[i].life; n++; }   // przepada część rzeczy, a w ogniu wszystko, co się pali
  grave[0]=7;grave[1]=how;grave[2]=length_;grave[3]=AT(px,py);grave[4]=n;grave[11]=(int)seedHash; graveNew=1; }
static void placeBody(void){             // ktoś, kto szedł przed tobą: poprzednik (ta sama jaskinia) albo obcy z twoją lampką
  int at=-1; bodyAt=-1;bodyRead=0;bodyWho=0;bodyN=0;
  if(grave[0]==7){ if(grave[11]==(int)seedHash&&grave[2]==length_){ bodyWho=2; int g=grave[3]; for(int q=0;q<81&&at<0;q++){ int d=0,a=0,b=0; for(int rr=0;rr<=4&&at<0;rr++) for(b=-rr;b<=rr&&at<0;b++) for(a=-rr;a<=rr&&at<0;a++){ d=g+b*W+a; if(d>W&&d<N-W&&!opaque(d)&&T[d]!=EXIT&&!O[d]&&!G[d]) at=d; } break; } }
    else if(rf()<.6f) bodyWho=1; }
  if(!bodyWho) return;
  if(at<0){ for(int t=0;t<40&&at<0;t++){ int i=spot(0,(int)(realLen*(.25f+.6f*rf()))); if(i>=0&&!crack[i]&&depth(i)<2) at=i; } if(at<0) return; }
  if(T[at]==TALL) T[at]=GRASS; O[at]=O_BODY; crack[at]=0; bodyAt=at; bodyHow=grave[1];
  bodyN=ci(grave[4],0,3); for(int i=0;i<bodyN;i++){ bodyK[i]=ci(grave[5+i],1,IN_-1); if(bodyK[i]==I_SEAL) bodyK[i]=I_BONE; bodyL[i]=grave[8+i];
    if(bodyWho==2&&bodyK[i]==I_PICK) geoPick=0; if(bodyWho==2&&bodyK[i]==I_COMPASS) needle=0; }      // wziął je tutaj, więc przy ciałach czwórki już ich nie ma
}
static const char*bodyDesc(int r),*splintDesc(void);
static void meetSplint(void){ if(splintRead) return; if(sees()<2){ say("Pod nogami trzeszczy połamane drewno.",0); return; } splintRead=1; say(splintDesc(),3); }
static void meetBody(int i){
  if(sees()<2){ say("Ktoś tu leży. Za ciemno, żeby zobaczyć więcej.",1); return; }
  int r=crewAt(i); if(r>=0){ if(crew[r].read) return; crew[r].read=1; say(bodyDesc(r),3); if(r==3&&geoPick) say("Obok leży kilof.",0); return; }
  if(bodyRead) return; bodyRead=1;
  if(bodyWho==1) say("Leży tu ktoś obcy. Ma taką samą lampkę jak ty, plecak też ułożył po twojemu.",3);
  else say(bodyHow==4?"Ktoś tu spłonął. Miał taką samą lampkę jak ty. Plecak też ułożył po twojemu.":bodyHow==5?"Ktoś tu utonął. Miał taką samą lampkę jak ty. Plecak też ułożył po twojemu.":bodyHow==7?"Ktoś tu leży z rozbitą głową, obok kamień. Miał taką samą lampkę jak ty. Plecak też ułożył po twojemu.":bodyHow==8?"Ktoś tu leży z wykręconą szyją, obok kamień. Miał taką samą lampkę jak ty. Plecak też ułożył po twojemu.":"Spod głazów wystaje ręka i lampka, taka sama jak twoja. Plecak też jest ułożony po twojemu.",3);
}

#include "story.c"
static void verdict(int ph);
// Koniec wyprawy: świat staje, zostaje dziennik i mapa. 2 z Artefaktem, 3 bez niego, 4 ogień, 5 woda, 6 zawał, 7 rozbita głowa, 8 skręcony kark (kamień po ciemku).
static void finish(int ph){
  static const char*const TX[]={
    "Wyniosłeś Artefakt na światło dzienne.",
    "Stoisz na świetle z pustymi rękami. Artefakt został w jaskini.",
    "Spłonąłeś. Płomienie gasną jeden po drugim i robi się ciemno.",
    "Zabrakło ci powietrza. Ostatni bąbel idzie w górę i pęka. Woda się wygładza.",
    "Strop runął na ciebie. Pył opada długo.",
    "Potknąłeś się o kamień w ciemności i uderzyłeś głową o skałę.",
    "Potknąłeś się o kamień w ciemności i upadłeś na kark. Coś w nim chrupnęło."};
  if(ph>3) bury(ph); mode=bagOpen=logOpen=0; say(TX[ph-2],ph==2?3:2); if(ph<=3) verdict(ph); phase=ph;
}
static void startZone(int z,int t){ if(!z||zoneT[z]) return; zoneT[z]=t; alarm_++; }
static int roofTurn(int me){         // zwraca 1, gdy zawał przysypał gracza
  int hit=0; static u8 fresh[ZONES]; for(int z=0;z<ZONES;z++) fresh[z]=0;
  for(int i=W;i<N-W;i++){ int z=crack[i]; if(!z||zoneT[z]||held[z]) continue; int hot_=burn[i]||onfire[i]; for(int k=0;k<4;k++) hot_|=burn[i+(const int[]){-W,1,W,-1}[k]]; if(hot_){ startZone(z,6); fresh[z]=1; if(vis[i]) say("Od żaru strop zaczyna pękać.",2); } }
  int z=crack[me]; if(z&&!zoneT[z]&&!held[z]){ int n=0; for(int i=0;i<N;i++) n+=crack[i]==z; startZone(z,2*n+2-seal(TR_HEAVY)); fresh[z]=1;   /* starcza, żeby dojść do końca i zawrócić */ say("Na kark sypie się pył. Strop trzeszczy. Nie stój tu.",2); }
  if(sealOut(TR_WARM)) for(int b=-HEAT_R;b<=HEAT_R;b++)for(int a=-HEAT_R;a<=HEAT_R;a++){ int i=me+b*W+a; if((a<0?-a:a)+(b<0?-b:b)>HEAT_R||i<W||i>=N-W) continue;
    z=crack[i]; if(!z||zoneT[z]||held[z]) continue; int n=0; for(int k=0;k<N;k++) n+=crack[k]==z; startZone(z,2*n+2); fresh[z]=1; say(vis[i]?"Od bijącego ciepła strop przed tobą zaczyna pękać.":"Gdzieś blisko od ciepła trzeszczy strop.",2); }
  for(z=1;z<=nzone;z++) if(zoneT[z]>0&&!fresh[z]){ zoneT[z]--;
    if(zoneT[z]<=4&&zoneT[z]&&crack[me]==z) say("Strop zaraz runie!",2);
    if(!zoneT[z]){ zoneT[z]=-1; dirty=1; if(crack[me]==z) hit=1; int far=SHAKE_FAR; for(int i=0;i<N;i++) if(crack[i]==z){ int a=i%W-px,b=i/W-py,d=(a<0?-a:a)+(b<0?-b:b); if(d<far) far=d; } shake=1-.65f*far/SHAKE_FAR; say("Strop wali się z hukiem. Przejście jest zasypane, ale głazy da się odgarnąć: idź prosto na nie.",1);
      for(int i=0;i<N;i++) if(crack[i]==z){ unseen(i); crack[i]=0; T[i]=CAVE; burn[i]=onfire[i]=0; life[i]=0; if(!wasT[i]) sure[i]=0; } } }
  return hit;
}
// Gazu nie widać. Płomień sinieje dwa pola od niego, a po ciemku czuć go dopiero w środku.
static int gasBy(int i){ for(int b=-GAS_NEAR;b<=GAS_NEAR;b++)for(int a=-GAS_NEAR;a<=GAS_NEAR;a++) if((a<0?-a:a)+(b<0?-b:b)<=GAS_NEAR&&gas[i+b*W+a]) return 1; return 0; }
static void smell(void){ int me=AT(px,py),w=lampOn||paperT>0?gasBy(me):gas[me]||(sealOut(TR_WARM)&&gasBy(me))?2:0; if(w&&w!=whiff) say(w==2?"Powietrze jest tu ciężkie i mdłe.":hood&&!paperT?"Płomień pod osłoną sinieje i drży.":"Płomień sinieje i drży.",2); whiff=w; }
static int crushed(int e){                          // czy to, co delikatne, leży tuż pod ciężkim Artefaktem
  if(trait!=TR_HEAVY||(bag[e].k!=I_FLASK&&bag[e].k!=I_SHROOM)) return 0;
  for(int i=0;i<nbag;i++) if(bag[i].k==I_SEAL&&(maskOf(I_SEAL,bag[i].rot,bag[i].x,bag[i].y)<<BAG_W&maskOf(bag[e].k,bag[e].rot,bag[e].x,bag[e].y))) return 1; return 0; }
static void crush(void){
  for(int i=0;i<nbag;i++) if(crushed(i)){ say(bag[i].k==I_FLASK?"Pod ciężarem Artefaktu pęka flakonik. Oliwa wsiąka w plecak.":"Artefakt miażdży grzyb, na którym leży.",1); bagDel(i); i=-1; } }
static void endTurn(void){
  turns++; felt=-1; logUp=0; crush();
  if(paperT>0&&--paperT==0) say("Kartka dopala się do popiołu.",1);
  if(lampOn&&!(hood?turns&1:wick&&++wickN%3==0)){ fuel--; used++; if(fuel<=0){fuel=0;setLamp(0);}
    int st=fuel<=0?3:fuel<30?2:fuel<FUEL_LOW?1:0;
    if(st>fuelStage){ static const char*m[]={"","Płomień żółknie i maleje. Oliwy zostało niewiele.","Knot skwierczy. Lampka zaraz zgaśnie.","Lampka zgasła. Sama oliwa już jej nie wskrzesi, trzeba ognia."}; say(m[st],st==3?2:1); }
    fuelStage=st; }
  for(int i=0;i<nbag;i++) if(bag[i].k==I_SHROOM&&bag[i].life>0&&--bag[i].life==0){ say("Grzyb w plecaku ciemnieje i rozpada się.",1); bagDel(i--); }
  for(int i=0;i<N;i++){ if(onfire[i]&&--*fuse(i)<=0){ onfire[i]=0;*fuse(i)=0; if(G[i]==I_TORCH){ unseen(i); G[i]=I_STUB; } if(vis[i]) say(O[i]==O_PIT?"Ognisko dopala się do popiołu.":"Pochodnia gaśnie, wypalona do końca.",1); }
    if(G[i]==I_SHROOM&&glife[i]&&--glife[i]==0) lost(i); }
  int me=AT(px,py),dead=0;
  if(gas[me]&&(spark||sealOut(TR_WARM)||(flame()&&(paperT>0||!wick||rf()<GAS_WICK)))) flare(me);
  if(burn[me]||(onfire[me]&&O[me]==O_PIT)){ static const char*const M[]={"Ogień parzy dłonie.","Ubranie tli się na rękawach.","Skóra piecze przy każdym ruchu.","Ledwie trzymasz się na nogach. Następnego płomienia nie przetrzymasz."};
    int m=burnMax(); if(++burns>=m) dead=4; else say(M[burns==m-1?3:ci(burns-1,0,2)],burns>=m-2?2:1); }
  if((flame()||spark)&&!burn[me]){ float pr=T[me]==OIL?.22f:T[me]==TALL?.09f:T[me]==GRASS?.05f:T[me]==PROP?.03f:0; if(wick&&!paperT&&!spark) pr*=.3f;   // iskra z lampki: rozlany olej, porosty, pnącza i drewno stempli; krótki knot iskrzy rzadziej, ale nie wcale
    if(pr>0&&rf()<pr){ ignite(me); if(T[me]!=PROP) say(T[me]==OIL?(paperT?"Płonący strzęp kartki spada w rozlany olej. Zajmuje się ogniem.":lampOn?"Iskra z lampki wpada w rozlany olej. Zajmuje się ogniem.":"Iskra z krzemienia wpada w rozlany olej. Zajmuje się ogniem."):paperT?"Płonący strzęp kartki spada na suche porosty, na których stoisz.":lampOn?"Iskra z lampki zajmuje suche porosty, na których stoisz.":"Iskra z krzemienia zajmuje suche porosty, na których stoisz.",2); } }
  int pull=seal(TR_HEAVY)?2:1;          // ciężki Artefakt ciągnie na dno: tchu starcza na dwa razy krócej
  if(T[me]==DEEP){ if((air+=pull)>=AIR_MAX) dead=5; else if(air>=AIR_MAX/2&&air-pull<AIR_MAX/2) say("W piersi zaczyna brakować powietrza.",1); else if(air>=AIR_MAX-2) say("Musisz się wynurzyć. Teraz.",2); }
  else { if(air>=AIR_MAX/2) say("Łapiesz oddech.",0); air=0; }
  spark=0;
  if(roofTurn(me)&&!dead) dead=6;
  if(dead){ observe(); finish(dead); return; }
  fireTurn(); wispTurn(); eyeTick=1; smell(); observe();
}

// ───────── czynności ─────────
// Co groźnego jest na polu obok. Gra o tym mówi, ale nigdy nie zatrzymuje kroku; sam staje tylko marsz i przytrzymany klawisz.
static const char*danger(int i){
  int me=AT(px,py); if(T[i]==EXIT) return hasSeal()?0:"wyjście bez Artefaktu";
  if(burn[i]||(onfire[i]&&O[i]==O_PIT)) return "ogień"; if(loose(i)&&crack[i]!=crack[me]) return zoneT[crack[i]]>0?"strop zaraz runie":"spękany strop";
  if(depth(i)>1&&lampOn) return depth(i)==3?"głębina":"woda zgasi lampkę"; if(depth(i)==3&&depth(me)<3) return "głębina"; return 0; }
// Głazy i kamień w szczelinie ustępują temu, kto na nie idzie: jeden ruch, tyle tur, ile trzeba. 0: coś przerwało.
static int clearWay(int i){
  if(T[i]==DOOR){ T[i]=RUBBLE; dirty=1; say("Kamień ustępuje z głuchym zgrzytem i odsłania przejście.",3); endTurn(); return phase==1; }
  say("Odgarniasz głazy.",0);
  while(T[i]==CAVE){ int l=lgn,b=burns; if(++life[i]>=DIG_TURNS){ T[i]=RUBBLE; life[i]=0; dirty=1; } endTurn(); if(phase!=1) return 0; if(T[i]==CAVE&&(lgn!=l||burns!=b)){ felt=i; say("Przerywasz odgarnianie.",0); return 0; } }
  return 1; }
static void step(int dx,int dy){
  int x=px+dx,y=py+dy; if(!IN(x,y)) return; { int f=dx?dx>0?1:3:dy>0?2:0; if(f!=face){ face=f; if(beaming()) observe(); } }       // snop idzie za ruchem: krok w ścianę też obraca
  int i=AT(x,y),dark=lum(L[i])<.02f;
  if(T[i]==EXIT){ finish(hasSeal()?2:3); return; }
  int hotc=burn[i]||(onfire[i]&&O[i]==O_PIT);
  if(hotc&&T[i]==THICKET){ say("Korzenie jeszcze stoją w ogniu. Nie przeciśniesz się.",1); return; }
  if((gap(i)||T[i]==CAVE)&&!clearWay(i)) return;
  if(ROCK(T[i])){ if(dark){ felt=i; say(mica[i]?"Dłoń ślizga się po czymś gładkim jak szkło.":mark[i]&&!ins[mark[i]].cold?"Pod palcami czujesz wyżłobienia, zbyt równe jak na skałę.":"Dłoń trafia na zimną skałę.",0); } else if(mark[i]&&shown[i]) say(insText(mark[i],1),3); else if(mica[i]) say("Gładka tafla miki. Widać w niej odbite światło.",0); return; }
  if(T[i]==THICKET){ felt=i; say(dark?"Dłoń grzęźnie w czymś suchym i splątanym.":"Suche korzenie zagradzają drogę. Zajęłyby się od byle płomienia.",0); return; }
  int d0=depth(AT(px,py)),d1=depth(i);
  int trip=0; if(G[i]==I_STONE&&d1<2&&T[i]!=TALL&&!known[i]&&told[i]>>2!=I_STONE&&clarity(x,y,lum(L[i]))<.5f){ float r=rf(); trip=r<.10f?2:r<.40f?1:0; }       // nieznany kamień po ciemku: potknięcie, czasem ostatnie; ten, na którym gracz już stał albo który sam położył, nie jest nieznany
  px=x;py=y;dirty=1; int tall=T[i]==TALL;
  if(trip==2){ observe(); finish(7+(int)((rnd()>>9)&1)); return; }
  if(trip==1) say("Potykasz się o kamień. Ledwie utrzymujesz równowagę.",1); if(tall){ T[i]=GRASS; if(dark) say("Pnącza osuwają się z szelestem.",0); }   // zerwane już nie zasłaniają, zostaje po nich suchy nalot
  if(d1>1&&paperT){ paperT=0; say("Kartka gaśnie w wodzie.",1); }
  if(d1>1&&lampOn){ setLamp(0); say("Woda zalewa lampkę. Płomień gaśnie z sykiem.",2); }
  else if(d1!=d0&&d1==3) say("Grunt ucieka spod nóg. Woda zamyka się nad głową.",1);
  else if(d1!=d0&&d1==2) say(d0==3?"Znów czujesz dno. Woda sięga pasa.":"Woda sięga pasa.",0);
  else if(d1==1&&!d0&&dark) say("Zimna woda sięga kostek.",0);
  endTurn(); if(phase!=1) return;
  noticeGap();
  if(T[i]==PAVE&&own[i]<=OWN_BRANCH){ int k=own[i]/2; if(k<256&&!hall[k]){ hall[k]=1; say(k==nk?"Cisza jest tu gęstsza. Wszystko stoi w równych odstępach.":dark?"Stoisz na równych płytach.":k&1?"Ściany są tu zbyt równe jak na skałę.":"Płyty leżą tu równo.",3); } }
  if(O[i]==O_BODY&&d1<2) meetBody(i); if(O[i]==O_SPLINT) meetSplint();
  // Dziennik milczy o tym, co leży pod stopami: mówi to stały wiersz obok niego (feetLine). found zatrzymuje marsz przy rzeczy nowej albo widzianej lepiej niż poprzednio.
  int sure_=G[i]?(d1>1?0:glows(G[i])?2:sees()):0,again=G[i]&&told[i]>>2==G[i]&&(told[i]&3)>=sure_; if(!again) told[i]=G[i]<<2|sure_;
  if(again||!G[i]) return;
  found=1; if(d1>1) say("Trącasz nogą coś, co leży na dnie.",0);
}
static const char*bagName(int e,u32 occ,int*s_,const char**u){   // im głębiej, tym mniej widać: trzy warstwy zostawiają domysł, cztery sam kształt
  int k=bag[e].k,c=mode==4&&e==sel?0:cover(e,occ),s=glows(k)?2:sees(); if(c>=BURY){ int sh=shOf(k),m=c==BURY&&(sh==S_DOT||sh==S_BAR||sh==S_ELL); s=sees()<m?sees():m; } *s_=s; return nameBy(s,k,k*31+e,0,u); }
static char tip[120]; static void setTip(const char*s),grab(int e); static int nIgla(void);
static int have(int k){ if(sees()==2) for(int e=0;e<nbag;e++) if(bag[e].k==k&&reach(e)) return e; return -1; }       // tylko to, co gracz sam potrafi rozpoznać w plecaku
static int nearCrystal(void){ int c=AT(px,py),d[5]={c,c-W,c+1,c+W,c-1}; for(int k=0;k<5;k++) if(O[d[k]]==O_CRYSTAL) return d[k]; return -1; }
static void use(int e);
static int deep(int e){ if(reach(e)) return 0; say("Nie sięgasz tak głęboko. Najpierw zdejmij to, co leży wyżej.",0); return 1; }
static int offer(int k,int lf,int from){ int r=stow(k,lf); if(r==1){ hand=from; sel=nbag-1; mode=4; logOpen=0; if(touchUI) bagOpen=1; } return r; }   // rzecz do ręki; schowa ją dopiero zatwierdzenie
static void take(void){
  int i=AT(px,py),k=G[i],pk_=have(I_PICK);
  if(!k&&!(O[i]==O_BODY&&loot(i))&&pk_>=0&&nearCrystal()>=0){ use(pk_); return; }
  if(O[i]==O_SPLINT&&!k){ if(splintRead) say("Połamane drewno nie przyda się do niczego.",0); else meetSplint(); return; }
  if(O[i]==O_BODY){ meetBody(i); int r_=crewAt(i),own_=i==bodyAt?bodyN:r_>=0&&crew[r_].item;
    int tl=toolAt(r_); if(tl){ int q=offer(tl,0,1); if(q==1) return;
      if(!own_){ say3(tl==I_PICK?"Kilof":"Kompas",q?": tego już nie da się upakować.":" nie wchodzi przy takim ułożeniu.",q?" Upuść coś.":" Przełóż coś.",1); return; } }
    if(!own_){ say("Nic więcej przy nim nie ma.",0); return; }
    int b=r_>=0?crew[r_].item:bodyK[bodyN-1],q=offer(b,r_>=0?crew[r_].life:bodyL[bodyN-1],2);
    if(q<1){ say3(sees()==2?K[b].nom:feel(b),q?": tego już nie da się upakować.":": nie wchodzi przy takim ułożeniu.",q?" Upuść coś.":" Przełóż coś.",1); } return; }
  if(!k){ say(O[i]==O_CRYSTAL?"Kryształ siedzi w skale. Nie da się go ruszyć.":O[i]?"Paleniska nie zabierzesz.":"Nie ma tu nic do podniesienia.",0); return; }
  if(onfire[i]||burn[i]){ say("Płonie. Nie schowasz tego do plecaka.",1); return; }
  int r=offer(k,k==I_SHROOM&&!glife[i]?SHROOM_TURNS:glife[i],3);
  if(r<1){ say3(sees()==2?K[k].nom:feel(k),r?": tego już nie da się upakować.":": nie wchodzi przy takim ułożeniu.",r?" Upuść coś.":" Przełóż coś.",1); }
}
static const char*sealFelt(int in){                  // co czuć przy podnoszeniu (0) i przy oglądaniu (1); dziennik opisuje, nie tłumaczy
  static const char*const A[TRAITS][2]={{"Ciągnie w dół, jakby był z litej skały.","Ręce opadają pod jego ciężarem."},{"Klamry plecaka lgną do niego.","Klamra plecaka obraca się za nim."},{"Ciepło czuć przez plecak.","Grzeje dłonie jak kamień wyjęty z ogniska."},
    {"Świeci zimno przez płótno plecaka.","Palce prześwitują w jego blasku."},{"Żaden jego bok nie pasuje do drugiego.","Nie wiadomo, którędy go chwycić."}}; return A[trait][in]; }
static void stowed(void){                          // rzecz z ręki wpadła do plecaka: znika stamtąd, gdzie leżała
  int from=hand,i=AT(px,py),k=bag[nbag-1].k; const char*u,*n=name(k,i,1,&u); hand=mode=0; bagOpen=touchUI!=0; if(from==4){ endTurn(); return; }
  if(from==1){ if(k==I_PICK) geoPick=0; else needle=0; say(k==I_PICK?"Zabierasz kilof.":sees()==2?"Zabierasz kompas. Igła drży i staje.":"Zabierasz kompas.",3); endTurn(); return; }
  if(from==2){ int r_=crewAt(i); if(r_>=0) crew[r_].item=0; else { bodyN--; if(grave[0]){ int same=1; for(int k=0;k<12;k++) same&=grave[k]==first0[k]; if(same){ grave[0]=0; graveNew=1; } } } say3("Zabierasz ",n,sees()==1&&!glows(k)?"… chyba.":".",3); endTurn(); return; }
  G[i]=0;glife[i]=0;known[i]=told[i]=0;
  if(k==I_SEAL&&(sees()||trait==TR_GLOW)) say3("Masz Artefakt. ",sealFelt(0)," Wyjście jest tam, skąd przyszedłeś.",3); else say3(depth(i)>1?"Wyławiasz ":"Podnosisz ",n,sees()==1&&!glows(k)?"… chyba.":".",3);
  if(k==I_SEAL&&trait==TR_MAG){ spin=(spin+1+(int)(rnd()%3))&3; center(); say("Zakręciło ci się w głowie. Wszystko jest teraz w innej stronie.",1); }
  endTurn();
}
static int freeSpot(int dry){                      // pod nogami, a gdy zajęte, tuż obok
  int c=AT(px,py); for(int k=-1;k<8;k++){ int i=k<0?c:c+(k<4?N4[k]:N8[(k-4)*2+1]); if(G[i]||O[i]||(i!=c&&(opaque(i)||T[i]==EXIT||burn[i]||depth(i)>depth(c)))||(dry&&depth(i))) continue; return i; } return -1; }
static void leave(int e){
  int c=AT(px,py),i=freeSpot(0),k=bag[e].k; if(deep(e)) return; if(i<0){ say("Nie ma tu wolnego miejsca.",0); return; }
  const char*u,*n=name(k,k*31+e,1,&u); G[i]=k; glife[i]=bag[e].life; wasT[i]=0; known[i]=sees()==2; told[i]=k<<2|2; bagDel(e); say3(i==c?"Upuszczasz ":"Kładziesz obok ",n,sees()==1&&!glows(k)?"… chyba.":".",0); endTurn();
}
// Co w zasięgu ręki da się zapalić: pochodnia lub ognisko, potem korzenie, olej, porosty i pnącza, na końcu stempel.
static int tinder(int*dead){
  int c=AT(px,py),d[5]={c,c-W,c+1,c+W,c-1},t=-1; *dead=0;
  for(int k=0;k<5;k++){ int i=d[k]; if(onfire[i]||depth(i)) continue; if(G[i]==I_TORCH||(O[i]==O_PIT&&k&&life[i]>0)) t=i; else if(G[i]==I_STUB||O[i]==O_PIT) *dead=1; }
  if(t<0) for(int k=1;k<5;k++) if(T[d[k]]==THICKET&&!burn[d[k]]) t=d[k];
  if(t<0) for(int k=1;k<5;k++) if(flammable(d[k])&&!burn[d[k]]&&(t<0||T[d[k]]==OIL||(T[t]==PROP&&T[d[k]]!=PROP))) t=d[k];
  if(whiff==1&&!gas[c]&&(t<0||T[t]==PROP)) for(int k=1;k<5;k++) if(gas[d[k]]) t=d[k];      // gaz podpala się z brzegu, nigdy ze środka
  return t;
}
static void kindle(int t){
  if(G[t]==I_TORCH||O[t]==O_PIT){ onfire[t]=1; known[t]=1; say(O[t]==O_PIT?"Ognisko zajmuje się ogniem.":"Pochodnia łapie ogień.",3); }
  else if(!flammable(t)) flare(t);
  else { ignite(t); if(T[t]!=PROP) say(T[t]==OIL?"Rozlany olej zajmuje się z hukiem.":T[t]==THICKET?"Korzenie zaczynają trzaskać w ogniu.":T[t]==TALL?"Pnącza zajmują się ogniem.":"Suche porosty zajmują się ogniem.",1); }
}
static void use(int e){
  if(deep(e)) return;
  switch(bag[e].k){
    case I_FLASK:
      if(fuel>FUEL_MAX-40){ say("Zbiornik lampki jest prawie pełny. Szkoda rozlać.",0); return; }
      fuel=ci(fuel+FUEL_FLASK,0,FUEL_MAX); fuelStage=fuel<30?2:fuel<FUEL_LOW?1:0; bagDel(e);
      say(lampOn?"Dolewasz oliwy. Płomień się prostuje.":"Dolewasz oliwy. Knot jest zimny, trzeba go od czegoś odpalić.",3); endTurn(); return;
    case I_FLINT: {
      if(lampOn){ say("Lampka już się pali.",0); return; }
      if(depth(AT(px,py))>1){ say("W wodzie po pas krzemień tylko zgrzyta. Wyjdź na płytsze.",0); return; }
      flash=1; spark=1; int dead,t,worn=++bag[e].life>=FLINT_USES;
      if(fuel>0){ setLamp(1); say("Iskra łapie knot. Lampka znów się pali.",3); }
      else if((t=tinder(&dead))>=0) kindle(t);
      else say("Iskry na chwilę rozcinają mrok, ale knot jest suchy. Najpierw oliwa.",1);
      if(worn){ bagDel(e); say("Krzemień rozsypuje się w palcach.",1); }
      endTurn(); return; }
    case I_TORCH: { int c=AT(px,py),d[5]={c,c-W,c+1,c+W,c-1},h_=lampOn||paperT>0,at=freeSpot(1); for(int k=0;k<5;k++) h_|=burn[d[k]]||onfire[d[k]];
      if(!h_){ say("Nie masz płomienia, od którego zajęłaby się pochodnia.",0); return; } if(at<0){ say("Pochodnię trzeba postawić na suchym, a tu nie ma gdzie.",0); return; }
      if(lampOn&&!paperT){ if(fuel<=FIRE_COST){ say("Za mało oliwy, żeby się nią dzielić.",0); return; } fuel-=FIRE_COST; used+=FIRE_COST; }
      G[at]=I_TORCH; wasT[at]=0; glife[at]=bag[e].life; told[at]=I_TORCH<<2|2; bagDel(e); kindle(at); endTurn(); return; }
    case I_PICK: { int t=nearCrystal();
      if(t<0){ say("Nie ma tu kryształu, w który dałoby się uderzyć.",0); return; }
      O[t]=O_NONE; known[t]=0; dirty=1; bagDel(e); say("Kilof odłupuje odłamek kryształu. Trzonek pęka.",3); offer(I_SHARD,0,4); return; }
    case I_SHARD: say("Odłamek świeci sam. Wystarczy mieć go przy sobie.",0); return;
    case I_SHROOM: say("Grzyb świeci sam. Wystarczy mieć go przy sobie, gdy zgaśnie lampka.",0); return;
    case I_COMPASS: if(nIgla()>>2){ say(hasSeal()?"Igła krąży i nie staje.":"Igła odwraca się od północy. Coś ją przyciąga.",0); return; } say("Igła sama ustawia się na północ. Wystarczy mieć kompas pod ręką.",0); return;
    case I_GLINT: say("Kamyk łapie światło i oddaje je błyskiem. Upuszczony widać z daleka.",0); return;
    case I_PEBBLE: say(sees()==2?"To tylko kamyk.":"Pocierasz, uderzasz. Nic. To tylko kamyk.",0); endTurn(); return;
    case I_STUB: case I_STONE: say(sees()==2?(bag[e].k==I_STUB?"Wypalona do końca. Do niczego.":"To tylko kamień."):"Obracasz to w dłoniach. Nic z tego.",0); endTurn(); return;
    case I_BONE: say(sees()==2?"To tylko kość.":"Szukasz korka i nie znajdujesz. To kość.",0); endTurn(); return;
    case I_NOTE: case I_READ: case I_MAP: {
      if(sees()<2){ say("Za ciemno, żeby cokolwiek odczytać.",0); return; }
      int k=bag[e].k,id=bag[e].life; if(k==I_NOTE) bag[e].k=I_READ; if(k==I_MAP) readMap(id); else readNote(id); endTurn(); return; }
    case I_SEAL: say3("Obracasz Artefakt w dłoniach. ",sealFelt(1)," Wzór na nim nie jest już taki jak przed chwilą.",0); return;
  }
}
// Palenie kartek: kilka tur światła za to, co na nich było. Ognia trzeba skądś wziąć: z lampki, z ognia obok albo z krzemienia.
static void burnPaper(int e){
  int k=bag[e].k,id=bag[e].life,c=AT(px,py),d[5]={c,c-W,c+1,c+W,c-1},hot_=lampOn||paperT>0,fl_=-1;
  if(deep(e)) return; if(!isPaper(k)){ say("Spalić da się tylko kartkę albo mapę.",0); return; }
  if(depth(c)>1){ say("W wodzie po pas nie utrzymasz płomienia.",0); return; }
  for(int q=0;q<5;q++) hot_|=burn[d[q]]||onfire[d[q]]; if(!hot_) for(int q=0;q<nbag;q++) if(bag[q].k==I_FLINT&&reach(q)&&(fl_<0||bag[q].life>bag[fl_].life)) fl_=q;
  if(!hot_&&fl_<0){ say("Nie masz płomienia, żeby ją zapalić. Trzeba ognia obok albo krzemienia.",0); return; }
  int worn=0; if(fl_>=0){ flash=1; spark=1; worn=++bag[fl_].life>=FLINT_USES; if(worn){ bagDel(fl_); if(fl_<e) e--; } }
  bagDel(e); int t=k==I_MAP?MAP_TURNS:NOTE_TURNS; if(t>paperT) paperT=t;
  say(k==I_MAP?(burnMap(id)?"Mapa zajmuje się ogniem. Rysunek znika.":"Mapa zajmuje się ogniem, nieobejrzana."):k==I_READ?"Przeczytana kartka zajmuje się ogniem.":"Kartka zajmuje się ogniem, nieprzeczytana.",3);
  if(worn) say("Krzemień rozsypuje się w palcach.",1); endTurn(); }
static void hoodKey(void){
  if(!lampOn){ say("Lampka się nie pali.",0); return; }
  hood=!hood; say(hood?"Zasłaniasz lampkę. Płomień pali się pod osłoną, wolniej zużywa oliwę.":"Odsłaniasz lampkę.",0); endTurn(); }
static void beamKey(void){
  if(!lampOn){ say("Lampka się nie pali.",0); return; }
  if(hood) hood=0,beam=1; else beam=!beam; say(beam?"Osłaniasz lampkę z trzech stron. Światło idzie wąsko i daleko, tam, dokąd idziesz.":"Rozchylasz osłonę. Światło rozlewa się na boki.",0); endTurn(); }
static void fireKey(void){
  int c=AT(px,py),d[5]={c,c-W,c+1,c+W,c-1},t=-1,dead;
  if(!lampOn){                                     // odpal lampkę od ognia
    if(depth(c)>1){ say("W wodzie po pas nie utrzymasz płomienia.",0); return; }
    for(int k=0;k<5;k++) if(burn[d[k]]||onfire[d[k]]) t=d[k];
    if(t<0&&!paperT){ int f=have(I_FLINT); if(f>=0&&(fuel>0||tinder(&dead)>=0)){ use(f); return; } say("Nie masz płomienia. Lampkę odpala się od pochodni, ogniska, płonącej kartki albo krzemieniem.",0); return; }
    if(fuel<=0&&paperT&&(t=tinder(&dead))>=0){ kindle(t); endTurn(); return; }
    if(fuel<=0){ say("Ogień jest, ale w lampce nie ma ani kropli oliwy.",1); return; }
    setLamp(1); say(t<0?"Odpalasz lampkę od płonącej kartki.":"Odpalasz lampkę od ognia.",3); endTurn(); return;
  }
  t=tinder(&dead);
  if(t<0){ say(dead?"Wypalone do końca. Nie ma co zapalać.":"Nie ma tu nic, co by się zajęło.",0); return; }
  if(paperT){ kindle(t); endTurn(); return; }
  if(fuel<=FIRE_COST){ say("Za mało oliwy, żeby się nią dzielić.",0); return; }
  fuel-=FIRE_COST; used+=FIRE_COST; kindle(t); endTurn();
}
// Jedna rzecz w plecaku jest zawsze wybrana (sel) i każda czynność dotyczy jej od razu. Układanie: mode 4, klocek w ręku. Obracanie i przesuwanie nie zabiera czasu, dopiero wrzucenie na nowe miejsce to tura.
// Klocek w ręku rysuje się od razu tam, gdzie wyląduje; gdy w tej kolumnie nie wchodzi, wisi u góry na czerwono.
static int heldFits(void){ Item*b=&bag[sel]; return dropY(b->k,b->rot,b->x,taken(sel))>=0; }
static void clampHeld(void){ Item*b=&bag[sel]; int X[CELLS],Y[CELLS],w,h; cells(b->k,b->rot,X,Y,&w,&h); b->x=ci(b->x,0,BAG_W-w); int y=dropY(b->k,b->rot,b->x,taken(sel)); b->y=y<0?0:y; }
static void grab(int e){ if(e<0||e>=nbag||deep(e)) return; for(int i=0;i<nbag;i++) bag0[i]=bag[i]; sel=e; mode=4; hand=0; settle(e); clampHeld(); }
static void arrange(int a){
  if(a==6) a=15;                                   // w układaniu R obraca
  Item*b=&bag[sel]; int moved=0;
  switch(a){
    case 1:b->x--;break; case 3:b->x++;break;
    case 0: case 15: { int X[CELLS],Y[CELLS],w,h; do{ b->rot=(b->rot+1)&3; cells(b->k,b->rot,X,Y,&w,&h); }while(w>BAG_W||h>BAG_H); } break;
    case 11: case 9:
      if(hand==4){ int lf=b->life; nbag--; stow(I_SHARD,lf); stowed(); return; }                                    // odłamek nie ma dokąd wrócić
      if(hand){ nbag--; hand=mode=bagOpen=0; if(sel>=nbag) sel=nbag?nbag-1:0; return; }                             // zostaje tam, gdzie leżała
      for(int i=0;i<nbag;i++) bag[i]=bag0[i]; mode=0; return;
    case 2: case 4: case 5: case 12: if(!heldFits()){ say("Tu się nie mieści. Obróć albo przesuń.",0); return; }
      if(hand){ stowed(); return; }
      mode=0; for(int i=0;i<nbag;i++) moved|=bag[i].x!=bag0[i].x||bag[i].y!=bag0[i].y||bag[i].rot!=bag0[i].rot; if(moved) endTurn(); return;
  }
  clampHeld();
}
// Ziarno to dowolne litery i cyfry; długość to przybliżona liczba kroków do Artefaktu.
static char seedS[16]="kaganek"; static int length_=200; static int focus,help,palReq; static char palName[24]="gruvbox"; static u32 ent=1;

static int newsOpen,newsPage; static void newsKey(int a),layTerrain(void); static u32 lex0; static int remember0; static void snapshot(void),blank(void);
static void begin(int ph){       // najpierw fabuła, potem poprzednik: to samo ziarno daje tę samą zagadkę bez względu na wcześniejsze wyprawy
  blank(); u32 h=2166136261u; for(const char*s=seedS;*s;s++) h=(h^(u8)*s)*16777619u;
  length_=ci(length_,LEN_MIN,LEN_MAX); seedHash=h; remember=remember0=memOn; lex=lex0=lexOn?lexAll:0; for(int k=0;k<12;k++) first0[k]=grave[k]; for(int z=0;z<ZONES;z++) zoneT[z]=0; wick=wickN=artShift=hideMem=bagOpen=logOpen=spin=0; int home=generate(h,length_); px=home%W; py=home/W; nbag=0; pickTrait(); fillStory(); placeBody(); layTerrain(); lastRead=accused=splintRead=0; guide=-1; riddle=trophOpen=0;
  nbag=0;fuel=FUEL_MAX;turns=used=0;setLamp(1);paperT=adapt=blind=eyeTick=0;nightLvl=blindLvl=0;fuelStage=burns=air=0;newsOpen=0;felt=-1;mode=sel=help=hand=0;lampLvl=0;lgn=0;flash=shake=sinceIn=0; for(int i=0;i<MARKS;i++) seen[i]=0; for(int i=0;i<256;i++) hall[i]=0;
  now=0; tipAt=-99; walkTo=-1; gapSeen=guideMet=guideGo=0; for(int i=0;i<N;i++) doorLit[i]=0;   // zegar od zera: po wielu godzinach float gubiłby klatki
  logUp=0;center();phase=ph;
  snapshot(); observe();
}
// Przesuwa mapę po zakończonej wyprawie, w granicach jaskini.
static void pan(int dx,int dy){
  int x0=W,x1=0,y0=W,y1=0; for(int i=0;i<N;i++) if(!ROCK(T[i])){ int x=VX(i%W,i/W),y=VY(i%W,i/W); if(x<x0)x0=x; if(x>x1)x1=x; if(y<y0)y0=y; if(y>y1)y1=y; } if(x0>x1) return;
  camx=ci(camx+dx,x0-mw/2,x1-mw/2); camy=ci(camy+dy,y0-mh/2,y1-mh/2); rect(); }
static void randomSeed(void){ u32 v=hash(ent,(u32)(now*1000),77)%900000+100000; for(int i=5;i>=0;i--){seedS[i]='0'+v%10;v/=10;} seedS[6]=0; }
enum {F_SEED,F_LEN,F_RAND,F_PAL,F_MEM,F_SIGNS,F_TROF,F_GO,F_OWN,F_GUEST,FN};   // F_OWN i F_GUEST stoją na ekranie najwyżej, a widać je tylko wtedy, gdy jest co wznowić
static int slots,slotReq;        // bity: 1 przerwana wyprawa, 2 przekazana linkiem; slotReq: którą wznowić (zapisy trzyma JS)
static int shownRow(int f){ return f==F_OWN?slots&1:f==F_GUEST?slots&2:1; }
EXPORT(set_slots) void set_slots(int m,int go){ slots=m; if(go&&shownRow(F_OWN+go-1)) focus=F_OWN+go-1; else if(!shownRow(focus)) focus=F_GO; }
static void setup(int a){       // ekran początkowy: wszystko, co ustala się przed wejściem i czego potem nie można zmienić
  if(trophOpen){ trophKey(a); return; }
  if(a==90||(a==12&&focus==F_TROF)){ focus=F_TROF; trophOpen=1; trophPage=trophTab=0; return; }
  if(a==96||a==97||(a==12&&focus>=F_OWN)){ if(a!=12) focus=F_OWN+a-96; slotReq=focus-F_OWN+1; return; }
  if(a==0||a==2||a==19) do focus=(focus+(a?1:FN-1))%FN; while(!shownRow(focus));
  else if((a==1||a==3)&&focus==F_LEN) length_=ci(length_+(a==3?20:-20),LEN_MIN,LEN_MAX);
  else if((a==1||a==3||a==12)&&focus==F_PAL) palReq=a==1?-1:1;
  else if((a==1||a==3||a==12)&&focus==F_MEM) memOn=!memOn;
  else if((a==1||a==3||a==12)&&focus==F_SIGNS) lexOn=!lexOn;
  else if(a==70) focus=F_SEED; else if(a==75) focus=F_LEN; else if(a==71||(a==12&&focus==F_RAND)){ randomSeed(); focus=F_GO; }
  else if(a==72||a==73){ focus=F_LEN; length_=ci(length_+(a==73?20:-20),LEN_MIN,LEN_MAX); }
  else if(a==76||a==77){ focus=F_PAL; palReq=a==76?-1:1; } else if(a==78){ focus=F_MEM; memOn=!memOn; } else if(a==91){ focus=F_SIGNS; lexOn=!lexOn; } else if(a==79) arrows_=!arrows_;
  else if(a==74||a==12){ if(!seedS[0]) randomSeed(); note_[0]=0; begin(1); }
}
EXPORT(pal_name) char*pal_name(void){ return palName; }
EXPORT(pal_req) int pal_req(void){ int q=palReq; palReq=0; return q; }
EXPORT(set_mem) void set_mem(int v){ memOn=v; }
EXPORT(set_signs) void set_signs(int v){ lexOn=v; }
EXPORT(type) void type(int c){  // pisanie w polu na ekranie początkowym; 8 = kasuj
  if(phase||trophOpen) return; if(focus>F_LEN){ if(c==8) return; focus=F_SEED; }
  if(focus==1){ if(c==8) length_/=10; else if(c>='0'&&c<='9'&&length_<1000) length_=length_*10+c-'0'; return; }
  int n=slen(seedS); if(c==8){ if(n) seedS[n-1]=0; } else if(((c>='0'&&c<='9')||(c>='a'&&c<='z'))&&n<12){ seedS[n]=c; seedS[n+1]=0; }
}
EXPORT(seed_ptr) char*seed_ptr(void){ return seedS; }
EXPORT(set_len) void set_len(int n){ length_=n; }
EXPORT(init) void init(int reduced,u32 e){ calm=reduced; ent=e|1; if(!seedS[0]) randomSeed(); begin(0); focus=F_GO; }

// Kody czynności: 0–3 kierunki, 4 czekaj, 5 podnieś, 8 ogień, 10 knot, 11 anuluj, 41 dolej oliwy;
// na wybranej rzeczy: 6 użyj (w układaniu: obróć), 7 upuść, 9 weź do ręki, 13 spal, 15 weź i obróć; 19 wybierz następną,
// 12 zatwierdź, 14 oznacz kłamstwo, 15 obróć klocek, 16 pomoc, 20 nowa wyprawa, 21+n wybierz rzecz n, 50 i 51 przewiń dziennik, 53 ukryj lub pokaż pamięć mapy, 70–78 ekran początkowy.
// 54 zasłoń albo odsłoń lampkę, 55 skup światło w snop albo rozprosz, 57 zagadka, 80–84 jej wiersze, 90 Trofea, 91 zapomnij znaki, 92 instrukcja i 99 źródła gry (otwiera je JS).
// 17 i 18 (powiększenie mapy) obsługuje JS.
static int inTouch; static int touchAct(int a);
EXPORT(act) void act(int a){
  if(newsOpen&&a!=98){ newsKey(a); return; }
  if(a==59&&!trophOpen&&!riddle&&(help||!phase)){ newsOpen=1; newsPage=0; return; }      // z ekranu początkowego i z pomocy: tam stoi numer wersji
  newsOpen=0;
  if(phase==0){ setup(a); return; }
  if(trophOpen){ trophKey(a); return; }
  if(a==98){ if(mode==4) arrange(11); help=riddle=mode=bagOpen=logOpen=phase=0; focus=F_GO; return; }     // na ekran początkowy: przyszedł link
  if(a==90){ if(mode==4) arrange(11); if(riddle||phase==0) return; trophHelp=help; trophOpen=help=1; trophPage=0; trophTab=phase==1; mode=0; return; }
  if(a==50||a==51){ logUp+=a==50?1:-1; if(logUp<0) logUp=0; return; }
  if(help&&a==53) help=0;
  if(help){ if(a==20){ help=0; phase=0; focus=F_GO; } else if(a==11||a==12||a==16||a==4) help=0; return; }
  if(riddle){ riddleKey(a); return; }
  if(a==57){ if(mode==4) arrange(11); riddle=1; help=logOpen=bagOpen=0; mode=0; return; }
  if(a==53){ if(phase==1){ if(!remember&&!anySketch) say("Ta wyprawa jest bez pamięci mapy. Włącza się ją przed wejściem.",0); else { hideMem=!hideMem; say(hideMem?"Chowasz mapę w pamięci. Widać tylko to, co oświetlone.":"Przypominasz sobie drogę. Znane miejsca wracają jako szkic.",0); } } return; }
  if(touchUI&&!inTouch){ inTouch=1; int done=touchAct(a); inTouch=0; if(done) return; }
  if(phase>1){       // po wyprawie: tylko oglądanie
    if(a==20||a==12){ randomSeed(); phase=0; focus=F_GO; } else if(a==16) help=1; else if(a<4) pan(a==1?-2:a==3?2:0,a==0?-1:a==2?1:0);
    return; }
  if(a==16){ if(mode==4) arrange(11); help=1; mode=0; return; } if(a==20||a>=70) return;
  if(mode==4){ arrange(a); return; }
  if(a>20&&a<=20+BAG_MAX){ if(a-21<nbag) sel=a-21; return; }
  if(sel>=nbag) sel=nbag?nbag-1:0;
  if(!nbag&&(a==6||a==7||a==9||a==13||a==15)){ say("Plecak jest pusty.",0); return; }
  switch(a){
    case 0: case 1: case 2: case 3: { int d=go(a); step(d==1?1:d==-1?-1:0,d==W?1:d==-W?-1:0); } break;
    case 4:endTurn();break; case 5:take();break;
    case 6:use(sel);break; case 7:leave(sel);break; case 9:grab(sel);break; case 13:burnPaper(sel);break;
    case 15:grab(sel); if(mode==4) arrange(15); break; case 19: if(nbag) sel=(sel+1)%nbag; break;
    case 41: { int e=have(I_FLASK); if(e>=0) use(e); else say("Nie widzisz w plecaku żadnego flakonika.",0); break; }
    case 8:fireKey();break;
    case 54: hoodKey(); break;
    case 55: beamKey(); break;
    case 14: accuse(); break;
    case 10: if(!lampOn) say("Lampka się nie pali.",0); else { wick=!wick; say(wick?"Skręcasz knot. Światła jest o połowę mniej, oliwy starczy na dłużej, a lampka iskrzy rzadziej.":"Podkręcasz knot. Płomień rośnie.",0); endTurn(); } break;
  }
}

// ───────── opisy ─────────
static const char*TD[TN]={"skała","skalne dno","suche porosty","woda do kostek","głęboka woda","rumosz","suche korzenie","rozlany olej","popiół","wyjście, wpada dzień","woda po pas","równe, kamienne płyty","suche pnącza, zasłaniają widok","skała","zawał, idź na niego, żeby odgarnąć głazy","drewniany stempel"};
#include "teren.c"
static const char*sealLook(void){ static const char*const A[]={"Artefakt, chyba okrągły","Artefakt, wyraźnie graniasty","Artefakt, płaski jak karta","Artefakt, wyższy, niż się wydawał","Artefakt, pusty w środku"}; return A[hash(turns/9,length_,3)%5]; }
static const char*look(int x,int y){   // opis pola mapy, z tą samą niepewnością, co obraz
  static char b[160]; if(!IN(x,y)) return "ciemność"; int i=AT(x,y); if(x==px&&y==py) return "to ty";
  if(phase>1){ if(mark[i]) return insText(mark[i],0); if(G[i]) return G[i]==I_SEAL?sealLook():K[G[i]].desc; if(O[i]) return O[i]==O_BODY?"ktoś tu leży":O[i]==O_CRYSTAL?"kryształ wrośnięty w skałę":O[i]==O_SPLINT?"złamany stempel":"palenisko";
    return T[i]==DOOR?"tajne przejście, kamień siedzi tu luźno":mica[i]&&T[i]==WALL?"tafla miki":T[i]==PROP?"drewniany stempel, trzyma strop":T[i]==CAVE?"zawał":crack[i]?"spękany strop":gas[i]?"zalega tu gaz":terrain(i,1); }
  float l=lum(S[i]); if(!vis[i]||(l<.02f&&!glint[i])){ if(!mem[i]||!remember||hideMem) return sketch[i]&&!hideMem?"zarys z dawnej mapy":"ciemność"; if(!sure[i]) return "nie wiadomo co"; if(mark[i]&&known[i]) return insText(mark[i],0);
    int g=wasT[i]?wasG[i]:G[i]; if(known[i]&&g) return K[g].desc; if(known[i]&&O[i]) return O[i]==O_BODY?"ktoś tu leży":O[i]==O_CRYSTAL?"kryształ wrośnięty w skałę":O[i]==O_SPLINT?"złamany stempel":"palenisko"; return TD[wasT[i]?wasT[i]-1:T[i]]; } if(burn[i]) return flammable(i)?"ogień":"płonie samo powietrze";
  for(int k=0;k<wisps;k++) if(wisp[k].cx==x&&wisp[k].cy==y) return "błędny ognik, płynie, dokąd chce";
  if(glint[i]) return "odblask: kamyk oddaje twoje światło";
  float c=clarity(x,y,l); if(loose(i)&&c>.4f) return zoneT[crack[i]]>0?"strop trzeszczy, zaraz runie":"świeży gruz, strop jest tu spękany"; if(onfire[i]) return O[i]==O_PIT?(life[i]<70?"ognisko dogasa":"ognisko"):(glife[i]<70?"pochodnia dogasa":"pochodnia");
  if(odd[i]) return "nie wiadomo co";
  if(gap(i)) return "szczelina w skale, kamień ustąpi, gdy na niego pójdziesz";
  if(mark[i]&&known[i]&&shown[i]&&c>.3f) return insText(mark[i],0);
  if(mica[i]&&c>.2f) return "tafla miki, odbija światło";
  if(T[i]==TALL) return c<.25f?"zarys czegoś, co się kołysze":terrain(i,c>.45f);
  if(G[i]&&depth(i)>1){ if(l>SUNK_SEEN&&c>.3f) return "coś leży na dnie, nie widać co"; }
  else if(O[i]||G[i]){
    if(!known[i]||c<=.2f){ if(c<=.13f) return "zarys skalnego dna"; if(!G[i]||shOf(G[i])>S_ELL) return "coś tam jest, stąd nie rozpoznasz co";
      int p=guess(G[i],i),q=p; for(int s=1;s<40&&q==p;s++) q=guess(G[i],i+s*977); int n=0; const char*z[4]={"może ",K[p].nom,", a może ",K[q].nom}; for(int k=0;k<4;k++) for(const char*t=z[k];*t;) b[n++]=*t++; b[n]=0; return b; }
    if(G[i]==I_SEAL) return sealLook(); if(G[i]) return K[G[i]].desc;
    if(O[i]==O_BODY) return "ktoś tu leży"; if(O[i]==O_CRYSTAL) return "kryształ wrośnięty w skałę"; if(O[i]==O_SPLINT) return "złamany stempel"; return life[i]>0?"zimne ognisko, jest w nim jeszcze drewno":"wypalone ognisko"; }
  if(c<.25f&&!ROCK(T[i])) return "zarys skalnego dna"; return T[i]==PROP?"drewniany stempel, trzyma strop":terrain(i,c>.45f);
}

// ───────── malowanie jaskini ─────────
// Mapa w pamięci to szkic: obrys przejść, kreskowana skała i kilka znaków, bez barw i faktury. Obrys biegnie środkami krawędzi między dnem a skałą,
// więc zakręty są zaokrąglone. Wynika tylko z pól, które gracz widział (albo które są na znalezionej mapie); gdzie ich brak, linia się urywa.
// Po wyprawie szkic obejmuje całą jaskinię: to, co umknęło, jest narysowane słabiej.
static int drawn(int i,int chart_){ return i<0||i>=N?0:chart_?sketch[i]:!mem[i]&&phase<2?0:ROCK(T[i])?1:2; }     // 0 nieznane, 1 skała, 2 dno
static int strokes(int i,int chart_){
  int me=drawn(i,chart_),q=0; for(int k=0;k<4;k++){ int dx=go(k&1?3:1),dy=go(k&2?2:0),h=drawn(i+dx,chart_),v=drawn(i+dy,chart_),d=drawn(i+dx+dy,chart_),s=SK_NONE;
    int a=h&&h!=me,b=v&&v!=me; if(a&&b) s=me==2?SK_IN:d==1?SK_HATCH:SK_OUT; else if(me==1) s=(a||b)&&d!=1?a?SK_V:SK_H:a||b||d==2?SK_HATCH:SK_NONE;
    q|=s<<3*k; }
  return q?q|(hash(i%W,i/W,77)&3)<<12|chart_<<14:0; }
static C3 chalk(int i){ return sc(mix(P[B4],P[B5],.5f),phase<2?.26f:mem[i]?.6f:.26f); }
static int recalled(int i){ return phase>1||(mem[i]&&remember&&!hideMem&&T[AT(px,py)]!=DEEP); }      // pole, które widać na szkicu, gdy nie pada na nie światło
static int drawnSign(int i,float n2,float*k){         // co gracz dorysował na polu; k: jak mocno
  int all=phase>1,old=!all&&wasT[i],t=old?wasT[i]-1:T[i],g=old?wasG[i]:G[i]; *k=1; if(!all&&odd[i]&&!sure[i]) return '?'; if(all?t==DOOR:gap(i)) return 0x253C;
  if((all||known[i])&&mark[i]){ const char*q=ins[mark[i]].sign; u32 cp='#'; for(int n=0;n<=mpos[i]&&*q;n++) cp=utf(&q); return cp; }
  if((all||known[i])&&g) return K[g].g; if((all||known[i])&&O[i]) return O[i]==O_BODY?'@':O[i]==O_SPLINT?0x2568:O[i]==O_CRYSTAL?0x2666:'x';
  *k=.6f; switch(t){ case WATER: return n2<.4f?'~':' '; case WAIST: return n2<.8f?0x2248:' '; case DEEP: *k=1; return 0x2248; case THICKET: return '%'; case CAVE: return '&'; case EXIT: *k=1; return '<';
    case TALL: return 0xA7; case GRASS: return n2<.35f?'"':' '; case PROP: return 0x2565; case OIL: return n2<.6f?0x223D:' '; }
  if(all){ if(mica[i]&&t==WALL){ *k=.7f; return 0x258C; } if(gas[i]&&n2<.5f) return 0xB0; if(crack[i]) return ':'; if(t==ASH&&n2<.5f) return '\''; *k=.35f; if(t==RUBBLE&&n2<.5f) return ','; if(t==PAVE&&n2<.3f) return '.'; }
  return ' '; }
static void drawMap(void){
  static const u16 GL[TN]={'#','.','"','~',0x2248,',','%','~','\'','<',0x2248,'.',0xA7,'#','&',0x2565};
  for(int sy=0;sy<mh;sy++)for(int sx=0;sx<mw;sx++){
    int x=WX(camx+sx,camy+sy),y=WY(camx+sx,camy+sy),vx_=camx+sx-VX(px,py),vy_=camy+sy-VY(px,py); C3 bg=VOID,fg=VOID,ink={0,0,0}; int g=' ',blank=!IN(x,y),q_=0; u32 sym=0;
    if(IN(x,y)){ int i=AT(x,y),t=T[i]==DOOR?WALL:T[i],o=O[i],it=G[i],here=x==px&&y==py; C3 s=S[i]; float l=lum(s),c=clarity(x,y,l);
      float n1=hf(x,y,1),n2=hf(x,y,2);
      C3 a=BG[t],f=FG[t],dno=BG[FLOOR]; g=GL[t];
      float kl=cl((c-.12f)*3,0,1); int r=lith[i],p=plant[i];                       // barwa skały i gatunek rośliny: im gorzej widać, tym mniej ich zostaje
      dno=mix(dno,sc(RKB[r],lum(dno)/(lum(RKB[r])+1e-4f)),.55f*kl);
      if(t==WALL){ a=mix(a,RKB[r],kl); f=mix(f,RKF[r],kl); if(c>.3f) g=RK[r].g[(int)(n2*3.99f)]; }
      else if(t==FLOOR) a=dno; else if(t==RUBBLE||t==CAVE||t==PAVE){ a=mix(a,sc(RKB[r],lum(a)/(lum(RKB[r])+1e-4f)),.6f*kl); f=mix(f,RKF[r],.35f*kl); }
      else if(p&&(t==GRASS||t==TALL||t==THICKET)){ int v=p>=K_VINE; C3 q=p>=K_ROOT?ROC[p-K_ROOT]:v?VIC[p-K_VINE]:LIC[p-K_LICH]; if(t==GRASS&&v) q=mix(q,P[B4],.4f);
        f=mix(f,q,kl); a=mix(a,mix(t==THICKET?BG[THICKET]:dno,q,t==GRASS?.11f:.17f),kl);
        if(c>.3f) g=p>=K_ROOT?ROOT[p-K_ROOT].g[n1>.5f]:t==TALL?VINE[p-K_VINE].g[n1>.5f]:v?'"':LICH[p-K_LICH].g[n2>.85f?2:n2>.5f]; }
      C3 flat=a; a=sc(a,.78f+.44f*n1);
      if(t==FLOOR&&n2>.6f) g=' ';
      if(t==PAVE){ a=sc(flat,(x+y)&1?1.f:.76f); if((x+y)&1) g=' '; }              // płyty: równa szachownica zamiast przypadku
      if(t==RUBBLE&&n1>.6f) g='`';
      if(t==GRASS&&n2>.6f&&(!p||c<=.3f)) g=n2>.85f?'.':':';                                      // nalot rwie się i rzednie
      int wtr=depth(i); if(wtr){ float w=vn(now*1.3f+x*.7f+n1*3,(u32)y); a=sc(a,.75f+.6f*w); f=sc(f,.4f+1.1f*w*w); if(w<.45f) g=' '; }
      if(t==OIL){ f=sc(f,.5f+vn(now*.5f+x*.4f,(u32)y+77)); if(n1>.7f) g=' '; }
      // z daleka teren traci fakturę i barwę
      if(c<.55f&&t!=WALL&&!wtr&&t!=EXIT){ float k=1-c/.55f; a=mix(a,dno,k*.8f); f=mix(f,a,.35f+.6f*k); if(k>.55f&&t!=THICKET) g=n2>.5f?' ':'.'; }
      else if(t==WALL) f=mix(a,f,.35f+.65f*c);
      if(mica[i]&&t==WALL&&c>.13f){ sym=0x258C; float q=.75f+.5f*vn(now*.9f+n1*9,(u32)i); f=sc(mix(P[B6],P[B7],n2),q*(.6f+.9f*c)); a=sc(a,1.3f); }
      if(mark[i]&&known[i]&&shown[i]&&c>(ins[mark[i]].cold?.15f:.3f)){ const char*q=ins[mark[i]].sign; u32 cp='#'; int len_=slen(q),at=mpos[i]; if(artShift&&(at^1)<len_) at^=1;   /* w parze znaków kolejność nie zmienia znaczenia */ for(int k=0;k<=at&&*q;k++) cp=utf(&q); sym=cp; f=P[ins[mark[i]].col]; a=sc(a,.55f); if(ins[mark[i]].cold) f=sc(f,1.8f+.5f*vn(now*.8f,(u32)i)); }
      C3 glow={0,0,0};
      if((it||o==O_BODY)&&wtr>1){ o=0; if(l>SUNK_SEEN&&c>.3f&&!here){ g='?'; f=mix(P[B6],P[BLUE],.35f); } it=0; }   // na dnie: widać, że coś jest, nigdy co
      if(t==TALL){ it=0; float w=vn(now*.8f+x*.6f+n1*4,(u32)y+31); f=sc(f,.55f+.7f*w); }   // co za nimi leży, widać dopiero po wejściu
      if(loose(i)&&c>.4f&&!it&&!o){ int zt=zoneT[crack[i]]; float d=vn(now*(zt>0?9:1.6f)+n1*20,(u32)i); g=d>(zt>0?.45f:.6f)?(n2>.5f?':':'\''):(n1>.5f?',':'.'); f=mix(P[B5],P[B6],d); a=sc(a,1.15f); }   // z góry sypie się pył
      if(o||it){ int og; C3 of;
        if(it){ og=K[it].g; of=it==I_TORCH?mix(P[BROWN],P[B6],.45f):P[K[it].col]; if(it==I_SHROOM) glow=sc(LT_SHROOM,.30f); if(it==I_SHARD) glow=sc(LT_CRYSTAL,.30f); }
        else { og=o==O_BODY?'@':o==O_SPLINT?0x2568:o==O_CRYSTAL?0x2666:onfire[i]?'*':'x'; of=o==O_BODY?mix(P[B3],P[B4],.35f):o==O_CRYSTAL?P[PURPLE]:o==O_SPLINT?FG[PROP]:life[i]>0?mix(P[BROWN],P[B5],.5f):P[B3];
          if(o==O_CRYSTAL) glow=sc(LT_CRYSTAL,.30f); }
        if(onfire[i]) glow=sc(LT_TORCH,flick(1.6f,.8f,i*3+13));
        if(known[i]&&c>.2f){ g=og; f=of; }
        else if(c>.13f){ int q=it?guess(it,i):0; g=q&&(hash(x,y,turns/3)&3)?K[q].g:'?'; f=mix(P[B4],a,.35f); }     // „coś tam jest” — domysł zmienia się co kilka tur
        else if(mx3(glow)>0) g='.';
      }
      if(odd[i]&&(!sure[i]||(vis[i]&&l>=.02f))&&!here&&!onfire[i]&&!burn[i]){ g='?'; sym=0; f=mix(P[B5],a,.15f); }
      if(gap(i)){ g=0x253C; sym=0; f=mix(P[YELLOW],P[B6],.4f); }
      C3 em=vis[i]?glow:(C3){0,0,0};
      if(wtr) s=mix(s,(C3){l,l,l*1.1f},.7f);                                             // woda odbija światło chłodniej niż skała
      C3 od=lit_(s); fg=add(VOID,add(mul(f,sc(od,1.25f)),em)); bg=add(VOID,add(mul(a,od),sc(em,.10f)));
      if(nightLvl>0&&l<.14f&&!sym){ float dz=.85f*nightLvl*cl(1.5f-l*7,0,1),v1=lum(fg),v2=lum(bg); fg=mix(fg,(C3){v1*2.9f,v1*3.f,v1*3.2f},dz); bg=mix(bg,(C3){v2*2.f,v2*2.1f,v2*2.2f},dz); }   // nocne widzenie nie rozróżnia barw
      if(burn[i]&&vis[i]){ float p=vn(now*11,i*5+1),q=vn(now*8,i*5+2); g=p>.6f?'^':p>.3f?0x203C:'\''; int air_=!flammable(i); fg=sc(air_?mix(P[BLUE],P[B7],q):mix(P[ORANGE],P[YELLOW],q),1.5f+q); bg=add(sc(bg,.5f),sc(air_?mix(P[BLUE],P[PURPLE],.3f):mix(P[RED],P[BROWN],.6f),.45f+p*.7f)); }
      if(glint[i]&&!here&&phase<2){ sym=0; g='o'; C3 q=S[AT(px,py)]; float t_=.8f+.7f*(calm?.5f:vn(now*3.1f,(u32)i)*vn(now*7.3f,(u32)i+5)*2); fg=add(VOID,sc(mix(norm(add(q,sc(P[B4],.02f))),P[B7],.35f),t_)); bg=l<.02f?VOID:bg; }
      else if((l<.02f||!vis[i])&&!here){
        sym=0; if(i==felt&&phase<2){ g=t==THICKET?'%':'#'; fg=P[B3]; bg=P[B1]; }                   // dotyk
        else if(recalled(i)){ float k; ink=chalk(i); g=drawnSign(i,n2,&k); if(g>126){ sym=g; g=' '; } q_=strokes(i,0); bg=VOID; fg=sc(ink,k); }
        else if(sketch[i]&&!hideMem&&T[AT(px,py)]!=DEEP){ g=' '; bg=VOID; ink=sc(mix(P[BLUE],P[B4],.35f),.16f); q_=strokes(i,1); }     // ołówkowy zarys ze znalezionej mapy
        else { g=' '; bg=VOID; blank=1; }
      }
      else if(l<.06f&&!here&&!burn[i]&&recalled(i)){ q_=strokes(i,0); ink=sc(chalk(i),(.06f-l)/.04f); }      // na skraju światła kreska blednie, zamiast migać razem z płomieniem
      if(here&&phase>1){ g='@'; sym=0; fg=P[phase>3?ORANGE:B7]; bg=VOID; q_=strokes(i,0); ink=chalk(i); }     // tu skończyła się wyprawa
      else if(here){ g='@'; fg=mix(P[B3],mix(sc(P[B7],1.6f),sc(mix(P[RED],P[ORANGE],.4f),1.5f),.85f*burns/burnMax()),cl(.15f+sq(l),0,1));   // poparzenia widać tylko po barwie postaci i ramek
        bg=add(sc(VOID,.5f),sc(bg,.35f)); }
      if(blindLvl>.01f&&!blank){ float dx=vx_*.6f,dy=vy_,q=blindLvl*(calm?.5f:.9f)*cl(1.25f-sq(dx*dx+dy*dy)/11.f,0,1)*(here?.4f:1); C3 w=sc(mix(P[B7],LT_LAMP,.4f),.75f); fg=mix(fg,w,q); bg=mix(bg,w,q); ink=mix(ink,w,q); }   // olśnienie
    }
    if(blank){ float ex=vx_/(mw*.5f),ey=vy_/(mh*.5f),d=sq(ex*ex+ey*ey),q=1-d; int dx=vx_,dy=vy_;
      if(T[AT(px,py)]==DEEP){ static const signed char RING[3][3]={{7,0,4},{3,-1,2},{5,1,6}};                                            // pod wodą: bąbel na każdą turę, na którą starczy tchu
        if(dx>=-1&&dx<=1&&dy>=-1&&dy<=1&&RING[dy+1][dx+1]>=0&&RING[dy+1][dx+1]<AIR_MAX-air){ float w=vn(now*2.2f,dx*7+dy*3+90); g=w>.55f?'o':'.'; fg=add(VOID,sc(P[BLUE],.16f+.22f*w)); } }
      else if(q>0&&hf(x,y,501)<.46f*q){ g=",.'`.,\""[hash(x,y,502)%7]; fg=add(VOID,sc(P[B3],.03f+.15f*q)); } }                           // ciemność ma ziarno, tym gęstsze, im bliżej gracza
    Cell*k=&mscr[sy*mw+sx]; k->bg=bg;k->fg=fg;k->g=sym?gi(sym):g<127?g-32:gi(g);k->q=q_;k->ink=ink;
  }
  for(int k=0;k<wisps&&phase<2;k++){ int x=(int)wisp[k].x,y=(int)wisp[k].y,sx=VX(x,y)-camx,sy=VY(x,y)-camy; if(!vis[AT(x,y)]||(x==px&&y==py)||sx<0||sy<0||sx>=mw||sy>=mh) continue;
    float e=wisp[k].eye/5; Cell*c=&mscr[sy*mw+sx]; c->bg=add(VOID,sc(LT_WISP,.03f+.12f*e)); c->g=(e>.5f?'*':'+')-32; c->fg=mix(P[BLUE],P[B7],.2f+.8f*e); }
}

// ───────── interfejs na tej samej siatce ─────────
static struct {short x,y,w,h,a;} btn[48]; static int nbtn;
static int hmx=-1,hmy=-1;     // kursor w pikselach
static int over(int x,int y,int w,int h){ return hx>=x&&hx<x+w&&hy>=y&&hy<y+h; }
static void hot(int x,int y,int w,int h,int a){ if(nbtn<48){btn[nbtn].x=x;btn[nbtn].y=y;btn[nbtn].w=w;btn[nbtn].h=h;btn[nbtn++].a=a;} }
static void fill(int x,int y,int w,int h,C3 bg){ for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++) if(i>=0&&j>=0&&i<cols&&j<rows){ scr[j*cols+i].bg=bg; scr[j*cols+i].g=scr[j*cols+i].q=0; } }
static C3 LINE(void){ return mix(P[B2],P[B3],.5f); }
static C3 seam(void){ return mix(LINE(),P[RED],phase?.8f*burns/burnMax():0); }   // ślad po ogniu
static void rule(int x,int y,int w,const char*t){ for(int i=0;i<w;i++) setc(x+i,y,0x2500,seam()); if(t){ setc(x+1,y,' ',P[B4]); int e=text(x+2,y,t,mix(P[YELLOW],P[B4],.35f)); setc(e,y,' ',P[B4]); } }
static void panel(int x,int y,int w,int h){ fill(x,y,w,h,mix(P[B0],P[B1],.18f)); }
// Obramówka przycisku: jedna cienka linia. Dolna i prawa krawędź leżą już na sąsiednim polu, więc przyciski obok siebie mają wspólną linię, a ogonki liter jej nie dotykają.
// Ramki zbierają się na liście, a frames() nanosi je naraz: na końcu rysowania i zanim okno (x, y, w, h) coś przykryje.
// To, co znajdzie się pod oknem, nie dostaje linii, więc nic nie wystaje spod niego, a przycisk stykający się z nim zachowuje swoją.
enum {E_T=1,E_L=2,E_B=4,E_R=8,E_DOT=16};
static struct {short x,y,w,h;} frm[64]; static int nfrm;
static void frame_(int x,int y,int w,int h){ if(nfrm<64){ frm[nfrm].x=x;frm[nfrm].y=y;frm[nfrm].w=w;frm[nfrm++].h=h; } }
static int ovx,ovy,ovw,ovh;
static int free_(int x,int y){ return x>=0&&y>=0&&x<cols&&y<rows&&scr[y*cols+x].g!=HOLE&&!(x>=ovx&&y>=ovy&&x<ovx+ovw&&y<ovy+ovh); }
static void edge_(int x,int y,int e){ if(free_(x,y)){ Cell*k=&scr[y*cols+x]; k->q|=e; k->ink=mix(P[B3],P[B4],.35f); } }
static void frames(int ox_,int oy_,int ow_,int oh_){ ovx=ox_;ovy=oy_;ovw=ow_;ovh=oh_; for(int f=0;f<nfrm;f++){ int x=frm[f].x,y=frm[f].y,X=x+frm[f].w,Y=y+frm[f].h;
    for(int i=x;i<X;i++){ edge_(i,y,E_T); if(!free_(i,Y)) edge_(i,Y-1,E_B); else if(free_(i,Y-1)) edge_(i,Y,E_T); }
    for(int j=y;j<Y;j++){ edge_(x,j,E_L); if(!free_(X,j)) edge_(X-1,j,E_R); else if(free_(X-1,j)) edge_(X,j,E_L); }
    if(free_(X-1,Y-1)) edge_(X,Y,E_DOT); }
  nfrm=0; }
static void button(int x,int y,int w,int h,const char*t,int a,int on){
  C3 b=over(x,y,w,h)?P[B3]:mix(P[B1],P[B2],on?.9f:.3f); fill(x,y,w,h,b); int n=slen(t); text(x+(w-n)/2,y+(h-1)/2,t,on?P[YELLOW]:P[B5]); hot(x,y,w,h,a); frame_(x,y,w,h); }
// Oliwa stoi w naczyniu jak prawdziwy płyn: widać poziom, bez podziałki i liczb. Po zgaszeniu lampki tylko majaczy.
static void oilJar(int x,int y,int w,int h){
  int in=(h-1)*8-3,v=(fuel*in+FUEL_MAX/2)/FUEL_MAX; if(fuel>0&&v<1) v=1; if(v>in) v=in; C3 oil=mix(P[YELLOW],P[ORANGE],.4f),gl=mix(P[B3],P[B4],.5f); if(!lampOn) oil=mix(oil,P[B1],.6f);
  fill(x,y,w,h,mix(P[B0],P[B1],.18f)); for(int j=0;j<h-1;j++){ int k=ci(v-(h-2-j)*8,0,8); if(k) for(int i=1;i<w-1;i++) setc(x+i,y+j,k==8?0x2588:0x2580+k,oil); setc(x,y+j,0x2595,gl); setc(x+w-1,y+j,0x258F,gl); }
  for(int i=1;i<w-1;i++){ setb(x+i,y+h-1,gl); setc(x+i,y+h-1,0x2587,mix(P[B0],P[B1],.18f)); } }   // dno: sam brzeg kratki, tuż pod płynem
static const char*lampText(void){ return lampOn?(hood?"zasłonięta":whiff==1?"sinieje i drży":wick&&fuel>=30?"knot skręcony":beam&&fuel>=FUEL_LOW?"wąski snop":fuel<30?"zaraz zgaśnie":fuel<FUEL_LOW?"przygasa":"pali się równo"):fuel>0?"zgaszona":"bez oliwy"; }
// ── Co da się zrobić tu i teraz ── Jedna lista dla komputera i telefonu; każda czynność ma stałe miejsce i stały klawisz.
typedef struct {const char*key,*a;char b[60];int code,on;} Act;          // on: 1 wyróżniona, 0 zwykła, −1 teraz nie zadziała
enum {A_HAND,A_FIRE,A_OIL,ACTS};
static void label(Act*o,const char*key,const char*a,const char*b,int code,int on){ o->key=key; o->a=a; int n=cat(o->b,0,b); o->b[n]=0; o->code=code; o->on=on; }
static void actions(Act*o){
  for(int i=0;i<ACTS;i++) o[i].code=-1; if(phase!=1||mode==4) return;
  int me=AT(px,py),dead,d[5]={me,me-W,me+1,me+W,me-1}; const char*u;
  if(G[me]&&!onfire[me]&&!burn[me]){ const char*n=depth(me)>1?"z dna":name(G[me],me,1,&u); if(depth(me)>1) u=""; label(o+A_HAND,"E","Podnieś",n,5,1); cat(o[A_HAND].b,blen(o[A_HAND].b),u); }
  else if(O[me]==O_BODY&&loot(me)) label(o+A_HAND,"E","Przeszukaj","ciało",5,1);
  else if(have(I_PICK)>=0&&nearCrystal()>=0) label(o+A_HAND,"E","Odłup","kryształ",5,1);
  if(!lampOn&&depth(me)<2){ int hot_=paperT>0; for(int k=0;k<5;k++) hot_|=burn[d[k]]||onfire[d[k]]; if(hot_&&fuel>0) label(o+A_FIRE,"F","Odpal","lampkę",8,1); else if(have(I_FLINT)>=0&&fuel>0) label(o+A_FIRE,"F","Skrzesz","ogień",8,1); }
  int t=tinder(&dead); if(o[A_FIRE].code<0&&t>=0&&((lampOn&&fuel>FIRE_COST)||paperT)) label(o+A_FIRE,"F",T[t]==THICKET&&G[t]!=I_TORCH?"Spal":"Zapal",G[t]==I_TORCH?"pochodnię":O[t]==O_PIT?"ognisko":!flammable(t)?"powietrze":T[t]==THICKET?"korzenie":T[t]==OIL?"olej":T[t]==TALL?"pnącza":T[t]==PROP?"stempel":"porosty",8,G[t]==I_TORCH||O[t]==O_PIT||T[t]==THICKET);
  if(fuel<FUEL_LOW&&have(I_FLASK)>=0) label(o+A_OIL,"O","Dolej","oliwy",41,1); }
static const char*verb(int e,int*on){                // co znaczy „użyj” dla tej rzeczy; po ciemku nazwa niczego nie zdradza
  int k=bag[e].k; *on=reach(e)?0:-1; if(!reach(e)||(!glows(k)&&sees()<2)) return "Użyj"; int w=1; const char*v="Użyj";
  switch(k){ case I_FLASK:v="Dolej oliwy";w=fuel<=FUEL_MAX-40;break; case I_FLINT:v="Skrzesz ogień";w=!lampOn&&depth(AT(px,py))<2;break; case I_TORCH:v="Zapal i postaw";break; case I_PICK:v="Odłup kryształ";w=nearCrystal()>=0;break;
    case I_NOTE:case I_READ:v="Przeczytaj";break; case I_MAP:v="Obejrzyj mapę";break; case I_SEAL:v="Obejrzyj";break; default:w=0; } *on=w?1:-1; return v; }
static int feetLine(char*b){                         // na czym się stoi; zwraca 1, gdy leży tam coś, 2 przy Artefakcie
  int i=AT(px,py),n; const char*u=""; if(G[i]){ n=cat(b,0,depth(i)>1?"coś na dnie":onfire[i]?"płonąca pochodnia":name(G[i],i,0,&u)); cat(b,n,u); return G[i]==I_SEAL&&depth(i)<2&&sees()?2:1; }
  if(O[i]){ cat(b,0,O[i]==O_BODY?"ktoś tu leży":O[i]==O_CRYSTAL?"kryształ w skale":O[i]==O_SPLINT?"złamany stempel":"palenisko"); return 1; }
  cat(b,0,loose(i)?zoneT[crack[i]]>0?"strop trzeszczy, zaraz runie":"świeży gruz, spękany strop":T[i]==OIL&&!sees()?"coś śliskiego":T[i]==TALL?TD[TALL]:terrain(i,!touchUI&&sees()==2)); return 0; }
EXPORT(feet) const char*feet(void){ static char b[200]; int n=cat(b,0,"Pod stopami: "); if(phase!=1||!feetLine(b+n)) b[0]=0; return b; }      // dla czytnika ekranu
static void dangerLine(char*b){                      // „► ogień”: kierunki i to, co tam grozi
  static const char*const AR[4]={"▲","◄","▼","►"}; const char*w[4]; int n=0; b[0]=0; for(int k=0;k<4;k++) w[k]=danger(AT(px,py)+go(k));
  for(int k=0;k<4;k++) if(w[k]){ const char*t=w[k]; if(n) n=cat(b,n,"   "); for(int q=k;q<4;q++) if(w[q]==t){ n=cat(b,n,AR[q]); w[q]=0; } n=cat(b,n," "); n=cat(b,n,t); } }
static int actBtn(int x,int y,int w,const char*key,const char*t,int code,int on){    // klawisz i nazwa; w=0: tyle, ile trzeba
  int k=slen(key),n=slen(t); if(!w) w=k+n+3; fill(x,y,w,1,over(x,y,w,1)?P[B3]:mix(P[B1],P[B2],on>0?.9f:.3f)); text(x+1,y,key,on<0?P[B3]:P[YELLOW]); text(x+2+k,y,t,on<0?P[B3]:on?P[B7]:P[B5]); hot(x,y,w,1,code); frame_(x,y,w,1); return x+w+1; }
// Plecak oświetla to samo światło, które pada na gracza: w mroku nie widać, co się w nim trzyma.
static const u16 NEEDLE[4]={0x25B2,0x25BA,0x25BC,0x25C4};      // ▲ ► ▼ ◄
// Magnetyczny Artefakt psuje kompas, ale nie po cichu: w plecaku igła krąży, a gdy leży blisko, igła stoi zwrócona ku niemu i podpis przestaje mówić o północy.
static int pulled(int*d){                           // 1: igła nie pokazuje północy; d: strona ekranu, w którą się zwraca
  *d=(north+spin)&3; if(trait!=TR_MAG||phase!=1) return 0; if(hasSeal()){ *d=hash(calm?turns:(int)(now*5),turns,31)&3; return 1; }
  for(int b=-PULL_R;b<=PULL_R;b++)for(int a=-PULL_R;a<=PULL_R;a++) if(a*a+b*b<=PULL_R*PULL_R&&IN(px+a,py+b)&&G[AT(px+a,py+b)]==I_SEAL){ if(!a&&!b) *d=hash(turns,3,31)&3; else *d=((ab(AX(a))>ab(AY(b))?a>0?1:3:b>0?2:0)+spin)&3; return 1; }
  return 0; }
static int nIgla(void){ int d,p=pulled(&d); return p<<2|d; }
static void northMark(int x,int y,int w){           // róg mapy, jak na każdej mapie: którędy na północ; tylko gdy kompas jest pod ręką i widać igłę
  if(phase!=1||have(I_COMPASS)<0||w<12) return; x+=w-10; fill(x,y,10,1,P[B1]); int d,p=pulled(&d); setc(text(x+1,y,p?"  igła ":"północ ",p?P[B4]:P[B5]),y,NEEDLE[d],P[p?ORANGE:YELLOW]); }
static void bagGrid(int x,int y){
  C3 s=S[AT(px,py)]; if(phase>1) s=sc(P[B6],.6f); s=sc(s,.62f/(1+.45f*mx3(s))); C3 lt=add(sc(P[B4],.13f),s);
  for(int j=0;j<BAG_H*BCH;j++)for(int i=0;i<BAG_W*BCW;i++){ int odd=(i/BCW+j/BCH)&1; setb(x+i,y+j,mul(mix(P[B1],P[B2],odd?.9f:.35f),lt)); setc(x+i,y+j,' ',P[B3]); }
  gx0=x;gy0=y; if(mode==4) for(int i=0;i<BAG_W*BAG_H;i++) hot(x+i%BAG_W*BCW,y+i/BAG_W*BCH,BCW,BCH,100+i);
  u32 occ=taken(mode==4&&!heldFits()?sel:-1);      // z klockiem w ręku: od razu widać, co by przykrył
  for(int q=0;q<=nbag;q++){ int e=q<nbag?q:sel,held=q==nbag; if(held!=(mode==4&&e==sel)||e>=nbag) continue;    // klocek w ręku rysujemy na końcu, nad resztą
    Item*b=&bag[e]; const char*u_; int v; bagName(e,occ,&v,&u_); int c_=held?0:cover(e,occ),buried=c_>=BURY; float dim=c_>BURY?.4f:buried?.58f:1-.1f*c_;
    int X[CELLS],Y[CELLS],w,h,n=cells(b->k,b->rot,X,Y,&w,&h),g=v==2?b->k:v==1?guess(b->k,b->k*31+e):0,ho=0,f=0;
    for(int i=0;i<n;i++){ if(over(x+(b->x+X[i])*BCW,y+(b->y+Y[i])*BCH,BCW,BCH)) ho=1; if(Y[i]*9+X[i]<Y[f]*9+X[f]) f=i; }
    int on=held,pick=!held&&sel==e; int frail=mode==4&&!held&&bag[sel].k==I_SEAL&&crushed(e);      // to zgniótłby ciężki Artefakt trzymany w ręku
    C3 col=g?P[K[g].col]:P[B4],bb=frail?mix(P[B1],P[RED],.7f):held?(heldFits()?mix(P[YELLOW],P[ORANGE],.3f):P[RED]):pick?mix(P[B2],P[YELLOW],.45f):mul(mix(P[B2],col,buried?.05f:.16f),sc(lt,dim*(ho&&mode!=4?1.9f:1.1f)*(e&1?1.12f:.92f)));
    C3 ink=on?P[B0]:pick?P[B7]:add(mul(col,sc(lt,2.6f*dim)),buried?(C3){0,0,0}:b->k==I_SHROOM?sc(LT_SHROOM,.35f):b->k==I_SHARD?sc(LT_CRYSTAL,.35f):(C3){0,0,0}),edge=on?P[BROWN]:mul(P[B0],lt);
    for(int i=0;i<n;i++){ int cx=b->x+X[i],cy=b->y+Y[i],R=1,D=1; for(int k=0;k<n;k++){ if(X[k]==X[i]+1&&Y[k]==Y[i])R=0; if(X[k]==X[i]&&Y[k]==Y[i]+1)D=0; }
      int sx=x+cx*BCW,sy=y+cy*BCH; fill(sx,sy,BCW,BCH,bb); if(D) for(int k=0;k<BCW;k++) setc(sx+k,sy+BCH-1,0x2581,edge); if(R) for(int k=0;k<BCH;k++) setc(sx+BCW-1,sy+k,D&&k==BCH-1?0x231F:0x2595,edge);
      if(i==f&&!touchUI) setc(sx,sy,e<9?'1'+e:0xB7,on?P[B0]:pick?P[B7]:mix(P[B3],P[B6],.6f));
      // symbol przedmiotu; w półmroku zgadywany razem z nazwą, a część pól to znaki zapytania
      int sure=v==2; setc(sx+BCW/2,sy+(BCH-1)/2,!g||(!sure&&hf(e*7+i,turns/3,3)>.55f)?'?':sure&&g==I_COMPASS?NEEDLE[nIgla()&3]:K[g].g,sure?ink:on?P[B0]:mix(ink,bb,g?.45f:.6f));
      if(mode!=4) hot(sx,sy,BCW,BCH,21+e); } }
}
static void bagList(int x,int y,int w,int h,int two){
  int cap=two?h*2:h,off=nbag>cap?ci(sel-cap/2,0,nbag-cap):0;   // długa lista przewija się za wyborem
  u32 occ=taken(mode==4&&!heldFits()?sel:-1);
  for(int e=off;e<nbag&&e<off+cap;e++){ int q=e-off,X=x+(two?q/h:0)*(w/2+1),Y=y+q%h; const char*u; int s,on=sel==e; const char*n=bagName(e,occ,&s,&u);
    C3 f=on?P[YELLOW]:s==2?P[B5]:s==1?mix(P[B3],P[B5],.5f):mix(P[B3],P[B4],.35f);
    setc(X,Y,e<9?'1'+e:0xB7,on?P[YELLOW]:P[B4]); int k=text(X+2,Y,n,f); text(k,Y,u,f); if(mode!=4) hot(X,Y,two?w/2:w,1,21+e); }
  if(!nbag) text(x,y,"pusty",P[B3]);
}
static void logPane(int x,int y,int w,int h){
  lgx=x;lgy=y;lgw=w;lgh=h; clip0=y;clip1=y+h; int row=h+logUp,first=lgn>LOGN?lgn-LOGN:0,k;
  for(k=lgn-1;k>=first&&row>0;k--){ int e=k%LOGN; const char*b=lg[e].s;
    row-=wrap(0,0,w,b,P[B5],0,0); if(row>=h) continue;
    float age=(lgn-1-k)*.22f+(turns-lg[e].turn)*.03f; C3 c=lg[e].tone==1?P[ORANGE]:lg[e].tone==2?P[RED]:lg[e].tone==3?P[YELLOW]:P[B6]; c=mix(c,P[B2],cl(age,0,logUp?.3f:.72f));    // przy czytaniu wstecz wpisy nie bledną
    wrap(x,y+row,w,b,c,1,calm||logUp?999:(int)((now-lg[e].at)*110)); }
  clip0=0;clip1=1<<20; if(row>0&&logUp>0) logUp-=row<logUp?row:logUp;      // nie dalej niż do pierwszego wpisu
}

// ── Ekran początkowy: litery stoją na skalnym dnie, pierwsze A jest latarnią. ──
// Światło wisi nad planszą na wysokości LH, litery mają wysokość 1, więc każda rzuca cień skończonej długości, od latarni na zewnątrz.
static const char*const FONT[5]={"#  #  ##   ###  ##  #  # #### #  #","# #  #  # #    #  # ## # #    # # ","##   #### # ## #### # ## ###  ##  ","# #  #  # #  # #  # #  # #    # # ","#  # #  #  ### #  # #  # #### #  #"};
// Latarnia to ta sama litera A z bloków: w jej oku pali się płomień (f, F), a u góry ma ucho (o).
static const char*const LAMPW[7]={"  oooo  ","  o  o  ","  ####  ","##ffff##","##FFFF##","########","##    ##"},*const LAMPN[7]={"    "," oo "," ## ","#ff#","#FF#","####","#  #"};
static u8 solid[MAXC*MAXR];
static float shade(float x,float y,float lx,float ly,float lh){   // ile światła latarni dociera do dna w punkcie (x,y)
  float dx=lx-x,dy=ly-y,len=ab(dx)>ab(dy)?ab(dx):ab(dy); int n=(int)(len/lh*1.7f)+1; float t=1;
  for(int k=1;k<=n;k++){ float q=k/(len*1.7f+.01f); if(q*lh>=1) break; int a=(int)(x+dx*q),b=(int)(y+dy*q); if(a>=0&&b>=0&&a<cols&&b<rows&&solid[b*cols+a]) t=0; if(t==0) return 0; }
  return 1;
}
static void titleScene(int ty){     // ty: wiersz, w którym zaczyna się latarnia; litery zajmują wiersze ty+2..ty+6
  int big=cols>=76,s=big?2:1,lw=4*s,wd=4*s+s+lw+s+4*s*5+s*4,x0=(cols-wd)/2,lampX=x0+5*s,fx=lampX+lw/2;
  for(int i=0;i<cols*rows;i++) solid[i]=0;
  for(int j=0;j<5;j++)for(int i=0;i<34;i++) if(FONT[j][i]=='#'&&i/5!=1){ int X=i<5?x0+i*s:lampX+lw+s+(i-10)*s; for(int q=0;q<s;q++) solid[(ty+2+j)*cols+X+q]=1; }
  for(int j=0;j<7;j++)for(int i=0;i<lw;i++){ char c=(big?LAMPW:LAMPN)[j][i]; if(c=='#'||c=='o') solid[(ty+j)*cols+lampX+i]=c=='o'?3:2; }
  float m=calm?.15f:1,gust=vn(now*.9f,71),lv=.86f+m*(.22f*(vn(now*8,72)-.5f)+.16f*(vn(now*21,73)-.5f)); if(!calm&&gust>.8f) lv*=.72f+.25f*vn(now*16,74);
  float lx=fx+m*1.1f*(vn(now*4.5f,75)-.5f),ly=ty+2.9f+m*.7f*(vn(now*5.5f,76)-.5f),lh=4.2f+m*.7f*(vn(now*3.7f,77)-.5f);
  for(int y=0;y<rows;y++)for(int x=0;x<cols;x++){ Cell*k=&scr[y*cols+x]; float dx=(x+.5f-lx)*.55f,dy=y+.5f-ly,d2=dx*dx+dy*dy,at=lv*2.9f/(1+d2*.010f)*cl(1.3f-sq(d2)/34.f,0,1);
    float n1=hf(x,y,1),n2=hf(x,y,2); int g=' '; C3 bg,fg;
    if(solid[y*cols+x]){ int sx=dx>0?-1:1,sy=dy>1.4f?-1:0,face=!solid[y*cols+x+sx]||(sy&&!solid[(y+sy)*cols+x]);     // ścianka zwrócona do płomienia jest jaśniejsza
      C3 a=mix(P[B4],P[YELLOW],.25f); float q=at*(face?1.05f:.62f)*(.9f+.2f*n1)*(solid[y*cols+x]>1?.30f:1)+.012f; /* oprawa latarni ciemniejsza od płomienia */ bg=add(VOID,mul(a,sc(LT_LAMP,q))); fg=add(VOID,mul(P[B7],sc(LT_LAMP,q*.55f))); g='#'; }
    else { float v=0; for(int q=0;q<5;q++) v+=shade(x+.5f+OX[q],y+.5f+OY[q],lx+OX[q]*1.6f,ly+OY[q],lh); v*=.2f; float q=at*(.05f+v*.62f); C3 l=sc(LT_LAMP,q);
      bg=add(VOID,mul(sc(BG[FLOOR],.78f+.44f*n1),l)); fg=add(VOID,mul(FG[FLOOR],l)); if(n2>.72f) g=n2>.96f?',':'.'; }
    k->bg=bg;k->fg=fg;k->g=g-32;k->q=0; }
  for(int j=3;j<5;j++)for(int i=0;i<lw;i++){ char c=(big?LAMPW:LAMPN)[j][i]; if(c!='f'&&c!='F') continue;
    float mid=1-ab(i+.5f-lw*.5f)/(big?2.6f:1.6f),a=vn(now*9,i*5+j),b=vn(now*7,i*5+j+40),h=calm?.6f:c=='F'?.55f+.45f*a:cl(mid*1.1f+(a-.55f)*1.3f,0,1);   // dół płomienia pełny, czubki strzelają
    float t=cl(h*(.35f+.85f*mid)+.25f*(b-.4f),0,1);                                     // od czerwieni na brzegu do bieli w środku
    C3 f=t<.55f?mix(sc(P[RED],.8f),mix(P[ORANGE],P[YELLOW],.35f),t/.55f):mix(mix(P[ORANGE],P[YELLOW],.6f),mix(P[YELLOW],P[B7],.8f),(t-.55f)/.45f); Cell*k=&scr[(ty+j)*cols+lampX+i];
    k->bg=add(sc(P[BROWN],.10f),sc(f,(c=='F'?2.6f:2.0f)*lv*(.25f+.75f*h))); k->fg=sc(mix(f,P[B7],.5f),lv*h*1.2f); k->g=0; }
}
static void box(int x,int y,int w,int h){
  fill(x,y,w,h,sc(P[B0],.75f)); C3 c=LINE();
  for(int i=1;i<w-1;i++){setc(x+i,y,0x2500,c);setc(x+i,y+h-1,0x2500,c);} for(int j=1;j<h-1;j++){setc(x,y+j,0x2502,c);setc(x+w-1,y+j,0x2502,c);}
  setc(x,y,0x250C,c);setc(x+w-1,y,0x2510,c);setc(x,y+h-1,0x2514,c);setc(x+w-1,y+h-1,0x2518,c);
}
static int field(int x,int y,int w,const char*s,int on,int a){ fill(x,y,w,1,mix(P[B1],P[B2],on?.9f:.25f)); int e=text(x+1,y,s,on?P[B7]:P[B5]); if(on&&(calm||vn(now*2.2f,60)>.35f)) setc(e,y,0x258F,P[YELLOW]); hot(x,y,w,1,a); frame_(x,y,w,1); return x+w; }
static void digits(int n,char*b){ char t[8]; int k=0; do{t[k++]='0'+n%10;n/=10;}while(n); while(k) *b++=t[--k]; *b=0; }
EXPORT(version) const char*version(void){ return VERSION; }
static void version_(int x,int y){ static const char v[]="wersja " VERSION; int n=(int)sizeof v-1; x-=n; text(x,y,v,P[over(x,y,n,1)?YELLOW:B4]); hot(x-1,y,n+2,touchUI?2:1,59); }     // kończy się przed kolumną x; otwiera listę zmian
static void repo(int x,int y){ static const char r[]="kod na GitHubie"; int n=slen(r),o=over(x,y,n,1); text(x,y,r,P[o?YELLOW:B4]); hot(x,y,n,1,99); }     // odnośnik do źródeł; otwiera go JS
static void window(int x,int y,int w,int h);
static void modal(void){
  int w=ci(cols-2,36,64),x=(cols-w)/2; {
    static const char*Q[][2]={{"W A S D","idź; głazy i luźny kamień ustąpią po drodze"},{"mysz","kliknij pole, a tam dojdziesz"},{"spacja","odczekaj turę"},{"E","podnieś, przeszukaj, odłup"},{"F","ogień: zapal coś obok albo lampkę"},{"C  V  X","skręć knot, skup światło, zasłoń lampkę"},{"",""},
      {"1–9  Tab","wybierz rzecz w plecaku"},{"R  Q","użyj jej, upuść ją"},{"G","weź ją do ręki i ułóż"},{"P  K","spal kartkę, oznacz ją jako kłamstwo"},{"",""},{"Z  T","zagadka, znaki i trofea"},{"L","przekaż wyprawę linkiem: sobie albo komuś"},{"M","pokaż albo ukryj pamięć mapy"},{"+  −","powiększ, pomniejsz mapę"}}; enum {NQ=sizeof Q/sizeof*Q};
    int h=NQ+9,y=ci((rows-h)/2,0,99); window(x,y,w,h); text(x+2,y+1,"Sterowanie",P[YELLOW]); version_(x+w-2,y+1);
    for(int i=0;i<NQ;i++){ text(x+2,y+3+i,Q[i][0],P[YELLOW]); text(x+13,y+3+i,Q[i][1],P[B5]); }
    int Y=y+NQ+4,go=phase==1; button(x+2,Y,17,1,"Esc  wróć",11,1); button(x+20,Y,w-22,1,"T  znaki i trofea",90,0);
    button(x+2,Y+2,17,1,"N  nowa wyprawa",20,0); int e=x+20; if(go){ button(e,Y+2,(w-23)/2,1,w>=60?"L  przekaż wyprawę":"L  przekaż",95,0); e+=(w-23)/2+1; } button(e,Y+2,x+w-2-e,1,"F1  instrukcja",92,0);
  }
}
static void startScreen(void){
  char b[40]; digits(length_,b); nbtn=0; int w=ci(cols-4,34,44),x=(cols-w)/2,n=6+(slots&1)+(slots>>1),ty=ci((rows-15-2*n)/2,0,20),y=ty+11,st=15+2*n<=rows?2:1; titleScene(ty); panel(0,ty+9,cols,rows-ty-9);
  #define ROW(f,name) { text(x,y,name,focus==f?P[YELLOW]:P[B4]); }
  if(slots&1){ ROW(F_OWN,"Przerwana"); button(x+14,y,19,1,"wróć do wyprawy",96,focus==F_OWN); y+=st; }
  if(slots&2){ ROW(F_GUEST,"Przekazana"); button(x+14,y,19,1,"podejmij wyprawę",97,focus==F_GUEST); y+=st; }
  ROW(F_SEED,"Ziarno"); int e=field(x+14,y,14,seedS,focus==F_SEED,70); button(e+1,y,7,1,"losuj",71,focus==F_RAND); y+=st;
  ROW(F_LEN,"Długość"); button(x+14,y,3,1,"−",72,0); field(x+17,y,8,b,focus==F_LEN,75); button(x+25,y,3,1,"+",73,0); y+=st;
  ROW(F_PAL,"Barwy"); button(x+14,y,3,1,"◄",76,0); button(x+17,y,13,1,palName,77,focus==F_PAL); button(x+30,y,3,1,"►",77,0); y+=st;
  ROW(F_MEM,"Pamięć mapy"); button(x+14,y,3,1,"◄",78,0); button(x+17,y,13,1,memOn?"tak":"nie",78,focus==F_MEM); button(x+30,y,3,1,"►",78,0); y+=st;
  ROW(F_SIGNS,"Pamięć znaków"); button(x+14,y,3,1,"◄",91,0); button(x+17,y,13,1,lexOn?"tak":"nie",91,focus==F_SIGNS); button(x+30,y,3,1,"►",91,0); y+=st;
  ROW(F_TROF,"Trofea"); trophLabel(b); button(x+14,y,19,1,b,90,focus==F_TROF); y+=st;
  if(st==1) y++;
  button(x,y,12,3,"instrukcja",92,0); button(x+14,y,19,3,"WEJDŹ",74,focus==F_GO); y+=4;
  version_(cols-1,rows-1); repo(1,rows-1);
  if(note_[0]&&y<rows) wrap(x,y,w,note_,P[B4],1,999);
}
static const char*bagTitle(void){ return mode==4?(hand?"Gdzie schować?":"Przekładasz"):"Plecak"; }
static void bagHead(int x,int y,int w){ rule(x,y,w,bagTitle()); }
#define SIDE 28
#define LOGH 5
static int paneW(void){ return cols-SIDE; }
static int paneH(void){ return ci(rows-1-(LOGH+5),5,rows); }
#include "trophy.c"
#include "news.c"
#include "touch.c"
#include "save.c"

static void ui_(void){
  if(phase==0){ if(touchUI) startTouch(); else startScreen(); if(trophOpen) trophScreen(); return; }
  if(touchUI){ touchScreen(); if(help&&!trophOpen) helpTouch(); if(riddle) riddleScreen(); if(trophOpen) trophScreen(); return; }
  int X0_,Y0_,w,h; pane(&X0_,&Y0_,&w,&h); nbtn=0; for(int y=0;y<h;y++)for(int x=0;x<w;x++) scr[(y+Y0_)*cols+x].g=HOLE; aim(); northMark(X0_,Y0_,w);
  char b[320]; const char*lk="najedź na mapę, a zobaczysz opis; kliknij, żeby tam pójść"; int c_=cellAt(hmx,hmy); if(hmx>=0&&c_>=0) lk=look(c_%W,c_/W); else c_=-1;
  panel(0,0,cols,1); text(2,0,"Kaganek",P[YELLOW]);
  button(w-20,0,3,1,"−",18,0); button(w-16,0,3,1,"+",17,0); button(w-12,0,11,1,"?  pomoc",16,0);
  int y=h+1,m=w*3/5; panel(0,y,w,rows-y); rule(0,y,w,"Dziennik"); button(w-9,y,3,1,"▲",50,logUp>0); button(w-5,y,3,1,"▼",51,0); actBtn(14,y,0,"Z","zagadka",57,0); logPane(2,y+1,w-4,LOGH); y+=LOGH+1;
  rule(0,y,m,phase>1?"Po wyprawie":"Pod stopami"); rule(m,y,w-m,"Pod kursorem"); setc(m,y,0x252C,LINE()); for(int j=y+1;j<rows;j++) setc(m,j,0x2502,LINE());
  clip0=y+1;clip1=rows; wrap(m+2,y+1,w-m-3,lk,c_>=0?P[B6]:P[B3],1,999); clip0=0;clip1=1<<20;
  if(phase>1){ text(2,y+1,"Przeciągnij mapę myszą albo przesuń ją WSAD.",P[B4]); actBtn(2,y+3,0,"Enter","Zacznij kolejną przygodę",20,1); }
  else { int some=feetLine(b); text(2,y+1,b,some>1?P[YELLOW]:some?P[B7]:P[B5]); dangerLine(b); clip1=y+3; if(now-tipAt<3) text(2,y+2,tip,P[ORANGE]); else wrap(2,y+2,m-3,b,P[ORANGE],1,999); clip1=1<<20;
    Act o[ACTS]; actions(o); int x=2; for(int i=0;i<ACTS;i++) if(o[i].code>=0){ int n=cat(b,0,o[i].a); n=cat(b,n," "); cat(b,n,o[i].b); if(x+slen(b)+4<m) x=actBtn(x,y+3,0,o[i].key,b,o[i].code,o[i].on); } if(x+16<m) actBtn(x,y+3,0,"spacja","czekaj",4,0); }
  int x=w,X=x+2,sw=SIDE-4; panel(x,0,SIDE,rows); for(int j=0;j<rows;j++) setc(x,j,0x2502,seam()); setc(x,h+1,0x2524,LINE()); setc(x,h+2+LOGH,0x2524,LINE());
  rule(x+1,0,SIDE-1,"Lampka"); setc(x,0,0x251C,LINE()); int J=rows>=36?6:4,jl=J==6?3:2; oilJar(X,1,8,J); text(X+10,1,lampText(),lampOn&&fuel>=30?P[B4]:P[ORANGE]);
  actBtn(X+10,jl,sw-10,"C",wick?"podkręć":"skręć",10,lampOn?0:-1); actBtn(X+10,jl+1,sw-10,"V",beam?"szerzej":"skup",55,lampOn?beam:-1); actBtn(X+10,jl+2,sw-10,"X",hood?"odsłoń":"zasłoń",54,lampOn?hood:-1);
  setc(x,J+1,0x251C,LINE()); bagHead(x+1,J+1,SIDE-1); bagGrid(X+(sw-BAG_W*BCW)/2,J+2); y=J+3+BAG_H*BCH;
  int st=rows>=34?2:1;                             // na wyższym ekranie przyciski mają odstęp
  if(mode==4){ int f=heldFits(); actBtn(X,y,sw,"E",f?"włóż":"tu się nie mieści",12,f?1:-1); actBtn(X,y+st,11,"R","obróć",15,0); actBtn(X+12,y+st,12,"Esc",hand&&hand<4?"zostaw":"cofnij",11,0); actBtn(X,y+2*st,11,"A","w lewo",1,0); actBtn(X+12,y+2*st,12,"D","w prawo",3,0); }
  else if(nbag&&phase==1){ int on,r=reach(sel)?0:-1; const char*v=verb(sel,&on); actBtn(X,y,sw,"R",v,6,on); actBtn(X,y+st,11,"Q","upuść",7,r); actBtn(X+12,y+st,12,"G","przełóż",9,r);
    if(isPaper(bag[sel].k)&&sees()==2){ actBtn(X,y+2*st,8,"P","spal",13,r); if(bag[sel].k==I_READ&&bag[sel].life) actBtn(X+9,y+2*st,15,"K",accused==bag[sel].life?"nie kłamie":"kłamie!",14,accused==bag[sel].life); } }
  y+=3*st+1; bagList(X,y,sw,ci(rows-y-1,1,20),0);
  if(help&&!trophOpen) modal();
  if(trophOpen) trophScreen();
  if(riddle) riddleScreen();
}

static void ui(void){ nfrm=0; ui_(); if(newsOpen) newsScreen(); frames(0,0,0,0); }

// ───────── siatka → piksele ─────────
static C3 tone(C3 c){ float m=mx3(c),k=(1+m*.12f)/(1+m*.62f); return sc(c,k); }
static u32 pack(C3 c){ c=tone(c); return (u32)(cl(sq(c.b),0,1)*255.f+.5f)<<16|(u32)(cl(sq(c.g),0,1)*255.f+.5f)<<8|(u32)(cl(sq(c.r),0,1)*255.f+.5f); }

// ───────── interfejs w świetle jaskini ─────────
// Panele i napisy są oświetlone tym, co pada na gracza: w lampce ciepłe, przy grzybie, krysztale i ogniku w ich barwie, po ciemku przygaszone i szarawe.
// Nagły blask (mood_.g) zalewa wszystko razem z mapą i mija sam, gdy oko przywyknie. Przy ogniu napisy i ramki żarzą się jak węgle.
// Cały ekran ma w danej chwili jedno światło, bez gradientów. Wartości skaczą po małych stopniach, żeby nie malować wszystkiego przy każdym drgnieniu płomienia.
static struct {C3 f,b,w; float gray,g,e,t;} mood_={{1,1,1},{1,1,1},{1,1,1},0,0,0,0};   // mnożnik znaków i tła, barwa blasku, odbarwienie, blask, żar i jego zegar
static float step48(float x){ return fl(x*48+.5f)/48; }
static void mood(float dt){
  static C3 hue={1,1,1}; static float lv=1,eye=1,g=0,e=0; C3 c=L[AT(px,py)],white={1,1,1},h=white; float l=lum(c),want=1,glare=0,fire=0; sinceIn+=dt;
  if(phase==1){ want=cl(sq(l/1.6f),0,1); h=mix(white,norm(c),.8f*cl(l*5,0,1)); fire=cl(fireHere*2,0,1);
    float a=sq(ambient); if(sinceIn<.8f) eye=a; else if(blind==BLIND_T&&eye>.2f&&blindLvl<.5f) eye=.2f;      // oko: blask liczy się od tego, do czego przywykło
    float s=cl((a-eye-.45f)/.75f,0,1),f=flash*flash*flash,p=(flash-.42f)/.09f; p=cl(1-p*p,0,1)*(flash>.01f); if(.45f*p>f) f=.45f*p;     // iskra błyska dwa razy: raz mocno, raz słabiej
    glare=s*s*.9f; if(.85f*f>glare) glare=.85f*f; { float d=(flash-.62f)/.14f; if(!calm) glare*=1-.75f*cl(1-d*d,0,1); } if(.12f*blindLvl>glare) glare=.12f*blindLvl;
    eye+=(a-eye)*cl(dt*(a>eye?1.1f:.5f),0,1); if(calm&&glare>.15f) glare=.15f; }
  else eye=1;
  hue=mix(hue,h,cl(dt*9,0,1)); lv+=(want-lv)*cl(dt*(want>lv?12:5),0,1); g+=(glare-g)*cl(dt*(glare>g?30:flash>.1f?24:9),0,1); e+=(fire-e)*cl(dt*4,0,1);
  C3 q={step48(hue.r),step48(hue.g),step48(hue.b)}; float v=step48(lv); mood_.f=sc(q,(.47f+.53f*v)/sq(lum(q))); mood_.b=sc(q,.14f+.86f*v); mood_.gray=.5f*(1-v);
  mood_.g=step48(g); mood_.w=sc(mix(white,q,.4f),1.7f); mood_.e=step48(e); mood_.t=calm?0:fl(now*12)/12; }
static C3 glared(C3 c){ return mood_.g>0?mix(c,mood_.w,mood_.g):c; }
static C3 inked(C3 c,C3 bg,int hard,int x,int y){              // znak albo ramka w polu (x,y); hard: pełny kształt, który się nie żarzy
  float y_=lum(c),up=hard?0:cl((y_-lum(bg))*8,0,1); c=mul(mix(c,(C3){y_,y_,y_},mood_.gray),mood_.f);
  if(mood_.e*up>0){ float n=calm?.4f:vn2(x*.16f,y*.33f+mood_.t*.9f,77); n=n*n*(3-2*n); c=mix(c,sc(LT_FIRE,.45f+.65f*n),mood_.e*up*(.12f+.5f*n)); }
  return glared(c); }
static C3 backed(C3 c){ c=mul(c,mood_.b); if(mood_.e>0) c=add(c,sc(LT_FIRE,mood_.e*(calm?.012f:.004f+.016f*step48(vn(mood_.t*.8f,78))))); return glared(c); }
static C3 edge(void){ return glared(mul(VOID,mood_.b)); }
static u32 rim;                                 // barwa marginesów, na których nie ma żadnego pola
static void wipe(void){ rim=pack(edge()); u32 v=0xff000000u|rim; for(int i=0;i<fw*fh&&i<FBMAX;i++) fb[i]=v; for(int i=0;i<MAXC*MAXR;i++) prev[i].g=254; for(int i=0;i<MMC*MMR;i++) mprev[i].g=254; }

static void paint(int X,int Y,int w,int h,int cx0,int cy0,int cx1,int cy1,Out o,const u8*m){   // jedno pole, przycięte do prostokąta
  int x0=X<cx0?cx0-X:0,x1=X+w>cx1?cx1-X:w,y0=Y<cy0?cy0-Y:0,y1=Y+h>cy1?cy1-Y:h; u32 B=o.bg,F=o.fg,b0=B&255,b1=B>>8&255,b2=B>>16,f0=F&255,f1=F>>8&255,f2=F>>16; m+=o.g*w*h;
  for(int y=y0;y<y1;y++){ u32*p=fb+(Y+y)*fw+X; const u8*q=m+y*w; if(!o.g){ for(int x=x0;x<x1;x++) p[x]=0xff000000u|B; continue; }
    for(int x=x0;x<x1;x++){ u32 a=q[x]; a+=a>>7; u32 k=256-a; p[x]=0xff000000u|((b2*k+f2*a)>>8)<<16|((b1*k+f1*a)>>8)<<8|((b0*k+f0*a)>>8); } }
}
static void draw(int X,int Y,int cx0,int cy0,int cx1,int cy1,Out o){       // kreski szkicu na polu mapy: każda ćwiartka ma swój kształt
  int hx_=mcw/2,hy_=mch/2,F0=o.ink&255,F1=o.ink>>8&255,F2=o.ink>>16; for(int k=0;k<4;k++){ int s=o.q>>3*k&7; if(!s) continue; const u8*m=satlas+(((o.q>>14&1)*(SK_SHAPES-1)+s-1)*4+(o.q>>12&3))*mcw*mch;
    int x0=k&1?hx_:0,x1=k&1?mcw:hx_,y0=k&2?hy_:0,y1=k&2?mch:hy_; if(X+x0<cx0) x0=cx0-X; if(X+x1>cx1) x1=cx1-X; if(Y+y0<cy0) y0=cy0-Y; if(Y+y1>cy1) y1=cy1-Y;
    for(int y=y0;y<y1;y++){ u32*p=fb+(Y+y)*fw+X; for(int x=x0;x<x1;x++){ u32 a=m[y*mcw+x],c=p[x]; if(!a) continue; a+=a>>7; u32 r=256-a; p[x]=0xff000000u|(((c>>16&255)*r+F2*a)>>8)<<16|(((c>>8&255)*r+F1*a)>>8)<<8|(((c&255)*r+F0*a)>>8); } } } }
static void bar(int x0,int y0,int x1,int y1,u32 c){ if(x0<0)x0=0; if(y0<0)y0=0; if(x1>fw)x1=fw; if(y1>fh)y1=fh; for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++) fb[y*fw+x]=0xff000000u|c; }
static void edges(int X,int Y,Out o){ int l=(ch+9)/18; if(l<1) l=1; int x=X+cw,y=Y+ch;      // tak gruba, jak ramki kreślone w atlasie
  if(o.q&E_B&&o.g){ bar(X,y-l,x,y,o.ink); const u8*m=atlas+(o.g*ch+ch-l)*cw; for(int j=0;j<l;j++)for(int i=0;i<cw;i++) if(m[j*cw+i]>90) bar(X+i,y-l+j,X+i+1,y-l+j+1,o.fg); }     // w ostatnim wierszu ogonki liter idą po wierzchu
  else if(o.q&E_B) bar(X,y-l,x,y,o.ink);
  if(o.q&E_T) bar(X,Y,x,Y+l,o.ink); if(o.q&E_L) bar(X,Y,X+l,y,o.ink); if(o.q&E_R) bar(x-l,Y,x,y,o.ink); if(o.q&E_DOT) bar(X,Y,X+l,Y+l,o.ink); }
static int blit(void){
  // Mapa jest pod interfejsem. Gdy okno odsłania jej kawałek, malujemy ją całą; pola okna leżące na mapie malujemy znowu, gdy mapa pod nimi się zmieniła.
  if(pack(edge())!=rim) wipe();
  int n=0,md=help||riddle,all=0; for(int i=0;i<rows*cols&&!all;i++) all=scr[i].g==HOLE&&prev[i].g!=HOLE;
  int X1=mx0+mpw>fw?fw:mx0+mpw,Y1=my0+mph>fh?fh:my0+mph;
  if(phase) for(int r=0;r<mh;r++)for(int c=0;c<mw;c++){ int i=r*mw+c; Cell*k=&mscr[i]; Out o={pack(glared(md?sc(k->bg,.45f):k->bg)),k->g?pack(glared(md?sc(k->fg,.35f):k->fg)):0,k->q?pack(glared(md?sc(k->ink,.35f):k->ink)):0,k->g,k->q};
    if(!all&&o.bg==mprev[i].bg&&o.fg==mprev[i].fg&&o.g==mprev[i].g&&o.ink==mprev[i].ink&&o.q==mprev[i].q) continue; mprev[i]=o; n++; paint(mx0+mox+c*mcw,my0+moy+r*mch,mcw,mch,mx0,my0,X1,Y1,o,matlas); if(o.q) draw(mx0+mox+c*mcw,my0+moy+r*mch,mx0,my0,X1,Y1,o); }
  int under=n>0,c0=(mx0-ox)/cw,r0=(my0-oy)/ch,c1=c0+mpw/cw,r1=r0+mph/ch;      // prostokąt mapy w polach interfejsu
  for(int r=0;r<rows;r++)for(int c=0;c<cols;c++){ int i=r*cols+c; if(scr[i].g==HOLE){ prev[i].g=HOLE; continue; } Out o={pack(backed(scr[i].bg)),scr[i].g?pack(inked(scr[i].fg,scr[i].bg,cps[scr[i].g]>=0x2580&&cps[scr[i].g]<=0x258F,c,r)):0,scr[i].q?pack(inked(scr[i].ink,scr[i].bg,0,c,r)):0,scr[i].g,scr[i].q};
    if(!(under&&c>=c0&&c<c1&&r>=r0&&r<r1)&&o.bg==prev[i].bg&&o.fg==prev[i].fg&&o.g==prev[i].g&&o.ink==prev[i].ink&&o.q==prev[i].q) continue; prev[i]=o; n++; paint(ox+c*cw,oy+r*ch,cw,ch,0,0,fw,fh,o,atlas); if(o.q) edges(ox+c*cw,oy+r*ch,o); }
  return n;
}

// ───────── interfejs dla JS ─────────
EXPORT(fb_ptr) u32*fb_ptr(void){return fb;}
EXPORT(atlas_ptr) u8*atlas_ptr(int map){return map?matlas:atlas;}
EXPORT(sketch_ptr) u8*sketch_ptr(void){return satlas;}
EXPORT(fb_max) int fb_max(void){return FBMAX;}
EXPORT(charset) const char*charset(void){ if(!ncp){ const char*s=CHARSET; while(*s&&ncp<GLYPHS) cps[ncp++]=utf(&s); } return CHARSET; }
EXPORT(resize) void resize(int w,int h,int c,int r){ if(w<1||h<1||w>FBMAX/h) return; fw=w;fh=h;cw=ci(c,4,GW);ch=ci(r,8,GH);cols=ci(w/cw,MINC,MAXC);rows=ci(h/ch,MINR,MAXR);ox=ci((w-cols*cw)/2,0,w);oy=ci((h-rows*ch)/2,0,h); }
// Rozmiar pola mapy; interfejs zostaje bez zmian. Wołać po resize i po każdej zmianie powiększenia.
EXPORT(zoom) void zoom(int c,int r){
  int ccx=camx+mw/2,ccy=camy+mh/2; mcw=ci(c,4,MGW);mch=ci(r,6,MGH); int pX,pY,pW,pH; pane(&pX,&pY,&pW,&pH); mx0=ox+pX*cw;my0=oy+pY*ch;mpw=pW*cw;mph=pH*ch;
  mw=ci((mpw+mcw-1)/mcw,1,MMC);mh=ci((mph+mch-1)/mch,1,MMR); mw|=1;mh|=1; if(mw>MMC)mw-=2; if(mh>MMR)mh-=2; mox=(mpw-mw*mcw)/2;moy=(mph-mh*mch)/2;
  if(phase>1){ camx=ccx-mw/2;camy=ccy-mh/2; wipe(); rect(); return; }
  center();wipe();observe();
}
EXPORT(repaint) void repaint(void){ recolor(); wipe(); observe(); }
// Kursor i kliknięcia w pikselach bufora. click zwraca kod czynności (-1: nic).
EXPORT(hover) void hover(int x,int y){ hmx=x;hmy=y; if(x<0){hx=hy=-1;return;} hx=(x-ox)/cw;hy=(y-oy)/ch; if(mode==4&&!touchUI&&over(gx0,gy0,BAG_W*BCW,BAG_H*BCH)){ bag[sel].x=(hx-gx0)/BCW; clampHeld(); } }
EXPORT(over_map) int over_map(int x,int y){ return phase>0&&!help&&!riddle&&!logOpen&&!(bagOpen&&(y-oy)/ch>=shY)&&x>=mx0&&y>=my0&&x<mx0+mpw&&y<my0+mph; }
EXPORT(over_log) int over_log(int x,int y){ int c=(x-ox)/cw,q=(y-oy)/ch; return newsOpen||(phase>0&&!help&&!riddle&&c>=lgx-2&&c<lgx+lgw+2&&q>=lgy-1&&q<=lgy+lgh); }      // lista zmian przewija się kółkiem tak samo jak dziennik
// Przeciąganie mapy po wyprawie, w pikselach; reszta z dzielenia czeka na następny ruch.
EXPORT(drag) void drag(int dx,int dy){ static int ax,ay; if((phase<2&&!touchUI)||!phase||help||riddle) return; ax-=dx;ay-=dy; int c=ax/mcw,q=ay/mch; ax-=c*mcw;ay-=q*mch; if(c||q) pan(c,q); }
EXPORT(click) int click(int x,int y){ int c=(x-ox)/cw,r=(y-oy)/ch; for(int i=nbtn-1;i>=0;i--) if(c>=btn[i].x&&c<btn[i].x+btn[i].w&&r>=btn[i].y&&r<btn[i].y+btn[i].h){ int a=btn[i].a; if(a>=100) return 12; if(a>20&&a<=20+BAG_MAX&&(phase!=1||a-21>=nbag)) return -1; return a; } return -1; }
// Światło dla oka goni policzone. Poza oknem tylko gaśnie, więc wystarczy prostokąt, w którym coś jeszcze świeci (hot): plansza jest kilkanaście razy większa.
static int hotX0,hotY0,hotX1=W-1,hotY1=H-1;
static void smooth(float up,float dn){
  int x0=hotX0<vx0?hotX0:vx0,x1=hotX1>vx1?hotX1:vx1,y0=hotY0<vy0?hotY0:vy0,y1=hotY1>vy1?hotY1:vy1; hotX0=W; hotY0=H; hotX1=hotY1=-1;
  for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){ int i=AT(x,y); C3 g=(x>=vx0&&x<=vx1&&y>=vy0&&y<=vy1&&vis[i]&&phase<2)?L[i]:(C3){0,0,0}; float a=lum(g),b=lum(S[i]); if(a<=0&&b<1e-7f){ S[i]=(C3){0,0,0}; continue; }   // zero zamiast zdenormalizowanych resztek, na których procesor zwalnia
    S[i]=mix(S[i],g,a>b?up:dn); if(x<hotX0)hotX0=x; if(x>hotX1)hotX1=x; if(y<hotY0)hotY0=y; if(y>hotY1)hotY1=y; } }
EXPORT(frame) int frame(float dt){
  dt=cl(dt,0,.1f); now+=dt; step_=dt; ent=ent*1664525u+1013904223u; flash*=1-cl(dt*3.5f,0,1);
  for(int k=0;k<wisps;k++){ float q=cl(dt*9,0,1); wisp[k].x+=(wisp[k].cx+.5f-wisp[k].x)*q; wisp[k].y+=(wisp[k].cy+.5f-wisp[k].y)*q; wisp[k].eye+=(wisp[k].lv-wisp[k].eye)*q*.6f; }  // tylko płynne dojście do pola z ostatniej tury
  nightLvl+=(cl((adapt-5)/(ADAPT_T-5.f),0,1)*!blind-nightLvl)*cl(dt*4,0,1); blindLvl+=((blind?.4f+.6f*blind/BLIND_T:0)-blindLvl)*cl(dt*(blind?9:3),0,1);
  if(phase){ lights(); smooth(cl(dt*16,0,1),cl(dt*11,0,1)); drawMap(); }      // na ekranie początkowym jaskini nie widać
  shake=shake>0&&!calm?shake-dt/.9f:0; if(shake<0) shake=0;
  mood(dt); ui(); return blit();
}
// 0 oliwa 1 sztuk w plecaku 2 pieczęć 3 tury 4 spalone 5 faza (0 wstęp,1 gra,2 wygrana,3 porażka) 6 lampka 7 widoczność w rękach×1000 8 x 9 y 10 tryb wyboru 11 kolumny 12 wiersze
EXPORT(get) int get(int k){ switch(k){case 0:return fuel;case 1:return nbag;case 2:return hasSeal();case 3:return turns;case 4:return used;case 5:return phase;case 6:return lampOn;case 7:return(int)(see*1000);case 8:return px;case 9:return py;case 10:return mode;case 11:return cols;case 12:return rows;case 13:return help;case 14:return length_;case 15:return realLen;case 16:return crossing;case 17:return camx;case 18:return camy;case 19:return mw;case 20:return mh;case 21:return focus;case 22:return memOn;case 23:return burns;case 24:return air;case 25:return logUp;case 26:return lgn;case 27:{int g=graveNew;graveNew=0;return g;}case 28:return alarm_;case 29:return bodyAt;case 30:return nzone;case 31:return wick;case 32:{int g=lexNew;lexNew=0;return g;}case 33:return (int)lexAll;case 34:return nnote;case 35:return nchart;case 36:return arrows_;case 37:return bagOpen;case 38:return logOpen;case 42:return adapt;case 43:return blind;case 44:return hood;case 45:return paperT;case 46:return hand; case 39:{int g=trophNew; trophNew=0; return g;} case 40:return riddle; case 41:{int g=slotReq; slotReq=0; return g;} case 47:return (int)lex; case 48:return lexOn; case 49:return trophOpen; case 50:return beam; case 51:return face;case 52:return burnMax();case 53:return (int)(shake*1000);} return 0; }
EXPORT(tile) int tile(int x,int y){ if(!IN(x,y)) return 0; int i=AT(x,y); return T[i]|O[i]<<4|G[i]<<8|(burn[i]?1<<16:0)|vis[i]<<17|onfire[i]<<18; }
EXPORT(light_at) float light_at(int x,int y){ return IN(x,y)?lum(L[AT(x,y)]):0; }
EXPORT(wisp_lv) float wisp_lv(int k){return wisp[k].lv;}
EXPORT(bag_at) int bag_at(int e){ return e<nbag?bag[e].k|bag[e].x<<5|bag[e].y<<9|bag[e].rot<<13:0; }
#ifdef TEST
EXPORT(t_look) const char*t_look(int i){ return look(i%W,i/W); }
EXPORT(t_mcell) int t_mcell(int i,int k){ int x=VX(i%W,i/W)-camx,y=VY(i%W,i/W)-camy; if(x<0||y<0||x>=mw||y>=mh) return -1; Cell*c=&mscr[y*mw+x]; return k==0?(int)pack(c->bg):k==1?(int)pack(c->fg):cps[c->g]; }      // barwa tła i znaku, znak
EXPORT(t_rock) int t_rock(int r,int l,int ch){ static C3*const Z[]={&LT_LAMP,&LT_SHROOM,&LT_CRYSTAL,&LT_WISP,&LT_DAY}; C3 c=mul(RKB[r],lit_(*Z[l])); return (int)(1e5f*(ch==0?c.r:ch==1?c.g:c.b)); }
static u32 fbSum(void){ u32 h=2166136261u; for(int i=0;i<fw*fh;i++) h=(h^fb[i])*16777619u; return h; }
EXPORT(t_clean) int t_clean(void){ u32 a=fbSum(); wipe(); blit(); return a==fbSum(); }      // czy oszczędne malowanie dało to samo, co malowanie od zera
EXPORT(t_set) void t_set(int k,int v){ if(k==0)fuel=v; if(k==10) wick=v; if(k==11){ trait=v; observe(); } if(k==12){ spin=v&3; center(); observe(); } if(k==1){px=v%W;py=v/W;dirty=1;observe();} if(k==2) stow(v,v==I_SHROOM?SHROOM_TURNS:v==I_TORCH?TORCH_TURNS:0); if(k==3){setLamp(v);observe();} if(k==8) adapt=v; if(k==9) paperT=v; if(k==4) nbag=hand=mode=0; if(k==6) burns=v; if(k==7) O[AT(px,py)]=v; if(k==5) G[AT(px,py)]=v; }
EXPORT(t_scr) int t_scr(int k){ return k==0?fw:k==1?fh:k==2?cols:rows; }
EXPORT(t_zone) int*t_zone(void){ return zoneT; }
EXPORT(t_mood) int t_mood(int k){ float v=k==0?lum(mood_.f):k==1?mood_.g:k==2?mood_.e:k==3?mood_.f.r:k==4?mood_.f.g:k==5?mood_.f.b:lum(mood_.b); return (int)(v*1000); }    // światło na interfejsie
EXPORT(t_px) int t_px(int x,int y){ return (int)(fb[y*fw+x]&0xffffff); }
EXPORT(t_edge) int t_edge(int x,int y){ return scr[y*cols+x].q; }      // brzegi przycisków w kratce ekranu
EXPORT(t_ch) int t_ch(int x,int y){ int g=scr[y*cols+x].g; return g<ncp?cps[g]:0; }   // co stoi w kratce ekranu
EXPORT(t_hit) int t_hit(int x,int y){ int c=(x-ox)/cw,r=(y-oy)/ch; for(int i=nbtn-1;i>=0;i--) if(c>=btn[i].x&&c<btn[i].x+btn[i].w&&r>=btn[i].y&&r<btn[i].y+btn[i].h) return btn[i].a; return -1; }
EXPORT(t_xy) int t_xy(int i){ return (mx0+mox+(VX(i%W,i/W)-camx)*mcw+mcw/2)<<16|(my0+moy+(VY(i%W,i/W)-camy)*mch+mch/2); }
EXPORT(t_sketch) int t_sketch(int i){ int x=VX(i%W,i/W)-camx,y=VY(i%W,i/W)-camy; if(x<0||y<0||x>=mw||y>=mh) return -1; Cell*k=&mscr[y*mw+x]; if(k->ink.r+k->ink.g+k->ink.b<=0) return -1; return k->q|k->g<<16|(k->bg.r==VOID.r&&k->bg.g==VOID.g&&k->bg.b==VOID.b)<<24; }   // pole narysowane jako szkic: kreski, znak, czy tło jest puste
EXPORT(t_burn) void t_burn(int i,int v){ burn[i]=v; }
EXPORT(t_cover) int t_cover(int e){ return cover(e,taken(mode==4?sel:-1)); }
EXPORT(t_named) const char*t_named(int e){ const char*u; int s; return bagName(e,taken(-1),&s,&u); }
EXPORT(t_gen) int t_gen(u32 s,int len){ return generate(s,len); }
EXPORT(t_ptr) void*t_ptr(int k){ return k==0?(void*)T:k==1?(void*)O:k==2?(void*)G:k==3?(void*)own:k==4?(void*)mark:k==6?(void*)odd:k==7?(void*)L:k==8?(void*)crack:k==9?(void*)sketch:k==10?(void*)glife:k==11?(void*)mica:k==40?(void*)lith:k==41?(void*)plant:k==12?(void*)glint:k==13?(void*)shown:k==14?(void*)known:k==15?(void*)told:k==16?(void*)mem:k==17?(void*)sure:k==18?(void*)life:k==19?(void*)gas:k==20?(void*)vis:k==21?(void*)wasT:k==22?(void*)burn:(void*)route; }
EXPORT(t_dir) int t_dir(int d){ return (d-spin)&3; }       // klawisz, który daje krok na planszy w stronę d
EXPORT(t_trait) int t_trait(int k){ return k==0?trait:k==1?spin:k==2?heavyOk:k==3?nIgla():shOf(I_SEAL); }
EXPORT(t_n) int t_n(int k){ return k==0?nroute:k==1?nk:k==2?nn:k==3?nins:wisps; }
EXPORT(t_cell) int t_cell(int x,int y){ return cellAt(x,y); }
EXPORT(t_grid) int t_grid(int k){ int w=ci((cols-2)/BAG_W,4,6); return k==0?ox+gx0*cw:k==1?oy+gy0*ch:k==2?w*cw:3*ch; }
EXPORT(t_note) const char*t_note(int id){ return paper[id].s; }
EXPORT(t_ins) const char*t_ins(int id){ return ins[id].n?insText(id,1):""; }
EXPORT(t_cold) int t_cold(int id){ return ins[id].cold; }
EXPORT(t_insat) int t_insat(int id){ return ins[id].at; }
EXPORT(t_claim) int t_claim(int id){ return paper[id].ck<<16|paper[id].cn<<8|paper[id].ca; }
EXPORT(t_crew) int t_crew(int r){ return crew[r].at; }
EXPORT(t_tale) int t_tale(int k){ return k==0?tale.gone:k==1?tale.fell:k==2?tale.why:k==9?tale.aim:tale.place[k-3]; }
EXPORT(t_lie) int t_lie(void){ return lieId; }
EXPORT(t_ent) int t_ent(void){ return entId; }
EXPORT(t_kind) int t_kind(int id){ return paper[id].kind; }
// zagadka dla dowolnego układu fabuły, bez jaskini: c = zawrócił | sprawca<<2 | kłamca<<4 | miejsca<<6 | ślad na stemplu<<12; zwraca liczbę prób
EXPORT(t_make) int t_make(int c,int seed){ tale.gone=c&3; tale.fell=c>>2&3; tale.liar=c>>4&3; for(int r=0,k=0;r<4;r++) tale.place[r]=r==tale.gone?3:c>>(6+2*k++)&3; splintAt=c>>12&1?0:-1; rs=seed; return makePuzzle(); }
EXPORT(t_clue) int t_clue(int k){ return k<0?nclue:clue[k].q<<16|clue[k].n<<8|clue[k].a|(k==clueLie)<<24; }
// barwy w świetle lampki, do legendy w instrukcji: k<100 teren, od 100 skały; t_mix: dwie barwy z palety; f: znak czy tło
static u32 lampLit(C3 c,int f){ return pack(add(VOID,mul(c,sc(lit_(LT_LAMP),f?2.2f:1.f)))); }
EXPORT(t_col) u32 t_col(int k,int f){ return lampLit(k>=100?f?RKF[k-100]:RKB[k-100]:f?FG[k]:BG[k],f); }
EXPORT(t_mix) u32 t_mix(int a,int b,int k,int f){ return lampLit(mix(P[a],P[b],k*.01f),f); }
EXPORT(t_read) void t_read(int id){ readNote(id); }
EXPORT(t_hand) int t_hand(int id){ return paper[id].hand-1; }
EXPORT(t_liar) int t_liar(int r){ return r<0?tale.liar:tale.late[r]; }
EXPORT(t_geo) int t_geo(int k){ return k==0?crew[3].at:k==1?geoPick:k==2?needle:k==4?splintAt:north; }
EXPORT(t_trace) const char*t_trace(void){ return splintDesc(); }
EXPORT(t_ans) void t_ans(int r,int v){ ans[r]=v; }
EXPORT(t_log) const char*t_log(int n){ return n<lgn?lg[(lgn-1-n)%LOGN].s:""; }
EXPORT(t_wisp) int t_wisp(int k){ return k==0?guide:k==1?(guide<0?-1:AT(wisp[guide].cx,wisp[guide].cy)):k==2?guideTo:guide>=0&&guideMet; }
EXPORT(t_part) void*t_part(int k){ return k<NPART?PART[k].p:0; }
EXPORT(t_partn) int t_partn(int k){ return k<NPART?PART[k].n:0; }
EXPORT(t_name) const char*t_name(int r){ return nameOf(r); }
EXPORT(t_body) const char*t_body(int r){ return bodyDesc(r); }
#endif
