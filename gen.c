// KAGANEK — generator jaskiń (włączany do core.c).
// Ziarno i długość wyznaczają jaskinię jednoznacznie. Kolejność:
//   1. zgrubna krata pól, a na niej trasa główna bez samoprzecięć: wejście → komnata z Artefaktem,
//   2. ślepe odnogi, bywa że długie; żadna nie łączy się z trasą główną w drugim miejscu,
//   3. rzeźbienie komnat (dzikie, ze strukturą, z Artefaktem) i kręte korytarze między nimi,
//   4. woda, przeprawa, korzenie, porosty i pnącza, napisy, przedmioty,
//   5. sprawdzian: Artefakt osiągalny, długość bliska zamówionej; jeśli nie — następna próba (też wyznaczona ziarnem).
#define KX 18                 // rozmiar pola zgrubnej kraty
#define KY 14
#define GX 15
#define GY 15
#define KMAX 110
enum {R_WILD,R_MADE,R_GOAL,R_START};
typedef struct {short gx,gy,cx,cy,up,m; u8 kind,main,hw,hh,ok;} Node;   // m: numer węzła trasy głównej (dla odnogi: ten, z którego wyrasta)
static Node nd[GX*GY]; static int nn,nk;             // nk: indeks komnaty z Artefaktem
static short grid[GY][GX];
static u16 own[N];                                   // do kogo należy wyrzeźbione pole
static int dist[N],que[N],prv[N],route[N],nroute,realLen,crossing;
#define OWN_BRANCH 10000

static int ri(int a,int b){ return a+(int)(rnd()%(u32)(b-a+1)); }
static int yes(float p){ return rf()<p; }
static int freeC(int i){ return !ROCK(T[i])&&T[i]!=THICKET; }
static int bare(int i){ return (T[i]==FLOOR||T[i]==PAVE||T[i]==RUBBLE||T[i]==GRASS||T[i]==TALL)&&!G[i]&&!O[i]&&!gas[i]; }
static const int N4[4]={-W,1,W,-1}, N8[8]={-W,-W+1,1,W+1,W,W-1,-1,-W-1};   // N8 dookoła, od północy

// Zgodność właścicieli: komnata m ma kod 2m, korytarz m→m+1 kod 2m+1. Odnogi stykają się tylko ze swoją komnatą i ze sobą.
// Dzięki temu do Artefaktu prowadzi jedna droga, a pętle powstają najwyżej w obrębie jednej ślepej odnogi.
static int compat(int a,int b){
  if(a>b){int t=a;a=b;b=t;} a--;b--; if(b<OWN_BRANCH) return b-a<=1; if(a>=OWN_BRANCH) return a==b; return a==2*(b-OWN_BRANCH); }
static int mayCarve(int i,int o){ int x=i%W,y=i/W; if(x<4||y<4||x>=W-4||y>=H-4) return 0; if(own[i]&&!compat(own[i],o)) return 0;
  for(int k=0;k<8;k++) if(own[i+N8[k]]&&!compat(own[i+N8[k]],o)) return 0; return 1; }
static int carve(int i,int o,int t){ if(!mayCarve(i,o)) return 0; if(T[i]==WALL) T[i]=t; if(!own[i]) own[i]=o; return 1; }

// ── krata: trasa główna i odnogi ──
static int budget;
static int walkK(int x,int y,int g,int left,int gx0,int gy0){
  grid[y][x]=nn; nd[nn]=(Node){.gx=x,.gy=y,.up=nn-1,.m=nn,.main=1}; nn++; if(!left) return 1;
  int d[4]={0,1,2,3}; for(int i=3;i>0;i--){int j=rnd()%(i+1),t=d[i];d[i]=d[j];d[j]=t;}
  static const int DX[4]={0,1,0,-1},DY[4]={-1,0,1,0};
  for(int k=0;k<4;k++){ int a=x+DX[d[k]],b=y+DY[d[k]]; if(a<gx0||b<gy0||a>=gx0+g||b>=gy0+g||a>=GX||b>=GY||grid[b][a]>=0) continue; if(--budget<0) break; if(walkK(a,b,g,left-1,gx0,gy0)) return 1; }
  nn--; grid[y][x]=-1; return 0;
}
static int layout(int K){
  int g=2; while(g*g<K*2.2f+3) g++; g=ci(g,2,GX);
  for(int t=0;t<40;t++){ nn=0; for(int y=0;y<GY;y++)for(int x=0;x<GX;x++) grid[y][x]=-1; budget=6000; int gx0=ri(0,GX-g),gy0=ri(0,GY-g);
    if(walkK(gx0+ri(0,g-1),gy0+g-1,g,K,gx0,gy0)) goto ok; }
  return 0;
ok: nk=nn-1;
  int extra=(int)(K*(.55f+.55f*rf()))+1;
  for(int t=0;t<extra*12&&extra>0;t++){ int a=rnd()%nn; if(a==nk) continue;                       // z komnaty Artefaktu nic nie wyrasta
    int len=yes(.3f)?ri(4,9):ri(1,3);
    while(len-->0&&extra>0){ static const int DX[4]={0,1,0,-1},DY[4]={-1,0,1,0}; int k=rnd()%4,f=0;
      for(int q=0;q<4;q++,k=(k+1)&3){ int x=nd[a].gx+DX[k],y=nd[a].gy+DY[k]; if(x<0||y<0||x>=GX||y>=GY||grid[y][x]>=0) continue;
        grid[y][x]=nn; nd[nn]=(Node){.gx=x,.gy=y,.up=a,.m=nd[a].m}; a=nn++; extra--; f=1; break; }
      if(!f) break; } }
  return 1;
}

