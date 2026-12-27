import fs from 'fs';
// Zapis: odczytana wyprawa toczy się dalej dokładnie tak samo, link jest krótki, a popsuty albo obcy zapis niczego nie rusza.
const W=288,N=W*220,dec=new TextDecoder(),bad=[],code=fs.readFileSync('core.wasm');
const mk=async(w=1280,h=800,c=11,r=20,t=0)=>{const X=(await WebAssembly.instantiate(code)).instance.exports;X.init(0,3);X.recolor();X.charset();X.resize(w,h,c,r);X.set_touch(t,0);X.zoom(c,r);return X};
const u8=(X,p,n)=>new Uint8Array(X.memory.buffer,p,n),str=(X,p)=>{const b=u8(X,p);return dec.decode(b.subarray(0,b.indexOf(0)))};
const save=(X,k=60)=>{const n=X.save(k),s=str(X,X.save_ptr());if(n!=s.length||!n)bad.push('zła długość zapisu');return s};
const load=(X,s)=>{const m=u8(X,X.save_ptr(),s.length+1);[...s].forEach((c,i)=>m[i]=c.charCodeAt(0));m[s.length]=0;return X.load()};
const start=(X,s,len)=>{X.act(11);X.act(11);if(X.get(5)==1){X.act(16);X.act(20)}else if(X.get(5)>1)X.act(20);const b=u8(X,X.seed_ptr(),16);b.fill(0);[...s].forEach((c,i)=>b[i]=c.charCodeAt(0));X.set_len(len);X.act(74);if(X.get(5)!=1)throw Error('brak startu')};
let r=7;const R=n=>(r=Math.imul(r,1103515245)+12345>>>0,(r>>>8)%n);
const ACT=[0,1,2,3,0,1,2,3,0,1,2,3,4,5,5,12,12,6,6,7,8,8,9,10,11,13,14,15,19,21,22,23,41,54,53];
const same=(A,B,w)=>{const L=X=>[8,9,0,1,3,4,5,6,10,23,24,28,31,42,43,44,45,46].map(k=>X.get(k)).join()+'|'+[0,1,2].map(k=>str(X,X.t_log(k))).join('|');
  if(L(A)!==L(B)){bad.push(`${w}: rozeszły się\n   ${L(A)}\n   ${L(B)}`);return 0}if(A.get(5)==1&&A.get(10)==0&&save(A,0)!==save(B,0)){bad.push(w+': stan poza ekranem jest inny');return 0}return 1};
