import fs from 'fs';
// Plecak: wszystko leży na dnie, wkłada się od góry, trzy warstwy odcinają od rzeczy, a głębiej coraz mniej widać.
const X=(await WebAssembly.instantiate(fs.readFileSync('core.wasm'))).instance.exports,W=288,N=W*220,BW=4,BH=5,mem=()=>X.memory.buffer,dec=new TextDecoder(),bad=[];
const str=p=>{const b=new Uint8Array(mem(),p);return dec.decode(b.subarray(0,b.indexOf(0)))},u8=k=>new Uint8Array(mem(),X.t_ptr(k),N),log=()=>X.get(26)?str(X.t_log(0)):'';
X.init(0,3);X.recolor();X.charset();X.resize(1280,800,11,20);X.zoom(11,20);
const start=s=>{if(X.get(5)==1){X.act(16);X.act(20)}else if(X.get(5)>1)X.act(12);const b=new Uint8Array(mem(),X.seed_ptr(),16);b.fill(0);[...s].forEach((c,i)=>b[i]=c.charCodeAt(0));X.set_len(300);X.act(74);
 const T=u8(0),G=u8(2),O=u8(1),r=new Int32Array(mem(),X.t_ptr(5),X.t_n(0));const c=r.slice(r.length>>1).find(i=>T[i]==1&&!G[i]&&!O[i]);X.t_set(4,0);X.t_set(1,c);X.t_set(11,s.charCodeAt(1)&1?4:2);SH[6]=[,,,,['xx','xx','xx'],,,['x..','x..','x..','xxx'],['.x.','xxx','.x.']][X.t_trait(4)];calm()};
const calm=()=>{X.t_set(0,300);X.t_set(3,1);X.t_set(6,0);X.t_set(5,0)};
// własne, niezależne od gry kształty i reguły
const dot=['x'],bar=['x','x','x'],ell=['x.','x.','xx'],SH={1:ell,2:['xxx','.x.'],3:dot,4:dot,5:bar,7:bar,8:bar,9:ell,10:['xxxx','xxxx','.xx.','.xx.','.xx.'],11:dot,12:dot,13:dot,14:['xx','xx'],15:dot};
const turn=s=>[...s[0]].map((_,x)=>s.map(r=>r[x]).reverse().join('')),shape=(k,r)=>{let s=SH[k];for(;r--;)s=turn(s);const o=[];s.forEach((l,y)=>[...l].forEach((c,x)=>c=='x'&&o.push([x,y])));return o};
const items=()=>[...Array(X.get(1)).keys()].map(e=>{const v=X.bag_at(e),k=v&31,x=v>>5&15,y=v>>9&15,r=v>>13&3;return{e,k,x,y,r,c:shape(k,r).map(([a,b])=>[a+x,b+y])}});
const grid=l=>{const g=Array.from({length:BH},()=>Array(BW).fill(-1));for(const i of l)for(const[x,y]of i.c){if(x>=BW||y>=BH)return null;if(g[y][x]>=0)return null;g[y][x]=i.e}return g};
const check=w=>{const l=items(),g=grid(l);if(!g){bad.push(w+': rzeczy nachodzą na siebie');return l}const ok=new Set();for(let up=1;up;){up=0;for(const i of l)if(!ok.has(i.e)&&i.c.some(([x,y])=>y==BH-1||(g[y+1][x]!=i.e&&ok.has(g[y+1][x])))){ok.add(i.e);up=1}}
 if(ok.size<l.length)bad.push(w+': coś wisi w powietrzu '+JSON.stringify(l.map(i=>[i.k,i.x,i.y,i.r])));for(const i of l){i.cov=0;for(let y=0;y<i.y;y++)i.cov+=g[y].some(v=>v>=0&&v!=i.e);if(X.t_cover(i.e)!=i.cov)bad.push(w+': warstwy '+X.t_cover(i.e)+' zamiast '+i.cov)}return l};
