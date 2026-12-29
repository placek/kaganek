// KAGANEK — rodzaje skał i rośliny: barwa, faktura i nazwa (włączane do core.c).
// Wszystko wynika ze skrótu ziarna i położenia, poza strumieniem losowym generatora: nie zmienia jaskini ani zapisów, a w grze służy tylko oku.
// Skały leżą warstwami, a każda jaskinia ma ich cztery. Porosty rosną na tej skale, którą lubią: jedne na wapiennej, inne na kwaśnej.
// Tajne przejście jest z tej samej skały co ściana wokół i niczym się nie wyróżnia.
#define NROCK 8
static const struct {const char*nom; u16 g[4]; u8 lime;} RK[NROCK]={          // g: znaki, z których składa się ściana; żaden nie znaczy na mapie nic innego
  {"wapień",{'#','#','#','#'},1},{"piaskowiec",{0x2592,0x2591,0x2592,0x2592},0},{"łupek",{0x2550,0x2550,0x2500,0x2550},0},{"bazalt",{0x2551,0x2503,0x2551,0x2016},0},
  {"zlepieniec, pełen otoczaków",{0x2059,0x2237,0x2058,0x2059},0},{"gips, kruchy i włóknisty",{0x2572,0x2572,0x2573,0x2572},1},{"żyłkowany marmur",{0x2240,0x2307,0x222B,0x2240},1},{"łuskowaty serpentynit",{0x259A,0x259E,0x259A,0x259E},0}};
#define NLICH 7
#define NVINE 6
#define NROOT 7
static const struct {const char*nom; u16 g[3]; u8 lime;} LICH[NLICH]={
  {"złotorost ścienny",{'"',':','.'},1},{"jaskrawiec",{0x2056,':','.'},1},{"liszajec",{':','.','.'},2},
  {"wzorzec geograficzny",{0x2235,':','.'},0},{"kruszownica szorstka",{0x201E,'"','.'},0},{"chrobotek strzępiasty",{0x02BC,'"',':'},0},{"płucnica islandzka",{0x201C,'"','.'},0}};
static const struct {const char*nom; u16 g[2];} VINE[NVINE]={
  {"bluszcz pospolity",{0xA7,0xA7}},{"powojnik pnący",{0x283,0xA7}},{"wiciokrzew pomorski",{0x226C,0xA7}},{"chmiel zwyczajny",{0xA7,0x283}},{"przestęp dwupienny",{'}','{'}},{"psianka słodkogórz",{0x283,0x283}}},
  ROOT[NROOT]={{"jesionu wyniosłego",{'%',0x3BE}},{"buka zwyczajnego",{'%','%'}},{"olszy czarnej",{0xA5,'%'}},{"dębu szypułkowego",{0x3BE,'%'}},{"świerka pospolitego",{0x3BE,0x3BE}},{"cisa pospolitego",{0x3BE,0xA5}},{"sosny zwyczajnej",{'%',0xA5}}};
enum {K_LICH=1,K_VINE=16,K_ROOT=32};
static u8 lith[N],plant[N];                        // rodzaj skały; roślina, która tu rosła: K_* + numer (0: nic)
static C3 RKB[NROCK],RKF[NROCK],LIC[NLICH],VIC[NVINE],ROC[NROOT];
// Barwy przy białym świetle, jak wszystko inne zmieszane z palety. Skały mają zbliżoną jasność, żeby ściana zawsze odcinała się od dna.
static void recolorTerrain(void){
  C3 b=P[B3],red=mix(P[RED],P[ORANGE],.45f),c[NROCK]={mix(b,P[B5],.25f),mix(b,red,.33f),mix(b,sat(P[BLUE],1.8f),.40f),mix(b,P[B1],.5f),mix(b,P[BROWN],.30f),mix(b,P[B7],.45f),mix(b,sat(P[PURPLE],1.3f),.45f),mix(b,sat(P[GREEN],1.2f),.38f)};
  static const float LV[NROCK]={1.05f,1.f,.95f,.72f,1.f,1.35f,1.15f,.95f};
  for(int r=0;r<NROCK;r++){ RKB[r]=sc(c[r],lum(b)*LV[r]/(lum(c[r])+1e-4f)); RKF[r]=mix(RKB[r],mix(P[B4],norm(c[r]),.35f),r==1||r==7?.38f:.7f); }
  C3 l[NLICH]={mix(P[YELLOW],P[B4],.4f),mix(mix(P[ORANGE],P[YELLOW],.45f),P[B4],.5f),mix(P[AQUA],P[B6],.35f),mix(P[GREEN],P[YELLOW],.3f),mix(P[B4],P[B3],.45f),mix(P[AQUA],P[B4],.6f),mix(P[BROWN],P[B4],.45f)};
  C3 v[NVINE]={mix(P[GREEN],P[AQUA],.45f),mix(P[B5],P[GREEN],.25f),mix(mix(P[BROWN],P[GREEN],.3f),P[B5],.55f),mix(P[YELLOW],P[GREEN],.55f),mix(P[AQUA],P[B6],.3f),mix(P[PURPLE],P[GREEN],.4f)};
  C3 o[NROOT]={mix(P[B6],P[YELLOW],.25f),mix(P[B4],P[BROWN],.2f),mix(mix(P[ORANGE],P[RED],.2f),P[B4],.35f),mix(P[BROWN],P[B3],.45f),mix(P[BROWN],P[B4],.35f),mix(mix(P[RED],P[BROWN],.6f),P[B4],.4f),mix(mix(P[YELLOW],P[BROWN],.5f),P[B4],.25f)};
  for(int k=0;k<NLICH;k++) LIC[k]=l[k]; for(int k=0;k<NVINE;k++) VIC[k]=v[k]; for(int k=0;k<NROOT;k++) ROC[k]=o[k]; }
