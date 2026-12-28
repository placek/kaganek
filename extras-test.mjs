// Kilof geologa i odłamek kryształu, oznaczanie kłamliwej notatki, ognik prowadzący po ciemku, arkusz zagadki, Trofea, zapominanie znaków.
import fs from 'fs';
const X=(await WebAssembly.instantiate(fs.readFileSync('core.wasm'))).instance.exports,W=288,N=W*220,mem=()=>X.memory.buffer,dec=new TextDecoder();
const str=p=>{const b=new Uint8Array(mem(),p);return dec.decode(b.subarray(0,b.indexOf(0)))},u8=k=>new Uint8Array(mem(),X.t_ptr(k),N),me=()=>X.get(9)*W+X.get(8);
X.init(0,3);X.recolor();X.charset();X.resize(1280,800,11,20);X.zoom(11,20);
const start=(s,l)=>{if(X.get(5)==1){X.act(16);X.act(20)}else if(X.get(5)>1)X.act(12);const b=new Uint8Array(mem(),X.seed_ptr(),16);b.fill(0);[...s].forEach((c,i)=>b[i]=c.charCodeAt(0));X.set_len(l);X.act(74)};
const ALL_=(1<<17)-1,PICK=10,SHARD=11,NOTE=12,bag=()=>[...Array(X.get(1)).keys()].map(e=>X.bag_at(e)&31),use=e=>{X.act(21+e);X.act(6)},bad=[];
const log=()=>[0,1,2,3].map(n=>str(X.t_log(n))).join(' | ');
// 1. w każdej jaskini leży geolog z kilofem i jest choć jeden kryształ; kilof → kryształ → odłamek, raz
{let caves=0,noGeo=0,noCrystal=0,took=0,mined=0,dark=0;for(let s=0;s<120;s++){start('g'+s,[60,150,300,900][s%4]);caves++;
  const g=X.t_geo(0),O=u8(1);if(g<0||!X.t_geo(1)||O[g]!=3){noGeo++;continue}const c=O.indexOf(2);if(c<0){noCrystal++;continue}
  X.t_set(4,0);X.t_set(0,300);X.t_set(3,1);X.t_set(1,g);X.act(5);X.act(12);if(bag().join()!=''+PICK){bad.push('g'+s+': nie wziął kilofa: '+bag()+' '+log());continue}took++;
  X.t_set(1,c);use(0);X.act(12);if(bag().join()!=''+SHARD||u8(1)[c]){bad.push('g'+s+': nie wydobył: '+bag()+' '+log());continue}mined++;
  X.t_set(3,0);if(X.light_at((c%W)+1,c/W|0)>0||X.light_at((c%W)-1,c/W|0)>0)dark++;
  if(s<8){for(let k=0;k<1500&&X.get(5)==1;k++){X.t_set(6,0);X.act(4)}if(!bag().includes(SHARD))bad.push('g'+s+': odłamek zgasł')}}
 console.log('jaskiń',caves,'bez geologa',noGeo,'bez kryształu',noCrystal,'| wzięty kilof',took,'wydobyty kryształ',mined,'świeci po ciemku',dark);
 if(noGeo||noCrystal||dark<mined*.9)bad.push('geolog/kryształ/światło: '+[noGeo,noCrystal,dark,mined])}
// 2. odłamek chroni przed potknięciem; kilofa nie da się nieść razem z Artefaktem
{const run=shard=>{let n=0,d=0;for(let t=0;t<200;t++){start('p'+t,300);const T=u8(0),G=u8(2),r=new Int32Array(mem(),X.t_ptr(5),X.t_n(0));let c=-1;
   for(let k=r.length>>1;k<r.length-3;k++)if(T[r[k]]==1&&T[r[k]+1]==1&&!G[r[k]]&&!G[r[k]+1]){c=r[k];break}if(c<0)continue;
   X.t_set(4,0);if(shard)X.t_set(2,SHARD);X.t_set(3,0);G[c+1]=9;X.t_set(1,c);X.act(3);n++;if(X.get(5)>1)d++}return[n,d]};
 const[a,da]=run(0),[b,db]=run(1);console.log('kamień po ciemku: bez światła zgonów',da,'/',a,'| z odłamkiem',db,'/',b);if(db)bad.push('odłamek nie chroni przed kamieniem')
 start('art',300);X.t_set(4,0);X.t_set(2,PICK);X.t_set(2,6);if(bag().join()!=''+PICK)bad.push('Artefakt wszedł obok kilofa: '+bag())}
