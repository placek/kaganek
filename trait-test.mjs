// Cechy Artefaktu: zapowiedź w notatce, a potem każda z osobna: ciężki, magnetyczny (z obrotem mapy), ciepły, świecący, nieforemny. Cecha 0–4 jak w core.c.
import fs from 'fs';
const X=(await WebAssembly.instantiate(fs.readFileSync('core.wasm'))).instance.exports,W=288,H=220,N=W*H,mem=()=>X.memory.buffer,bad=[],D=[-W,-1,W,1];
const HEAVY=0,MAG=1,WARM=2,GLOW=3,ODD=4,SEAL=6,FLASK=1,SHROOM=2,BONE=5,PEBBLE=4,COMPASS=16;
const u8=k=>new Uint8Array(mem(),X.t_ptr(k),N),T=()=>u8(0),G=()=>u8(2),me=()=>X.get(9)*W+X.get(8),str=p=>{const b=new Uint8Array(mem(),p,400);return Buffer.from(b.subarray(0,b.indexOf(0))).toString()};
const since=l=>{let s='';for(let k=0;k<X.get(26)-l;k++)s+=str(X.t_log(k))+'|';return s},kinds=()=>[...Array(X.get(1)).keys()].map(e=>X.bag_at(e)&31);
X.init(0,3);X.recolor();X.charset();X.resize(1280,800,11,20);X.zoom(11,20);
const start=(s,l=300)=>{if(X.get(5)==1){X.act(11);X.act(16);X.act(20)}else if(X.get(5)>1)X.act(12);const b=new Uint8Array(mem(),X.seed_ptr(),16);b.fill(0);[...s].forEach((c,i)=>b[i]=c.charCodeAt(0));X.set_len(l);X.act(74)};
const room=(s,trait)=>{start(s);const m=100*W+140;u8(8).fill(0);for(let i=0;i<N;i++){if(G()[i]==SEAL)G()[i]=0;if(T()[i]==15)T()[i]=1}                             // pusta sala 23×17 z dala od wszystkiego
  for(let b=-9;b<=9;b++)for(let a=-12;a<=12;a++){const i=m+b*W+a;T()[i]=Math.abs(b)==9||Math.abs(a)==12?0:1;for(const k of[1,2,4,8,11,14,15,17,19])u8(k)[i]=0;new Int16Array(mem(),X.t_ptr(10),N)[i]=0;new Int16Array(mem(),X.t_ptr(18),N)[i]=0;X.t_burn(i,0)}
  X.t_set(4,0);X.t_set(0,300);X.t_set(3,1);X.t_set(11,trait);X.t_set(1,m);return m};
const lift=()=>{G()[me()]=SEAL;X.act(5);X.act(12)},go=d=>X.act(X.t_dir(d)),put=(k,x,rot)=>{G()[me()]=k;X.act(5);for(let n=0;n<4&&(X.bag_at(X.get(1)-1)>>13&3)!=rot;n++)X.act(15);for(let n=0;n<4;n++)X.act(1);for(let n=0;n<x;n++)X.act(3);X.act(12)};
const n={},hit=(k,v)=>{n[k]??=[0,0];n[k][1]++;if(v)n[k][0]++;else if(!bad.includes(k))bad.push(k)};

{const HINT=['omijali wodę','północ gdzie indziej','Śnieg','bez lampy','Skrzynię'],c=[0,0,0,0,0];for(let s=0;s<120;s++){const l=[60,200,300,600][s%4];start('ce'+s,l);const t=X.t_trait(0);c[t]++;const e=str(X.t_note(X.t_ent()));
  hit('zapowiedź mówi o właściwej cesze',HINT.every((h,i)=>e.includes(h)==(i==t))&&/chodzimy (dzisiaj|sprawdzić)/.test(e)&&/[.]$/.test(e));hit('ciężki tylko tam, gdzie da się z nim wrócić',t!=HEAVY||X.t_trait(2));hit('wejściowa notatka nie kłamie',X.t_lie()!=X.t_ent());
  if(s<20){start('inna',100);start('ce'+s,l);hit('ta sama jaskinia ma ten sam Artefakt',X.t_trait(0)==t)}}
 console.log('cechy w 120 jaskiniach:',c.join(' '));hit('każda cecha się trafia',c.every(v=>v>=8))}

