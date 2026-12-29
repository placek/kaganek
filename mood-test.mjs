// Interfejs w świetle jaskini: jasność i barwa paneli idą za światłem na graczu, blask mija sam, ogień się żarzy, krzemień błyska, a zawał trzęsie obrazem.
import fs from 'fs';
const html=fs.readFileSync('/tmp/kaganek-test.html','utf8'),mod=new WebAssembly.Module(Buffer.from(html.match(/atob\("([^"]+)"\)/)[1],'base64')),W=288,N=W*220,bad=[],no=(ok,s)=>{if(!ok&&bad.length<20)bad.push(s)};
const make=(calm=0)=>{const X=new WebAssembly.Instance(mod).exports,mem=()=>X.memory.buffer,u8=k=>new Uint8Array(mem(),X.t_ptr(k),N);X.charset();X.recolor();X.init(calm,3);X.set_touch(0,0);X.resize(1100,700,10,18);X.zoom(12,22);new Uint8Array(mem(),X.atlas_ptr(0),200*180).fill(255);   // znaki jako pełne pola: tu liczą się barwy, nie kształty

 const start=s=>{X.act(11);X.act(11);if(X.get(5)==1){X.act(16);X.act(20)}else if(X.get(5)>1)X.act(20);const b=new Uint8Array(mem(),X.seed_ptr(),16);b.fill(0);[...s].forEach((c,i)=>b[i]=c.charCodeAt(0));X.set_len(200);X.act(74);if(X.get(5)!=1)throw Error('brak startu')};
 const run=t=>{const r=[];for(let i=0;i<t*50;i++){X.frame(.02);r.push([0,1,2,3,4,5,6].map(k=>X.t_mood(k)/1000))}return r};
 // pusta komora 9×9 bez żadnego światła prócz tego, co położy próba
 const arena=s=>{start(s);const r=new Int32Array(mem(),X.t_ptr(5),X.t_n(0)),c=r[r.length>>1];for(let y=-9;y<=9;y++)for(let x=-9;x<=9;x++){const i=c+y*W+x,in_=Math.abs(x)<5&&Math.abs(y)<5;u8(0)[i]=in_?1:0;for(const k of[1,2,4,8])u8(k)[i]=0}X.t_set(4,0);X.t_set(0,300);X.t_set(3,1);X.t_set(1,c);run(3);return c};
 return{X,u8,start,run,arena,mem}};
const LUM=0,GL=1,EMB=2,R=3,G=4,B=5,last=r=>r[r.length-1],top=(r,k)=>Math.max(...r.map(v=>v[k]));
const{X,u8,start,run,arena}=make();
const mem_=()=>X.memory.buffer,ratio=()=>{const l=v=>[16,8,0].map(s=>{const q=(v>>s&255)/255;return q<=.04045?q/12.92:((q+.055)/1.055)**2.4}),y=v=>{const[b,g,r]=l(v);return .2126*r+.7152*g+.0722*b};let hi=0,lo=9;for(let j=4;j<680;j+=1)for(let x=820;x<1090;x++){const v=y(X.t_px(x,j));if(v>hi)hi=v;if(v<lo)lo=v}return+((hi+.05)/(lo+.05)).toFixed(1)};
// 1. na starcie nic nie razi, a ekran początkowy i koniec wyprawy mają zwykłe barwy
{let g=0;for(let s=0;s<12;s++){X.frame(.02);no(X.t_mood(1)==0,'blask na ekranie początkowym');start('b'+s);g=Math.max(g,top(run(3),GL))}no(g<.1,'blask zaraz po wejściu: '+g)}
// 2. lampka: jasno i ciepło; bez niej ciemno; grzyb, kryształ i ognik dają swoje odcienie
{const c=arena('m'),lamp=last(run(1));X.t_set(3,0);const dark=last(run(4));no(dark[LUM]<lamp[LUM]*.55&&dark[LUM]>.2,`po ciemku ${dark[LUM]}, w lampce ${lamp[LUM]}`);no(dark[6]<lamp[6]*.4,'tło po ciemku nie ciemnieje');no(lamp[R]>lamp[B]*1.2,'lampka nie jest ciepła: '+lamp);
 const tint=put=>{put(1);X.t_set(1,c);const v=last(run(4));put(0);X.t_set(1,c);run(4);return v};
 const sh=tint(v=>u8(2)[c+1]=v?2:0),cr=tint(v=>u8(1)[c+1]=v?2:0);no(sh[LUM]>dark[LUM],'grzyb nie rozjaśnia');no(sh[G]>sh[R]&&sh[G]>sh[B],'grzyb nie jest zielonkawy: '+sh);console.log('lampka',lamp.map(v=>v.toFixed(2)).join(' '),'| ciemno',dark.map(v=>v.toFixed(2)).join(' '),'| grzyb',sh.map(v=>v.toFixed(2)).join(' '),'| kryształ',cr.map(v=>v.toFixed(2)).join(' '));
 no(cr[LUM]>dark[LUM]&&cr[R]>cr[G]&&cr[B]>cr[G],'kryształ nie jest różowy: '+cr)}
// 3. nagły blask po ciemności zalewa wszystko i mija bez żadnego ruchu gracza; zwykły krok w lampce nie razi
{const c=arena('n');no(top(run(3),GL)<.05,'stałe światło lampki razi');X.t_set(3,0);run(8);const t=X.get(3);X.t_set(3,1);const r=run(4),p=top(r,GL);no(p>.6,'nagłe światło nie razi: '+p);no(last(r)[GL]<.06,'blask nie mija: '+last(r)[GL]);const dl=r.filter(v=>v[GL]>.4).length*.02;no(dl>.1&&dl<1.5,'blask trwa '+dl);no(X.get(3)==t,'blask zabrał turę');console.log('blask: szczyt',p.toFixed(2),'gęsty przez',dl.toFixed(2),'s')
 X.t_set(3,1);let g=0;for(let k=0;k<6;k++){X.act(k%2?1:3);g=Math.max(g,top(run(.2),GL))}no(g<.1,'zwykły krok razi: '+g)}
// 4. ogień: napisy żarzą się, i to nierówno; przy samej lampce nie
{const c=arena('o');no(last(run(1))[EMB]==0,'lampka się żarzy');u8(0)[c+1]=2;X.t_burn(c+1,9);const r=run(3);no(last(r)[EMB]>.3,'ogień się nie żarzy: '+last(r));const px=()=>{let s=0;for(let y=5;y<60;y++)for(let x=20;x<140;x++)s+=X.t_px(x,y)&255;return s},a=new Set;for(let i=0;i<25;i++){run(.1);a.add(px())}no(a.size>8,'żar stoi w miejscu: '+a.size);X.t_burn(c+1,0);no(last(run(3))[EMB]==0,'żar nie gaśnie');console.log('żar',last(r)[EMB],'odmian',a.size)}
// 5. krzemień: dwa błyski, nie więcej, także przy zapalonej lampce
{let n=0;const c=arena('p');X.t_set(3,0);X.t_set(2,3);run(5);const l=X.get(3);X.act(6);const r=run(2).map(v=>v[GL]);let up=0,lo=0,hi=0,rise=1;for(const v of r){if(rise){hi=Math.max(hi,v);if(hi>.15&&v<hi-.1){up++;rise=0;lo=v}}else{lo=Math.min(lo,v);if(v>lo+.1){rise=1;hi=v}}}console.log('krzemień: tur',X.get(3)-l,'szczyt',Math.max(...r).toFixed(2),'błysków',up);no(X.get(3)>l,'krzemień nie krzesał');no(Math.max(...r)>.5,'krzemień nie błyska: '+Math.max(...r));no(up==2,'błysków: '+up);no(r[r.length-1]<.1,'błysk nie gaśnie')}
// 6. zawał trzęsie, bliski mocniej niż daleki, i zaraz cichnie; przy ograniczonym ruchu wcale
const quake=(m,d)=>{const c=m.arena('q'),i=c+d;m.X.t_set(3,1);const z=new Int32Array(m.mem(),m.X.t_zone(),2);m.u8(8).fill(0);m.u8(8)[i]=1;z[1]=2;m.X.act(4);m.X.act(4);const a=m.X.get(53);m.X.frame(.02);const f=m.X.get(53);m.run(1.2);return[a,f,m.X.get(53),m.u8(0)[i]]};
{const near=quake({X,u8,run,arena,mem:()=>X.memory.buffer},2),far=quake({X,u8,run,arena,mem:()=>X.memory.buffer},W*40);console.log('zawał: blisko',near.join(' '),'daleko',far.join(' '));no(near[3]==14&&far[3]==14,'zawału nie było');no(near[0]>900&&far[0]>200&&far[0]<near[0]*.6,'wstrząs nie zależy od odległości');no(!near[2]&&!far[2],'wstrząs nie ustaje');
 const q=make(1),s=quake(q,2);no(s[3]==14&&!s[1],'wstrząs mimo ograniczonego ruchu');q.arena('r');q.X.t_set(3,0);q.run(8);q.X.t_set(3,1);const g=top(q.run(2),GL);no(g<=.17,'blask mimo ograniczonego ruchu: '+g)}
// 7. gdy oko przywyknie, napisy da się czytać w każdym świetle; oszczędne malowanie zgadza się z pełnym także w blasku i żarze
{const c=arena('s');const out={};for(const[n,put]of Object.entries({lampka:()=>X.t_set(3,1),ciemno:()=>X.t_set(3,0),grzyb:()=>{u8(2)[c+1]=2},kryształ:()=>{u8(2)[c+1]=0;u8(1)[c+1]=2},ogień:()=>{u8(1)[c+1]=0;u8(0)[c+1]=2;X.t_burn(c+1,9)}})){put();X.t_set(1,c);for(let i=0;i<20;i++){run(.1);if(!X.t_clean()){no(0,n+': niedomalowany obraz');break}}run(3);out[n]=ratio();no(out[n]>4,`${n}: kontrast ${out[n]}`)}console.log('kontrast',JSON.stringify(out))}
// 8. ognik, który prowadzi: panele biorą jego niebieskawą barwę
{let n=0;for(let s=0;s<60&&n<3;s++){start('w'+s);X.t_set(4,0);X.t_set(3,0);const r=new Int32Array(mem_(),X.t_ptr(5),X.t_n(0));X.t_set(1,r[r.length>>1]);for(let k=0;k<120&&!X.t_wisp(3)&&X.get(5)==1;k++){X.t_set(6,0);X.act(4)}if(X.t_wisp(0)<0||!X.t_wisp(3)||X.get(5)!=1)continue;
  const w=X.t_wisp(1);X.t_set(1,w);const v=last(run(4));if(!n)console.log('ognik',v.map(q=>q.toFixed(2)).join(' '));n++;no(v[LUM]>.45&&v[B]>v[R]*1.05,'ognik nie barwi interfejsu: '+v)}no(n>0,'nie było ognika')}
// 9. w pozostałych schematach barw też jest co czytać: tekst i tło różnią się po ciemku i w lampce
{for(const m of html.matchAll(/'([a-z]+)':\s*'([0-9a-f]{6}(?: [0-9a-f]{6}){15})'/g)){new Uint32Array(mem_(),X.pal_ptr(),16).set(m[2].split(' ').map(h=>parseInt(h,16)));X.repaint();arena('t');const o={};for(const[n,l]of[['lampka',1],['ciemno',0]]){X.t_set(3,l);run(8);o[n]=ratio();no(o[n]>3,`${m[1]}, ${n}: kontrast ${o[n]}`)}console.log(m[1],JSON.stringify(o))}}
if(bad.length){console.log(bad.join('\n'));process.exit(1)}
