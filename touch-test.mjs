import fs from 'fs';
const X=(await WebAssembly.instantiate(fs.readFileSync('core.wasm'))).instance.exports,W=288;
const enc=s=>{const b=new Uint8Array(X.memory.buffer,X.seed_ptr(),16);b.fill(0);for(let i=0;i<s.length;i++)b[i]=s.charCodeAt(i)};
X.init(0,3);X.recolor();X.charset();X.resize(1280,800,11,20);X.zoom(11,20);
let zones=0,roofs=0,bodies=0,al=0,burnt=0,air=0,win=0,lose=[],turns=0;const t0=performance.now();
// Losowe stukanie w mapę: marsz (stuknięcie dalej niż o pole) nie może zgasić lampki wodą, poparzyć, wejść pod świeżo spękany strop ani wyprowadzić z jaskini.
X.resize(780,1688,19,35);X.set_touch(1,0);X.zoom(19,35);
let sd=+(process.env.SEED||7);const rnd=n=>(sd=sd*1103515245+12345&0x7fffffff,(sd>>8)%n);let steps=0,walks=0,bad=[],stuck=0;
for(let s=0;s<60;s++){if(X.get(5)>1)X.act(20);if(X.get(5)===1){X.act(16);X.act(20)}enc('t'+s);X.set_len([60,150,300,900][s%4]);X.act(74);if(X.get(5)!==1){bad.push('start '+s);continue}
 const route=new Int32Array(X.memory.buffer,X.t_ptr(5),X.t_n(0)).slice();
 for(let q=0;q<40&&X.get(5)===1;q++){ if(q%8===0){X.t_set(1,route[rnd(route.length)]);X.t_set(0,300);X.t_set(4,1);} for(let i=0;i<30;i++)X.frame(.05,1);
  const hurt=X.get(23);const dx=rnd(15)-7,dy=rnd(13)-6;if(Math.abs(dx)+Math.abs(dy)<2)continue;let go=X.tap((X.get(8)-X.get(17)+dx)*19+9,70+(X.get(9)-X.get(18)+dy)*35+17);if(X.get(5)!==1){bad.push('tap '+s);break}if(!go)continue;walks++;let k=0;
  for(;k<200;k++){const lamp=X.get(6),fled=X.tile(X.get(8),X.get(9))>>16&1;go=X.walk()   /* fled: ucieczka z pola, które zajęło się od iskry; ogień biegnie po porostach razem z graczem */;steps++;const d=X.tile(X.get(8),X.get(9))&15;if(X.get(5)!==1){bad.push('koniec '+s+' faza '+X.get(5));break}if(X.get(23)>hurt&&!fled){bad.push('oparzenie '+s);break}if(lamp&&!X.get(6)&&X.get(0)>0){bad.push('lampka '+s);break}if(!go)break}
  if(k===200)stuck++;}}
console.log(`stuknięcia: ${walks} marszów, ${steps} kroków, bez końca ${stuck}, groźnych ${bad.length}`,bad.slice(0,8).join('; '));process.exit(bad.length||stuck?1:0);
