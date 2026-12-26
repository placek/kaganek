// Światło: oczy przywykające do ciemności i olśnienie, palenie kartek, odblaskowe kamyki, napisy z zimnego światła, tafle miki, zasłona lampki.
import fs from 'fs';
const X=(await WebAssembly.instantiate(fs.readFileSync('core.wasm'))).instance.exports,W=288,N=W*220,mem=()=>X.memory.buffer,dec=new TextDecoder();
const str=p=>{const b=new Uint8Array(mem(),p);return dec.decode(b.subarray(0,b.indexOf(0)))},u8=k=>new Uint8Array(mem(),X.t_ptr(k),N),me=()=>X.get(9)*W+X.get(8);
X.init(0,3);X.recolor();X.charset();X.resize(1280,800,11,20);X.zoom(11,20);
const start=(s,l)=>{if(X.get(5)==1){X.act(16);X.act(20)}else if(X.get(5)>1)X.act(12);const b=new Uint8Array(mem(),X.seed_ptr(),16);b.fill(0);[...s].forEach((c,i)=>b[i]=c.charCodeAt(0));X.set_len(l);X.act(74)};
const SHROOM=2,FLINT=3,GLINT=15,NOTE=12,READ=13,MAP=14,bad=[],log=(n=4)=>[...Array(n).keys()].map(k=>str(X.t_log(k))).join(' | '),bag=()=>[...Array(X.get(1)).keys()].map(e=>X.bag_at(e)&31);
const lit=i=>X.light_at(i%W,i/W|0),route=()=>new Int32Array(mem(),X.t_ptr(5),X.t_n(0)).slice();
// spokojne miejsce na trasie: pole i jego wschodni sąsiad to gołe dno, w pobliżu żadnego obcego światła
const calm=()=>{const T=u8(0),G=u8(2),O=u8(1),r=route();X.t_set(4,0);X.t_set(3,0);for(let k=r.length>>1;k<r.length-6;k++){const c=r[k];if(T[c]!=1||T[c+1]!=1||G[c]||G[c+1]||O[c]||O[c+1])continue;X.t_set(1,c);if(lit(c)==0)return c}return -1};
const wait=n=>{for(let k=0;k<n&&X.get(5)==1;k++){X.t_set(6,0);X.act(4)}};
// 1. oczy: po ADAPT_T turach widać sąsiednie pola, nieznany kamień przestaje grozić, a nagły płomień oślepia na parę tur
{let n=0,seen=0,far=0,trips=0,dazed=0,turns={},quiet=0;for(let s=0;s<150;s++){start('n'+s,300);const c=calm();if(c<0||lit(c+1)>0)continue;
  wait(16);if(X.get(5)!=1||lit(c)>.2)continue;n++;if(X.get(42)!=15){bad.push('n'+s+': oczy nie przywykły: '+X.get(42));continue}
  if(lit(c+1)>.05)seen++;if(lit(c+5)>.05&&X.t_n(4)==0)far++;
  if(s%2){u8(2)[c+1]=9;u8(14)[c+1]=0;wait(1);X.act(3);if(X.get(5)>1||log(3).includes('Potykasz'))trips++}
  else{X.t_set(0,300);X.t_set(2,FLINT);X.act(21);X.act(6);if(X.get(43)){dazed++;const v=X.get(7);let k=0;while(X.get(43)&&k<20){wait(1);k++}turns[k]=(turns[k]||0)+1;if(v<950)bad.push('olśniony przy słabym świetle '+v)}else bad.push('n'+s+': nie olśniło: '+log());
    // drugi raz, od razu: oczy nieprzyzwyczajone, więc nic się nie dzieje
    X.t_set(3,0);wait(3);X.t_set(2,FLINT);X.act(20+X.get(1));X.act(6);if(!X.get(43))quiet++}}
 console.log('oczy: prób',n,'(zaczynanych w całkowitej ciemności) | potem widać obok',seen,'daleko',far,'| potknięć o nieznany kamień',trips,'| olśnień',dazed,'trwają',JSON.stringify(turns),'| bez przywyknięcia nie oślepia',quiet);
 if(n<90||seen<n||far||trips||dazed<50||quiet<dazed)bad.push('oczy: '+[n,seen,far,trips,dazed,quiet])}
