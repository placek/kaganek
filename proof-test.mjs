// Sprawdza zagadki z twierdzeniami z DOWOD.md. Dla każdej wylicza wszystkie możliwe historie i liczy, ile zdań byłoby w nich fałszywych.
// Część A: każdy układ fabuły (kto zawrócił, kto zawalił, kto kłamie, kto gdzie leży, czy jest ślad), bez jaskini. Część B: kartki leżące w jaskiniach.
import fs from 'fs';
const X=(await WebAssembly.instantiate(fs.readFileSync('core.wasm'))).instance.exports,W=288,N=W*220,mem=()=>X.memory.buffer,dec=new TextDecoder(),bad=[],err=t=>{if(bad.length<20)bad.push(t)};
const str=p=>{const b=new Uint8Array(mem(),p);return dec.decode(b.subarray(0,b.indexOf(0)))};
X.init(0,3);X.recolor();X.charset();X.resize(1280,800,11,20);
const orders=a=>a.length?a.flatMap((x,i)=>orders([...a.slice(0,i),...a.slice(i+1)]).map(r=>[x,...r])):[[]],PERM=orders([0,1,2,3]);
// historia: osoba n nosi przedmiot P[n], zawaliła osoba f; w prawdziwej osoba n nosi przedmiot n. Miejsca ciał z przedmiotami i brak czwartego widać na własne oczy.
const holds=(c,P,f,see)=>{const r=P[c.n],here=r!=see.gone&&see.place[r]==c.a;return[,r==c.a,r!=c.a,here,!here,r==see.gone,r!=see.gone,f==c.n,f!=c.n,P[f]==c.a,P[f]!=c.a][c.q]};
const worlds=(cl,see,mark)=>PERM.flatMap(P=>[0,1,2,3].filter(f=>!mark||P[f]==see.fell).map(f=>({P,f,no:cl.filter(c=>!holds(c,P,f,see))})));
const real=(w,see)=>w.f==see.fell&&w.P.every((p,n)=>p==n);
let pairs=0,hist={};
const prove=(cl,lie,see,mark,name)=>{const all=worlds(cl,see,mark),truth=all.find(w=>real(w,see));for(const w of all)hist[w.no.length]=(hist[w.no.length]||0)+1;
 if(all.length!=(mark?24:96))err(name+': historii '+all.length);
 // T1: prawdziwa historia pasuje, a fałszywa jest w niej tylko kartka kłamcy
 if(truth.no.length!=1||truth.no[0]!=lie)err(name+': T1, w prawdziwej historii fałszywych '+truth.no.length);
 // T2: każda inna ma fałszywych zero albo co najmniej dwie
 for(const w of all)if(w!=truth&&w.no.length==1)err(name+': T2, pasuje też inna historia '+w.P+' '+w.f);
 // T3: każda prawdziwa kartka ma świadka, a usunięcie jej naprawdę daje drugie rozwiązanie
 for(const c of cl)if(c!=lie){const witness=all.some(w=>w.no.length==2&&w.no.includes(c)),rest=worlds(cl.filter(o=>o!=c),see,mark).filter(w=>w.no.length==1).length;pairs++;if(!witness||rest<2)err(name+': T3, zbędna kartka '+[c.q,c.n,c.a]+' świadek '+witness+' rozwiązań bez niej '+rest)}
 // T4: ślad na stemplu jest potrzebny
 if(mark&&worlds(cl,see,false).filter(w=>w.no.length==1).length<2)err(name+': T4, ślad na stemplu zbędny');
 if(cl.length<5||new Set(cl.filter(c=>c.q<9).map(c=>c.n)).size<4)err(name+': za mało kartek albo imion')};

