// Ryzyka: iskra z lampki na trawie (rzadziej przy krótkim knocie, ale nie nigdy), „?” tylko tam, gdzie coś jest, nieznany kamień po ciemku.
import fs from 'fs';
const X=(await WebAssembly.instantiate(fs.readFileSync('core.wasm'))).instance.exports,W=288,N=W*220,mem=()=>X.memory.buffer;
const u8=k=>new Uint8Array(mem(),X.t_ptr(k),N);
X.init(0,3);X.recolor();X.charset();X.resize(1280,800,11,20);X.zoom(11,20);
const start=(s,l)=>{if(X.get(5)==1){X.act(16);X.act(20)}else if(X.get(5)>1)X.act(12);const b=new Uint8Array(mem(),X.seed_ptr(),16);b.fill(0);[...s].forEach((c,i)=>b[i]=c.charCodeAt(0));X.set_len(l);X.act(74)};
const bad=[];
// 1. „?” (odd) nigdy nie stoi na gołej skale
{let odd=0,empty=0;for(let s=0;s<40;s++){start('o'+s,[100,300][s%2]);X.t_set(3,0);X.act(4);X.act(4);const T=u8(0),O=u8(1),G=u8(2),M=u8(4),C=u8(8),D=u8(6);
  for(let i=0;i<N;i++)if(D[i]){odd++;if(!(G[i]||O[i]||M[i]||C[i]||[3,4,10,2,12,6,7,14].includes(T[i])))empty++}}
 console.log('znaków zapytania',odd,'na samej skale',empty);if(!odd)bad.push('brak „?” w ogóle');if(empty)bad.push('„?” na gołej skale: '+empty)}
// 2. iskra z lampki na trawie
{const run=wick=>{let n=0,hit=0;for(let s=0;s<80;s++){start('t'+s,[100,300][s%2]);X.t_set(0,300);X.t_set(3,1);if(wick)X.act(10);
   const T=u8(0),cells=[];for(let i=W*3;i<N-W*3&&cells.length<25;i++)if(T[i]==2&&cells.every(c=>Math.abs(c-i)>W*3&&Math.abs(c%W-i%W)>6||Math.abs(c-i)>W*8))cells.push(i);
   for(const c of cells){X.t_set(6,0);X.t_set(0,300);X.t_set(1,c);X.act(4);n++;if(X.tile(c%W,c/W|0)>>16&1)hit++;if(X.get(5)>1)start('t'+s,100)}}return[n,hit]};
 const[a,ha]=run(0),[b,hb]=run(1);console.log('trawa: pełny knot',ha,'/',a,'| krótki knot',hb,'/',b);
 if(ha<a*.02||ha>a*.1)bad.push('zapłon przy pełnym knocie poza zakresem: '+ha+'/'+a);if(!hb)bad.push('krótki knot nigdy nie iskrzy');if(hb>=ha)bad.push('krótki knot nie jest bezpieczniejszy')}
// 3. nieznany kamień po ciemku (każda próba w innej jaskini, żeby losowanie nie powtarzało się od ziarna)
{const trial=lamp=>{let n=0,dead=0,how={};for(let t=0;t<400;t++){start('k'+t,300);const T=u8(0),G=u8(2),r=new Int32Array(mem(),X.t_ptr(5),X.t_n(0));let c=-1;
   for(let k=r.length>>1;k<r.length-3;k++)if(T[r[k]]==1&&T[r[k]+1]==1&&!G[r[k]]&&!G[r[k]+1]){c=r[k];break}if(c<0)continue;
   X.t_set(0,300);X.t_set(3,0);G[c+1]=9;X.t_set(1,c);if(lamp)X.t_set(3,1);X.act(3);n++;
   if(X.get(5)>1){dead++;how[X.get(5)]=(how[X.get(5)]||0)+1}}return[n,dead,how]};
 const[n,d,how]=trial(0),[n2,d2]=trial(1);console.log('kamień po ciemku: zgonów',d,'/',n,JSON.stringify(how),'| przy lampce zgonów',d2,'/',n2);
 if(d<n*.05||d>n*.2)bad.push('zgony po ciemku poza zakresem: '+d+'/'+n);if(d2)bad.push('zgon na oświetlonym kamieniu');if(!(how[7]&&how[8]))bad.push('brakuje któregoś ze zgonów 7/8')}
if(bad.length){console.log(bad.join('\n'));process.exit(1)}