// ── komnaty ──
static int code(Node*n){ return n->main?2*n->m+1:OWN_BRANCH+n->m+1; }
static void wild(Node*n){      // dzika jaskinia: nierówna gwiazda (6 harmonicznych, głębokie zatoki) plus 1-2 zatoki-odnogi; wszystko wokół środka, więc zawsze spójne
  float rx=3+rf()*3.4f,ry=2.2f+rf()*2.4f,a[6],p[6]; for(int i=0;i<6;i++){a[i]=(.10f+.26f*rf())/(1+i*.3f);p[i]=rf();} n->hw=rx+1;n->hh=ry+1;
  int nl=ri(1,2); float lx[2],ly[2],lw[2],lh[2]; for(int l=0;l<nl;l++){ lh[l]=1.3f+rf()*1.7f; lw[l]=lh[l]*1.6f; lx[l]=cl((rf()*2-1)*.55f*rx,-(7.6f-lw[l]),7.6f-lw[l]); ly[l]=cl((rf()*2-1)*.55f*ry,-(5.6f-lh[l]),5.6f-lh[l]); }
  for(int y=-6;y<=6;y++)for(int x=-8;x<=8;x++){ float u=x/rx,v=y/ry,d=sq(u*u+v*v),w=0; // szum po kątach, bez funkcji trygonometrycznych
    float t=ab(u)+ab(v)>0?(u/(ab(u)+ab(v))):0; t=v<0?3-t:1+t; for(int i=0;i<6;i++) w+=a[i]*(1-4*ab((t*(i+1)*.25f+p[i])-fl(t*(i+1)*.25f+p[i])-.5f)); if(w<-.7f) w=-.7f;
    int in=d<1+w; for(int l=0;l<nl&&!in;l++){ float q=(x-lx[l])/lw[l],r=(y-ly[l])/lh[l]; in=q*q+r*r<1; }
    if(in) carve(AT(n->cx+x,n->cy+y),code(n),FLOOR); }
  carve(AT(n->cx,n->cy),code(n),FLOOR);
}
static int inShape(int s,int x,int y,int hw,int hh){ int a=x<0?-x:x,b=y<0?-y:y; if(a>hw||b>hh) return 0;
  if(s==0) return !(a==hw&&b==hh); if(s==1) return x*x*(hh*hh)*1.f+y*y*(hw*hw)<=hw*hw*hh*hh*1.12f; return a*2+b*3<=hw*2+hh*3-hh*2+1; }
static void made(Node*n,int goal){
  int s=goal?ri(0,1)*2:ri(0,2); n->hw=goal?7:ri(5,7); n->hh=goal?5:ri(3,5);
  for(int y=-n->hh;y<=n->hh;y++)for(int x=-n->hw;x<=n->hw;x++) if(inShape(s,x,y,n->hw,n->hh)){
    int rim=!inShape(s,x+(x<0?-1:1),y,n->hw,n->hh)||!inShape(s,x,y+(y<0?-1:1),n->hw,n->hh);
    if(!goal&&rim&&yes(.14f)) continue;                      // czas nadgryzł krawędzie
    carve(AT(n->cx+x,n->cy+y),code(n),goal||yes(.8f)?PAVE:yes(.5f)?RUBBLE:FLOOR); }
}

// ── korytarze: najtańsza droga przez skałę o nierównej twardości ──
static float vn2(float x,float y,u32 s){ int a=(int)x,b=(int)y; float u=x-a,v=y-b; u=u*u*(3-2*u);v=v*v*(3-2*v);
  float p=hf(a,b,s)+(hf(a+1,b,s)-hf(a,b,s))*u,q=hf(a,b+1,s)+(hf(a+1,b+1,s)-hf(a,b+1,s))*u; return p+(q-p)*v; }
static struct{float c;int i;} heap[N]; static int hn; static float cost[N];
static void hpush(float c,int i){ int k=hn++; while(k&&heap[(k-1)/2].c>c){heap[k]=heap[(k-1)/2];k=(k-1)/2;} heap[k].c=c;heap[k].i=i; }
static int hpop(float*c){ int r=heap[0].i; *c=heap[0].c; float v=heap[--hn].c; int i=heap[hn].i,k=0; for(;;){ int a=2*k+1; if(a>=hn)break; if(a+1<hn&&heap[a+1].c<heap[a].c)a++; if(heap[a].c>=v)break; heap[k]=heap[a];k=a; } heap[k].c=v;heap[k].i=i; return r; }
static int corridor(Node*a,Node*b,int o,u32 salt){
  int x0=ci((a->cx<b->cx?a->cx:b->cx)-13,4,W-5),x1=ci((a->cx>b->cx?a->cx:b->cx)+13,4,W-5),y0=ci((a->cy<b->cy?a->cy:b->cy)-11,4,H-5),y1=ci((a->cy>b->cy?a->cy:b->cy)+11,4,H-5);
  int A=AT(a->cx,a->cy),B=AT(b->cx,b->cy),oa=code(a),ob=code(b); for(int y=y0-1;y<=y1+1;y++)for(int x=x0-1;x<=x1+1;x++) cost[AT(x,y)]=1e9f;
  hn=0; cost[A]=0; prv[A]=-1; hpush(0,A);
  while(hn){ float c; int i=hpop(&c); if(i==B) break; if(c>cost[i]) continue;
    for(int k=0;k<4;k++){ int j=i+N4[k],x=j%W,y=j/W; if(x<x0||x>x1||y<y0||y>y1) continue;
      if(own[j]!=oa&&own[j]!=ob&&!mayCarve(j,o)) continue;
      float h=vn2(x*.38f+salt%97,y*.42f+salt%89,salt),q=c+(own[j]?.8f:1.f+34*h*h*h); if(q<cost[j]){cost[j]=q;prv[j]=i;hpush(q,j);} } }
  if(cost[B]>1e8f) return 0;
  float wide=yes(.25f)?.6f:.18f;
  for(int i=B;i>=0;i=prv[i]){ if(T[i]==WALL){ T[i]=FLOOR; own[i]=o; if(yes(wide)){ int j=i+N4[rnd()%4]; if(T[j]==WALL) carve(j,o,FLOOR); } } }
  return 1;
}

// ── odległości i sprawdziany ──
static int bfs(int from,int noDeep,int noWaist){   // noDeep: bez głębokiej wody, noWaist: suchą nogą; korzenie zawsze zatrzymują
  for(int i=0;i<N;i++) dist[i]=-1; int a=0,b=0; que[b++]=from; dist[from]=0; prv[from]=-1;
  while(a<b){ int i=que[a++]; for(int k=0;k<4;k++){ int j=i+N4[k]; if(dist[j]>=0||!freeC(j)||T[j]==EXIT||(noDeep&&T[j]==DEEP)||(noWaist&&(T[j]==DEEP||T[j]==WAIST))) continue; dist[j]=dist[i]+1; prv[j]=i; que[b++]=j; } }
  return b;
}
static int localCut(int i){   // czy zatkanie pola i rozdziela jego najbliższe otoczenie (spójność czterokierunkowa)
  int p[8],all=1,runs=0; for(int k=0;k<8;k++){p[k]=freeC(i+N8[k]);all&=p[k];} if(all) return 0;
  int s=0; while(p[s]) s++; for(int q=1,in=0,even=0;q<=8;q++){ int k=(s+q)&7; if(p[k]){in=1;even|=!(k&1);} else { if(in&&even)runs++; in=even=0; } } return runs>1; }
static int byWall(int i){ int n=0; for(int k=0;k<4;k++) n+=T[i+N4[k]]==WALL; return n; }