for(let s=0;s<12;s++){let c,l;
  // ciężki
  for(const[t,want]of[[HEAVY,4],[WARM,8]]){c=room('a'+s,t);lift();for(let b=-3;b<=3;b++)for(let a=-3;a<=3;a++)T()[c+b*W+a]=4;let k=0;for(;k<20&&X.get(5)==1;k++)X.act(4);hit(t?'z innym Artefaktem tchu starcza jak zwykle':'z ciężkim Artefaktem tchu starcza na połowę',k==want&&X.get(5)==5)}
  room('b'+s,0);if(X.get(30)){const d=[];for(const t of[HEAVY,GLOW]){c=room('b'+s,t);lift();for(let a=1;a<=3;a++)u8(8)[c+a]=1;const from=X.get(3);go(3);let k=0;while(T()[c+1]!=14&&k++<30&&X.get(5)==1)X.act(k==1?X.t_dir(1):4);d.push(X.get(3)-from)}hit('strop wali się pod ciężkim o turę wcześniej',d[1]-d[0]==1)}
  for(const[k,what,flat,up]of[[FLASK,'flakonik',1,0],[SHROOM,'grzyb',0,1]]){room('c'+s,HEAVY);l=X.get(26);put(k,0,flat);put(SEAL,0,1);hit('ciężki miażdży '+what+' pod spodem',kinds().join()==''+SEAL&&/pęka flakonik|miażdży grzyb/.test(since(l)));
    room('c'+s,HEAVY);put(SEAL,0,0);put(k,0,0);hit(what+' nad ciężkim zostaje cały',kinds().length==2);room('c'+s,WARM);put(k,0,flat);put(SEAL,0,1);hit('inny Artefakt nie miażdży: '+what,kinds().length==2);
    room('c'+s,HEAVY);put(k,0,up);G()[me()]=SEAL;X.act(5);X.act(12);hit('podpowiedź układania omija '+what,kinds().length==2)}
  // magnetyczny
  c=room('d'+s,MAG);l=X.get(26);lift();let sp=X.t_trait(1);hit('podniesiony magnetyczny obraca mapę',sp>0&&since(l).includes('Zakręciło'));X.act(7);hit('odłożenie nie obraca',X.t_trait(1)==sp);X.act(5);X.act(12);hit('ponowne podniesienie obraca znowu',X.t_trait(1)!=sp);
  X.act(21);X.act(9);X.act(1);X.act(12);sp=X.t_trait(1);
  X.frame(.05);X.frame(.05);hit('obraz po obrocie jest domalowany',X.t_clean());
  for(let d=0;d<4;d++){const p=me(),q=X.t_xy(p);X.act(d);const r=X.t_xy(me()),dx=(r>>16)-(q>>16),dy=(r&65535)-(q&65535);if(me()!=p)hit('klawisz prowadzi w swoją stronę ekranu',Math.sign(dx)==[0,-1,0,1][d]&&Math.sign(dy)==[-1,0,1,0][d]||(!dx&&!dy))}
  for(let k=0;k<4;k++){X.t_set(1,c);X.t_set(12,k);let ok=1;for(let b=-6;b<=6;b++)for(let a=-6;a<=6;a++){const i=c+b*W+a,q=X.t_xy(i);ok&=X.t_cell(q>>16,q&65535)==i}hit('stuknięcie trafia w pole, które widać',ok);
    for(let d=0;d<4;d++){X.t_set(1,c);const q=X.t_xy(c+D[d]);X.tap(q>>16,q&65535);hit('stuknięcie obok to krok na to pole',me()==c+D[d])}
    X.t_set(1,c);const q=X.t_xy(c+4*W+3);if(X.tap(q>>16,q&65535))for(let z=0;z<20&&X.walk();z++);hit('marsz dochodzi do wskazanego pola',me()==c+4*W+3)}
  // kompas
  X.t_set(4,0);X.t_set(1,c);lift();sp=X.t_trait(1);const seen=new Set;for(let k=0;k<12;k++){X.act(4);const v=X.t_trait(3);hit('z magnetycznym w plecaku igła nie udaje północy',v>>2==1);seen.add(v&3)}hit('igła krąży',seen.size>1);
  X.t_set(4,0);G()[c]=SEAL;X.t_set(1,c-5);hit('blisko igła zwraca się ku Artefaktowi',X.t_trait(3)==(4|(1+sp&3)));X.t_set(1,c+7*W);hit('blisko igła zwraca się ku Artefaktowi',X.t_trait(3)==(4|(0+sp&3)));X.t_set(1,c+11);hit('dalej igła znów pokazuje północ, już obróconą',X.t_trait(3)==(X.t_geo(3)+sp&3));
  // ciepły; b: przysypany trzema rzędami
  const cover=()=>{X.t_set(4,0);put(SEAL,0,1);put(BONE,0,0);return X.t_cover(0)};
  for(const b of[0,1]){c=room('e'+s,WARM);if(b)hit('na płask i pod kością Artefakt jest zasypany',cover()==3);else lift();X.act(54);X.t_set(6,0);u8(19)[c]=1;X.act(4);hit(b?'zasypany nie podpala gazu':'ciepły podpala gaz mimo zasłoniętej lampki',!!u8(19)[c]==!!b);
    c=room('f'+s,WARM);if(b)cover();else lift();if(X.get(30)){for(let a=3;a<=5;a++)u8(8)[c+a]=1;const z=X.get(28);X.act(4);hit(b?'zasypany nie rusza stropu':'ciepły narusza strop z daleka',X.get(28)-z==(b?0:1));
      if(!b){for(let k=0;k<6;k++)go(3);hit('od pierwszego trzasku starcza czasu, żeby przejść',X.get(5)==1&&me()==c+6)}}}
  c=room('f'+s,WARM);lift();for(let a=-2;a<=2;a++)for(let b=-2;b<=2;b++)T()[c+b*W+a]=2;X.t_set(3,0);for(let k=0;k<25;k++)X.act(4);hit('ciepły nie zapala porostów',X.get(23)==0&&T()[c]==2);
  // świecący
  const lum=()=>X.light_at(me()%W,me()/W|0);c=room('g'+s,GLOW);X.t_set(3,0);X.t_set(0,0);const dark=lum();lift();const lit=lum();cover();X.t_set(3,0);const hid=lum();hit('świecący daje światło bez oliwy',lit>.8&&dark<.1);hit('zasypany nie świeci',hid<.1);
  c=room('g'+s,GLOW);X.t_set(3,0);G()[c+4]=SEAL;X.act(4);hit('leżący też świeci',X.light_at((c+3)%W,c/W|0)>.3);c=room('g'+s,WARM);X.t_set(3,0);lift();hit('inny nie świeci',lum()<.1);
  // nieforemny
  c=room('h'+s,ODD);const odd=X.t_trait(4);X.t_set(11,WARM);hit('nieforemny ma własny kształt',odd>6&&X.t_trait(4)==4);X.t_set(11,ODD);lift();X.act(5);hit('nieforemny wchodzi do plecaka',X.get(2)==1)}

