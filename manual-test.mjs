import fs from 'fs';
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
console.log('instrukcja:',Math.round(h.length/1024),'KB, klawisze',keys.join(''));if(bad.length){console.log(bad.join('\n'));process.exit(1)}
