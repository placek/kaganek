// Czy znaki mówią prawdę, notatki się zapełniają, a znak da się poznać; czy fabuła jest spójna i kłamie dokładnie jedna notatka.
// Bez argumentu: statystyka; z argumentem: teksty jednej jaskini.
import fs from 'fs';
const X=(await WebAssembly.instantiate(fs.readFileSync('core.wasm'))).instance.exports,W=288,N=W*220,mem=()=>X.memory.buffer,dec=new TextDecoder();
const str=p=>{const b=new Uint8Array(mem(),p);return dec.decode(b.subarray(0,b.indexOf(0)))},u8=k=>new Uint8Array(mem(),X.t_ptr(k),N);
X.init(0,3);X.recolor();X.charset();X.resize(1280,800,11,20);X.zoom(11,20);
const start=(s,l)=>{if(X.get(5)==1){X.act(16);X.act(20)}else if(X.get(5)>1)X.act(12);const b=new Uint8Array(mem(),X.seed_ptr(),16);b.fill(0);[...s].forEach((c,i)=>b[i]=c.charCodeAt(0));X.set_len(l);X.act(74)};
const ALL=(1<<17)-1;
if(process.argv[2]){X.set_lex(+(process.argv[4]??ALL));start(process.argv[2],+process.argv[3]);for(let i=1;i<X.t_n(3);i++){const t=str(X.t_ins(i));if(t)console.log('napis:',t)}for(let i=1;i<=X.get(34);i++)console.log('notatka:',str(X.t_note(i)));console.log('map',X.get(35));console.log('wejście:',X.t_ent(),'kłamie:',X.t_lie(),'kartka:',str(X.t_body()));process.exit()}
let ins=0,bad=0,notes=0,empty=0,maps=0,why={};const THING={'krzemień':[2,3],'oliwa':[2,1],'grzyb':[2,2]},DIR={'na północ':[0,-1],'na południe':[0,1],'na wschód':[1,0],'na zachód':[-1,0]};
for(let s=0;s<120;s++){const len=[100,200,400,900][s%4];X.set_lex(ALL);start('s'+s,len);const T=u8(0).slice(),G=u8(2).slice(),O=u8(1).slice(),C=u8(8).slice();
 for(let i=1;i<X.t_n(3);i++){const t=str(X.t_ins(i));if(!t)continue;ins++;const at=X.t_insat(i);
  for(const f of t.slice(t.indexOf('„')+1,t.indexOf('”')).split(', ')){const th=Object.keys(THING).find(k=>f.startsWith(k)),d=Object.keys(DIR).find(k=>f.endsWith(k));
   const hit=j=>th?G[j]==THING[th][1]:f.startsWith('Artefakt')?G[j]==6:f.startsWith('woda')?T[j]==4||T[j]==10:f.startsWith('korzenie')?T[j]==6:f.startsWith('komnata')?T[j]==11:f.startsWith('kryształ')?O[j]==2:f.startsWith('kruchy')?C[j]>0:f.startsWith('tajne')?T[j]==13:f.startsWith('ogień')?G[j]==7||O[j]==1:f.startsWith('człowiek')?O[j]==3:false;
   let ok=false;for(let j=0;j<N&&!ok;j++){if(!hit(j))continue;const dx=(j%W-(at%W))*.6,dy=(j/W|0)-(at/W|0);if(d){const[a,b]=DIR[d];ok=a?dx*a>0&&Math.abs(dx)>=Math.abs(dy)-1.3:dy*b>0&&Math.abs(dy)>=Math.abs(dx)-1.3}else ok=true}
   if(!ok){bad++;why[f]=(why[f]||0)+1}}}
 notes+=X.get(34);maps+=X.get(35);for(let i=1;i<=X.get(34);i++)if(!str(X.t_note(i)))empty++}
console.log('napisów',ins,'nieprawdziwych',bad,why,'| notatek',notes,'pustych',empty,'| map',maps);