// ── napisy ──
static const char*const TXT[4][7]={{
  "Znaki są płytkie, ryte w pośpiechu. Ktoś coś liczył i przerwał.",
  "Rowki są gładkie od dotyku. Wiele dłoni szukało tu drogi po ciemku.",
  "Napis zaczyna się równo, a kończy tak, jakby ręka drżała.",
  "Nie umiesz tego odczytać, ale masz wrażenie, że to ostrzeżenie.",
  "Pod znakami jest sadza. Ktoś stał tu długo z lampką.",
  "Znaki są na wysokości oczu. Czyichś oczu, nie twoich.",
  "Obok znaków ktoś odcisnął dłoń. Ma o jeden palec za mało."},{
  "Znaki ryte od prawej do lewej, jakby autor wracał.",
  "Część znaków zamazano gliną. Palce, które to zrobiły, były drobne.",
  "Skała wokół napisu jest cieplejsza, niż powinna.",
  "Takie znaki już widziałeś. Tamte wyglądały na starsze.",
  "Ochra jest sucha od wieków, a jednak brudzi palce.",
  "Ktoś dopisał jeden znak później. Innym ostrzem, inną ręką.",
  "Próbujesz zapamiętać znaki. Gdy zamykasz oczy, układają się inaczej."},{
  "Znaki zwrócone są w głąb jaskini, nie do ciebie.",
  "Im dalej, tym staranniejsze pismo. Tu nikt się już nie spieszył.",
  "W rowkach nie ma kurzu.",
  "Napis urywa się w pół znaku. Dalej skała jest nietknięta.",
  "Gdy odsuwasz światło, znaki widać jeszcze przez chwilę.",
  "Skała pod znakami drży, bardzo wolno. Może to tylko twoje tętno.",
  "To jeden i ten sam znak, powtarzany, aż przestał być podobny do siebie."},{
  "Znaki są symetryczne. Czytane od końca mówią to samo, cokolwiek mówią.",
  "Znaki i kolumny mają ten sam rytm. Ktoś zmierzył to miejsce, zanim je wykuł.",
  "Tych znaków nikt nie rył. Skała tak urosła.",
  "Znaki wykuto razem z komnatą, nie po niej.",
  "Każdy znak ma tu swoje lustrzane odbicie. Poza jednym.",
  "Rowki wypełniono czymś ciemnym, co nie jest farbą.",
  "Pod znakami są ślady klękania, całe pokolenia śladów."}};
static int txtAt[4];
static int newIns(const char*sign,int tier,int col){ if(nins>=MARKS) return 0; ins[nins].sign=sign; ins[nins].text=TXT[tier][txtAt[tier]++%7]; ins[nins].col=col; ins[nins].n=0; ins[nins].cold=0; return nins++; }
static void put1(int i,int id,int pos){ mark[i]=id; mpos[i]=pos; }
static int edgeW(int i){ int x=i%W,y=i/W; if(x<3||y<3||x>W-4||y>H-4||T[i]!=WALL||mark[i]||mica[i]) return 0; for(int k=0;k<4;k++) if(T[i+N4[k]]!=WALL&&T[i+N4[k]]!=EXIT) return 1; return 0; }
static int inscribe(int at,int tier){          // słowo ryte wzdłuż załomu skały w pobliżu pola at
  int st=-1; for(int t=0;t<60&&st<0;t++){ int i=at+ri(-3,3)+ri(-3,3)*W; if(i>4*W&&i<N-4*W&&edgeW(i)) st=i; } if(st<0) return 0;
  int n=yes(.28f)?4:2,gap=yes(.25f)?2:1,p[12],len=0; p[len++]=st;
  while(len<n*gap&&len<12){ int c[8],m=0; for(int k=0;k<8;k++){ int j=p[len-1]+N8[k],u=1; for(int q=0;q<len;q++) if(p[q]==j)u=0; if(u&&edgeW(j)) c[m++]=j; } if(!m) break; p[len++]=c[rnd()%m]; }
  if((len+gap-1)/gap<n) return 0;
  int id=newIns("",tier,yes(.45f)?ORANGE:B6); if(!id) return 0; ins[id].n=n; ins[id].at=st;
  int rev=p[0]>p[(n-1)*gap]; for(int q=0;q<n;q++) put1(p[q*gap],id,rev?n-1-q:q); return 1;
}
static int coldIns(int at){                    // napis, który widać tylko w świetle grzyba, kryształu albo ognika
  static const char*const C[3]={"Znaki są w samej skale, nie na niej. Przy płomieniu gasną.","Znaki świecą zielonkawo i nie dają się zetrzeć.","Nie ma tu rowków ani farby. Świeci sama skała."};
  if(!inscribe(at,2)) return 0; ins[nins-1].cold=1; ins[nins-1].col=AQUA; ins[nins-1].text=C[rnd()%3]; return 1; }
static void micaAt(int i){                      // tafla miki: 1–3 pola skały naprzeciw otwartej przestrzeni
  for(int k=0;k<4;k++){ int d=N4[k],s=d==1||d==-1?W:1,j=i+d,free_=1; if(T[j]!=WALL||mark[j]||mica[j]) continue; for(int q=0;q<6;q++) free_&=!opaque(i-d*q); if(!free_) continue;
    for(int q=-1;q<2;q++){ int w=j+q*s; if(T[w]==WALL&&!mark[w]&&!opaque(w-d)) mica[w]=1; } return; } }
static void picture(int cx,int y,int tier){    // rysunek kilkurzędowy nad podłogą
  static const char*const PIC="◉∴Ψ△∿∿∿"; static const int px_[7]={0,-1,0,1,-1,0,1},py_[7]={-2,-1,-1,-1,0,0,0};
  for(int k=0;k<7;k++) if(T[AT(cx+px_[k],y+py_[k])]!=WALL) return; int id=newIns(PIC,tier,ORANGE); if(id) for(int k=0;k<7;k++) put1(AT(cx+px_[k],y+py_[k]),id,k); }

