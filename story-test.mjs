// Czy znaki mówią prawdę, notatki się zapełniają, a znak da się poznać; czy zagadka o czwórce ma jedno rozwiązanie z jedną kłamliwą kartką.
// Bez argumentu: statystyka; z argumentem: teksty jednej jaskini.
import fs from 'fs';
const X=(await WebAssembly.instantiate(fs.readFileSync('core.wasm'))).instance.exports,W=288,N=W*220,mem=()=>X.memory.buffer,dec=new TextDecoder();
const str=p=>{const b=new Uint8Array(mem(),p);return dec.decode(b.subarray(0,b.indexOf(0)))},u8=k=>new Uint8Array(mem(),X.t_ptr(k),N);
X.init(0,3);X.recolor();X.charset();X.resize(1280,800,11,20);X.zoom(11,20);
const start=(s,l)=>{if(X.get(5)==1){X.act(16);X.act(20)}else if(X.get(5)>1)X.act(12);const b=new Uint8Array(mem(),X.seed_ptr(),16);b.fill(0);[...s].forEach((c,i)=>b[i]=c.charCodeAt(0));X.set_len(l);X.act(74)};
const ALL=(1<<17)-1;
if(process.argv[2]){X.set_lex(+(process.argv[4]??ALL));start(process.argv[2],+process.argv[3]);for(let i=1;i<X.t_n(3);i++){const t=str(X.t_ins(i));if(t)console.log('napis:',t)}for(let i=1;i<=X.get(34);i++)console.log('notatka:',str(X.t_note(i)));console.log('map',X.get(35));console.log('wejście:',X.t_ent(),'kłamie:',X.t_lie(),'ciała:',[0,1,2,3].filter(r=>X.t_crew(r)>=0).map(r=>str(X.t_body(r))).join(' / '));process.exit()}
let ins=0,bad=0,notes=0,empty=0,maps=0,why={};const THING={'krzemień':[2,3],'oliwa':[2,1],'grzyb':[2,2]},SIDE=[[0,-1],[1,0],[0,1],[-1,0]],ZONE=['północ','wschód','południe','zachód'],norths=[0,0,0,0];let doors=0;
for(let s=0;s<120;s++){const len=[100,200,400,900][s%4];X.set_lex(ALL);start('s'+s,len);const nor=X.t_geo(3),DIR=Object.fromEntries(ZONE.map((z,i)=>['na '+z,SIDE[(i+nor)%4]]));norths[nor]++;const T=u8(0).slice(),G=u8(2).slice(),O=u8(1).slice(),C=u8(8).slice();
 for(let i=1;i<X.t_n(3);i++){const t=str(X.t_ins(i));if(!t)continue;ins++;const at=X.t_insat(i);
  for(const f of t.slice(t.indexOf('„')+1,t.indexOf('”')).split(', ')){const th=Object.keys(THING).find(k=>f.startsWith(k)),d=Object.keys(DIR).find(k=>f.endsWith(k));
   const hit=j=>th?G[j]==THING[th][1]:f.startsWith('Artefakt')?G[j]==6:f.startsWith('woda')?T[j]==4||T[j]==10:f.startsWith('korzenie')?T[j]==6:f.startsWith('komnata')?T[j]==11:f.startsWith('kryształ')?O[j]==2:f.startsWith('kruchy')?C[j]>0:f.startsWith('tajne')?T[j]==13:f.startsWith('ogień')?G[j]==7||O[j]==1:f.startsWith('człowiek')?O[j]==3:false;
   let ok=false;for(let j=0;j<N&&!ok;j++){if(!hit(j))continue;const dx=(j%W-(at%W))*.6,dy=(j/W|0)-(at/W|0);if(d){const[a,b]=DIR[d];ok=a?dx*a>0&&Math.abs(dx)>=Math.abs(dy)-1.3:dy*b>0&&Math.abs(dy)>=Math.abs(dx)-1.3}else ok=true}
   if(!ok){bad++;why[f]=(why[f]||0)+1}}}
 notes+=X.get(34);maps+=X.get(35);for(let i=1;i<=X.get(34);i++)if(!str(X.t_note(i)))empty++;
 // kartka o tajnym przejściu: skała od podanej strony świata, po przełożeniu na ekran, naprawdę jest przejściem
 for(let i=1;i<=X.get(34);i++){const m=str(X.t_note(i)).match(/(?:skał\S*|ta) od (północy|wschodu|południa|zachodu)/i);if(!m)continue;doors++;const[a,b]=SIDE[(['północy','wschodu','południa','zachodu'].indexOf(m[1])+nor)%4];if(!T.some((t,j)=>t==13&&![0,9,13].includes(T[j-a-b*W]))){bad++;why['drzwi '+m[1]]=1}}}