// ── fabuła ──
// Każda notatka z twierdzeniem (t_claim: rodzaj<<8|wartość) ma się zgadzać z prawdą jaskini (t_fact), z wyjątkiem dokładnie jednej: t_lie.
// Notatka przy wejściu (t_ent) leży blisko startu i podaje prawdziwe imiona, powód, prowadzącego i liczbę dni.
{const CL={LEAD:1,WHY:2,DAYS:3,FIRST:4};const WHYS=['zlecenie towarzystwa naukowego','dług, który trzeba spłacić','rodzinna legenda o skarbie','zakład, że ta jaskinia istnieje'];
 const names=new Set(),kinds={},lead=new Set(),why=new Set(),firsts=new Set();let seeds=0,bad=[],tooLong=0,leftover=0,lieStory=0,lieBody=0,fem=0,male=0,claims=0;
 for(let s=0;s<160;s++){const len=[100,200,400,900][s%4];X.set_lex(ALL);start('f'+s,len);seeds++;
  const ent=X.t_ent(),G=u8(2),gl=new Int16Array(mem(),X.t_ptr(10),N),home=X.get(9)*W+X.get(8),role=[0,1,2,3].map(r=>str(X.t_name(r)));role.forEach(n=>names.add(n));
  const err=m=>bad.push('f'+s+' '+len+': '+m);
  if(new Set(role.map(n=>n[0])).size<4)err('powtórzony inicjał '+role);
  if(!ent){err('brak notatki przy wejściu');continue}
  let at=-1;for(let j=0;j<N;j++)if(G[j]==10&&gl[j]==ent){at=j;break}
  const d=Math.max(Math.abs(at%W-home%W),Math.abs((at/W|0)-(home/W|0)));if(at<0||d>5)err('notatka przy wejściu za daleko: '+d);
  const E=str(X.t_note(ent));role.forEach((n,r)=>{if(!E.includes(n))err('wejście bez imienia '+n)});
  const L=X.t_fact(1),Wy=X.t_fact(2),D=X.t_fact(3);lead.add(L);why.add(Wy);firsts.add(X.t_fact(4));
  if(!E.includes('Prowadzę ja, '+role[L]))err('wejście: zły prowadzący');if(!E.includes('Powód: '+WHYS[Wy]))err('wejście: zły powód');if(!E.includes('za '+D+' dni'))err('wejście: zła liczba dni');
  if(!E.trimEnd().endsWith(role[L][0]+'.'))err('wejście: podpis nie prowadzącego');
  const lies=[];let nreg=X.get(34)-1;
  for(let i=1;i<=X.get(34);i++){const t=str(X.t_note(i));if(!t)err('pusta notatka '+i);if(new TextEncoder().encode(t).length>=296)tooLong++;if(/[{}\[\]<>|]/.test(t)){leftover++;err('nierozwinięty znacznik: '+t)}
   if(!/[.!?”]( [A-ZŁ]\.)?$/.test(t.trim()))err('notatka obcięta: '+t);
   const c=X.t_claim(i),ck=c>>8,cv=c&255;if(ck&&i!=ent){claims++;kinds[ck]=(kinds[ck]||0)+1;if(cv!=X.t_fact(ck))lies.push(i)}}
  const B=str(X.t_body());if(B){const c=X.t_claim(0),ck=c>>8,cv=c&255;claims++;kinds[ck]=(kinds[ck]||0)+1;if(!ck)err('kartka bez twierdzenia');else if(cv!=X.t_fact(ck))lies.push(-1)}
  if(lies.length!=1)err('kłamstw: '+lies.length+' '+JSON.stringify(lies));else if(lies[0]!=X.t_lie())err('t_lie='+X.t_lie()+' a kłamie '+lies[0]);else lies[0]<0?lieBody++:lieStory++;
  const f=X.t_first();if(f<1||f>3)err('zniknął pierwszy: '+f);}
 console.log('fabuła: jaskiń',seeds,'| kłamie notatka',lieStory,'kartka',lieBody,'| twierdzeń',claims,JSON.stringify(kinds),'| imion',names.size,'prowadzących',lead.size,'powodów',why.size,'pierwszych',firsts.size,'| za długich',tooLong,'znaczników',leftover,'| błędów',bad.length);
 if(bad.length){console.log(bad.slice(0,12).join('\n'));process.exit(1)}
 if(names.size<12||lead.size<4||why.size<4||firsts.size<3||lieStory<20||lieBody<5){console.log('fabuła za mało zróżnicowana');process.exit(1)}}