// 2. zimne światło (grzyb w ręku) nie przeszkadza oczom
{start('n1',300);calm();X.t_set(2,SHROOM);wait(16);if(X.get(42)!=15)bad.push('grzyb psuje wzrok nocny: '+X.get(42))}
// 3. palenie: kartka i mapa dają światło na kilka tur i znikają razem z tym, co na nich było; bez ognia się nie zapalą
{start('p1',300);let c=calm();const read=()=>X.t_set(0,300);
 const G=u8(2),gl=new Int16Array(mem(),X.t_ptr(10),N),find=k=>{for(let i=0;i<N;i++)if(G[i]==k)return i;return -1};
 const m=find(MAP),nt=find(NOTE);if(u8(0)[m]==12)u8(0)[m]=1;if(u8(0)[nt]==12)u8(0)[nt]=1;
 read();X.t_set(3,1);X.t_set(1,m);X.act(5);X.act(12);X.t_set(3,1);X.t_set(1,nt);X.act(5);X.act(12);if(bag().join()!=MAP+','+NOTE)bad.push('plecak przed paleniem: '+bag());
 X.t_set(3,1);X.act(21);X.act(6);const sk=()=>u8(9).reduce((a,v)=>a+(v>0),0),drawn=sk();if(!drawn)bad.push('mapa nic nie narysowała: '+log());
 c=calm.call(null);X.t_set(4,0);                                   // calm() opróżnia plecak, więc kartki wracają przez t_set
 X.t_set(2,NOTE);X.act(21);X.act(13);if(!bag().includes(NOTE)||X.get(45))bad.push('zapaliła się bez ognia');X.act(11);
 X.t_set(2,FLINT);X.act(21);X.act(13);if(bag().includes(NOTE)||!X.get(45)||X.get(7)<950)bad.push('krzemień nie zapalił kartki albo jest ciemno: '+bag()+' '+X.get(7)+' '+log());
 let k=1;for(;X.get(45)&&k<40;k++)wait(1);if(k<6||k>9||lit(me())>.2)bad.push('kartka paliła się '+k);
 // od płonącej kartki odpala się lampkę
 X.t_set(4,0);X.t_set(2,NOTE);X.t_set(2,FLINT);X.act(21);X.act(13);X.t_set(0,100);X.act(8);if(!X.get(6)||!log(2).includes('kartki'))bad.push('lampka nie zajęła się od kartki: '+log());
 // spalona mapa zabiera swój rysunek
 start('p1',300);const m2=find(MAP);if(u8(0)[m2]==12)u8(0)[m2]=1;X.t_set(4,0);X.t_set(1,m2);X.act(5);X.act(12);X.act(21);X.act(6);const a=sk();X.act(21);X.act(13);let q=1;const b=sk();for(;X.get(45)&&q<60;q++){X.t_set(6,0);X.act(4)}
 console.log('kartka pali się tur',k,'| mapa',q,'| zarys z mapy przed',a,'po',b);if(!a||b||q<17||q>21)bad.push('spalona mapa: '+[a,b,q])
 // tak samo mapa, która leżała obejrzana obok ognia
 start('p1',300);const m3=find(MAP);if(u8(0)[m3]==12)u8(0)[m3]=1;X.t_set(4,0);X.t_set(1,m3);X.act(5);X.act(12);X.act(21);X.act(6);const a3=sk();X.act(21);X.act(7);const lay=u8(2)[m3]==MAP;X.t_set(2,7);X.act(21);X.act(6);const b3=sk();
 console.log('mapa przy pochodni: zarys przed',a3,'po',b3);if(!a3||!lay||b3||u8(2).slice(m3-1,m3+2).includes(MAP)||!log().includes('Mapa leżąca przy ogniu'))bad.push('mapa przy pochodni: '+[a3,lay,b3,log()])}