console.log('napisów',ins,'nieprawdziwych',bad,why,'| notatek',notes,'pustych',empty,'| map',maps,'| kartek o przejściach',doors,'| północ: góra, prawo, dół, lewo',norths.join());if(bad||norths.some(n=>n<12)||!doors)process.exit(1);

// ── zagadka ──
// Test rozwiązuje ją sam: bierze z mapy, przy czym leży które ciało, a z kartek zdania (t_claim: rodzaj<<16|osoba<<8|co).
// Przy założeniu, że kłamie dokładnie jedno zdanie, ma wyjść jedno przypisanie imion do przedmiotów i jeden sprawca zawału: prawdziwe.
{const WHYS=[/Towarzystw/,/dług/,/legend/,/[Zz]akład/],AIMS=[/Artefakt.* na dole/,/nikt tu po nas nie przyszedł/,/coś za nami szło|co szło z tyłu/,/o powrocie|nikt nie zawrócił/],all=new Set(),wom=new Set('Halina Irena Zofia Wanda Marta Agata Natalia Dorota Róża Lena Celina Janina'.split(' '));let aimed=0,around=0;
 const POOL='Halina Irena Zofia Wanda Marta Agata Natalia Dorota Róża Lena Celina Janina Tadeusz Jakub Emil Bronisław Kazimierz Ludwik Stefan Oskar Henryk Roman Feliks Gustaw'.split(' ');
 const PLACE=['przy wypalonym ognisku','przy krysztale','nad wodą'],THINGS=[/[Rr]yl/,/[Kk]ompas/,/[Ff]lakonik|[Oo]liw/,/[Mm]łot/];
 const perms=[];for(const a of[0,1,2,3])for(const b of[0,1,2,3])for(const c of[0,1,2,3])for(const d of[0,1,2,3])if(new Set([a,b,c,d]).size==4)perms.push([a,b,c,d]);
 const names=new Set(),kinds={},gones=new Set(),fells=new Set(),sizes={};let seeds=0,bad=[],tooLong=0,leftover=0,rubble=0,onRoad=0,traced=0,needed=0;
 for(let s=0;s<240;s++){const len=[60,150,400,900][s%4];X.set_lex(s%2?ALL:0);start('f'+s,len);seeds++;
  const T=u8(0),O=u8(1),G=u8(2),gl=new Int16Array(mem(),X.t_ptr(10),N),home=X.get(9)*W+X.get(8),role=[0,1,2,3].map(r=>str(X.t_name(r)));role.forEach(n=>names.add(n));
  const err=m=>bad.push('f'+s+' '+len+': '+m),named=t=>POOL.filter(n=>t.includes(n));
  const route=new Int32Array(mem(),X.t_ptr(5),X.t_n(0)),blocks=T.filter(t=>t==14).length;rubble+=blocks>0;onRoad+=[...route].some(i=>T[i]==14);
  if(new Set(role).size<4)err('powtórzone imię '+role);
  // ciała: trzy, geolog zawsze, każde przy czym innym, bez imion
  const place=[0,1,2,3].map(r=>{const c=X.t_crew(r);if(c<0)return -1;if(O[c]!=3)err('brak ciała '+r);const f=new Set();for(const d of[1,-1,W,-W,W+1,W-1,-W+1,-W-1]){if(O[c+d]==1)f.add(0);if(O[c+d]==2)f.add(1);if(T[c+d]==3)f.add(2)}
   if(f.size!=1){err('niejasne miejsce ciała '+r+' '+[...f]);return -2}const B=str(X.t_body(r));if(named(B).length)err('imię przy ciele: '+B);if(!B.includes(['obok wypalonego ogniska','przy krysztale','nad samą wodą'][[...f][0]]))err('opis nie zgadza się z miejscem: '+B);return[...f][0]});
  const gone=place.indexOf(-1);if(place.filter(x=>x>=0).length!=3||gone==3||gone==1||gone<0||!X.t_geo(2)){err('ciała '+place);continue}gones.add(gone);
  const ent=X.t_ent();if(!ent){err('brak notatki przy wejściu');continue}
  let at=-1;for(let j=0;j<N;j++)if(G[j]==12&&gl[j]==ent){at=j;break}
  const d=Math.max(Math.abs(at%W-home%W),Math.abs((at/W|0)-(home/W|0)));if(at<0||d>5)err('notatka przy wejściu za daleko: '+d);
  const E=str(X.t_note(ent));if(WHYS.some((r,k)=>r.test(E)!=(k==X.t_tale(2))))err('wejście bez powodu: '+E);if(named(E).length||/czworo|znaki|mapy|zapasy/.test(E))err('wejście zdradza skład: '+E);
  // dokąd da się dojść bez tajemnych przejść
  const seen=new Uint8Array(N);seen[home]=1;for(let q=[home],a=0;a<q.length;a++)for(const d of[1,-1,W,-W]){const j=q[a]+d;if(!seen[j]&&T[j]!=0&&T[j]!=13&&T[j]!=9){seen[j]=1;q.push(j)}}
  const near=new Uint8Array(N);near[home]=1;for(let q=[home],a=0;a<q.length;a++)for(const d of[1,-1,W,-W]){const j=q[a]+d;if(!near[j]&&![0,13,9,14].includes(T[j])){near[j]=1;q.push(j)}}
  const after=new Set(),once=new Set(),clues=[];for(let i=1;i<=X.get(34);i++){const t=str(X.t_note(i));if(!t){if([...G].some((g,j)=>g==12&&gl[j]==i))err('pusta notatka '+i);continue}
   if(once.has(t))err('dwa razy to samo: '+t);once.add(t);all.add(t.replace(new RegExp(role.join('|'),'g'),'X'));if(/jej(go|mu)|  /.test(t))err('zła odmiana: '+t);
   if(X.t_kind(i)==4&&WHYS.some((r,k)=>k!=X.t_tale(2)&&r.test(t)))err('zapisek o cudzym powodzie: '+t);
   for(let k=0;k<4;k++)if((X.t_kind(i)==4&&/^Przejście zasypano/.test(t)||X.t_claim(i)>>16==7)&&AIMS[k].test(t)){aimed++;if(k!=X.t_tale(9))err('zawał z innego powodu: '+t)}
   const me=X.t_kind(i)==1?0:X.t_kind(i)==4?gone:-1;if(me>=0&&/\S(łem|łam)\b/.test(t)&&/łam\b/.test(t)!=wom.has(role[me]))err('nie ta płeć piszącego: '+t);if(new TextEncoder().encode(t).length>=296)tooLong++;if(/[{}\[\]<>|]/.test(t)){leftover++;err('nierozwinięty znacznik: '+t)}
   if(!/[.!?”]$/.test(t.trim()))err('notatka obcięta: '+t);
   const c=X.t_claim(i),q=c>>16,n=c>>8&255,a=c&255;if(!q){if(named(t).length)err('imię poza zagadką: '+t);continue}
   clues.push({i,q,n,a});kinds[q]=(kinds[q]||0)+1;
   let p=-1;for(let j=0;j<N;j++)if(G[j]==12&&gl[j]==i){p=j;break}if(p<0||!seen[p])err('kartka za tajnym przejściem albo jej brak '+i);
   const who=named(t);if(q<9?who.length!=1||who[0]!=role[n]:who.length)err('zdanie mówi o kim innym: '+t);
   if((q==1||q==2||q>=9)&&!THINGS[a].test(t))err('zdanie o innym przedmiocie ('+a+'): '+t);if((q==3||q==4)&&!t.includes(PLACE[a]))err('zdanie o innym miejscu: '+t)}
  // o zawale pisano za zawałem, a przed nim tylko o zejściu i sporze
  if(T.reduce((n,_,j)=>n+(seen[j]&&!near[j]),0)<30)around++;else{for(let j=0;j<N;j++){if(G[j]!=12)continue;const t=str(X.t_note(gl[j])),q=X.t_claim(gl[j])>>16,past=!near[j]&&seen[j];if((q>=7||/^Przejście zasypano/.test(t))&&!past)err('o zawale przed zawałem: '+t);if(past&&X.t_kind(gl[j])==4)after.add(j)}
  if(!after.size)err('za zawałem brak zapisków')}
  sizes[clues.length]=(sizes[clues.length]||0)+1;if(clues.length<5)err('za mało kartek: '+clues.length);
  if(new Set(clues.filter(c=>c.q<9).map(c=>c.n)).size<4)err('nie każde imię pada');
  const holds=(c,P,f)=>{const r=P[c.n],at=r!=gone&&place[r]==c.a;return[0,r==c.a,r!=c.a,at,!at,r==gone,r!=gone,f==c.n,f!=c.n,P[f]==c.a,P[f]!=c.a][c.q]};
  // ślad na złamanym stemplu: leży na drodze, tuż przed zawałem, i mówi, jakim przedmiotem posłużył się sprawca
  const sp=X.t_geo(4),tr=sp<0?-1:[/ostrzem/,/szkła/,/oliwę/,/młotku/].findIndex(r=>r.test(str(X.t_trace())));if(sp>=0){const k=[...route].indexOf(sp);if(O[sp]!=4||k<0||T[route[k+1]]!=14)err('stempel nie leży przed zawałem');if(tr!=X.t_tale(1))err('ślad kłamie: '+str(X.t_trace()));if(named(str(X.t_trace())).length)err('imię na stemplu')}
  {let m=0;for(const P of perms)for(let f=0;f<4;f++)m+=clues.filter(c=>!holds(c,P,f)).length==1;if(sp>=0){traced++;needed+=m>1}}
  const sol=[];for(const P of perms)for(let f=0;f<4;f++){if(tr>=0&&P[f]!=tr)continue;const no=clues.filter(c=>!holds(c,P,f));if(no.length==1)sol.push({P,f,lie:no[0].i})}
  const x=sol[0];if(sol.length!=1)err('rozwiązań: '+sol.length);else{if(x.P.join()!='0,1,2,3'||x.f!=X.t_tale(1))err('rozwiązanie inne niż prawda '+x.P+' '+x.f);if(x.lie!=X.t_lie())err('kłamie '+x.lie+' a t_lie='+X.t_lie());fells.add(x.f)}}
 console.log('różnych treści',all.size,'| z powodem zawału',aimed,'| zawał do obejścia',around);if(all.size<200||aimed<200)bad.push('za mało treści');
 console.log('zagadka: jaskiń',seeds,'| kartek na zagadkę',JSON.stringify(sizes),'| rodzaje zdań',JSON.stringify(kinds),'| imion',names.size,'| ze śladem',traced,'potrzebnym',needed,'| z zawałem',rubble,'na trasie',onRoad,'| za długich',tooLong,'znaczników',leftover,'| błędów',bad.length);
 if(bad.length){console.log(bad.slice(0,12).join('\n'));process.exit(1)}
 if(names.size<12||gones.size<2||fells.size<4||Object.keys(kinds).length<10||rubble<seeds*.95||onRoad<seeds*.8||traced<seeds*.85||needed<traced*.97){console.log('za mało zróżnicowane albo brak zawałów');process.exit(1)}}
