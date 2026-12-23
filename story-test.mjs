// Czy znaki mówią prawdę, notatki się zapełniają, a znak da się poznać. Bez argumentu: statystyka; z argumentem: teksty jednej jaskini.
import fs from 'fs';
const X=(await WebAssembly.instantiate(fs.readFileSync('core.wasm'))).instance.exports,W=288,N=W*220,mem=()=>X.memory.buffer,dec=new TextDecoder();
const str=p=>{const b=new Uint8Array(mem(),p);return dec.decode(b.subarray(0,b.indexOf(0)))},u8=k=>new Uint8Array(mem(),X.t_ptr(k),N);
X.init(0,3);X.recolor();X.charset();X.resize(1280,800,11,20);X.zoom(11,20);
const start=(s,l)=>{if(X.get(5)==1){X.act(16);X.act(20)}else if(X.get(5)>1)X.act(12);const b=new Uint8Array(mem(),X.seed_ptr(),16);b.fill(0);[...s].forEach((c,i)=>b[i]=c.charCodeAt(0));X.set_len(l);X.act(74)};
const ALL=(1<<17)-1;
if(process.argv[2]){X.set_lex(+(process.argv[4]??ALL));start(process.argv[2],+process.argv[3]);for(let i=1;i<X.t_n(3);i++){const t=str(X.t_ins(i));if(t)console.log('napis:',t)}for(let i=1;i<=X.get(34);i++)console.log('notatka:',str(X.t_note(i)));console.log('map',X.get(35));process.exit()}
let ins=0,bad=0,notes=0,empty=0,maps=0,why={};const THING={'krzemień':[2,3],'oliwa':[2,1],'grzyb':[2,2]},DIR={'na północ':[0,-1],'na południe':[0,1],'na wschód':[1,0],'na zachód':[-1,0]};
for(let s=0;s<120;s++){const len=[100,200,400,900][s%4];X.set_lex(ALL);start('s'+s,len);const T=u8(0).slice(),G=u8(2).slice(),O=u8(1).slice(),C=u8(8).slice();
 for(let i=1;i<X.t_n(3);i++){const t=str(X.t_ins(i));if(!t)continue;ins++;const at=X.t_insat(i);
  for(const f of t.slice(t.indexOf('„')+1,t.indexOf('”')).split(', ')){const th=Object.keys(THING).find(k=>f.startsWith(k)),d=Object.keys(DIR).find(k=>f.endsWith(k));
   const hit=j=>th?G[j]==THING[th][1]:f.startsWith('Artefakt')?G[j]==6:f.startsWith('woda')?T[j]==4||T[j]==10:f.startsWith('korzenie')?T[j]==6:f.startsWith('komnata')?T[j]==11:f.startsWith('kryształ')?O[j]==2:f.startsWith('kruchy')?C[j]>0:f.startsWith('tajne')?T[j]==13:f.startsWith('ogień')?G[j]==7||O[j]==1:f.startsWith('człowiek')?O[j]==3:false;
   let ok=false;for(let j=0;j<N&&!ok;j++){if(!hit(j))continue;const dx=(j%W-(at%W))*.6,dy=(j/W|0)-(at/W|0);if(d){const[a,b]=DIR[d];ok=a?dx*a>0&&Math.abs(dx)>=Math.abs(dy)-1.3:dy*b>0&&Math.abs(dy)>=Math.abs(dx)-1.3}else ok=true}
   if(!ok){bad++;why[f]=(why[f]||0)+1}}}
 notes+=X.get(34);maps+=X.get(35);for(let i=1;i<=X.get(34);i++)if(!str(X.t_note(i)))empty++}
console.log('napisów',ins,'nieprawdziwych',bad,why,'| notatek',notes,'pustych',empty,'| map',maps);