// 4. odblaskowy kamyk widać daleko poza zasięgiem światła, ale tylko gdy gracz ma jakiekolwiek światło; sam niczego nie oświetla
{let caves=0,none=0,tried=0,shine=0,dark=0,spill=0,mx=0;for(let s=0;s<80;s++){start('k'+s,[60,150,300,900][s%4]);caves++;const G=u8(2),T=u8(0);if(!G.includes(GLINT))none++;u8(11).fill(0);
  const r=route();let done=0;for(let k=8;k<r.length-4&&!done;k+=3){if(T[r[k]]==6||T[r[k]]==14)continue;X.t_set(4,0);X.t_set(3,0);X.t_set(1,r[k]);if(lit(r[k])>0)continue;
   for(let d=9;d<18;d++){for(const v of[d,-d,d*W,-d*W]){const j=r[k]+v;if(j<0||j>=N||T[j]!=1||G[j]||u8(1)[j]||(j/W|0)<X.get(18)||(j/W|0)>=X.get(18)+X.get(20)||!(X.tile(j%W,j/W|0)>>17&1)||lit(j)>0)continue;const near=lit(j+1)+lit(j-1);
     G[j]=GLINT;X.t_set(1,r[k]);if(u8(12)[j])dark++;X.t_set(2,SHROOM);X.t_set(1,r[k]);tried++;if(u8(12)[j]){shine++;mx=Math.max(mx,d)}if(lit(j)>.02||lit(j+1)+lit(j-1)>near+.02)spill++;G[j]=0;done=1;break}if(done)break}}}
 console.log('kamyki: jaskiń',caves,'bez kamyka',none,'| prób z daleka',tried,'błysnęło',shine,'(najdalej',mx,'pól) po ciemku',dark,'oświetliło otoczenie',spill);
 if(none>caves*.05||tried<25||shine<tried||dark||spill)bad.push('kamyki: '+[none,tried,shine,dark,spill])}
// 5. napisy z zimnego światła: widać je przy grzybie, nie widać przy lampce; mówią prawdę o przejściach
{let caves=0,with_=0,tot=0,cold=0,fire=0,door=0;const A=(1<<17)-1;for(let s=0;s<60;s++){X.set_lex(A);start('c'+s,[100,200,400,900][s%4]);caves++;let any=0;const M=u8(4),T=u8(0);
  for(let id=1;id<X.t_n(3);id++){if(!X.t_cold(id))continue;any=1;tot++;const t=str(X.t_ins(id));if(!t.startsWith('Świeci w skale: '))bad.push('zły wstęp: '+t);if(t.includes('tajn'))door++;
   const at=X.t_insat(id),f=[1,-1,W,-W].map(d=>at+d).find(j=>T[j]&&T[j]!=13&&T[j]!=9&&T[j]!=6&&T[j]!=14&&T[j]!=4&&T[j]!=12);if(f===undefined){tot--;continue}
   X.t_set(4,0);X.t_set(0,300);X.t_set(3,1);X.t_set(1,f);if(u8(13)[at])fire++;X.t_set(3,0);X.t_set(2,SHROOM);X.t_set(1,f);if(u8(13)[at]&&u8(14)[at])cold++}
  with_+=any}
 console.log('zimne napisy: w jaskiniach',with_,'/',caves,'| razem',tot,'przy grzybie widać',cold,'przy lampce',fire,'| o tajnych przejściach',door);
 if(with_<caves*.8||cold<tot*.95||fire>tot*.05||!door)bad.push('zimne napisy: '+[with_,caves,tot,cold,fire,door])}
// 6. tafle miki: z daleka oddają światło lampki na pola, których ona sama nie dosięga
{let caves=0,none=0,tried=0,brighter=0,hidden=0;for(let s=0;s<60;s++){start('l'+s,[100,300][s%2]);caves++;const Mi=u8(11),T=u8(0),r=route();let c=-1,mj=-1;if(!Mi.includes(1)){none++;continue}
  for(let j=0;j<N&&c<0;j++)if(Mi[j]){if(T[j]!=0)bad.push('tafla poza skałą');for(const d of[W,-W,1,-1])for(let q=7;q<13&&c<0;q++){let ok=1;for(let e=1;e<=q;e++)ok&=T[j+d*e]==1||T[j+d*e]==5;if(ok){c=j+d*q;mj=j;var f=j+d}}}
  if(c<0)continue;const keep=[];for(let j=0;j<N;j++)if(Mi[j])keep.push(j);X.t_set(4,0);X.t_set(0,300);X.t_set(3,1);X.t_set(1,c);const on=lit(f);for(const j of keep)Mi[j]=0;X.t_set(1,c);const off=lit(f);for(const j of keep)Mi[j]=1;tried++;if(on>off+.05)brighter++;
  X.t_set(1,c);X.act(54);if(X.get(44)!=1||lit(f)>=on)hidden++}
 console.log('tafle: jaskiń',caves,'bez tafli',none,'| prób',tried,'rozjaśniły otoczenie',brighter,'| świeciły przy zasłoniętej lampce',hidden);if(none>caves*.1||tried<15||brighter<tried||hidden)bad.push('tafle: '+[none,tried,brighter,hidden])}