static void layTerrain(void){                      // raz na wyprawę, zanim gracz cokolwiek zmieni
  int o[NROCK]; for(int r=0;r<NROCK;r++) o[r]=r; for(int r=NROCK-1;r>0;r--){ int j=hash(seedHash,length_,300+r)%(r+1),t=o[r]; o[r]=o[j]; o[j]=t; }
  float tilt=hf(seedHash,length_,310)*2-1,dx=tilt*.6f,dy=1-.45f*ab(tilt); u32 s1=hash(seedHash,length_,311),s2=hash(seedHash,length_,312);
  for(int i=0;i<N;i++){ int x=i%W,y=i/W; float v=(x*.6f*dx+y*dy)/11.f+40+2.6f*vn2(x*.03f+3,y*.05f+3,s1)+.5f*vn2(x*.16f+3,y*.25f+3,s2); lith[i]=o[(int)v&3]; plant[i]=0; }
  static int q[N]; for(int i=0;i<N;i++){ int t=T[i]; if(plant[i]||(t!=GRASS&&t!=TALL&&t!=THICKET)) continue;       // jedna kępa to jeden gatunek
    u32 h=hash(seedHash,i,313); int k; if(t==TALL) k=K_VINE+h%NVINE; else if(t==THICKET) k=K_ROOT+h%NROOT; else { int m=h%NLICH; while(LICH[m].lime!=2&&LICH[m].lime!=RK[lith[i]].lime) m=(m+1)%NLICH; k=K_LICH+m; }
    int a=0,n=0; q[n++]=i; plant[i]=k; while(a<n){ int c=q[a++]; for(int d=0;d<8;d++){ int j=c+N8[d]; if(j>=0&&j<N&&T[j]==t&&!plant[j]){ plant[j]=k; q[n++]=j; } } } } }
// Światło odbite: barwa rzeczy razy barwa światła, kanał po kanale. Płomień prawie nie ma błękitu, grzyb czerwieni, a kryształ zieleni; wykładnik oddaje,
// że w prawdziwym widmie braki są głębsze niż w trzech kanałach. Dlatego dwie skały odległe barwą w lampce mogą być nie do odróżnienia przy grzybie.
static C3 lit_(C3 s){ float m=mx3(s)+1e-6f; return (C3){s.r*sq(s.r/m),s.g*sq(s.g/m),s.b*sq(s.b/m)}; }
static const char*terrain(int i,int sharp){        // nazwa pola; sharp: widać dość dobrze, żeby rozpoznać gatunek
  static char b[120]; int t=T[i],p=plant[i],k; if(!sharp) return TD[t];
  if(ROCK(t)){ k=cat(b,0,"skała, "); cat(b,k,RK[lith[i]].nom); return b; } if(!p) return TD[t];
  if(t==GRASS){ int v=p>=K_VINE&&p<K_ROOT; k=cat(b,0,v?"suche resztki, ":"suche porosty, "); cat(b,k,v?VINE[p-K_VINE].nom:p<K_VINE?LICH[p-K_LICH].nom:"korzenie"); return b; }
  if(t==TALL&&p>=K_VINE&&p<K_ROOT){ k=cat(b,0,"suche pnącza, "); k=cat(b,k,VINE[p-K_VINE].nom); cat(b,k,"; zasłaniają widok"); return b; }
  if(t==THICKET&&p>=K_ROOT){ k=cat(b,0,"suche korzenie "); cat(b,k,ROOT[p-K_ROOT].nom); return b; }
  return TD[t]; }
