// KAGANEK — zapis wyprawy w kilkuset znakach: do wznowienia po przerwie i do przekazania linkiem (włączane do core.c).
//
// Jaskinię odtwarza ziarno, więc zapis trzyma tylko różnice między stanem gry a stanem z chwili wejścia (first[]),
// ściśnięte koderem arytmetycznym. Skrót stanu z wejścia (firstSum) mówi, czy ta budowa gry daje tę samą jaskinię:
// zapis z innej wersji otworzy się wtedy i tylko wtedy, gdy generator i układ pól się nie zmieniły.
// Nowa zmienna, która zmienia się w trakcie wyprawy, musi trafić do PART albo GRID; pilnuje tego save-test.mjs.

static const struct {void*p;int n;} PART[]={
  #define V(x) {&x,sizeof x}
  V(rs),V(px),V(py),V(turns),V(used),V(lampOn),V(fuel),V(hideMem),V(fuelStage),V(burns),V(air),V(felt),V(mode),V(hand),V(sel),V(nbag),V(bag),V(bag0),
  V(hood),V(beam),V(face),V(paperT),V(adapt),V(blind),V(wick),V(wickN),V(artShift),V(zoneT),V(alarm_),V(wisp),V(guide),V(guideMet),V(guideGo),V(guideTo),V(gapSeen),V(whiff),V(splintRead),
  V(bodyN),V(bodyRead),V(crew),V(geoPick),V(needle),V(lastRead),V(accused),V(heard),V(ans),V(lex),V(seen),V(hall),V(paper),V(chartOn),V(anySketch)
  #undef V
};
// Plansze. mem jest pierwsza: mówi koderowi, gdzie gracz był, a poza tymi miejscami rzadko coś się zmienia.
static const struct {void*p;int sz;} GRID[]={{mem,1},{sure,1},{odd,1},{known,1},{told,1},{T,1},{O,1},{G,1},{burn,1},{onfire,1},{crack,1},{gas,1},{mark,1},{mica,1},{wasT,1},{wasG,1},{sketch,1},{life,2},{glife,2}};
#define NPART (int)(sizeof PART/sizeof*PART)
#define NGRID (int)(sizeof GRID/sizeof*GRID)
static u8 first[21*N+(1<<16)]; static u32 firstSum;     // stan z chwili wejścia; poprzednik i znane znaki, od których zależy jaskinia
static void blank(void){ for(int f=0;f<NPART;f++) __builtin_memset(PART[f].p,0,PART[f].n); }      // resztki poprzedniej wyprawy nie mogą zmieniać skrótu
static u32 fnv(u32 h,const u8*p,int n){ for(int i=0;i<n;i++) h=(h^p[i])*16777619u; return h; }
_Static_assert(sizeof paper+sizeof hall+sizeof seen+4096<1<<16,"first[] za małe");
static void snapshot(void){                    // woła begin(), zanim gracz cokolwiek zobaczy
  u8*b=first; for(int f=0;f<NPART;f++){ __builtin_memcpy(b,PART[f].p,PART[f].n); b+=PART[f].n; } for(int f=0;f<NGRID;f++){ __builtin_memcpy(b,GRID[f].p,GRID[f].sz*N); b+=GRID[f].sz*N; }
  const u32*w=(const u32*)first; u32 h=2166136261u; for(int i=0;i<(int)(b-first)/4;i++) h=(h^w[i])*16777619u; firstSum=h; }

// ── koder: prawdopodobieństwo każdego bitu uczy się w trakcie, więc puste miejsca prawie nic nie kosztują ──
#define SAVE_MAX (1<<17)
static u8 sbuf[SAVE_MAX+16]; static char stext[SAVE_MAX*4/3+32]; static int sn,spos,sio;     // sio: 0 zapis, 1 odczyt, 2 tylko nauka
static unsigned long long slow; static u32 srng,scode; static int scache,srun;
static void sout(int v){ if(sn<SAVE_MAX) sbuf[sn++]=v; }
static void sshift(void){ if((u32)slow<0xFF000000u||slow>>32){ int c=(int)(slow>>32); if(scache>=0) sout(scache+c); while(srun){ sout(255+c); srun--; } scache=(slow>>24)&255; } else srun++; slow=(u32)slow<<8; }
static int bit(u16*p,int v){                   // p: szansa na zero w 1/4096
  if(sio<2){ u32 m=(srng>>12)*(*p); if(sio){ v=scode>=m; if(v){ scode-=m; srng-=m; } else srng=m; } else if(v){ slow+=m; srng-=m; } else srng=m;
    while(srng<1u<<24){ srng<<=8; if(sio) scode=scode<<8|(spos<sn?sbuf[spos++]:0); else sshift(); } }
  if(v) *p-=*p>>4; else *p+=(4096-*p)>>4; return v; }