// A. Generator nie ma wyjścia awaryjnego, więc dla każdego układu musi istnieć zagadka, i to nietrudna do wylosowania
let made=0,sum=0,most=0;const forms=new Set();
for(const gone of[0,2])for(let fell=0;fell<4;fell++)for(let liar=0;liar<4;liar++)for(const pl of orders([0,1,2]))for(const mark of[0,1]){
 forms.add([gone,fell,liar,pl,mark].join());const place=[0,1,2,3].map(r=>r==gone?3:pl[r-(r>gone)]),see={gone,fell,place};
 for(let k=0;k<12;k++){const t=X.t_make(gone|fell<<2|liar<<4|pl[0]<<6|pl[1]<<8|pl[2]<<10|mark<<12,(forms.size*7919+k*104729)|1),cl=[...Array(X.t_clue(-1)).keys()].map(i=>{const c=X.t_clue(i);return{q:c>>16&255,n:c>>8&255,a:c&255,lie:c>>24&1}});
  made++;sum+=t;most=Math.max(most,t);prove(cl,cl.find(c=>c.lie),see,mark,`układ ${[gone,fell,liar,pl,mark]}`)}}
console.log('A: układów fabuły',forms.size,'| zagadek',made,'| prób średnio',(sum/made).toFixed(1),'najwięcej',most);
if(forms.size!=384)err('układów '+forms.size);if(most>1500)err('za trudno o zagadkę: prób '+most);

// B. To samo na kartkach, które naprawdę leżą w jaskini, i zgodność kartek kłamcy
let n=0,own=0,ownTrue=0,unsigned=0,cards=0,noMark=0;
for(let s=0;s<700;s++){if(X.get(5)==1){X.act(16);X.act(20)}else if(X.get(5)>1)X.act(12);X.set_lex(0);const b=new Uint8Array(mem(),X.seed_ptr(),16);b.fill(0);[...'p'+s].forEach((c,i)=>b[i]=c.charCodeAt(0));X.set_len([60,100,200,400,900][s%5]);X.act(74);const name='p'+s;n++;
 const at=[0,1,2,3].map(r=>X.t_crew(r)),gone=at.findIndex(p=>p<0),see={gone,fell:X.t_tale(1),place:at.map((p,r)=>p<0?3:X.t_tale(3+r))},mark=X.t_geo(4)>=0,lying=new Set();
 if(at.filter(p=>p>=0).length!=3||X.t_tale(3+gone)!=3||new Set(see.place).size!=4)err(name+': nie widać trzech ciał w trzech miejscach');
 {const G=new Uint8Array(mem(),X.t_ptr(2),N),gl=new Int16Array(mem(),X.t_ptr(10),N);for(let i=0;i<N;i++)if(G[i]==12)lying.add(gl[i])}
 const cl=[];for(let i=1;i<=X.get(34);i++){const c=X.t_claim(i);if(c>>16)cl.push({i,q:c>>16,n:c>>8&255,a:c&255})}
 if(cl.length!=X.t_clue(-1)||cl.some(c=>!lying.has(c.i)))err(name+': kartek w jaskini '+cl.length+' z '+X.t_clue(-1));
 const lie=cl.find(c=>c.i==X.t_lie());if(!lie){err(name+': brak kłamstwa');continue}if(!mark)noMark++;prove(cl,lie,see,mark,name);
 // T5: jest historia, w której wszystkie kartki kłamcy razem z kłamstwem są prawdziwe
 const Y=X.t_liar(-1),his=cl.filter(c=>X.t_hand(c.i)==Y);if(!his.includes(lie))err(name+': kłamstwo nie w ręku kłamcy');if(!worlds(his,see,mark).some(w=>!w.no.length))err(name+': T5, kłamca przeczy sam sobie: '+his.map(c=>str(X.t_note(c.i))).join(' / '));
 own+=his.length>1;ownTrue+=his.length-1;cards+=cl.length;unsigned+=cl.filter(c=>X.t_hand(c.i)<0).length}
console.log('B: jaskiń',n,'| bez śladu na stemplu',noMark,'| kłamca napisał też prawdziwe kartki w',own,'średnio',(ownTrue/n).toFixed(2),'| kartek',cards,'bez śladu autora',unsigned);
console.log('sprawdzonych kartek',pairs,'| historie według liczby fałszywych kartek',JSON.stringify(hist));
if(own<n*.75)err('kłamca za rzadko pisze też prawdę: '+own);
if(bad.length){console.log(bad.join('\n'));process.exit(1)}