// 3. oznaczona notatka rozstrzyga się po wyjściu
{let right=0,wrong=0;for(let s=0;s<80&&(right<10||wrong<10);s++){start('m'+s,[150,300][s%2]);const lie=X.t_lie(),want=right<=wrong?lie:X.t_ent();if(lie<=0||want<=0)continue;
   const G=u8(2),gl=new Int16Array(mem(),X.t_ptr(10),N);let at=-1;for(let i=0;i<N;i++)if(G[i]==NOTE&&gl[i]==want){at=i;break}if(u8(0)[at]==12)u8(0)[at]=2;   /* gracz wchodzący sam zrywa pnącza */
   X.t_set(4,0);X.t_set(0,300);X.t_set(3,1);X.t_set(6,0);X.t_set(1,at);X.act(5);X.act(12);X.t_set(0,300);X.t_set(3,1);use(0);X.act(14);if(!str(X.t_log(0)).startsWith('Znaczysz')){bad.push('m'+s+': brak znaku: '+log());continue}
   const T=u8(0),x=T.indexOf(9),side=[[W,0],[-W,2],[1,1],[-1,3]].find(([d])=>T[x+d]==1||T[x+d]==5||T[x+d]==2);if(!side)continue;
   X.t_set(1,x+side[0]);X.act(side[1]);if(X.get(5)==1)X.act(side[1]);
   const L=log();if(want==lie&&L.includes('rzeczywiście kłamała'))right++;else if(want!=lie&&L.includes('mówiła prawdę'))wrong++;else bad.push('m'+s+' faza '+X.get(5)+': '+L)}
 console.log('oznaczenia: trafne',right,'chybione',wrong);if(right<10||wrong<10)bad.push('za mało sprawdzonych oznaczeń')}
// 4. po ciemku ognik podpływa i prowadzi do celu; przy lampce nie prowadzi
{let tried=0,met=0,arrived=0,water=0,lit=0;for(let s=0;s<60;s++){start('w'+s,300);if(!X.t_n(4))continue;const T=u8(0),r=new Int32Array(mem(),X.t_ptr(5),X.t_n(0));
   X.t_set(4,0);X.t_set(3,0);X.t_set(1,r[r.length>>1]);let k=0;for(;k<120&&!X.t_wisp(3)&&X.get(5)==1;k++){X.t_set(6,0);X.act(4)}
   if(X.t_wisp(0)<0)continue;tried++;if(!X.t_wisp(3))continue;met++;const to=X.t_wisp(2);let stand=me();
   for(k=0;k<1500&&X.get(5)==1&&X.t_wisp(1)!=to;k++){const w=X.t_wisp(1);if(T[w]!=4&&T[w]!=6)stand=w;X.t_set(6,0);X.t_set(1,stand);X.act(4)}
   if(X.t_wisp(1)==to){arrived++;water+=T[to]==4}
   if(X.get(5)==1){X.t_set(0,300);X.t_set(3,1);X.act(4);if(X.t_wisp(0)>=0)lit++}}
 console.log('ogniki: szukały',tried,'podpłynęły',met,'doprowadziły',arrived,'(nad wodę',water,') | prowadzi przy lampce',lit);
 if(met<tried*.8||arrived<met*.7||!water||water==arrived||lit)bad.push('ogniki nie prowadzą jak trzeba')}