const land=(l,k,r,x)=>{const g=grid(l),c=shape(k,r);let y=-1;for(;;y++)if(c.some(([a,b])=>{const X_=a+x,Y=b+y+1;if(X_>=BW||Y>=BH)return 1;for(let q=0;q<=Y;q++)if(g[q][X_]>=0)return 1}))return y};
let rng=11;const rnd=n=>(rng=(rng*1103515245+12345)&0x7fffffff,(rng>>8)%n),same=(a,b)=>JSON.stringify(a.map(i=>[i.k,i.x,i.y,i.r]))==JSON.stringify(b.map(i=>[i.k,i.x,i.y,i.r]));
let put=0,left=0,noFit=0,moved=0,deny=0,buried=0,drops=0,max=0;const kinds=[3,4,12,15,5,8,1,9,14,3,4,12,6,2,10];
for(let s=0;s<30;s++){start('b'+s);
 for(let q=0;q<90&&X.get(5)==1&&bad.length<9;q++){calm();const w='b'+s+'/'+q,l=check(w),t=X.get(3),what=rnd(10);
  if(what<5){const k=kinds[rnd(kinds.length)];X.t_set(5,k);X.act(5);
   if(X.get(10)!=4){noFit++;for(let r=0;r<4;r++)for(let x=0;x<BW;x++)if(shape(k,r).every(([a])=>a+x<BW)&&land(l,k,r,x)>=0){bad.push(w+': miejsce było, a nie wzięło '+k);r=x=9}if(X.get(3)!=t)bad.push(w+': odmowa kosztuje turę');continue}
   for(let n=rnd(7);n--;)X.act([1,3,15,0][rnd(4)]);const h=items().at(-1),y=land(l,k,h.r,h.x);if(X.get(3)!=t)bad.push(w+': układanie w ręku zabiera czas');
   if(rnd(5)==0){X.act(11);left++;if(X.get(10)||X.get(3)!=t||!same(items(),l)||(X.tile(X.get(8),X.get(9))>>8&31)!=k)bad.push(w+': zostawienie zmieniło plecak albo ziemię');continue}
   X.act(12);if(y<0){if(X.get(10)!=4||X.get(3)!=t)bad.push(w+': weszło tam, gdzie nie ma drogi');X.act(11);continue}
   put++;const m=items().at(-1);if(m.y!=y||m.x!=h.x||X.get(10)||X.get(3)!=t+1||(X.tile(X.get(8),X.get(9))>>8&31))bad.push(w+': wylądowało '+[m.x,m.y]+' zamiast '+[h.x,y]+' albo zły koszt '+(X.get(3)-t));check(w+' po');continue}
  if(!l.length)continue;const i=l[rnd(l.length)];max=Math.max(max,i.cov);
  if(what<7){X.act(21+i.e);X.act(9);if(i.cov>2){deny++;if(X.get(10)||X.get(3)!=t)bad.push(w+': dało się chwycić zasypane');continue}
   if(X.get(10)!=4){bad.push(w+': nie chwyciło '+i.cov);continue}for(let n=rnd(6);n--;)X.act([1,3,15][rnd(3)]);if(X.get(3)!=t)bad.push(w+': przesuwanie zabiera czas');
   if(rnd(3)==0){X.act(11);if(!same(items(),l)||X.get(3)!=t)bad.push(w+': cofnięcie nie przywróciło układu');continue}
   X.act(12);if(X.get(10)==4){X.act(11);continue}moved++;if(X.get(3)-t!=(same(items(),l)?0:1))bad.push(w+': koszt przełożenia '+(X.get(3)-t));check(w+' przełożone')}
  else{X.act(21+i.e);X.act(7);if(i.cov>2){buried++;if(X.get(1)!=l.length||X.get(3)!=t||!log().startsWith('Nie sięgasz'))bad.push(w+': upuściło zasypane');X.act(6);if(X.get(1)!=l.length||X.get(3)!=t||!log().startsWith('Nie sięgasz'))bad.push(w+': użyło zasypanego')}
   else{drops++;if(X.get(1)!=l.length-1)bad.push(w+': nie upuściło');check(w+' upuszczone')}}}}
console.log('plecak: schowane',put,'zostawione',left,'bez miejsca',noFit,'przełożone',moved,'upuszczone',drops,'odmowy przy zasypanych',deny+buried,'najwięcej warstw',max);
if(put<300||moved<80||deny+buried<40||max<4)bad.push('za mało prób');
// rzecz na dnie pod rosnącą wieżą: nazwa pewna, potem domysł, potem sam kształt; odłamek pod trzema warstwami nie świeci na zewnątrz
const into=(k,x,rot)=>{calm();X.t_set(5,k);X.act(5);for(let n=0;n<4&&items().at(-1).r!=rot;n++)X.act(15);for(let n=0;n<4;n++)X.act(1);for(let n=0;n<x;n++)X.act(3);X.act(12)};
start('n');into(3,0,0);const names=[];for(let n=0;n<=4;n++){calm();names.push(str(X.t_named(0)));if(n<4)into(4,1,0),n==0&&into(4,1,0)}
console.log('krzemień pod warstwami:',names.join(' → '));if(names.slice(0,2).some(n=>n!='krzemień')||names[4]!='coś małego')bad.push('nazwy: '+names);
{let glow=[];for(const h of[3,4]){start('s');into(11,0,0);for(let n=0;n<h;n++)into(4,1,0);X.t_set(3,0);X.act(4);glow.push(+X.light_at(X.get(8),X.get(9)).toFixed(2)+'/'+X.t_cover(0))}console.log('odłamek, światło/warstwy:',glow.join(' '));const[a,b]=glow.map(parseFloat);if(!(a>b+.05))bad.push('zasypany odłamek świeci: '+glow)}
if(bad.length){console.log(bad.slice(0,12).join('\n'));process.exit(1)}