// ── zawartość komnat ──
static int column(int x,int y){ int i=AT(x,y); if(!bare(i)) return 0; for(int k=0;k<8;k++) if(!freeC(i+N8[k])) return 0; T[i]=WALL; return 1; }
static void item(int i,int k){ if(!bare(i)) return; G[i]=k; if(k==I_TORCH) glife[i]=TORCH_TURNS; }
static void addWisp(int x,int y){ if(wisps>=WISPS) return; int k=wisps++; wisp[k].cx=wisp[k].px=x;wisp[k].cy=wisp[k].py=y;wisp[k].x=x+.5f;wisp[k].y=y+.5f;wisp[k].lv=wisp[k].eye=1+.25f*(int)(8*rf());wisp[k].will=1+.25f*(int)(16*rf()); }
static void pit(int i){ if(bare(i)){O[i]=O_PIT;life[i]=PIT_TURNS;} }
static void centre(Node*n){ int i=AT(n->cx,n->cy); switch(rnd()%4){ case 0:case 1: if(bare(i))O[i]=O_CRYSTAL; break; case 2: addWisp(n->cx,n->cy); break; default: if(yes(.5f)) pit(i); else item(i,I_SHROOM); } }
static void furnishMade(Node*n){
  int x=n->cx,y=n->cy,hw=n->hw,hh=n->hh;
  switch(rnd()%5){
    case 0: for(int d=0;d<hw-1;d+=3)for(int s=-1;s<2;s+=2){ int r=hh>3?2:1; column(x-d-(hw>5),y+s*r); column(x+d+(hw>5),y+s*r); } centre(n); break;            // kolumnada
    case 1: { static const int R[8][2]={{4,0},{-4,0},{3,2},{-3,2},{3,-2},{-3,-2},{0,3},{0,-3}}; for(int k=0;k<8;k++) column(x+R[k][0],y+R[k][1]); centre(n); break; }  // krąg kolumn
    case 2: { float a=hw-2.2f,b=hh-1.4f; for(int v=-hh;v<=hh;v++)for(int u=-hw;u<=hw;u++){ float d=(u*u)/(a*a)+(v*v)/(b*b); int i=AT(x+u,y+v); if(d<=1&&bare(i)) T[i]=d<.12f&&hh>3?DEEP:d<.45f?WAIST:WATER; }
      if(yes(.4f)) addWisp(x,y); for(int s=-1;s<2;s+=2)for(int q=-1;q<2;q+=2) column(x+s*(hw-2),y+q*(hh-1)); break; }                                             // basen
    case 3: { static const signed char SHP[3][12][2]={{{3,0},{-3,0},{2,1},{-2,1},{2,-1},{-2,-1},{0,2},{0,-2},{1,2},{-1,-2},{-1,2},{1,-2}},{{2,0},{3,0},{-2,0},{-3,0},{0,2},{0,-2},{0,1},{0,-1},{4,0},{-4,0},{1,0},{-1,0}},{{0,-1},{1,0},{0,1},{-1,1},{-2,0},{-2,-1},{-1,-2},{1,-2},{2,-1},{3,0},{2,1},{1,2}}};
      int s=rnd()%3; for(int k=0;k<12;k++) if(!yes(.08f)) item(AT(x+SHP[s][k][0],y+SHP[s][k][1]),I_BONE); centre(n); break; }                                      // kości: krąg, krzyż, spirala
    default: for(int s=-1;s<2;s+=2)for(int q=-1;q<2;q+=2) column(x+s*2,y+q*(hh>3?2:1)); addWisp(x,y); if(yes(.5f)&&bare(AT(x,y))) O[AT(x,y)]=O_CRYSTAL; }
  int e=hw-1; item(AT(x-e,y),I_TORCH); if(yes(.5f)) item(AT(x+e,y),I_TORCH);
  if(yes(.8f)) for(int t=0;t<30;t++){ int i=AT(x+ri(-hw,hw),y+ri(-hh,hh)); if(own[i]!=code(n)||!bare(i)) continue; float r=rf(); item(i,r<.55f?I_FLASK:r<.78f?I_TORCH:r<.92f?I_SHROOM:I_FLINT); break; }
}
static void mirrorIns(int x0,int y0,int dx,int dy,int n,int id){ for(int k=0;k<n;k++){ int i=AT(x0+k*dx,y0+k*dy); if(T[i]==WALL&&!mark[i]) put1(i,id,k); } }
static void furnishGoal(Node*n){
  int x=n->cx,y=n->cy; G[AT(x,y)]=I_SEAL;
  switch(rnd()%3){
    case 0: for(int s=-1;s<2;s+=2)for(int q=-1;q<2;q+=2){ column(x+s*2,y+q*2); column(x+s*5,y+q*2); } break;
    case 1: for(int s=-1;s<2;s+=2)for(int u=1;u<6;u+=2) {column(x+u,y+s*3);column(x-u,y+s*3);} break;
    default: for(int v=-2;v<=2;v++)for(int u=-3;u<=3;u++){ int m=u*u+v*v*2; if(m>=6&&m<=12&&bare(AT(x+u,y+v))) T[AT(x+u,y+v)]=WATER; } for(int s=-1;s<2;s+=2)for(int q=-1;q<2;q+=2) column(x+s*5,y+q*3); }
  item(AT(x-5,y),I_TORCH); item(AT(x+5,y),I_TORCH); if(yes(.7f)){ if(bare(AT(x,y-3)))O[AT(x,y-3)]=O_CRYSTAL; if(bare(AT(x,y+3)))O[AT(x,y+3)]=O_CRYSTAL; }
  int id=newIns("◈◇⊙◉⊙◇◈",3,B6); if(id) mirrorIns(x-3,y-n->hh-1,1,0,7,id);
  id=newIns("△Ψ◉Ψ△",3,ORANGE); if(id) mirrorIns(x-n->hw-1,y-2,0,1,5,id); id=newIns("△Ψ◉Ψ△",3,ORANGE); if(id) mirrorIns(x+n->hw+1,y-2,0,1,5,id);
  if(yes(.6f)){ id=newIns("◇Ψ◉Ψ◇",3,B6); if(id) mirrorIns(x-2,y+n->hh+1,1,0,5,id); }
}
static int wallDist(int i){ for(int r=1;r<5;r++)for(int b=-r;b<=r;b++)for(int a=-r;a<=r;a++) if(T[i+b*W+a]==WALL) return r; return 5; }
static void blobT(int c,float r,int t,int only){ int x0=c%W,y0=c/W; u32 s=rnd(); for(int y=-6;y<=6;y++)for(int x=-8;x<=8;x++){ if(!IN(x0+x,y0+y)) continue; int i=AT(x0+x,y0+y); float d=sq(x*x*.6f+y*y),q=.7f+.6f*vn2(x*.45f+9,y*.45f+9,s); if(d<r*q&&(T[i]==FLOOR||(!only&&(T[i]==RUBBLE||T[i]==GRASS)))&&!O[i]) T[i]=t; } }
// losowe wolne pole: where 0 gdziekolwiek, 1 przy trasie głównej, 2 w odnogach; możliwie blisko odległości d od wejścia (d<0: obojętnie)
static int cells_[N],ncell;
static int spot(int where,int d){
  int best=-1,bd=1<<30; for(int t=0;t<(d<0?400:160);t++){ int i=cells_[rnd()%ncell]; if(!bare(i)||dist[i]<6||own[i]==code(&nd[nk])) continue; int br=own[i]>OWN_BRANCH; if((where==1&&br)||(where==2&&!br)) continue;
    int e=d<0?0:dist[i]>d?dist[i]-d:d-dist[i]; if(e<bd){bd=e;best=i;} if(d<0) break; } return best; }