// 5. arkusz zagadki, Trofea i pamięć znaków: tylko przez czynności, które ma gracz
{const trof=()=>[...new Int32Array(mem(),X.trophy_ptr(),289)];new Int32Array(mem(),X.trophy_ptr(),289).fill(0);
  const outside=()=>{const T=u8(0),x=T.indexOf(9),[d,a]=[[W,0],[-W,2],[1,1],[-1,3]].find(([d])=>T[x+d]==1||T[x+d]==5||T[x+d]==2||T[x+d]==11);X.t_set(1,x+d);X.act(a)};
  const run=(seed,right)=>{start(seed,150);X.t_set(4,0);
    // przeczytaj wszystkie kartki, żeby poznać imiona
    const G=u8(2),gl=new Int16Array(mem(),X.t_ptr(10),N),at=[];for(let i=0;i<N;i++)if(G[i]==NOTE)at.push([gl[i],i]);
    for(const[id,i]of at){if(!(X.t_claim(id)>>16))continue;X.t_set(4,0);X.t_set(0,300);X.t_set(3,1);X.t_set(6,0);if(u8(0)[i]==12)u8(0)[i]=2;X.t_set(1,i);X.act(5);X.act(12);X.t_set(3,1);use(0);if(X.get(5)!=1)return 0}
    X.t_set(4,0);X.t_set(2,6);const want=[0,1,2,3,X.t_tale(1)].map(n=>str(X.t_name(n)));
    X.act(57);if(!X.get(40))bad.push(seed+': arkusz się nie otwiera');const turns=X.get(3);
    // każdy wiersz: klikaj dalej, aż stanie właściwe imię (−1 → pierwsze poznane)
    for(let r=0;r<5;r++){const order=[0,1,2,3].map(n=>str(X.t_name(n)));const names='Halina Irena Zofia Wanda Marta Agata Natalia Dorota Róża Lena Celina Janina Tadeusz Jakub Emil Bronisław Kazimierz Ludwik Stefan Oskar Henryk Roman Feliks Gustaw'.split(' ');
      const sorted=[...order].sort((a,b)=>names.indexOf(a)-names.indexOf(b)),target=(right===true?31:+right)>>r&1?want[r]:want[r<4?(r+1)%4:(X.t_tale(1)+1)%4];for(let k=0;k<=sorted.indexOf(target);k++)X.act(80+r)}
    X.act(11);if(X.get(40)||X.get(3)!=turns)bad.push(seed+': arkusz nie zamyka się albo kosztuje turę');
    X.t_set(6,0);X.t_set(3,1);X.t_set(0,300);outside();return X.get(5)==2?1:0};
  let n=0,last='';for(let s=0;s<30&&n<3;s++){const right=n!=1;if(!run('t'+s,right))continue;n++;const L=[0,1,2,3,4].map(k=>str(X.t_log(k))).join(' | ');
    if(!L.includes(right?'wszystkie odpowiedzi są trafne':'żadna odpowiedź nie jest trafna'))bad.push('zagadka: '+L);if(!L.includes('W świetle dnia Artefakt to '))bad.push('brak opisu Artefaktu: '+L);
    const t=trof();if(t[0]!=n||(t[6]&15)!=(right?5:0)||t[4]!=150)bad.push('trofeum: '+t.slice(0,7));last='t'+s}
  // trofeum wie, które odpowiedzi były trafne, i pokazuje to przy każdym pytaniu; bez odpowiedzi jest kreska
  {const F=1<<26,look=()=>{X.act(90);X.act(93);X.frame(.02);let r='';for(let y=0;y<X.t_scr(3);y++){for(let x=0;x<X.t_scr(2);x++)r+=String.fromCodePoint(X.t_ch(x,y)||32);r+='\n'}X.act(11);return r};
   for(let s=0;s<30;s++){if(!run('m'+s,0b01010))continue;const v=trof()[6];if((v>>16&31)!==0b01010||(v>>21&31)!==31||!(v&F)||(v&15)!==2)bad.push('trofeum nie wie, co było trafne: '+v.toString(2));const l=look();for(const q of['✗ rylec','✓ kompas','✗ flakoniki','✓ młotek','✗ kto zawalił','– kłamstwo'])if(!l.includes(q))bad.push('Trofea nie pokazują: '+q);n++;break}
   const keep=trof().slice(0,1+trof()[0]*6),one=v=>{const p=new Int32Array(mem(),X.trophy_ptr(),7);p.set([1,1,0,0,200,9,v]);const l=look();return l};
   if(!one(3|1<<4|2<<8).includes('zagadka prawie rozwiązana'))bad.push('dawne trofeum straciło opis zagadki');if(!one(5|2<<4).includes('✓ kto zawalił')||!one(5|2<<4).includes('✗ kłamstwo'))bad.push('dawne trofeum z kompletem trafień');if(!one(F).includes('zagadka nietknięta'))bad.push('zagadka nietknięta');
   const p=new Int32Array(mem(),X.trophy_ptr(),keep.length);p.set(keep);X.trophy_merge(0)}
  const before=trof()[0];run(last,true);if(trof()[0]!=before)bad.push('ta sama wyprawa dała drugie trofeum');
  console.log('trofea',trof()[0],'po 3 wyprawach; powtórka nie dubluje');if(n<3)bad.push('za mało wypraw z Artefaktem: '+n);
  X.act(12);X.act(90);X.frame(.016);X.act(2);X.act(2);X.act(0);X.frame(.016);X.act(11);X.frame(.016);if(X.get(5)!=0)bad.push('Trofea wypuściły z ekranu startowego');
  // nic nie znika: długa lista z przeglądarki dochodzi do tej w pamięci, bez powtórek, a z dwóch wyników zostaje lepszy
  const add=l=>{new Int32Array(mem(),X.trophy_in(),l.length*6).set(l.flat());X.trophy_merge(l.length)},mine=trof().slice(1,7),many=[...Array(300)].map((_,i)=>[1000+i,0,0,200,50,1]);
  add([[...mine.slice(0,4),9,0],...many]);const all=()=>{const n=new Int32Array(mem(),X.trophy_ptr(),1)[0];return[...new Int32Array(mem(),X.trophy_ptr(),1+n*6)]};let L=all();
  if(L[0]!=before+300||L.slice(1,7).join()!=mine.join())bad.push('łączenie trofeów: '+L[0]);add([[1005,0,0,200,9,5]]);add([[1005,0,0,200,9,2]]);L=all();if(L[0]!=before+300||L[1+(before+5)*6+5]!=5)bad.push('z dwóch wyników nie został lepszy');
  run(last,false);L=all();if(L[0]!=before+300||(L[6]&15)!=5)bad.push('gorsza powtórka zepsuła trofeum: '+L.slice(0,7));
  // pamięć znaków: wyłączona daje wyprawę od zera, ale listy poznanych nigdy nie rusza; nauka w takiej wyprawie listę powiększa
  X.act(12);X.set_lex(6);X.act(91);if(X.get(48))bad.push('przełącznik pamięci znaków nie działa');start('zn',300);if(X.get(47)||X.get(33)!=6)bad.push('pamięć znaków wyłączona: '+X.get(47)+' '+X.get(33));
  {const G=u8(2),g=new Int16Array(mem(),X.t_ptr(10),N);for(let i=0;i<N;i++)if(G[i]==NOTE&&X.t_kind(g[i])&&X.get(5)==1){X.t_set(4,0);X.t_set(6,0);X.t_set(0,300);X.t_set(3,1);if(u8(0)[i]==12)u8(0)[i]=2;X.t_set(1,i);X.act(5);X.act(12);X.t_set(3,1);use(0)}}
  const now=X.get(47);if(!now||(X.get(33)|6|now)!=X.get(33)||!X.get(32))bad.push('nauka znaków: '+now+' '+X.get(33));X.act(16);X.act(90);if(!X.get(49))bad.push('Trofea nie otwierają się w grze');X.frame(.016);X.act(3);X.frame(.016);X.act(11);X.act(11);if(X.get(49)||X.get(13)||X.get(5)!=1)bad.push('Trofea w grze nie zamykają się');
  X.act(16);X.act(20);X.act(91);start('zn',300);if(X.get(47)!=X.get(33))bad.push('pamięć znaków włączona nie działa');console.log('trofea: 300 dopisanych, żadne nie zginęło; znaki poznane bez pamięci',now)}
