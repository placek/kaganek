// Najgorszy powrót, sprawdzany prawdziwymi ruchami w silniku: gracz dochodzi do celu z pełnym wyposażeniem, po czym traci wszystko
// (plecak, oliwę, płomień) i ma wyjść na światło; Artefakt podnosi naprawdę, więc wraca z jego cechą, także z obróconą mapą i na krótszym oddechu. Cele: Artefakt oraz losowe miejsca, także w odnogach za korzeniami i tajemnymi przejściami.
import fs from 'fs';
const X=(await WebAssembly.instantiate(fs.readFileSync('core.wasm'))).instance.exports,W=288,N=W*220,mem=()=>X.memory.buffer;
const seed=s=>{const b=new Uint8Array(mem(),X.seed_ptr(),16);b.fill(0);for(let i=0;i<s.length;i++)b[i]=s.charCodeAt(i)},T=()=>new Uint8Array(mem(),X.t_ptr(0),N),me=()=>X.get(9)*W+X.get(8);
const dec=new TextDecoder(),said=()=>{const b=new Uint8Array(mem(),X.last(),200);return dec.decode(b.subarray(0,b.indexOf(0)))};
const D={[-W]:0,[-1]:1,[W]:2,1:3};let rng=1;const rnd=n=>(rng=(rng*1103515245+12345)&0x7fffffff)%n;
X.init(0,3);X.recolor();X.charset();X.resize(1280,800,11,20);X.zoom(11,20);
const best=new Uint8Array(N),prev=new Int32Array(N*8);                      // stan: pole*8 + tury pod wodą
function path(from,to,block,lim=6){                       // najkrótsza droga z limitem oddechu
  const t=T(),q=[from*8+(t[from]==4?1:0)];best.fill(99);best[from]=q[0]&7;prev.fill(-1);
  for(let a=0;a<q.length;a++){const i=q[a]>>3,v=q[a]&7;if(i==to){const r=[];for(let k=q[a];k>=0;k=prev[k])r.push(k>>3);return r.reverse()}
    if(v>best[i])continue;for(const d of[1,-1,W,-W]){const j=i+d;if(block(t[j]))continue;const w=t[j]==4?v+1:0;if(w>lim||w>=best[j])continue;best[j]=w;prev[j*8+w]=q[a];q.push(j*8+w)}}return null}
function walk(p,rich){let guard=0;for(let k=1;k<p.length;){const a=D[p[k]-me()];if(a===undefined)return 'zgubiony';if(++guard>6000)return 'utknął na polu typu '+T()[p[k]];
  if(rich){X.t_set(0,300);X.t_set(3,1);X.t_set(6,0);const c=T()[p[k]];if(c==6){X.act(8);for(let i=0;i<3;i++)X.act(4)}}
  const was=me();X.act(X.t_dir(a));if(X.get(5)>1)return 'koniec '+X.get(5);if(me()==p[k])k++;else if(me()!=was)return 'zgubiony'}return 0}
const[part,parts]=(process.env.PART||'0/1').split('/').map(Number);   // PART=1/3: co trzecia czwórka jaskiń, żeby test mógł iść równolegle
const kinds=[0,0,0,0,0];let ok=0,all=0,forced=0,deep=0,dug=0,bad={};
for(let s=0;s<+(process.argv[2]||150);s++){if((s>>2)%parts!==part)continue;rng=s+1;const len=[60,150,300,600][s%4];
  for(let g=0;g<4;g++){if(X.get(5)==1){X.act(16);X.act(20)}else if(X.get(5)>1)X.act(12);seed('r'+s);X.set_len(len);X.act(74);
    const home=me(),t=T(),r=new Int32Array(mem(),X.t_ptr(5),X.t_n(0));let goal=r[r.length-1];
    if(g){path(home,-1,v=>v==0||v==9);const c=[];for(let j=0;j<N;j++)if(best[j]<99&&j!=home&&t[j]!=6&&t[j]!=13)c.push(j);goal=c[rnd(c.length)]}   // -1: zalewa wszystko, dokąd da się dojść
    const p=path(home,goal,v=>v==0||v==9||(g==0&&v==13));if(!p){bad['brak drogi']=(bad['brak drogi']||0)+1;all++;continue}
    all++;let e=walk(p,true);if(e){bad['tam: '+e]=(bad['tam: '+e]||0)+1;continue}
    const C=new Uint8Array(mem(),X.t_ptr(8),N),under=[-3,-2,-1,0,1,2,3].some(d=>[-2*W,-W,0,W,2*W].some(e=>C[me()+d+e]));   // pod uzbrojonym stropem ani pod wodą się nie czeka
    for(let w=0;w<90&&!under&&T()[me()]!=4&&X.get(5)==1;w++){X.t_set(6,0);X.t_set(0,300);X.t_set(3,1);X.act(4)}   // ogień z własnej lampki najpierw dopala się do końca
    X.t_set(4,0);X.t_set(0,0);X.t_set(3,0);X.t_set(6,0);if(!g){kinds[X.t_trait(0)]++;X.act(5);X.act(12);if(!X.get(2)){bad["nie wziął Artefaktu"]=1;continue}}const see=[...p].some(i=>T()[i]==4);deep+=see;
    const back=path(me(),home,v=>v==0||v==9||v==6||v==13,!g&&X.t_trait(0)==0?2:6);if(!back){bad['brak powrotu']=(bad['brak powrotu']||0)+1;continue}
    dug+=back.some(i=>T()[i]==14);e=walk(back,false);if(!e&&(X.get(6)||X.get(1)>(g?0:1)))e='miał światło lub rzeczy';if(e){bad['z powrotem: '+e]=(bad['z powrotem: '+e]||0)+1;continue}ok++}}
console.log('najgorszy powrót udany',ok,'/',all,'| przez głęboką wodę',deep,'| przez zawał',dug,'| cechy Artefaktu',kinds.join(' '),JSON.stringify(bad));if(ok<all||!all)process.exit(1);