const A=await mk(),B=await mk(),PART=+(process.env.PART||'0/1').split('/')[0],OF=+(process.env.PART||'0/1').split('/')[1];
let runs=0,moves=0,ends=0,held=0,long=0;const size=[];
for(let s=PART;s<48;s+=OF){r=s*7919+7;const len=[80,200,400,900][s%4];A.set_mem(s&1);A.set_signs(s>>1&1);A.set_lex(s%3?0:0x5a5a);B.set_mem(~s&1);B.set_signs(~s>>1&1);B.set_lex(0x101);
  // co druga jaskinia pamięta poprzednika: leży tam ciało, którego odczytujący nie ma u siebie
  if(s&1)new Int32Array(A.memory.buffer,A.grave_ptr(),12).set([7,4,len,0,2,3,1,0,0,260,0,5]);
  start(A,'z'+s,len);const rt=new Int32Array(A.memory.buffer,A.t_ptr(5),A.t_n(0)).slice();
  for(let round=0;round<6&&A.get(5)==1;round++){
    if(round){A.t_set(6,0);A.t_set(0,120+R(180));A.t_set(1,rt[rt.length*round/6|0])}         // dalej w głąb, żeby zapis trafiał na różne miejsca
    if(round==2)A.t_set(2,3);if(round==3){A.t_set(3,1);A.t_set(4,0);A.t_set(5,6);A.act(5);A.act(12)}         // dalej z Artefaktem, więc i z jego cechą
    for(let k=0;k<60&&A.get(5)==1;k++)A.act(ACT[R(ACT.length)]);if(A.get(5)!=1)break;
    if(A.get(10)==4){held++;A.act(11);if(A.get(5)!=1)break}
    A.zoom(11,20);                                         // odczyt ustawia kamerę na postaci; pola rozpoznaje się tylko w oknie, więc okno ma być to samo
    const t=save(A);size.push(t.length);long=Math.max(long,t.length);const g0=[...new Int32Array(B.memory.buffer,B.grave_ptr(),12)].join(),l0=B.get(33),m0=B.get(22),q=load(B,t);
    if(q){bad.push(`z${s}/${round}: odczyt zwrócił ${q}`);break}
    if([...new Int32Array(B.memory.buffer,B.grave_ptr(),12)].join()!=g0||B.get(33)!=l0||B.get(22)!=m0)bad.push(`z${s}/${round}: odczyt zmienił poprzednika, znaki albo ustawienia urządzenia`);
    runs++;if(!same(A,B,`z${s}/${round} zaraz po odczycie`))break;
    let ok=1;for(let k=0;k<150&&A.get(5)==1&&ok;k++){const a=ACT[R(ACT.length)];A.act(a);B.act(a);moves++;if(k%10==0||A.get(5)!=1)ok=same(A,B,`z${s}/${round} ruch ${k} (${a})`)}if(!ok)break;if(A.get(5)!=1)ends++}
  if(bad.length>6)break}
// rzecz w ręku, zapis na komputerze, odczyt na telefonie: plecak wraca do porządku, postać stoi w tym samym miejscu
const T=await mk(780,1688,19,35,1);
for(const how of[()=>A.act(5),()=>{A.act(21);A.act(9)}]){start(A,'reka',200);A.t_set(3,1);A.t_set(4,0);A.t_set(2,1);A.t_set(5,3);how();if(A.get(10)!=4)bad.push('brak rzeczy w ręku');const t=save(A);if(A.get(10)!=4)bad.push('zapis ruszył trwającą grę');
  if(load(T,t)||T.get(10)!=0||T.get(1)!=1||T.get(8)!=A.get(8)||T.get(9)!=A.get(9)||T.get(5)!=1)bad.push('odczyt na telefonie: '+[T.get(10),T.get(1),T.get(5)]);T.frame(.02);if(!T.t_clean())bad.push('odczyt na telefonie: niedomalowany obraz')}
// zapis popsuty, ucięty, pusty: nic się nie zmienia; zapis z jaskinią, której ta gra nie potrafi odtworzyć: odmowa i czysty ekran startowy
{start(A,'psuj',200);for(let k=0;k<80;k++)A.act(R(5));const t=save(A);start(B,'moja',200);const was=save(B);let n=0;
 for(let k=0;k<400;k++){const i=R(t.length),c='ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_'[R(64)],q=k%4==0?t.slice(0,R(t.length)):k%4==1?t+c:k%4==2?t.slice(0,i)+'%'+t.slice(i+1):t.slice(0,i)+c+t.slice(i+1);if(q===t)continue;n++;if(load(B,q)!=1)bad.push('przyjęty popsuty zapis');}
 if(load(B,t))bad.push('dobry zapis odrzucony');if(load(B,was)||save(B)!==was)bad.push('zapis po zapisie nie wraca do tego samego');console.log('popsutych zapisów odrzucono',n)}
size.sort((a,b)=>a-b);console.log('zapis: odczytów',runs,'wspólnych ruchów',moves,'końców wyprawy',ends,'z rzeczą w ręku',held,'| znaków w linku: mediana',size[size.length>>1],'najwięcej',long);
if(runs<120/OF||moves<8000/OF)bad.push('za mało prób');if(long>6000)bad.push('zapis za długi na link: '+long);
if(bad.length){console.log(bad.slice(0,12).join('\n'));process.exit(1)}