// 6. o rzeczy pod stopami mówi tylko stały wiersz, dziennik milczy; marsz staje przy niej raz, a potem dopiero wtedy, gdy widać ją lepiej
{let n=0,said=0,line=0,first=0,again=0,better=0;for(let s=0;s<60;s++){start('u'+s,300);const T=u8(0),G=u8(2),O=u8(1);const c=X.get(9)*W+X.get(8)>W*6?new Int32Array(mem(),X.t_ptr(5),X.t_n(0))[X.t_n(0)>>1]:-1;if(c<0)continue;
   for(let y=-2;y<=2;y++)for(let x=-6;x<=6;x++){const i=c+y*W+x;T[i]=1;G[i]=O[i]=u8(4)[i]=u8(8)[i]=0}n++;const at=()=>X.get(9)*W+X.get(8),l0=X.get(26);
   const go=(from,to)=>{X.t_set(6,0);X.t_set(0,300);X.t_set(1,from);const v=X.t_xy(to);let k=0;if(X.tap(v>>16,v&65535))while(X.walk()&&k++<20);const here=at();if(here==c&&/^Pod stopami: ./.test(str(X.feet())))line++;return here==c};
   X.t_set(4,0);for(const y of[-1,1])for(let x=-6;x<=6;x++)T[c+y*W+x]=0;u8(14)[c]=1;G[c]=5;
   X.t_set(3,1);first+=go(c-3,c+3);again+=go(c-3,c+3);
   for(let k=0;k<X.get(26);k++)if(/pod stop/i.test(str(X.t_log(k))))said++}
 console.log('pod stopami: prób',n,'marsz stanął',first,'ponownie',again,'wiersz mówi',line,'dziennik',said);if(n<40||first<n*.9||again>n*.1||line<first||said)bad.push('pod stopami: '+[n,first,again,line,said])}