static void scatter(int k,int n,int where){ while(n-->0){ int i=spot(where,-1); if(i>=0) item(i,k); } }
static int round_(float v){ int n=(int)v; return n+(rf()<v-n); }

static int heapable(int i){ return (T[i]==FLOOR||T[i]==RUBBLE)&&!G[i]&&!O[i]&&!crack[i]; }
static int narrow(int i){ return (ROCK(T[i-1])&&ROCK(T[i+1]))||(ROCK(T[i-W])&&ROCK(T[i+W])); }
static int roof(const int*way,int n,int branch,int props_){   // props_: strop podparty stemplami na obu końcach (i w środku długiego odcinka)
  int L_=ri(3,5); if(n<L_+24||nzone>=ZONES-1) return 0; int r=ri(branch?4:12,n-L_-(branch?4:12));
  for(int k=-6;k<L_+6;k++){ if(r+k<0||r+k>=n) continue; int i=way[r+k]; if(T[i]==THICKET||T[i]==OIL||T[i]==TALL||T[i]==PROP||depth(i)||crack[i]) return 0; for(int q=0;q<4;q++) if(T[i+N4[q]]==THICKET||T[i+N4[q]]==DOOR) return 0;
    if(k>=0&&k<L_&&(!(T[i]==FLOOR||T[i]==RUBBLE)||G[i]||O[i]||byWall(i)<2||(branch?own[i]<=OWN_BRANCH:(own[i]>OWN_BRANCH||(own[i]&1))))) return 0; }
  nzone++; for(int k=0;k<L_;k++) { crack[way[r+k]]=nzone; if(props_&&(!k||k==L_-1||(L_==5&&k==2))) T[way[r+k]]=PROP; } return 1; }
// Kieszeń gazu: wnętrze ślepej odnogi, zawsze z dala od trasy głównej, kartek i korzeni. Coś w niej leży, a od wybuchu przepada.
static int gasAt(int j){ if(own[j]<=OWN_BRANCH||!(T[j]==FLOOR||T[j]==RUBBLE||T[j]==PAVE||T[j]==GRASS||T[j]==TALL||T[j]==WATER||T[j]==WAIST||T[j]==OIL)||isPaper(G[j])||crack[j]) return 0;
  for(int b=-2;b<=2;b++)for(int a=-2;a<=2;a++){ int e=j+b*W+a; if((own[e]&&own[e]<=OWN_BRANCH)||T[e]==CAVE||T[e]==DOOR||(a*a+b*b<2&&(T[e]==THICKET||isPaper(G[e])))) return 0; } return 1; }
static int pocket(int c){ static int q[256]; static u8 d[256]; int a=0,b=0,r=ri(3,5); if(!gasAt(c)) return 0; q[b++]=c; d[0]=0; gas[c]=1;
  while(a<b){ int i=q[a],e=d[a]; a++; if(e<r) for(int k=0;k<4;k++){ int j=i+N4[k]; if(b<256&&!gas[j]&&gasAt(j)){ gas[j]=1; q[b]=j; d[b++]=e+1; } } }
  int p=0; for(int t=0;t<60&&b>=9&&p<2;t++){ int j=q[rnd()%b]; gas[j]=0; if(bare(j)){ item(j,p?yes(.5f)?I_SHROOM:I_FLINT:I_FLASK); p++; } gas[j]=1; }
  if(p<2) for(int k=0;k<b;k++) gas[q[k]]=0; return p==2; }
// Najgorszy powrót: pusty plecak, zgaszona lampka, zero oliwy. Tajemne przejścia i nietknięte korzenie są ścianą, zawały się odgarnia rękami,
// a pod wodą wolno spędzić z rzędu najwyżej lim tur, żeby został zapas na pomyłkę: AIR_MAX-3, a z ciężkim Artefaktem AIR_MAX/2-2.
static int heavyOk;                                  // czy tą jaskinią da się wrócić z ciężkim Artefaktem
static int wayBack(int from,int home,int lim){
  static u8 best[N]; for(int i=0;i<N;i++) best[i]=99; int a=0,b=0,cnt=0; static int qq[N*2]; qq[b++]=from; best[from]=T[from]==DEEP;
  while(a!=b&&cnt++<N*8){ int i=qq[a]; a=(a+1)%(N*2); if(i==home) return 1; for(int k=0;k<4;k++){ int j=i+N4[k]; if(!freeC(j)||T[j]==EXIT) continue; int v=T[j]==DEEP?best[i]+1:0; if(v>lim||v>=best[j]) continue; best[j]=v; qq[b]=j; b=(b+1)%(N*2); } }
  return 0; }
