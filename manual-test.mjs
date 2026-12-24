import fs from 'fs';
// Instrukcja: zbudowana w całości, bez pustych miejsc, a każdy odnośnik ma dokąd prowadzić; wymienione klawisze działają w grze.
const h=fs.readFileSync(process.env.MANUAL||'instrukcja.html','utf8'),page=fs.readFileSync('page.html','utf8'),core=fs.readFileSync('core.c','utf8'),bad=[];
if(/@@/.test(h))bad.push('niewypełnione: '+h.match(/@@.{0,20}/)[0]);
for(const[,id]of h.matchAll(/href="#(\w+)"/g))if(!h.includes(`id="${id}"`))bad.push('brak rozdziału '+id);
for(const n of['FUEL_MAX','FUEL_FLASK','TORCH_TURNS','PIT_TURNS','NOTE_TURNS','MAP_TURNS']){const v=core.match(new RegExp(`#define ${n}\\s+(\\d+)`))[1];if(!h.slice(h.indexOf("$('bars')")).includes(','+v+','))bad.push('zła liczba '+n)}
const keys=[...new Set([...h.matchAll(/<kbd>([A-Z])<\/kbd>/g)].map(m=>m[1]))];for(const k of keys)if(!page.includes('Key'+k+':'))bad.push('klawisz '+k+' nic nie robi');
for(const[,k]of page.matchAll(/Key([A-Z]):/g))if(!keys.includes(k))bad.push('instrukcja nie zna klawisza '+k);
console.log('instrukcja:',Math.round(h.length/1024),'KB, klawisze',keys.join(''));if(bad.length){console.log(bad.join('\n'));process.exit(1)}
