import fs from 'fs';
const [part,parts]=(process.env.PART||'0/1').split('/').map(Number);let games=0;   // PART=1/2: druga połowa jaskiń, żeby test mógł iść równolegle
const X=(await WebAssembly.instantiate(fs.readFileSync('core.wasm'))).instance.exports,W=288;
const enc=s=>{const b=new Uint8Array(X.memory.buffer,X.seed_ptr(),16);b.fill(0);for(let i=0;i<s.length;i++)b[i]=s.charCodeAt(i)};
X.init(0,3);X.recolor();X.charset();X.resize(1280,800,11,20);X.zoom(11,20);
let zones=0,roofs=0,bodies=0,al=0,burnt=0,air=0,win=0,lose=[],turns=0;const t0=performance.now();
X.set_touch(process.env.TOUCH?1:0,0);
for(let s=0;s<120;s++){if((s>>2)%parts!==part)continue;games++;const len=[60,150,300,900][s%4];if(X.get(5))X.act(12);enc('z'+s);X.set_len(len);X.act(74);
 const n=X.t_n(0),r=new Int32Array(X.memory.buffer,X.t_ptr(5),n).slice();const go=(t)=>{let k=0;for(;k<60;k++){const x=X.get(8),y=X.get(9);if(y*W+x==t)return 1;const d=t-(y*W+x),a=d==-W?0:d==-1?1:d==W?2:d==1?3:-1;if(a<0)return 0;X.t_set(0,300);X.t_set(3,1);if(X.get(23)){burnt++;X.t_set(6,0)}air=Math.max(air,X.get(24));if(X.tile(t%W,t/W|0)%16==6&&!(X.tile(t%W,t/W|0)>>16&1)){X.t_set(3,1);X.act(8);X.act(4)}X.act(X.t_dir(a));if(X.get(5)>1)return 1;if(y*W+x==X.get(9)*W+X.get(8)&&k>3)X.act(4)}return 0};
 let ok=1;for(let i=1;i<n&&ok;i++)ok=go(r[i]);if(ok){X.act(5);X.act(12);if(!X.get(2))ok=0}for(let i=n-2;i>=0&&ok;i--)ok=go(r[i]);
 if(ok){for(let k=0;k<12&&X.get(5)==1;k++)X.act(X.t_dir(2))}
 if(X.get(5)==2)win++;else lose.push([s,len,ok,X.get(5)]);zones+=X.get(30);roofs+=X.get(28)>al;al=X.get(28);bodies+=X.get(29)>=0;turns+=X.get(3);X.frame(.016)}
console.log('wygrane',win,'/'+games,JSON.stringify(lose),'stropów',zones,'wypraw z zawałem',roofs,'poprzedników',bodies,'poparzenia',burnt,'najdłużej pod wodą',air,'ms/tura',((performance.now()-t0)/turns).toFixed(2));
if(win<games||!games)process.exit(1);