static int build(int K,int L_,int*home){
  for(int i=0;i<N;i++){ T[i]=WALL; O[i]=G[i]=mark[i]=mpos[i]=told[i]=mica[i]=shown[i]=glint[i]=odd[i]=sure[i]=crack[i]=burn[i]=vis[i]=wasT[i]=wasG[i]=mem[i]=known[i]=onfire[i]=gas[i]=0; life[i]=glife[i]=0; own[i]=0; L[i]=S[i]=(C3){0,0,0}; }
  wisps=0; nins=1; crossing=0; splintAt=-1; for(int k=0;k<4;k++) txtAt[k]=rnd()%7;
  if(!layout(K)) return 0;
  // rodzaje komnat: co kilka węzłów trasy głównej coś, co ktoś kiedyś uporządkował
  int next=ri(1,3); for(int i=0;i<nn;i++){ Node*n=&nd[i]; n->kind=i==0?R_START:i==nk?R_GOAL:R_WILD; if(n->main&&i&&i<nk&&i==next){ n->kind=R_MADE; next+=ri(3,6); }
    int j=n->kind==R_WILD; n->cx=10+n->gx*KX+8+(j?ri(-1,1):0); n->cy=5+n->gy*KY+7+(j?ri(-1,1):0); }
  for(int i=0;i<nn;i++) if(nd[i].main){ if(nd[i].kind==R_MADE||nd[i].kind==R_GOAL) made(&nd[i],nd[i].kind==R_GOAL); else wild(&nd[i]); nd[i].ok=1; }
  for(int i=1;i<=nk;i++) if(!corridor(&nd[i-1],&nd[i],2*(i-1)+2,rnd())) return 0;
  for(int i=nk+1;i<nn;i++){ Node*n=&nd[i]; rnd(); if(!nd[n->up].ok) continue; int c=AT(n->cx,n->cy); if(!mayCarve(c,code(n))) continue; if(yes(.75f)) wild(n); else carve(c,code(n),FLOOR); n->ok=corridor(&nd[n->up],n,code(n),rnd()); }
  // wejście u dołu pierwszej komnaty
  int ex=-1; for(int y=nd[0].cy+7;y>nd[0].cy-2&&ex<0;y--)for(int q=0;q<17&&ex<0;q++){ int i=AT(nd[0].cx+(q&1?-(q+1)/2:q/2),y); if(T[i]!=WALL||own[i-W]!=code(&nd[0])||T[i-1]!=WALL||T[i+1]!=WALL||T[i+W]!=WALL||T[i+2*W]!=WALL) continue; ex=i; }
  if(ex<0) return 0; T[ex]=EXIT; own[ex]=1; *home=ex-W;
  for(int k=0;k<3&&T[*home-W]==FLOOR;k++) *home-=W;
  // nieosiągalne resztki wracają do skały
  bfs(*home,0,0); for(int i=0;i<N;i++) if(T[i]!=WALL&&T[i]!=EXIT&&dist[i]<0){ T[i]=WALL; own[i]=0; }
  ncell=0; for(int i=0;i<N;i++) if(T[i]!=WALL&&T[i]!=EXIT) cells_[ncell++]=i;
  int goal=AT(nd[nk].cx,nd[nk].cy); goalAt=goal; nzone=0; if(dist[goal]<0) return 0;
  // dzikie komnaty: pojedyncze filary, jeziora, czasem palenisko
  for(int i=0;i<nn;i++){ Node*n=&nd[i]; if(!n->ok||n->kind!=R_WILD) continue;
    for(int k=ri(0,4);k>0;k--) column(n->cx+ri(-n->hw,n->hw),n->cy+ri(-n->hh,n->hh));
    if(yes(.24f)){ static u8 wd[17*13]; for(int y=-6;y<=6;y++)for(int x=-8;x<=8;x++){ int j=AT(n->cx+x,n->cy+y); wd[(y+6)*17+x+8]=own[j]==code(n)&&T[j]==FLOOR?wallDist(j):0; }
      for(int y=-6;y<=6;y++)for(int x=-8;x<=8;x++){ int w=wd[(y+6)*17+x+8]; if(w>1) T[AT(n->cx+x,n->cy+y)]=w==2?WATER:w==3?WAIST:DEEP; }
      bfs(*home,1,1); if(dist[goal]<0) for(int y=-6;y<=6;y++)for(int x=-8;x<=8;x++){ int j=AT(n->cx+x,n->cy+y); if(T[j]==WAIST||T[j]==DEEP) T[j]=WATER; } }
    else if(yes(.2f)) pit(AT(n->cx+ri(-2,2),n->cy+ri(-1,1))); }
  for(int i=1;i<nk;i++) if(nd[i].kind==R_MADE) furnishMade(&nd[i]);
  furnishGoal(&nd[nk]);
  bfs(*home,0,0); if(dist[goal]<0) return 0;
  // przeprawa: pas głębokiej wody w poprzek jednej z dalszych komnat, przez całą jej szerokość
  int xd=-1; if(K>=4&&yes(L_>400?.6f:.4f)){ int c[KMAX],m=0; for(int i=K/3+1;i<nk;i++) if(nd[i].kind==R_WILD) c[m++]=i;
    if(m){ Node*n=&nd[c[rnd()%m]]; int d0=dist[AT(n->cx,n->cy)]; if(d0>12){
      for(int y=-9;y<=9;y++)for(int x=-12;x<=12;x++){ int px_=n->cx+x,py_=n->cy+y; if(!IN(px_,py_)) continue; int i=AT(px_,py_),o=own[i]-1; if(T[i]==WALL||T[i]==PAVE||T[i]==EXIT||G[i]||!(o==2*n->m||o==2*n->m-1||o==2*n->m+1||o==OWN_BRANCH+n->m)) continue;
        int q=dist[i]-d0; q=q<0?-q:q; if(q>5) continue; O[i]=0;life[i]=0; T[i]=q<=1?DEEP:q<=3?WAIST:WATER; }
      xd=d0; } } }
  bfs(*home,1,0); crossing=dist[goal]<0; bfs(*home,0,0); realLen=dist[goal];
  nroute=0; for(int i=goal;i>=0;i=prv[i]) route[nroute++]=i; for(int a=0,b=nroute-1;a<b;a++,b--){int t=route[a];route[a]=route[b];route[b]=t;}
  // roślinność i rumosz
  int area=0; for(int i=0;i<N;i++) if(T[i]==FLOOR){ area++; if(yes(.05f)) T[i]=RUBBLE; }
  for(int k=area/190;k>0;k--){ int i=spot(0,-1); if(i>=0) blobT(i,2.5f+3*rf(),GRASS,1); }
  for(int k=area/330+1;k>0;k--){ int i=spot(0,-1); if(i>=0) blobT(i,1.6f+2.4f*rf(),TALL,0); }   // pnącza: zasłaniają, dopóki się ich nie zerwie
  for(int k=round_(L_/170.f);k>0;k--){ int i=spot(0,-1); if(i>=0) blobT(i,1.6f+1.4f*rf(),OIL,1); }
  // korzenie, które trzeba spalić: przewężenia na trasie głównej
  static int gate[16]; int ng=0,want=ci(round_(L_/230.f+.35f),0,14);
  // za obowiązkową przeprawą nie ma już korzeni do spalenia: tam lampka bywa mokra, więc dalej musi dać się iść i po ciemku
  int lim=crossing?xd-8:nroute-6; if(lim<20) want=0;
  for(int g=0;g<want;g++){ int c=(int)(lim*(.15f+.78f*(g+rf())/want)); for(int t=0;t<50;t++){ int r=c+(t&1?-(t+1)/2:t/2); if(r<8||r>lim) continue; int i=route[r]; if((T[i]!=FLOOR&&T[i]!=RUBBLE&&T[i]!=GRASS)||O[i]||G[i]||!localCut(i)) continue;
      int was=T[i]; T[i]=THICKET; bfs(*home,0,0); if(dist[goal]<0){ gate[ng++]=i; T[i]=was; break; } T[i]=was; } }
  // i takie, które zamykają ślepe odnogi
  static int side[64]; int ns=0; for(int i=nk+1;i<nn&&ns<64;i++) if(nd[i].ok&&nd[nd[i].up].main&&yes(.35f)){ bfs(AT(nd[i].cx,nd[i].cy),0,0); int to=AT(nd[nd[i].up].cx,nd[nd[i].up].cy); if(dist[to]<0) continue; int t=0; for(int j=to;j>=0;j=prv[j],t++) if(own[j]>OWN_BRANCH&&T[j]!=WATER&&!depth(j)&&!O[j]&&!G[j]&&localCut(j)&&yes(.4f)){ side[ns++]=j; break; } }
  // tajemne przejścia: zamykają niektóre ślepe odnogi tuż przy wylocie i zawsze coś kryją; droga do Artefaktu nigdy ich nie wymaga
  static int door[64]; int nds=0; for(int i=nk+1;i<nn&&nds<64;i++) if(nd[i].ok&&nd[nd[i].up].main&&yes(.55f)){ int to=AT(nd[nd[i].up].cx,nd[nd[i].up].cy),c=AT(nd[i].cx,nd[i].cy); bfs(c,0,0); if(dist[to]<0) continue;
    int got=-1,n=0; for(int j=to;j>=0&&n<9;j=prv[j]) if(own[j]>OWN_BRANCH){ n++; int a=freeC(j-1)+freeC(j+1),b=freeC(j-W)+freeC(j+W); if(!((a==2&&b==0)||(a==0&&b==2))||depth(j)||O[j]||G[j]||j==c) continue; got=j; break; }
    if(got<0) continue; int used_=0; for(int k=0;k<ns;k++) if(own[side[k]]==own[got]) used_=1; if(used_) continue;       // odnoga już zamknięta korzeniami
    int was=T[got]; T[got]=WALL; int far=bfs(c,0,0); int open=dist[to]>=0; T[got]=was; if(open||far<8) continue;                  // musi naprawdę coś zamykać
    static const u8 GIFT[8]={I_FLASK,I_FLASK,I_FLASK,I_SHROOM,I_SHROOM,I_FLINT,I_TORCH,I_TORCH}; int p=0; for(int t=0;t<200&&p<2;t++){ int j=que[rnd()%far]; if(j!=got&&bare(j)&&dist[j]<30){ item(j,p?GIFT[rnd()%8]:I_FLASK); p++; } }
    door[nds++]=got; }
  bfs(*home,0,0);
  // napisy: tylko wzdłuż właściwej drogi, im głębiej, tym dziwniejsze
  for(int r=ri(12,22);r<nroute-14;r+=ri(38,70)) for(int t=0;t<8;t++){ int q=r+t*2; if(q>=nroute-10) break; int tier=ci(q*3/nroute,0,2); if(yes(.2f)){ int i=route[q],b=nins; int y=i/W; while(y>6&&T[AT(i%W,y)]!=WALL) y--; if(i/W-y<4) picture(i%W,y,tier); if(nins>b) break; } if(inscribe(route[q],tier)) break; }
  for(int i=1;i<nk;i++) if(nd[i].kind==R_MADE&&yes(.7f)) for(int t=0;t<6;t++) if(inscribe(AT(nd[i].cx+ri(-nd[i].hw,nd[i].hw),nd[i].cy+(yes(.5f)?-1:1)*nd[i].hh),3)) break;
  // przedmioty. Oliwy starcza na drogę tam i z powrotem z zapasem na błądzenie.
  int nf=ci(round_((3.1f*realLen-FUEL_MAX)/FUEL_FLASK)+1,2,90); for(int k=0;k<nf;k++){ int i=spot(yes(.45f)?1:2,(int)((k+.2f+.6f*rf())/nf*realLen)); if(i<0||dist[i]>realLen*1.3f) i=spot(1,(int)((k+.5f)/nf*realLen)); if(i>=0) item(i,I_FLASK); }
  if(crossing){ int i=-1; for(int t=0;t<40&&i<0;t++){ int j=spot(1,(int)(xd*(.35f+.45f*rf()))); if(j>=0&&dist[j]<xd-6) i=j; } if(i<0) return 0; item(i,I_FLINT); }      // przed przeprawą zawsze leży krzemień
  else if(yes(.5f)) scatter(I_FLINT,1,0);
  scatter(I_FLINT,round_(realLen/900.f),0);
  for(int r=ri(20,60);r<nroute-15;r+=ri(70,130)){ for(int t=0;t<20;t++){ int i=route[r]+ri(-3,3)+ri(-2,2)*W; if(own[i]&&own[i]<=OWN_BRANCH&&bare(i)){ item(i,I_TORCH); break; } } }
  scatter(I_SHROOM,round_(.3f+realLen/520.f),0); for(int k=round_(realLen/700.f)>1?round_(realLen/700.f):1;k>0;k--){ int i=spot(0,-1); if(i>=0){ O[i]=O_CRYSTAL; if(T[i]==TALL) T[i]=GRASS; } }
  scatter(I_BONE,round_(realLen/80.f),0); scatter(I_PEBBLE,round_(realLen/70.f),0); scatter(I_STONE,round_(realLen/110.f),0);
  // notatki i mapy: pierwsza notatka zawsze blisko wejścia, reszta wszędzie, chętnie w ślepych odnogach
  nnote=nchart=0; int wn=ci(round_(1.6f+realLen/105.f),2,NOTES-2); for(int k=0;k<wn;k++){ int i=spot(k?(yes(.55f)?2:1):1,k?(int)(realLen*(k+rf()*.8f)/wn):ri(10,34)); if(i<0) i=spot(0,-1); if(i>=0){ item(i,I_NOTE); glife[i]=++nnote; } }
  int wm=ci(round_(.7f+realLen/340.f),1,6); for(int k=0;k<wm;k++){ int i=spot(yes(.4f)?2:1,(int)(realLen*(k+.25f+.6f*rf())/wm)); if(i<0) continue; item(i,I_MAP); glife[i]=++nchart; chart[nchart].at=i; chart[nchart].flip=dist[i]<realLen*.5f?0:ri(1,3); }
  for(int k=round_(1.2f+realLen/300.f);k>0;k--){ int i=spot(0,-1); if(i>=0) addWisp(i%W,i/W); }
  static const u8 SUNK[20]={I_STONE,I_STONE,I_STONE,I_STONE,I_STONE,I_STONE,I_STONE,I_BONE,I_BONE,I_BONE,I_BONE,I_BONE,I_PEBBLE,I_PEBBLE,I_PEBBLE,I_STUB,I_STUB,I_FLASK,I_FLASK,I_FLINT};
  for(int i=0;i<N;i++) if(depth(i)>1&&!G[i]&&yes(.075f)) G[i]=SUNK[rnd()%20];     // na dnie: zwykle kamień albo kość, rzadko coś, co się przyda
  for(int k=0;k<ng;k++){ G[gate[k]]=O[gate[k]]=0; T[gate[k]]=THICKET; } for(int k=0;k<ns;k++) if(!G[side[k]]&&!O[side[k]]) T[side[k]]=THICKET;
  for(int k=0;k<nds;k++){ int i=door[k]; if(G[i]||O[i]) continue; T[i]=DOOR; for(int q=0;q<4;q++) if(T[i+N4[q]]==THICKET) T[i+N4[q]]=FLOOR; }
  // korzenie dla zmyłki: przy samej skale, niczego nie zasłaniają
  for(int k=(ng+ns)*2+realLen/30,t=0;k>0&&t<4000;t++){ int i=spot(0,-1); if(i<0) continue; if(G[i]||T[i]==PAVE||!byWall(i)||localCut(i)||dist[i]<9) continue; int nearD=0; for(int q=0;q<4;q++) nearD|=T[i+N4[q]]==DOOR; if(nearD) continue; T[i]=THICKET; k--;
    for(int q=ri(0,2);q>0;q--){ int j=i+N4[rnd()%4]; if(bare(j)&&T[j]!=PAVE&&byWall(j)&&!localCut(j)&&j!=*home) T[j]=THICKET; } }
  // spękany strop: 3–5 pól korytarza, z dala od korzeni, wody i komnat. Zawał da się odgarnąć, więc nigdy nie zamyka drogi na stałe.
  // Część stropów ktoś podstemplował: trzymają, dopóki stempel nie spłonie.
  for(int w=round_(.35f+realLen/300.f),t=0;w>0&&t<200;t++) w-=roof(route,nroute,0,0);
  for(int w=round_(.8f+realLen/260.f),t=0;w>0&&t<200;t++) w-=roof(route,nroute,0,1);
  for(int i=nk+1;i<nn;i++) if(nd[i].ok&&nd[nd[i].up].main&&yes(.26f)){ int st=yes(.5f); static int way[N]; int m=0; for(int k=0;k<ng;k++) T[gate[k]]=FLOOR; bfs(AT(nd[i].cx,nd[i].cy),0,0); for(int k=0;k<ng;k++) T[gate[k]]=THICKET;
    int to=AT(nd[nd[i].up].cx,nd[nd[i].up].cy); if(dist[to]<0) continue; for(int j=to;j>=0;j=prv[j]) way[m++]=j; for(int t=0;t<12;t++) if(roof(way,m,1,st)) break; }
  // przejścia zawalone czyjąś ręką: przewężenia zasypane głazami, jedno na trasie głównej, kilka przed odnogami. Odgarnia się je jak każdy zawał.
  { int lo=nroute/4,hi=nroute*3/4;
    for(int t=0;t<80&&hi>lo+2;t++){ int r=lo+rnd()%(hi-lo); int i=route[r],j=route[r+1]; int s=route[r-1]; if(!heapable(i)||(t<40&&!narrow(i))||(t<60&&!heapable(s))) continue; T[i]=CAVE; if(heapable(j)&&narrow(j)) T[j]=CAVE;
      if(heapable(s)){ O[s]=O_SPLINT; splintAt=s; } break; }          // od strony wejścia leży złamany stempel: nie da się go minąć
    for(int w=round_(.5f+realLen/400.f),t=0;w>0&&t<600&&ncell;t++){ int i=cells_[rnd()%ncell]; if(own[i]<=OWN_BRANCH||!heapable(i)||(t<400&&!narrow(i))||dist[i]<9) continue; T[i]=CAVE; w--; } }
  for(int w=round_(.5f+realLen/300.f),t=0;w>0&&t<80&&nn>nk+1;t++){ Node*n=&nd[ri(nk+1,nn-1)]; if(n->ok) w-=pocket(AT(n->cx,n->cy)); }
  // sprawdzian: spalone przejścia = Artefakt osiągalny
  for(int k=0;k<ng;k++) T[gate[k]]=FLOOR; bfs(*home,0,0); int ok=dist[goal]>=0&&wayBack(goal,*home,AIR_MAX-3); heavyOk=ok&&wayBack(goal,*home,AIR_MAX/2-2);
  // oliwa na drogę nie może zależeć od znalezienia tajemnych przejść ani od gazu: ile flakoników zostało za nimi albo w nim, tyle dokładamy gdzie indziej
  int open_=0; for(int i=0;i<N;i++) open_+=G[i]==I_FLASK&&dist[i]>=0&&depth(i)<2&&!gas[i]; for(int t=0;open_<nf&&t<60;t++){ int i=spot(1,(int)(rf()*realLen)); int free_=i>=0&&dist[i]>=0&&!crack[i]; for(int k=0;k<ng;k++) free_&=i!=gate[k];      /* wypalone na próbę korzenie zaraz wrócą */ if(free_){ item(i,I_FLASK); open_++; } }
  for(int k=0;k<ng;k++) T[gate[k]]=THICKET;
  // odblaskowe kamyki po drodze, pierwszy blisko wejścia
  for(int n=round_(2.2f+realLen/260.f),k=0;k<n;k++){ int i=spot(1,k?(int)(realLen*(k+rf()*.8f)/n):ri(8,28)); if(i>=0&&!crack[i]) item(i,I_GLINT); }
  // tafle miki i napisy, które widać tylko w zimnym świetle: przy części kryształów i tu i ówdzie przy drodze
  for(int w=round_(1.4f+realLen/160.f),t=0;w>0&&t<400;t++){ int i=cells_[rnd()%ncell],was=0; if(!freeC(i)||opaque(i)) continue; for(int k=0;k<4;k++) was|=mica[i+N4[k]]; if(was) continue; micaAt(i); for(int k=0;k<4;k++) if(mica[i+N4[k]]){ w--; break; } }
  for(int i=0;i<N;i++) if(O[i]==O_CRYSTAL&&yes(.6f)) for(int t=0;t<6;t++) if(coldIns(i)) break;
  for(int w=round_(.8f+realLen/260.f),t=0;w>0&&t<60;t++){ int i=route[ri(8,nroute-8)]; w-=coldIns(i); }
  return ok&&G[goal]==I_SEAL;
}
static int generate(u32 seed,int len){     // zwraca pole startowe
  int K=ci((len+10)/20,2,KMAX-2),home=0,bestK=K,bestE=1<<30; u32 bestS=0;
  for(int t=0;t<14||!bestS;t++){ u32 s=hash(seed,len,t)|1; rs=s; if(!build(K,len,&home)) continue; int e=realLen>len?realLen-len:len-realLen; if(e<bestE){bestE=e;bestK=K;bestS=s;} if(e*8<=len) return home;
    int q=(int)(K*(float)len/realLen+.5f); K=ci(q==K?K+(realLen<len?1:-1):q,2,KMAX-2); }
  rs=bestS; build(bestK,len,&home); return home;
}