// szkic: po obrocie widoku te same kreski, przeniesione na właściwe ćwiartki pola
{let cells=0,wrong=0;for(let s=0;s<8;s++){start('sk'+s);X.t_set(3,1);X.set_mem(1);const M=u8(16);M.fill(1);X.t_set(3,0);X.t_set(1,new Int32Array(mem(),X.t_ptr(5),X.t_n(0))[20]);for(let i=0;i<N;i++)M[i]=1;
  const shot=k=>{X.t_set(12,k);X.frame(.05);for(let q=0;q<20;q++)X.frame(.1);const o=new Map;const c=me();for(let b=-9;b<=9;b++)for(let a=-9;a<=9;a++){const v=X.t_sketch(c+b*W+a);if(v>=0)o.set(c+b*W+a,v)}return o};
  const quad=(v,k)=>v>>3*k&7,A=shot(0);for(let k=1;k<4;k++){const B=shot(k);for(const[i,v]of A){if(!B.has(i))continue;cells++;for(let q=0;q<4;q++){let x=q&1?1:-1,y=q&2?1:-1,z=quad(v,q);for(let r=0;r<k;r++){[x,y]=[-y,x];if(z==4||z==5)z=9-z}if(quad(B.get(i),(x>0)|(y>0)<<1)!=z){wrong++;break}}}}}
 console.log('szkic po obrocie: pól',cells,'źle',wrong);hit('szkic obraca się razem z mapą',cells>200&&!wrong)}
// krąg światła jest na ekranie taki sam przy każdym obrocie
{const c=room('kr',MAG),shot=()=>{const o={};for(let b=-8;b<=8;b++)for(let a=-11;a<=11;a++){const i=c+b*W+a,q=X.t_xy(i),z=X.t_xy(c);if(Math.abs((q>>16)-(z>>16))<=80&&Math.abs((q&65535)-(z&65535))<=150)o[(q>>16)-(z>>16)+','+((q&65535)-(z&65535))]=X.light_at(i%W,i/W|0)}return o};
 X.t_set(12,0);const A=shot();for(const k of[1,2,3]){X.t_set(12,k);const B=shot();hit('krąg światła nie zmienia kształtu po obrocie',Object.keys(A).length>50&&Object.keys(A).every(q=>Math.abs(A[q]-B[q])<.06*(A[q]+.1)))}}
// zapis pamięta obrót, a trofeum cechę
{room('z',MAG);lift();const sp=X.t_trait(1),at=me(),q=X.t_xy(at);if(X.save(0)){X.act(4);X.t_set(12,0);hit('wczytana wyprawa ma obróconą mapę',X.load()==0&&X.t_trait(1)==sp&&me()==at)}else bad.push('zapis się nie udał');
 for(let t=0;t<5;t++){start('tr'+t,60);const e=T().indexOf(9),d=[0,1,2,3].find(d=>T()[e-D[d]]&&T()[e-D[d]]!=13);T()[e-D[d]]=1;X.t_set(4,0);X.t_set(11,t);X.t_set(2,SEAL);X.t_set(1,e-D[d]);go(d);hit('wyjście z Artefaktem',X.get(5)==2);
  const f=new Int32Array(mem(),X.trophy_ptr(),7);hit('trofeum zna cechę',(f[6]>>8&255)==t+1);hit('dziennik nazywa cechę',new RegExp(['ciężk','magnetyczn','ciepł','świecąc','nieforemn'][t]).test(since(X.get(26)-3)));
  const old=[...f].slice(1);old[5]=5|1<<4;new Int32Array(mem(),X.trophy_in(),6).set(old);X.trophy_merge(1);hit('lepszy wynik z innej karty zostawia cechę',new Int32Array(mem(),X.trophy_ptr(),7)[6]==(5|1<<4|t+1<<8))}}
for(const k in n)console.log((n[k][0]==n[k][1]?'✓ ':'✗ ')+k,n[k].join('/'));
if(bad.length){console.log('BŁĘDY:',bad.join(' · '));process.exit(1)}
