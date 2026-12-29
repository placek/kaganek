import fs from 'fs';
// Otoczenie: skały i gatunki roślin są zawsze te same dla ziarna, nie zdradzają tajnych przejść, nie mylą się ze znakami rzeczy, a barwy zmieniają się ze światłem.
const X=(await WebAssembly.instantiate(fs.readFileSync('core.wasm'))).instance.exports,W=288,N=W*220,mem=()=>X.memory.buffer,dec=new TextDecoder(),bad=[],no=(c,s)=>{if(!c)bad.push(s)};
const u8=k=>new Uint8Array(mem(),X.t_ptr(k),N),str=p=>{const b=new Uint8Array(mem(),p);return dec.decode(b.subarray(0,b.indexOf(0)))};
X.init(0,3);X.recolor();X.charset();X.resize(1280,800,11,20);X.zoom(11,20);
const start=(s,l)=>{if(X.get(5)==1){X.act(16);X.act(20)}else if(X.get(5)>1)X.act(12);const b=new Uint8Array(mem(),X.seed_ptr(),16);b.fill(0);[...s].forEach((c,i)=>b[i]=c.charCodeAt(0));X.set_len(l);X.act(74)};
const WALL=0,GRASS=2,THICKET=6,TALL=12,DOOR=13,D=[-W,-1,W,1];
// 1. w każdej jaskini kilka skał, w całej puli wszystkie; każda roślina ma gatunek, porost pasuje do swojej skały, kępa jest jednogatunkowa
{const rocks=new Set(),kinds=new Set();let few=0;const LIME=[1,0,0,0,0,1,1,0],LL=[1,1,2,0,0,0,0];
 for(let s=0;s<60;s++){start('t'+s,[150,300,500][s%3]);const T=u8(0).slice(),L=u8(40).slice(),P=u8(41).slice(),near=new Set();
  for(let i=W;i<N-W;i++){if(!T[i]&&D.some(d=>T[i+d]==1)){near.add(L[i]);rocks.add(L[i])}
   if([GRASS,THICKET,TALL].includes(T[i])){const p=P[i];kinds.add(p);if(T[i]==GRASS?!(p>=1&&p<=7):T[i]==TALL?!(p>=16&&p<22):!(p>=32&&p<39)){bad.push(`t${s}: roślina bez gatunku ${T[i]} ${p}`);break}
    for(const d of D)if(T[i+d]==T[i]&&P[i+d]!=p){bad.push(`t${s}: kępa z dwóch gatunków`);break}}
   if(P[i]>=1&&P[i]<=7&&T[i]!=GRASS)bad.push(`t${s}: porost poza porostami`)}
  if(near.size<2)few++;
  start('x',150);start('t'+s,[150,300,500][s%3]);no(!Buffer.compare(Buffer.from(L),Buffer.from(u8(40)))&&!Buffer.compare(Buffer.from(P),Buffer.from(u8(41))),`t${s}: otoczenie zależy od poprzedniej gry`)}
 console.log('otoczenie: skał',rocks.size,'gatunków',kinds.size,'| jaskiń z jedną skałą',few);no(rocks.size==8&&kinds.size==20&&few<6,'za mało odmian')}
// 2. tajne przejście z daleka wygląda i nazywa się jak ściana (szczelinę widać dopiero z sąsiedniego pola)
{let n=0;for(let s=0;s<60;s++){start('d'+s,300);const T=u8(0);X.t_set(0,300);X.t_set(3,1);X.t_set(4,0);for(let i=W;i<N-W&&n<40;i++){if(T[i]!=DOOR)continue;const e=D.find(d=>T[i+d]==1&&T[i+2*d]==1&&T[i+3*d]==1);if(!e)continue;const f=i+3*e;X.t_set(1,f);X.frame(.02);const a=[str(X.t_look(i)),X.t_mcell(i,0),X.t_mcell(i,1),X.t_mcell(i,2)];T[i]=WALL;X.t_set(1,f);X.frame(0);const b=[str(X.t_look(i)),X.t_mcell(i,0),X.t_mcell(i,1),X.t_mcell(i,2)];T[i]=DOOR;n++;if(a.join()!=b.join())bad.push(`d${s}: przejście widać: ${a} / ${b}`)}}
 console.log('tajnych przejść porównanych ze ścianą',n);no(n>10,'za mało przejść '+n)}
// 3. znaki skał i roślin nie znaczą nic innego: ani rzeczy, ani przedmiotów, ani napisów
{const src=fs.readFileSync('teren.c','utf8').split('enum {K_LICH')[0],core=fs.readFileSync('core.c','utf8'),story=fs.readFileSync('story.c','utf8');const lit=t=>[...t.matchAll(/0x([0-9A-F]{2,4})|'(.)'/g)].map(m=>m[1]?String.fromCharCode(parseInt(m[1],16)):m[2]);
 const env=new Set([...src.matchAll(/\{((?:0x[0-9A-F]+|'.')(?:,(?:0x[0-9A-F]+|'.'))+)\}/g)].flatMap(m=>lit(m[1])));
 const items=[...core.matchAll(/^  \{"[^"]+","[^"]+",(0x[0-9A-F]+|'.'),S_/gm)].flatMap(m=>lit(m[1])),signs=[...story.matchAll(/^  \{"(.)","/gm)].map(m=>m[1]);no(items.length>10&&signs.length>10&&env.size>20,'nie widzę znaków: '+[items.length,signs.length,env.size]);
 for(const g of [...items,...signs,...'@x♦╨╥?~≈∽&^‼▌┼+<≡/='])no(!env.has(g),`znak „${g}” znaczy też co innego`)}
// 4. światło: w lampce czerwony piaskowiec jest jaśniejszy od łupku, a przy grzybie i ogniku odwrotnie; przy krysztale gaśnie zielony serpentynit
{const l=(r,z)=>.3*X.t_rock(r,z,0)+.59*X.t_rock(r,z,1)+.11*X.t_rock(r,z,2),LAMP=0,SHROOM=1,CRYSTAL=2,WISP=3,q=(a,b,z)=>+(l(a,z)/l(b,z)).toFixed(2);
 const r=[q(1,2,LAMP),q(1,2,SHROOM),q(1,2,WISP),q(6,7,LAMP),q(6,7,CRYSTAL)];console.log('piaskowiec do łupku: lampka, grzyb, ognik | marmur do serpentynitu: lampka, kryształ',r.join(' '));
 no(r[0]>1.15&&r[1]<.9&&r[2]<.9&&r[4]>r[3]*1.1,'barwy nie zmieniają się ze światłem: '+r)}
// 5. nazwy
{const names=new Set();for(let s=0;s<40;s++){start('n'+s,300);X.t_set(0,900);X.t_set(4,0);X.t_set(3,1);const T=u8(0);for(let i=W*3;i<N-W*3;i++){if(![GRASS,TALL,THICKET,WALL].includes(T[i]))continue;if(names.has(T[i]+'/'+(T[i]?u8(41)[i]:u8(40)[i])))continue;const f=D.map(d=>i+d).find(j=>T[j]==1&&!u8(2)[j]);if(!f)continue;X.t_set(1,f);X.frame(.02);const t=str(X.t_look(i));if(/^(skała, |suche porosty, |suche pnącza, |suche korzenie )/.test(t)){names.add(T[i]+'/'+(T[i]?u8(41)[i]:u8(40)[i]));names.add(t)}}}
 const t=[...names].filter(s=>!/^\d+\//.test(s));console.log(t.join(' | '));no(t.length==28,'nazw '+t.length+' z 28')}
if(bad.length){console.log(bad.slice(0,20).join('\n'));process.exit(1)}
