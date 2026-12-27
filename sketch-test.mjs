import fs from 'fs';
// Mapa jako szkic: rysuje tylko to, co gracz widział, obrys nie ma dziur, tło jest puste, a mapa cudzą ręką nie zdradza, co jest naprawdę.
const X=(await WebAssembly.instantiate(fs.readFileSync('core.wasm'))).instance.exports,W=288,N=W*220,mem=()=>X.memory.buffer,bad=[];
const u8=k=>new Uint8Array(mem(),X.t_ptr(k),N),err=s=>{if(bad.length<12)bad.push(s)};
X.init(0,3);X.recolor();X.charset();X.resize(1280,800,11,20);X.zoom(11,20);
{const n=40*11*20,a=new Uint8Array(mem(),X.sketch_ptr(),n);for(let i=0;i<n;i++)a[i]=i*37&255}      // bez przeglądarki kresek nikt nie rysuje, a malowanie ma je sprawdzać
const start=(s,m)=>{if(X.get(5)==1){X.act(16);X.act(20)}else if(X.get(5)>1)X.act(12);X.set_mem(m);const b=new Uint8Array(mem(),X.seed_ptr(),16);b.fill(0);[...s].forEach((c,i)=>b[i]=c.charCodeAt(0));X.set_len(300);X.act(74);X.t_set(4,0);X.t_set(3,1)};
const settle=()=>{for(let k=0;k<14;k++)X.frame(.1)},rock=t=>t==0||t==13,shot=()=>{const m=new Map;for(let i=0;i<N;i++){const c=X.t_sketch(i);if(c>=0)m.set(i,c)}return m},quad=(c,k)=>c>>3*k&7;
const OUT=2,IN=1,V=4,H=5;let cells=0,edges=0,charts=0,chartCells=0,off=0;
// w każdej połowie krawędzi między dnem a skałą biegnie linia: na polu dna łuk albo na polu skały łuk lub prosta
const outline=(m,kind,who)=>{for(const[i,c]of m)if(kind(i)==2)for(const[d,h]of[[1,1],[-1,1],[W,0],[-W,0]]){const j=i+d;if(kind(j)!=1||!m.has(j))continue;for(const side of[0,1]){edges++;
  const k=h?(d>0?1:0)|side<<1:side|(d>0?2:0),o=h?k^1:k^2,a=quad(c,k),b=quad(m.get(j),o);if(a!=IN&&b!=OUT&&b!=(h?V:H))err(`${who}: dziura w obrysie przy ${i%W},${i/W|0}: ${a} ${b}`)}}};
for(let s=0;s<24;s++){start('sz'+s,1);const T=u8(0),M=u8(16),r=new Int32Array(mem(),X.t_ptr(5),X.t_n(0)).slice(),end=r.length*(.3+s%5*.15)|0;for(let k=0;k<end;k++){X.t_set(0,300);X.t_set(1,r[k])}
  settle();const a=shot(),kind=i=>!M[i]?0:rock(T[i])?1:2;cells+=a.size;if(!a.size)err('sz'+s+': nie ma szkicu');
  for(const[i,c]of a){if(!M[i])err('szkic pola, którego gracz nie widział');if(!(c>>24)&&X.light_at(i%W,i/W|0)<.01)err('szkic ma tło');if(c>>14&1)err('zła ręka')}
  outline(a,kind,'gracz');if(!X.t_clean())err('oszczędne malowanie gubi kreski');
  // to, czego gracz nie widział, nie zmienia ani jednej kreski
  const was=T.slice();for(let i=W;i<N-W;i++)if(!M[i])T[i]=rock(T[i])?1:0;X.frame(.0001);const b=shot();T.set(was);for(const[i,c]of a)if(b.has(i)&&b.get(i)!=c)err('szkic zdradza nieznane pole przy '+[i%W,i/W|0]);
  X.act(53);settle();if(shot().size)err('schowana mapa nadal jest na ekranie');X.act(53)}
// znaleziona mapa: osobna ręka, kreski tylko z rysunku
for(let s=0;s<60&&charts<20;s++){start('cz'+s,0);const G=u8(2),T=u8(0),K=u8(9),g=G.indexOf(14);if(g<0)continue;if(T[g]!=1)T[g]=1;X.t_set(1,g);X.act(5);X.act(12);for(let k=0;k<3&&X.get(10)==4;k++)X.act(12);X.act(6);settle();if(!K.some(v=>v))continue;charts++;
  const a=shot();chartCells+=a.size;for(const[i,c]of a)if(!K[i]||!(c&0x7fff?c>>14&1:1))err('rysunek poza mapą');outline(a,i=>K[i],'mapa');if(!X.t_clean())err('mapa: oszczędne malowanie gubi kreski');
  const was=T.slice();for(let i=W;i<N-W;i++)if(a.has(i))T[i]=rock(T[i])?1:0;X.frame(.0001);const b=shot();T.set(was);for(const[i,c]of a)if(b.has(i)&&b.get(i)!=c)err('mapa zdradza prawdziwą jaskinię')}
start('bez',0);{const r=new Int32Array(mem(),X.t_ptr(5),X.t_n(0)).slice();for(const i of r.slice(0,60))X.t_set(1,i);settle();off=shot().size;if(off)err('szkic mimo wyłączonej pamięci mapy')}
console.log('szkic: pól',cells,'połówek krawędzi',edges,'| map',charts,'pól',chartCells,'| bez pamięci mapy',off);
if(cells<4000||edges<8000||charts<8||chartCells<500)err('za mało prób');if(bad.length){console.log(bad.join('\n'));process.exit(1)}
