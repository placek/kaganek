import fs from 'fs';import{gunzipSync}from'zlib';
// Instrukcja: zbudowana w całości, bez pustych miejsc, a każdy odnośnik ma dokąd prowadzić; wymienione klawisze działają w grze.
const h=fs.readFileSync(process.env.MANUAL||'instrukcja.html','utf8'),page=fs.readFileSync('page.html','utf8'),core=fs.readFileSync('core.c','utf8'),bad=[];
if(/@@/.test(h))bad.push('niewypełnione: '+h.match(/@@.{0,20}/)[0]);
for(const[,id]of h.matchAll(/href="#(\w+)"/g))if(!h.includes(`id="${id}"`))bad.push('brak rozdziału '+id);
for(const n of['FUEL_MAX','FUEL_FLASK','TORCH_TURNS','PIT_TURNS','NOTE_TURNS','MAP_TURNS']){const v=core.match(new RegExp(`#define ${n}\\s+(\\d+)`))[1];if(!h.slice(h.indexOf("$('bars')")).includes(','+v+','))bad.push('zła liczba '+n)}
const keys=[...new Set([...h.matchAll(/<kbd>([A-Z])<\/kbd>/g)].map(m=>m[1]))];for(const k of keys)if(!page.includes('Key'+k+':')&&!page.includes("'Key"+k+"'"))bad.push('klawisz '+k+' nic nie robi');
for(const[,k]of page.matchAll(/Key([A-Z]):/g))if(!keys.includes(k))bad.push('instrukcja nie zna klawisza '+k);
// Każda rzecz, którą można nieść, ma w tabeli swój wiersz i ten sam znak, co na mapie; każdy teren jest w legendzie.
const own=[...core.slice(core.indexOf('K[IN_]=')).split('}};')[0].matchAll(/\{"([^"]+)","[^"]*",(?:'(.)'|0x([0-9A-F]+))/g)].map(m=>[m[1],m[2]||String.fromCodePoint(parseInt(m[3],16))]).filter(m=>m[0]!=='stara kartka');if(own.length!==15)bad.push('nie umiem odczytać listy rzeczy z core.c');
const row=h.split('\n').find(l=>l.startsWith("$('items')"));for(const[name,g]of own)if(!row.split('], [').some(r=>r.includes(`"${g}", "`)&&r.includes(`"${name}"`)))bad.push(`instrukcja nie zna rzeczy: ${name} (${g})`);
const leg=h.slice(h.indexOf("$('legend')"),h.indexOf("$('bars')"));for(const w of['skała','dno','porosty','pnącza','stemple','korzenie','olej','woda','ogień','zawał','popiół','wyjście','szczelina','kryształ','ognisko','mik','znaki','ognik','strop'])if(!leg.includes(w))bad.push('legenda nie zna: '+w);
// Barwy: tylko z palety, więc poza schematami i wydrukiem nie ma w źródle żadnego koloru na sztywno.
const src=fs.readFileSync('manual/page.html','utf8'),fixed=src.replace(/@media print\{[\s\S]*?\n\}/,'').match(/#[0-9a-f]{6}\b|#(?!000)[0-9a-f]{3}\b(?=[;,)}'"])/gi);if(fixed)bad.push('barwa na sztywno: '+fixed.slice(0,5));
for(const n of['gruvbox','nord','solarized'])if(!h.includes(`'${n}':`))bad.push('instrukcja nie zna schematu '+n);
// Obrazy: każda scena daje się ustawić i pokazuje to, co obiecuje podpis.
const X=(await WebAssembly.instantiate(gunzipSync(Buffer.from(h.match(/Uint8Array\.from\(atob\("([^"]+)"\),c=>c\.charCodeAt\(0\)\)\]\)\.stream/)[1],'base64')))).instance.exports;
const{SCENES,stage}=new Function(h.match(/\/\/ <<sceny[^\n]*\n([\s\S]*?)\/\/ >>/)[1]+';return{SCENES,stage}')(),used=[...h.matchAll(/data-scene="(\w+)"/g)].map(m=>m[1]),N=288*220,u8=k=>new Uint8Array(X.memory.buffer,X.t_ptr(k),N);
if([...used].sort().join()!==Object.keys(SCENES).sort().join())bad.push('sceny i obrazy się nie zgadzają: '+used);
X.charset();X.recolor();X.init(1,1);X.resize(1280,800,11,20);X.zoom(11,20);
const glow={};
for(const n of used){const s=SCENES[n];stage(X,s);for(let k=0;k<8;k++)X.frame(.1);const me=X.get(9)*288+X.get(8),T=u8(0),sum=(a,f)=>a.reduce((q,v,i)=>q+(f(v,i)?1:0),0),near=i=>Math.abs(i%288-me%288)<8&&Math.abs((i/288|0)-(me/288|0))<6,L=new Float32Array(X.memory.buffer,X.t_ptr(7),N*3);
 glow[n]=sum(T,(_,i)=>u8(20)[i]&&L[i*3]+L[i*3+1]+L[i*3+2]>.15);const ok={woda:sum(T,(t,i)=>near(i)&&[3,4,10].includes(t))>12,ogien:sum(u8(22),v=>v>0)>2,szkic:sum(u8(16),v=>v>0)>150}[n]??true;
 if(X.get(5)!==1||[0,13].includes(T[me])||!ok)bad.push(`obraz ${n} nie pokazuje tego, co powinien (pole ${T[me]})`)}
if(!(glow.knot>glow.krotki&&glow.krotki>glow.grzyb&&glow.grzyb>=glow.oczy&&glow.barwa_lampka>20&&glow.barwa_grzyb>5&&glow.barwa_krysztal>5&&glow.snop>15))bad.push('światło na obrazach nie zgadza się z podpisami: '+JSON.stringify(glow));
// Przykład zagadki: zdania są takie jak w grze, a z ciał, stempla i kartek wynika dokładnie jedno rozwiązanie, to z arkusza.
{const story=fs.readFileSync('story.c','utf8'),forms=[0,1].map(g=>story.replace(/<([^|<>]*)\|([^<>|]*)>/g,(_,m,f)=>g?f:m)),IT=['rylec','kompas','flakoniki','młotek'],ex=h.slice(h.indexOf('id="przyklad"'),h.indexOf('id="odkrycia"'));
 const cards=[...ex.matchAll(/<li data-fakt="([^"]+)">„([^”]+)” <small>([^<]+)<\/small>/g)].map(m=>({f:m[1].split('/'),t:m[2],mark:m[3]})),who=[...new Set(cards.map(c=>c.f[1]))],sheet=[...ex.matchAll(/<dd>([^<]+)<\/dd>/g)].map(m=>m[1]);
 const splint=ex.match(/<li>(Złamany stempel[^<]+)/)[1],fell=[...story.slice(story.indexOf('*const D[4]')).matchAll(/"(Złamany stempel[^"]+)"/g)].findIndex(m=>m[1]===splint),bodies=[...ex.matchAll(/<li>Leży tu ktoś ([^<]+?), ([^<]+)\.<\/li>/g)].map(m=>({it:IT.findIndex(t=>m[1].includes(t.slice(0,4))),at:m[2]}));
 if(cards.length!==5||who.length!==4||bodies.length!==3||bodies.some(b=>b.it<0)||fell<0)bad.push('przykład: nie umiem go odczytać');
 for(const c of cards){if(c.f[0]==='leży z'&&!bodies.some(b=>b.it===IT.indexOf(c.f[2])&&['wod','kryszta','ognisk'].some(w=>b.at.includes(w)&&c.t.includes(w))))bad.push('przykład: kartka nie zgadza się z ciałem: '+c.t);const t=c.t.replaceAll(c.f[1],'{X}').replace(/przy wypalonym ognisku|przy krysztale|nad wodą/,'{p}');if(!forms.some(s=>s.includes('"'+t+'"')))bad.push('przykład: gra nie zna już kartki: '+c.t);if(!story.includes('"'+c.mark+'"'))bad.push('przykład: gra nie zna już śladu: '+c.mark)}
 const perms=a=>a.length?a.flatMap((x,i)=>perms(a.filter((_,j)=>j!==i)).map(r=>[x,...r])):[[]],sol=[];
 for(const p of perms(who)){const has=(n,t)=>p[IT.indexOf(t)]===n,no=cards.filter(({f:[k,n,t]})=>!({'nie nosi':!has(n,t),'leży z':has(n,t),'zawalił':p[fell]===n,'nie zawalił':p[fell]!==n}[k]));if(no.length===1)sol.push([...p,p[fell],cards.indexOf(no[0])+1].join())}
 const told=ex.match(/a kłamie kartka (\d)/)?.[1];if(sol.length!==1||sol[0]!==[...sheet,told].join())bad.push('przykład: rozwiązania '+sol.join(' | ')+', a w arkuszu '+[...sheet,told])}
console.log('instrukcja: obrazów',used.length,Math.round(h.length/1024),'KB, klawisze',keys.join(''));if(bad.length){console.log(bad.join('\n'));process.exit(1)}