static int byte_(u16*t,int v){ int n=1; for(int i=7;i>=0;i--) n=n<<1|bit(t+n,v>>i&1); return n&255; }
static struct {u16 dirty[2],nz[2][4],val[4][256],row[NGRID*2][3],cell[NGRID*2][32],gval[NGRID*2][256],num[4][256],tone[8],txt[2048][256];} M;
static int number(int v){ u32 r=0; for(int k=0;k<4;k++) r|=(u32)byte_(M.num[k],(u32)v>>8*k&255)<<8*k; return (int)r; }

static void part(u8*p,const u8*b,int n){       // zmienna po zmiennej, kawałkami po 32 bajty
  for(int i=0;i<n;i+=32){ int e=i+32<n?i+32:n,d=0; for(int k=i;k<e;k++) d|=p[k]!=b[k]; d=bit(M.dirty,d); int l=0;
    for(int k=i;k<e;k++){ int v=p[k]^b[k]; if(!d) v=0; else { int z=bit(&M.nz[l][k&3],v!=0); v=z?byte_(M.val[k&3],v):0; l=z; } if(sio) p[k]=b[k]^v; } } }
static void plane(int f,u8*p,const u8*b,int st){   // plansza: o polu mówią sąsiedzi z lewej i z góry oraz to, czy gracz je widział
  static u8 z[2][W+2]; for(int x=0;x<W+2;x++) z[0][x]=z[1][x]=0; int was=0;
  for(int y=0;y<H;y++){ u8*up=z[y&1],*me=z[~y&1]; int d=0; for(int x=0;x<W;x++){ int i=AT(x,y); d|=p[i*st]!=b[i*st]; }
    d=bit(&M.row[f][was],d); was=d; for(int x=0;x<W;x++){ int i=AT(x,y),v=p[i*st]^b[i*st],s=0;
      if(d){ s=bit(&M.cell[f][me[x]|up[x+1]<<1|up[x+2]<<2|(f&&mem[i])<<3|(f&&mem[i]&&(x+1<W&&mem[i+1])&&(y+1<H&&mem[i+W]))<<4],v!=0); v=s?byte_(M.gval[f],v):0; } else v=0;
      me[x+1]=s; if(sio) p[i*st]=b[i*st]^v; } } }
static void words(char*s,int max){             // tekst: o literze mówią dwie poprzednie
  int a=0,b=0,n=0; for(;;){ int c=byte_(M.txt[(a*7^b*163)&2047],(u8)s[n]); if(sio==1) s[n]=n<max-1?c:0; if(!c) return; b=a; a=c; if(n<max-1) n++; } }

static void settleWisps(void){ for(int k=0;k<wisps;k++){ wisp[k].x=wisp[k].cx+.5f; wisp[k].y=wisp[k].cy+.5f; wisp[k].eye=wisp[k].lv; } }      // płynne dojście ognika do pola to tylko obraz
#define KEEP 60                                // tyle ostatnich wpisów dziennika przechodzi do zapisu
static void body(int keep){                    // jedna droga dla zapisu i odczytu, żeby nie mogły się rozejść
  const u8*b=first; for(int f=0;f<NPART;f++){ part(PART[f].p,b,PART[f].n); b+=PART[f].n; }
  static u8 was[N]; int g=0;
  for(int f=0;f<NGRID;f++){ u8*p=GRID[f].p;
    if(p==sketch){                             // zarys z map wynika z tego, które mapy obejrzano
      __builtin_memcpy(was,sketch,N); int a=anySketch; for(int i=0;i<N;i++) sketch[i]=0; for(int k=1;k<=nchart;k++) if(chartOn[k]) drawChart(k); anySketch=a;
      static u8 drawn[N]; __builtin_memcpy(drawn,sketch,N); __builtin_memcpy(sketch,was,N); plane(g++,sketch,drawn,1); }
    else if(p==odd&&!sio){ for(int i=0;i<N;i++) was[i]=mem[i]&&!sure[i]&&odd[i]; plane(g++,was,b,1); }     // „?” liczy się tylko tam, gdzie pola jeszcze nie rozpoznano
    else for(int k=0;k<GRID[f].sz;k++) plane(g++,p+k,b+k,GRID[f].sz);
    b+=GRID[f].sz*N; }
  int io=sio; sio=2; for(int i=1;i<=nnote;i++) words(paper[i].s,sizeof paper[i].s); sio=io;     // kartki zna i zapis, i odczyt: uczą koder języka gry, a przeczytane i tak stoją w dzienniku
  int n=number(lgn<keep?lgn:keep); n=ci(n,0,KEEP); if(sio) lgn=n;
  for(int k=0;k<n;k++){ int e=(lgn-n+k)%LOGN; int t=lg[e].tone; t=bit(&M.tone[1],t>>1&1); t=t<<1|bit(&M.tone[2+t],lg[e].tone&1); words(lg[e].s,sizeof lg[e].s); if(sio){ lg[e].tone=t; lg[e].turn=turns; lg[e].at=-99; } } }
