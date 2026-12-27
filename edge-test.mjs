// Styki mechanik: ogień i woda, iskra i gaz, kamień znany z dotyku, koszt knota, oparzenia a długość jaskini, pamięć tego, co widziano, ognik i przeniesiony Artefakt, rzeczy poprzednika.
import fs from 'fs';
const X=(await WebAssembly.instantiate(fs.readFileSync('core.wasm'))).instance.exports,W=288,N=W*220,mem=()=>X.memory.buffer,bad=[],D=[-W,-1,W,1];
const u8=k=>new Uint8Array(mem(),X.t_ptr(k),N),s16=k=>new Int16Array(mem(),X.t_ptr(k),N),T=()=>u8(0),G=()=>u8(2),gas=()=>u8(19),burns=i=>X.tile(i%W,i/W|0)>>16&1,me=()=>X.get(9)*W+X.get(8);
X.init(0,3);X.recolor();X.charset();X.resize(1280,800,11,20);X.zoom(11,20);
const start=(s,l=300)=>{if(X.get(5)==1){X.act(11);X.act(16);X.act(20)}else if(X.get(5)>1)X.act(12);const b=new Uint8Array(mem(),X.seed_ptr(),16);b.fill(0);[...s].forEach((c,i)=>b[i]=c.charCodeAt(0));X.set_len(l);X.act(74)};
const str=p=>{const b=new Uint8Array(mem(),p,400);return Buffer.from(b.subarray(0,b.indexOf(0))).toString()},since=l=>{let s='';for(let k=0;k<X.get(26)-l;k++)s+=str(X.t_log(k))+'|';return s};
const room=s=>{start(s);const r=new Int32Array(mem(),X.t_ptr(5),X.t_n(0)),c=r[r.length>>1],x=Math.min(Math.max(c%W,12),W-13),y=Math.min(Math.max(c/W|0,10),208),m=y*W+x;      // pusta sala 15×11
  for(let b=-6;b<=6;b++)for(let a=-8;a<=8;a++){const i=m+b*W+a;T()[i]=Math.abs(b)==6||Math.abs(a)==8?0:1;for(const k of[1,2,4,8,11,14,15,19])u8(k)[i]=0;s16(10)[i]=s16(18)[i]=0;X.t_burn(i,0)}
  X.t_set(4,0);X.t_set(0,300);X.t_set(3,1);X.t_set(1,m);return m};