// 7. zasłona: płomień pali się dalej, wolniej, a odsłonięty świeci od razu
{start('h1',300);calm();X.t_set(0,200);X.t_set(3,1);X.act(54);const f0=X.get(0);wait(40);const u=f0-X.get(0);if(!X.get(6)||u<15||u>25)bad.push('zasłonięta zużyła '+u);X.act(54);if(X.get(44)||X.get(7)<950)bad.push('odsłonięta nie świeci '+X.get(7));if(!X.get(43))bad.push('odsłonięcie po ciemku nie olśniło');console.log('zasłonięta lampka: 40 tur, oliwy',u)}
// sala 33×13 bez niczego, gracz pośrodku; zwraca jego pole
const hall=s=>{start(s,300);calm();const r=route();let c=0;for(const i of r)if(i%W>40&&i%W<W-40&&i/W>30&&i/W<180){c=i;break}for(let y=-9;y<=9;y++)for(let x=-19;x<=19;x++){const i=c+y*W+x;u8(0)[i]=Math.abs(x)<17&&Math.abs(y)<7?1:0;for(const k of[1,2,4,8,11,19])u8(k)[i]=0;X.t_burn(i,0)}X.t_set(4,0);X.t_set(0,300);X.t_set(3,0);X.t_set(1,c);for(let y=-6;y<=6;y++)for(let x=-16;x<=16;x++)if(lit(c+y*W+x)>0)return-1;   /* ognik w sali psułby pomiar */
 X.t_set(3,1);X.t_set(1,c);return c};
// 8. snop: przed graczem sięga dalej niż odsłonięta lampka, z tyłu i z boku jest ciemno, na rękach jasno; idzie za krokiem, także w ścianę
{const D=[-W,1,W,-1],A=[0,3,2,1];let n=0;for(let s=0;s<24;s++){const c=hall('b'+s);if(c<0)continue;X.act(3);X.act(1);const at=()=>X.get(9)*W+X.get(8),far=lit(at()-13),side=lit(at()+4*W);X.act(55);const p=at();
  if(X.get(50)!=1||X.get(51)!=3)bad.push('snop: stan '+[X.get(50),X.get(51)]);if(!(lit(p-13)>far+.03))bad.push('snop nie sięga dalej: '+[far,lit(p-13)]);if(lit(p+5)>.01||lit(p+4*W)>.01||side<.05)bad.push('snop świeci na boki: '+[lit(p+5),lit(p+4*W),side]);if(X.get(7)<950)bad.push('przy snopie ciemno na rękach '+X.get(7));
  for(let k=0;k<4;k++){const q=at();u8(0)[q+D[k]]=0;const t=X.get(3);X.act(A[k]);if(at()!=q||X.get(3)!=t||X.get(51)!=k)bad.push('obrót w ścianę: '+[k,X.get(51),X.get(3)-t]);u8(0)[q+D[k]]=1;X.t_set(1,q);if(!(lit(q+4*D[k])>.05)||lit(q-4*D[k])>.01)bad.push('snop nie obrócił się '+k)}
  X.act(54);if(X.get(44)!=1)bad.push('snopu nie da się zasłonić');X.act(54);if(X.get(44)||!X.get(50))bad.push('po odsłonięciu snop ma wrócić');X.act(55);if(X.get(50)||lit(at()+4*W)<.05)bad.push('światło się nie rozlało');n++}
 console.log('snop: prób',n);if(n<8)bad.push('za mało prób snopu')}
// 9. tafla miki jest lustrem: przegroda zasłania drugą połowę sali, a w tafli nad nią widać i oświetla się to, co za przegrodą, i to po właściwej stronie
{let n=0;for(let s=0;s<24;s++){const c=hall('z'+s);if(c<0)continue;const V=()=>u8(20);for(let y=-3;y<=6;y++)u8(0)[c+y*W]=0;const me=c-4;X.t_set(1,me);const q=c+4,v0=V()[q],l0=lit(q);for(const x of[-1,0,1])u8(11)[c-7*W+x]=1;X.t_set(1,me);const v1=V()[q],l1=lit(q),off=V()[c+14];
  if(v0||l0>0)bad.push('przegroda przepuszcza '+[v0,l0]);if(!v1||!(l1>.02))bad.push('w tafli nic nie widać '+[v1,l1]);if(off)bad.push('tafla pokazuje to, co pod innym kątem');X.act(54);if(lit(q)>0)bad.push('odbicie bez światła');n++}
 console.log('lustro: prób',n);if(n<8)bad.push('za mało prób lustra')}
if(bad.length){console.log(bad.slice(0,15).join('\n'));process.exit(1)}