static void headWords(int*len,int*rem,u32*lx,int*gr){
  words(seedS,sizeof seedS); *len=number(*len); *rem=number(*rem); *lx=number((int)*lx); gr[0]=number(gr[0]); if(gr[0]==7) for(int k=1;k<12;k++) gr[k]=number(gr[k]); }
static void fresh(void){ u16*m=(u16*)&M; for(u32 i=0;i<sizeof M/2;i++) m[i]=2048; slow=0; srng=~0u; scache=-1; srun=0; scode=0; spos=0; }

static const char B64[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
EXPORT(save_ptr) char*save_ptr(void){ return stext; }
EXPORT(save_max) int save_max(void){ return sizeof stext-1; }
EXPORT(save) int save(int keep){                // zapis w stext; zwraca długość. Stanu gry nie rusza.
  fresh(); sio=0; sn=0; headWords(&length_,&remember0,&lex0,first0); int s=(int)firstSum; s=number(s); static u8 w[sizeof wisp]; __builtin_memcpy(w,wisp,sizeof w); settleWisps(); body(ci(keep,0,KEEP)); __builtin_memcpy(wisp,w,sizeof w); for(int k=0;k<5;k++) sshift();
  if(sn>=SAVE_MAX) return 0; u32 h=fnv(2166136261u,sbuf,sn); sbuf[sn++]=h; sbuf[sn++]=h>>8; sbuf[sn++]=h>>16;
  int t=0; for(int i=0;i<sn;i+=3){ u32 v=sbuf[i]<<16|(i+1<sn?sbuf[i+1]:0)<<8|(i+2<sn?sbuf[i+2]:0); for(int k=0;k<4&&k<=sn-i;k++) stext[t++]=B64[v>>(18-6*k)&63]; } stext[t]=0; return t; }
EXPORT(load) int load(void){                    // czyta stext: 0 dobrze, 1 zapis uszkodzony albo niepełny, 2 zapis z innej wersji gry
  sn=0; u32 v=0; int q=0; for(const char*s=stext;*s;s++){ int d=0; while(d<64&&B64[d]!=*s) d++; if(d==64) return 1; v=v<<6|d; q+=6; if(q>=8){ q-=8; if(sn>=SAVE_MAX) return 1; sbuf[sn++]=v>>q; } }
  if(sn<16||q>=6||(v&((1u<<q)-1))) return 1; sn-=3; u32 h=fnv(2166136261u,sbuf,sn); if(sbuf[sn]!=(h&255)||sbuf[sn+1]!=(h>>8&255)||sbuf[sn+2]!=(h>>16&255)) return 1;
  fresh(); sio=1; for(int k=0;k<4;k++) scode=scode<<8|sbuf[spos++];
  char seed0[16]; __builtin_memcpy(seed0,seedS,16); int len0=length_,rem=0,g[12]={0},own[12]; u32 lx=0; headWords(&length_,&rem,&lx,g); int sum=number(0);
  int m0=memOn,s0=lexOn; u32 all=lexAll; __builtin_memcpy(own,grave,sizeof own); __builtin_memcpy(grave,g,sizeof g); memOn=rem; lexOn=1; lexAll=lx;    // jaskinia ma powstać z tego, z czego powstała u zapisującego…
  begin(1); __builtin_memcpy(grave,own,sizeof own); memOn=m0; lexOn=s0; lexAll=all;                                  // …ale ustawienia, znaki i poprzednik tego urządzenia zostają
  if(sum!=(int)firstSum){ __builtin_memcpy(seedS,seed0,16); length_=len0; begin(0); return 2; }
  body(0); settleWisps();
  if(mode==4) arrange(11); camx=px-mw/2; camy=py-mh/2; dirty=1; observe(); return 0; }
