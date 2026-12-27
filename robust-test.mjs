import fs from 'fs';
// Odporność: losowa gra w oknach każdej wielkości, oszczędne malowanie równe pełnemu, fabuła wyznaczona samym ziarnem, przedmiot nieskasowany przez ciało poprzednika.
const html=fs.readFileSync('/tmp/kaganek-test.html','utf8'),mod=new WebAssembly.Module(Buffer.from(html.match(/atob\("([^"]+)"\)/)[1],'base64')),bad=[];
const make=()=>{const X=new WebAssembly.Instance(mod).exports;X.charset();X.recolor();X.init(0,1);return X};
const str=(X,p)=>{const b=new Uint8Array(X.memory.buffer,p);return Buffer.from(b.subarray(0,b.indexOf(0))).toString()};
const seed=(X,s,len)=>{const b=new Uint8Array(X.memory.buffer,X.seed_ptr(),16);b.fill(0);[...s].forEach((c,i)=>b[i]=c.charCodeAt(0));X.set_len(len)};
const enter=(X,s,len)=>{X.act(11);X.act(16);X.act(20);seed(X,s,len);X.act(74)};

// ── to samo ziarno = ta sama zagadka, także po śmierci gdzie indziej i w tej samej jaskini ──
{const X=make(),grave=a=>new Int32Array(X.memory.buffer,X.grave_ptr(),12).set(a),items=()=>new Uint8Array(X.memory.buffer,X.t_ptr(2),288*220);
 const tale=()=>{let s='';for(let r=0;r<4;r++)s+=str(X,X.t_name(r))+X.t_crew(r)+' ';for(let i=1;i<=X.get(34);i++)s+=str(X,X.t_note(i))+'|';return s};
 const hash=s=>{let h=2166136261;for(const c of s)h=Math.imul(h^c.charCodeAt(0),16777619);return h|0};
 for(let k=0;k<60;k++){const s='st'+k;grave(Array(12).fill(0));enter(X,s,200);const t=tale(),g=items().slice(),at=g.findIndex((v,i)=>v&&v!==6&&i%288>8&&i%288<280);
  grave([7,4,300,at,1,5,0,0,0,0,0,1]);enter(X,s,200);if(tale()!==t)bad.push(s+': inna fabuła po śmierci gdzie indziej');
  grave([7,4,200,at,1,5,0,0,0,0,0,hash(s)]);enter(X,s,200);if(tale()!==t)bad.push(s+': inna fabuła po śmierci w tej jaskini');
  if(X.get(29)<0)bad.push(s+': nie ma ciała poprzednika');if(items().some((v,i)=>v!==g[i]))bad.push(s+': ciało poprzednika skasowało przedmiot')}}

// ── każda szerokość okna, także śmiesznie mała: rysowanie nigdy nie rzuca wyjątku ──
{const X=make();for(let tm=0;tm<3;tm++)for(let w=1;w<420;w+=3)for(const h of[1,70,300]){try{X.set_touch(tm,w&1);X.resize(w,h,8,15);X.zoom(8,15);if(X.get(5)===0)X.act(74);X.frame(.02);if(!X.t_clean())throw Error('niedomalowany obraz');
 for(const a of[16,16,57,57,9,11]){X.act(a);X.frame(.02)}if(tm){for(const a of[56,58,58]){X.act(a);X.frame(.02)}}if(w%30===1){X.act(16);X.act(20);X.frame(.02)}}catch(e){bad.push(`okno ${w}×${h} dotyk ${tm}: ${e.message}`)}}}

// ── losowa gra: nic nie rzuca wyjątku, a obraz jest zawsze odświeżony ──
let frames=0,turns=0;
for(let s=0;s<36;s++){let r=s*7919+13;const R=n=>{r=(Math.imul(r,1103515245)+12345)&0x7fffffff;return(r>>8)%n};const X=make(),tm=s%3;
 const size=()=>{const[w,h]=R(3)===0?[1+R(260),1+R(260)]:tm===1?[390,700]:tm===2?[740,360]:[[700,520],[960,640],[340,480]][R(3)],c=7+R(5);X.set_touch(tm,s&1);X.resize(w,h,c,Math.round(c/.55));X.zoom(5+R(12),9+R(22));return[w,h]};
 let[w,h]=size(),step=0,last=[];seed(X,'r'+s,60+s%5*40);X.act(74);
 try{for(;step<500;step++){const q=R(100);let a=q<58?R(4):q<65?5:q<70?6:q<74?7:q<79?8:q<82?9:q<87?12:q<90?21+R(20):q<97?[10,11,13,14,15,16,20,50,51,53,54,56,57,58,60,61,62,81][R(18)]:-1;
  last=[...last.slice(-7),a];if(a>=0)X.act(a);else{const x=R(w),y=R(h);X.hover(x,y);if(tm&&X.bag_down(x,y)){X.bag_move(R(w),R(h));X.bag_up()}else{const c=X.click(x,y);if(c>=0)X.act(c);else if(tm&&X.over_map(x,y)){X.tap(x,y);for(let i=0;i<20&&X.walk();i++);}}}
  if(X.get(5)===1&&R(40)===0&&X.get(10)!==4){const n=X.t_n(0);X.t_set(1,new Int32Array(X.memory.buffer,X.t_ptr(5),n)[R(n)]);if(R(2)){X.t_set(11,R(5));X.t_set(12,R(4));X.t_set(5,6);X.act(5);X.act(12)}}   // czasem z Artefaktem o losowej cesze i z obróconą mapą
  if(R(120)===0)[w,h]=size();if(R(4)===0){X.frame(R(40)/1000);frames++;if(R(3)===0&&!X.t_clean())throw Error('niedomalowany obraz')}
  if(X.get(1)<0||X.get(1)>20||X.get(0)<0||X.get(0)>300)throw Error('plecak albo oliwa poza zakresem')}turns+=X.get(3)}
 catch(e){bad.push(`gra ${s}, krok ${step}, okno ${w}×${h}, czyny ${last}: ${e.message}`)}}
console.log('odporność: klatek',frames,'tur',turns);if(bad.length){console.log(bad.slice(0,12).join('\n'));process.exit(1)}