const n={},hit=(k,v,want=0)=>{n[k]??=[0,0];n[k][1]++;if(!!v==!!want)n[k][0]++;else if(!bad.includes(k))bad.push(k)};
for(let s=0;s<25;s++){let c=room('a'+s),l;
  for(let a=-2;a<=2;a++)for(let b=-2;b<=2;b++){T()[c+3+b*W+a]=b<0?3:10;gas()[c+3+b*W+a]=1}G()[c+3]=1;G()[c+4]=5;G()[c+5]=7;G()[c+3-W]=1;G()[c+4-W]=2;s16(10)[c+5]=100;X.t_burn(c+1,3);for(let k=0;k<20;k++)X.act(4);
  hit('gaz nad wodą się wypala',gas()[c+3],0);hit('rzeczy w wodzie nie płoną, a woda zostaje wodą',G()[c+3]==1&&G()[c+4]==5&&G()[c+5]==7&&s16(10)[c+5]==100&&G()[c+3-W]==1&&G()[c+4-W]==2&&T()[c+3]==10&&T()[c+3-W]==3,1);
  for(const fuel of[0,200]){c=room('b'+s);X.t_set(10,1);for(let a=-2;a<=2;a++)gas()[c+a]=1;X.t_set(0,fuel);X.t_set(3,0);X.t_set(2,3);X.act(21);X.act(6);hit('krzesanie iskier w gazie zawsze go podpala',gas()[c],0)}
  c=room('c'+s);X.t_set(3,0);X.t_set(2,9);X.act(21);X.act(7);l=X.get(26);for(let k=0;k<8&&X.get(5)==1;k++){X.act(3);X.act(1)}hit('gracz nie potyka się o kamień, który sam położył',X.get(5)>1||since(l).includes('Potykasz'),0);
  c=room('d'+s);X.t_set(3,0);G()[c+1]=9;X.act(3);if(X.get(5)==1){l=X.get(26);for(let k=0;k<8&&X.get(5)==1;k++){X.act(1);X.act(3)}hit('kamień raz wymacany już nie grozi',X.get(5)>1||since(l).includes('Potykasz'),0)}
  c=room('e'+s);l=X.get(3);X.act(10);hit('skręcenie knota trwa turę',X.get(3)-l==1&&X.get(31),1);
  c=room('g'+s);const g=G().indexOf(6);if(g>=0){G()[g]=0;G()[c+3]=6;X.t_set(3,0);for(let k=0;k<40&&X.t_wisp(0)<0;k++)X.act(4);hit('ognik nie prowadzi tam, gdzie Artefaktu już nie ma',X.t_wisp(0)>=0&&X.t_wisp(2)==g,0)}
  // coś płonie za ścianą: szkic i pamięć pokazują stan sprzed pożaru, a po powrocie ze światłem to, co jest
  c=room('h'+s);T()[c+5]=2;G()[c+6]=5;T()[c+6]=2;if(X.get(30))u8(8)[c+7]=1;for(let k=0;k<4;k++)X.act(3);const w=u8(21);for(let k=0;k<4;k++)X.act(1);for(let b=-6;b<=6;b++)T()[c+3+b*W]=0;X.t_set(1,c-3);X.act(4);X.t_burn(c+6,4);X.t_burn(c+5,4);for(let k=0;k<18;k++)X.act(4);if(X.get(30))hit('zawał za plecami: pamięć go nie zna',T()[c+7]==14&&w[c+7]==2&&u8(17)[c+7],1);
  hit('spalone za plecami: jaskinia się zmieniła, pamięć nie',T()[c+5]==8&&!G()[c+6]&&w[c+5]==3&&w[c+6]==3,1);X.t_set(1,c+4);X.act(4);hit('po powrocie pamięć zgadza się z jaskinią',w[c+5]||w[c+6],0)}
// oparzenia: im dłuższa jaskinia, tym więcej ich zniesie, a gra kończy się dokładnie na granicy
{const m=[];for(const len of[100,200,400,900,2000]){start('dl',len);const k=X.get(52);m.push(k);const at=me();T()[at]=1;for(let b=0;b<k&&X.get(5)==1;b++){hit('przed ostatnim oparzeniem gra trwa',X.get(5)==1,1);X.t_burn(at,3);X.act(4)}hit('ostatnie oparzenie kończy grę',X.get(5)==4,1)}
 console.log('oparzenia do końca gry dla długości 100, 200, 400, 900, 2000:',m.join(' '));if(m[0]!=5||m[1]!=5||m.some((v,i)=>i&&v<m[i-1])||m[4]<=m[2])bad.push('limit oparzeń: '+m)}
// poprzednik zabrał kilof i kompas: nie ma ich drugi raz przy ciałach; w ogniu nie ocalała pochodnia ani kość
{const hash=s=>{let h=2166136261;for(const c of s)h=Math.imul(h^c.charCodeAt(0),16777619);return h|0},grave=new Int32Array(mem(),X.grave_ptr(),12);start('zz1',200);const at=me()-W;grave.set([7,6,200,at,2,10,16,0,0,0,0,hash('zz1')]);start('zz1',200);hit('kilof i kompas są w jaskini tylko raz',X.get(29)>=0&&!X.t_geo(1)&&!X.t_geo(2),1);
 for(let s=0;s<30;s++){grave.fill(0);start('sp'+s,200);X.t_set(4,0);for(const k of[7,5,1,2])X.t_set(2,k);const p=me();for(let k=0;k<9&&X.get(5)==1;k++){X.t_burn(p,3);X.act(4)}hit('w ogniu nie ocalało nic, co się pali',X.get(5)==4&&grave[4]==0,1)}grave.fill(0)}
for(const k in n)console.log((n[k][0]==n[k][1]?'✓ ':'✗ ')+k,n[k].join('/'));
if(bad.length){console.log('BŁĘDY:',bad.join(' · '));process.exit(1)}