// 7. kompas leży przy ciele w każdej jaskini; niesiony pokazuje północ tej jaskini, ale nie po ciemku i nie spod trzech warstw
{const C=16,A='▲►▼◄',seen=[0,0,0,0];let n=0,took=0,ok=0,quiet=0,back=0;const mark=()=>{X.frame(.02);for(let y=0;y<X.t_scr(3);y++){let r='';for(let x=0;x<X.t_scr(2);x++)r+=String.fromCodePoint(X.t_ch(x,y)||32);const m=r.match(/północ ([▲►▼◄])/);if(m)return A.indexOf(m[1])}return-1};
 for(let s=0;s<60;s++){start('c'+s,[60,150,300,900][s%4]);n++;const c=X.t_crew(1);if(c<0||!X.t_geo(2))continue;X.t_set(4,0);X.t_set(0,300);X.t_set(3,1);X.t_set(1,c);if(mark()>=0)bad.push('c'+s+': strzałka bez kompasu');
  X.act(5);if(X.get(10)==4)X.act(12);if(bag().join()!=''+C||X.t_geo(2)){bad.push('c'+s+': nie wziął kompasu: '+bag()+' '+log());continue}took++;if(!/futerałem/.test(str(X.t_body(1))))bad.push('c'+s+': ciało nadal z kompasem');
  const v=X.t_geo(3);if(mark()==v){ok++;seen[v]++}X.t_set(3,0);const d=mark();X.t_set(3,1);
  X.t_set(4,0);X.t_set(2,C);for(let k=0;k<3;k++){X.t_set(2,9)}const cov=X.t_cover(0);if((cov<3)==(mark()==v))quiet++;back+=d<0}
 console.log('kompas: jaskiń',n,'wzięty',took,'wskazuje dobrze',ok,'po ciemku milczy',back,'zależy od warstw',quiet,'| strony',seen.join());if(took<n||ok<n||quiet<n||back<n*.6||seen.some(q=>!q))bad.push('kompas: '+[n,took,ok,back,quiet,seen])}
if(bad.length){console.log(bad.slice(0,15).join('\n'));process.exit(1)}
