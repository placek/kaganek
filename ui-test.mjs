import fs from 'fs';
// Interfejs: żaden krok nie jest połykany, przytrzymany klawisz staje przed groźnym polem, przycisk na ekranie robi to, co obiecuje, a plecak po włożeniu zostaje otwarty.
const X=(await WebAssembly.instantiate(fs.readFileSync('core.wasm'))).instance.exports,W=288,N=W*220,mem=()=>X.memory.buffer,dec=new TextDecoder(),bad=[];
const u8=k=>new Uint8Array(mem(),X.t_ptr(k),N),me=()=>X.get(9)*W+X.get(8),str=p=>{const b=new Uint8Array(mem(),p);return dec.decode(b.subarray(0,b.indexOf(0)))},log=n=>str(X.t_log(n||0));
const D=[-W,-1,W,1],ROCK=[0,9,13,14],no=(c,s)=>{if(!c)bad.push(s)};
X.init(0,3);X.recolor();X.charset();
const LAY={szeroki:()=>{X.resize(1280,800,11,20);X.set_touch(0,0);X.zoom(11,20)},pionowo:()=>{X.resize(780,1688,19,35);X.set_touch(1,0);X.zoom(19,35)},poziomo:()=>{X.resize(1688,780,20,37);X.set_touch(2,0);X.zoom(20,37)},strzałki:()=>{X.resize(780,1688,19,35);X.set_touch(1,1);X.zoom(19,35)},'poziomo ze strzałkami':()=>{X.resize(1688,780,20,37);X.set_touch(2,1);X.zoom(20,37)}};
const start=s=>{X.act(11);X.act(11);if(X.get(40))X.act(11);if(X.get(5)==1){X.act(16);X.act(20)}else if(X.get(5)>1)X.act(20);const b=new Uint8Array(mem(),X.seed_ptr(),16);b.fill(0);[...s].forEach((c,i)=>b[i]=c.charCodeAt(0));X.set_len(200);X.act(74);if(X.get(5)!=1)throw Error('brak startu '+s)};
// równe, puste miejsce: skalne dno 9×9 wokół gracza, z dala od wszystkiego
const arena=s=>{start(s);const r=new Int32Array(mem(),X.t_ptr(5),X.t_n(0)),c=r[r.length>>1],T=u8(0);for(let y=-4;y<=4;y++)for(let x=-4;x<=4;x++){const i=c+y*W+x;T[i]=1;u8(1)[i]=0;u8(2)[i]=0;u8(8)[i]=0;u8(4)[i]=0}X.t_set(4,0);X.t_set(0,300);X.t_set(3,1);X.t_set(1,c);return c};
const btns=()=>{const m=new Map();for(let y=4;y<X.t_scr(1);y+=8)for(let x=3;x<X.t_scr(0);x+=8){const a=X.t_hit(x,y);if(a>=0&&!m.has(a))m.set(a,[x,y])}return m};
for(const[lay,set]of Object.entries(LAY)){set();
 // 1. świeży ruch zawsze coś robi: zagrożenia nie zatrzymują, a przytrzymany klawisz staje tuż przed nimi
 for(const[name,put]of Object.entries({ogień:i=>{u8(0)[i]=2;X.t_burn(i,9)},woda:i=>u8(0)[i]=10,głębina:i=>u8(0)[i]=4,strop:i=>u8(8)[i]=1})){
  let c=arena('u');put(c+1);X.t_set(1,c);const t=X.get(3);no(X.swipe(3,0)==0&&me()==c&&X.get(3)==t,`${lay}: przytrzymany klawisz wszedł w: ${name}`);X.act(3);no(me()==c+1&&X.get(3)==t+1,`${lay}: krok połknięty: ${name}, ${log()}`)}
 {let c=arena('u');u8(0)[c-W]=9;X.t_set(1,c);no(X.swipe(0,0)==0&&X.get(5)==1,lay+': przytrzymany klawisz wyprowadził z jaskini');X.act(0);no(X.get(5)==3,lay+': wyjście nie działa za pierwszym razem')}
 // 2. głazy i kamień w szczelinie ustępują jednym ruchem, bez osobnej czynności
 {let c=arena('u');u8(0)[c+1]=14;X.t_set(1,c);const t=X.get(3);X.act(3);no(me()==c+1&&X.get(3)==t+5,`${lay}: głazy, tur ${X.get(3)-t}, ${log()}`)}
 {let c=arena('u');u8(0)[c+1]=13;X.t_set(1,c);const t=X.get(3);X.act(3);no(me()==c+1&&X.get(3)==t+2,`${lay}: szczelina, tur ${X.get(3)-t}, ${log()}`)}
 // 3. podniesienie, ułożenie i od razu użycie; na telefonie plecak zostaje otwarty
 {let c=arena('u');X.t_set(5,1);X.t_set(0,100);X.frame(.02);let b=btns();no(b.has(5),lay+': brak przycisku podnoszenia');X.act(5);X.frame(.02);b=btns();for(const a of[12,15,11,1,3])no(b.has(a),`${lay}: z rzeczą w ręku brak czynności ${a}`);const[x,y]=b.get(12);X.act(X.click(x,y));
  no(X.get(1)==1&&X.get(10)==0,lay+': nie włożyło');no(lay=='szeroki'||X.get(37)==1,lay+': plecak zamknął się po włożeniu');X.frame(.02);b=btns();for(const a of[6,7,9])no(b.has(a),`${lay}: po włożeniu brak czynności ${a}`);const f=X.get(0);X.act(X.click(...b.get(6)));no(X.get(0)>f&&X.get(1)==0,lay+': „użyj” zaraz po włożeniu nie dolało oliwy: '+log());
  if(lay!='szeroki'){no(X.get(37)==1,lay+': plecak zamknął się po użyciu');X.act(3);no(me()==c+1&&!X.get(37),lay+': otwarty plecak blokuje krok')}}
 // 4. upuszczenie na zajęte pole kładzie rzecz obok; pochodnia zapala się wprost z plecaka
 {let c=arena('u');X.t_set(2,3);X.t_set(5,4);X.act(21);X.act(7);no(X.get(1)==0&&u8(2)[c]==4&&D.some(d=>u8(2)[c+d]==3),lay+': nie odłożyło obok: '+log())}
 {let c=arena('u');X.t_set(2,7);X.act(21);X.act(6);no(X.get(1)==0&&u8(2)[c]==7&&X.tile(X.get(8),X.get(9))>>18&1,lay+': pochodnia nie zapłonęła: '+log())}
 // 5. klik w siebie podnosi, klik w dal prowadzi, klik obok to krok
 {let c=arena('u');X.t_set(5,3);const at=i=>X.t_xy(i),go=i=>{const v=at(i);return X.tap(v>>16,v&65535)};X.frame(.02);go(c);no(X.get(10)==4,lay+': klik w siebie nie podniósł');X.act(12);X.act(11);for(let i=0;i<8;i++)X.frame(.05);
  if(go(c+3*W+2)){for(let k=0;k<20&&X.walk();k++);}no(me()==c+3*W+2,lay+': marsz nie doszedł: '+(me()-c));const m=me();go(m-1);no(me()==m-1,lay+': klik obok to nie krok')}
 // 8. wersja gry stoi na ekranie początkowym i w pomocy, a pomoc ma przyciski znaków, trofeów i przekazania wyprawy
 {const all=()=>{X.frame(.02);let r='';for(let y=0;y<X.t_scr(3);y++)for(let x=0;x<X.t_scr(2);x++)r+=String.fromCharCode(X.t_ch(x,y)||32);return r},v='wersja '+fs.readFileSync('VERSION','utf8').trim();arena('u');X.act(16);no(all().includes(v),lay+': pomoc bez numeru wersji');let b=btns();for(const a of[11,20,90,92,95])no(b.has(a),`${lay}: w pomocy brak przycisku ${a}`);
  X.act(20);for(const m of[0,1,2,3]){X.set_slots(m,0);no(all().includes(v),lay+': ekran początkowy bez numeru wersji');b=btns();for(const a of[74,78,90,91,92,99])no(b.has(a),`${lay}: na ekranie początkowym brak ${a}`);no(b.has(96)==!!(m&1)&&b.has(97)==!!(m&2),`${lay}: wznawianie przy ${m}`)}X.act(97);no(X.get(41)==2&&X.get(41)==0,lay+': wznowienie nie prosi o zapis');X.set_slots(0,0)}
 // 9. rzecz pod stopami jest nazwana raz w opisie i raz na przycisku podnoszenia, a dziennik jej nie powtarza
 {const c=arena('u');u8(2)[c+1]=3;X.t_set(1,c);X.act(3);no(me()==c+1,lay+': nie wszedł na rzecz');for(let k=0;k<60;k++)X.frame(.05);let r='';for(let y=0;y<X.t_scr(3);y++){for(let x=0;x<X.t_scr(2);x++)r+=String.fromCharCode(X.t_ch(x,y)||32);r+='\n'}const n=(r.match(/pod stopami/gi)||[]).length,m=(r.match(/pochodnia|flakonik|krzemień/gi)||[]).length;no(n==1&&m==2,`${lay}: „Pod stopami” ${n} razy, nazwa rzeczy ${m} razy`)}
 // 10. kompas w plecaku: w rogu mapy strzałka ku północy, bez kompasu nic; znaki wszystkich stron świata mają swój rysunek
 {arena('u');const see=()=>{X.frame(.02);let r='';for(let y=0;y<X.t_scr(3);y++)for(let x=0;x<X.t_scr(2);x++)r+=String.fromCodePoint(X.t_ch(x,y)||32);return(r.match(/północ [▲►▼◄]/g)||[]).join()};no(see()=='',lay+': strzałka bez kompasu');X.t_set(2,16);no(see()=='północ '+'▲►▼◄'[X.t_geo(3)],`${lay}: kompas pokazuje „${see()}”`);for(const z of'☆☼◓◒')no(str(X.charset()).includes(z),'brak znaku '+z)}
 // 11. każdy przycisk ma obramówkę: linię od góry i z lewej w swoim polu, od dołu i z prawej w swoim albo sąsiednim; to, co nie jest przyciskiem, nie ma jej wcale
 {const NOT=a=>a<0||a===58||a===99||(a>=21&&a<=40)||a>=100;let n=0;const ck=w=>{X.frame(.02);const C=X.t_scr(2),R=X.t_scr(3),cw=X.t_scr(0)/C,ch=X.t_scr(1)/R,hit=(x,y)=>x<0||y<0||x>=C||y>=R?-9:X.t_hit((x+.5)*cw|0,(y+.5)*ch|0),e=(x,y)=>x<0||y<0||x>=C||y>=R?0:X.t_edge(x,y);
   for(let y=0;y<R;y++)for(let x=0;x<C;x++){const a=hit(x,y);if(NOT(a))continue;n++;const miss=[hit(x,y-1)!==a&&!(e(x,y)&1),hit(x-1,y)!==a&&!(e(x,y)&2),hit(x,y+1)!==a&&!(e(x,y+1)&1||e(x,y)&4),hit(x+1,y)!==a&&!(e(x+1,y)&2||e(x,y)&8)];if(miss.includes(true)){bad.push(`${lay}: ${w}, przycisk ${a} bez obramówki ${miss}`);return}}};
  arena('u');X.t_set(2,1);X.t_set(5,3);ck('gra');if(lay!='szeroki'){X.act(56);ck('plecak');X.act(56);X.act(58);ck('dziennik');X.act(58)}X.act(5);ck('układanie');X.act(11);X.act(57);ck('zagadka');X.act(11);X.act(16);ck('pomoc');X.act(90);ck('trofea');X.act(11);X.act(16);X.act(20);ck('ekran początkowy');no(n>60,lay+': za mało sprawdzonych przycisków '+n)}
 // 7. bez liczb i procentów: na szerokim ekranie cyfra to tylko klawisz rzeczy w plecaku; oliwa stoi w naczyniu i jej poziom rośnie z zapasem
 {const c=arena('u');for(const k of[1,3,7])X.t_set(2,k);X.t_set(5,3);X.act(4);X.act(4);const rows=()=>{X.frame(.02);const o=[];for(let y=0;y<X.t_scr(3);y++){let r='';for(let x=0;x<X.t_scr(2);x++)r+=String.fromCharCode(X.t_ch(x,y)||32);o.push(r)}return o};
  const side=X.t_scr(2)-28,num=(o,w)=>o.forEach((r,y)=>[...r].forEach((q,x)=>{if(/[0-9%]/.test(q)&&!(lay=='szeroki'&&x>side&&y>6))bad.push(`${lay}: ${w} pokazuje „${r.trim()}”`)}));
  num(rows(),'gra');let was=-1;for(const f of[0,1,30,75,150,225,300]){X.t_set(0,f);X.t_set(3,1);let v=0;for(const r of rows())for(const q of r)if(q>='\u2581'&&q<='\u2588')v+=q.charCodeAt(0)-0x2580;if(was>=0&&v<=was)bad.push(`${lay}: poziom oliwy nie rośnie przy ${f}: ${was} → ${v}`);was=v}
  if(lay!='szeroki'){X.act(56);num(rows(),'plecak');X.act(56);X.act(58);num(rows(),'dziennik');X.act(58)}X.act(57);num(rows(),'zagadka');X.act(11)}
 // 6. każdy przycisk widoczny na ekranie da się nacisnąć i nic nie rzuca wyjątku; przycisk wyróżniony nie kończy się samą odmową
 for(let s=0;s<12;s++){const c=arena('p'+s);for(const k of[1,3,7,12,4].slice(0,1+s%5))X.t_set(2,k);if(s&1)X.t_set(5,3);if(s&2){u8(0)[c+2]=6;u8(0)[c+1]=6}if(s&4)X.t_set(0,60);X.t_set(1,c);
  if(lay!='szeroki'&&s%3==0)X.act(56);X.frame(.02);for(const a of btns().keys()){if([20,92,16,17,18].includes(a))continue;const l=X.get(26),t=X.get(3);try{X.act(a);X.frame(.02);if(!X.t_clean())throw Error('niedomalowany obraz')}catch(e){bad.push(`${lay} p${s} przycisk ${a}: ${e.message}`)}if(X.get(40)||X.get(38))X.act(11);if(X.get(5)!=1)break}}}
console.log('interfejs: układów',Object.keys(LAY).length,'błędów',bad.length);if(bad.length){console.log(bad.slice(0,25).join('\n'));process.exit(1)}
