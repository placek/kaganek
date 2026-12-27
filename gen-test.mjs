import fs from 'fs';
const X=(await WebAssembly.instantiate(fs.readFileSync('core.wasm'))).instance.exports,W=288,H=220,N=W*H;
const u8=k=>new Uint8Array(X.memory.buffer,X.t_ptr(k),N),u16=k=>new Uint16Array(X.memory.buffer,X.t_ptr(k),N);
X.init(0,5);X.recolor();
function bfs(s,T,block){const d=new Int32Array(N).fill(-1),q=[s];d[s]=0;for(let a=0;a<q.length;a++){const i=q[a];for(const k of[1,-1,W,-W]){const j=i+k;if(d[j]<0&&!block(T[j])){d[j]=d[i]+1;q.push(j)}}}return d}
export function dump(){const T=u8(0),O=u8(1),G=u8(2),M=u8(4);let x0=W,x1=0,y0=H,y1=0;for(let i=0;i<N;i++)if(T[i]){const x=i%W,y=i/W|0;x0=Math.min(x0,x);x1=Math.max(x1,x);y0=Math.min(y0,y);y1=Math.max(y1,y)}
 const g='#."~D,%o\'<w:|+&H',IT=[' ','!','m','k','p','b','$','l','i','S','T','*','=','=','[','o'];let s='';for(let y=y0-2;y<=y1+2;y++){for(let x=x0-2;x<=x1+2;x++){const i=y*W+x;s+=M[i]?String(M[i]%10):G[i]?IT[G[i]]:O[i]?(O[i]==1?'C':'*'):g[T[i]]}s+='\n'}return s}
const arg=process.argv.slice(2);
if(arg[0]=='show'){const h=X.t_gen(+arg[1],+arg[2]);console.log(dump());console.log('start',h%W,h/W|0,'len',X.get(15),'przeprawa',X.get(16),'napisy',X.t_n(3)-1,'ogniki',X.t_n(4));process.exit()}
const broken=[];
for(const len of[60,120,200,400,800,2000]){let bad=0,err=0,t=0,mx=0,cr=0,gates=0,ent=0,by=0,ins=0,fl=0,fk=0,th=0,dr=0,n=len>=800?60:200,lo=1e9,hi=0;
 for(let s=1;s<=n;s++){const a=performance.now(),h=X.t_gen(s*7919,len),e=performance.now()-a;t+=e;mx=Math.max(mx,e);const T=u8(0).slice(),G=u8(2).slice(),own=u16(3).slice(),L=X.get(15);
  const goal=G.indexOf(6);const free=bfs(h,T,c=>c==0||c==9||c==13);if(goal<0||free[goal]<0){bad++;continue}
  err+=Math.abs(L-len)/len;lo=Math.min(lo,L);hi=Math.max(hi,L);if(bfs(h,T,c=>c==0||c==9||c==6)[goal]<0)gates++;cr+=X.get(16);
  // jedna droga: usunięcie dowolnego odcinka korytarza trasy głównej (kod nieparzysty) odcina Artefakt
  const nk=X.t_n(1);for(let m=0;m<nk;m++){const T2=T.slice();for(let i=0;i<N;i++)if(own[i]==2*m+2)T2[i]=0;if(bfs(h,T2,c=>c==0||c==9)[goal]>=0){by++;break}}
  ins+=X.t_n(3)-1;for(let i=0;i<N;i++){fl+=G[i]==1;fk+=G[i]==3;th+=T[i]==6;dr+=T[i]==13}
  // nic nie wrasta w skałę ani w korzenie, a pod kruchym stropem nic nie leży
  {const O=u8(1),C=u8(8);for(let i=0;i<N;i++){if((G[i]||O[i])&&[0,6,9,13].includes(T[i]))broken.push(`rzecz ${G[i]||'o'+O[i]} w terenie ${T[i]}: ${s} ${len}`);if((G[i]||O[i])&&C[i])broken.push(`rzecz ${G[i]||'o'+O[i]} pod kruchym stropem: ${s} ${len}`)}}
  // krzemień przed przeprawą
  if(X.get(16)){const d=bfs(h,T,c=>c==0||c==9||c==4);let ok=0;for(let i=0;i<N;i++)if(G[i]==3&&d[i]>=0)ok=1;if(!ok)broken.push('brak krzemienia '+s+' '+len)}}
 if(bad)broken.push('bez drogi do Artefaktu: '+bad+' przy '+len);if(by)broken.push('objazd trasy głównej: '+by+' przy '+len);if(lo<len*.85||hi>len*1.15)broken.push('długość '+lo+'–'+hi+' zamiast '+len);
 console.log(len,{zle:bad,objazd:by,odchylka:(err/n*100).toFixed(1)+'%',zakres:[lo,hi],ms:(t/n).toFixed(0),maxms:mx.toFixed(0),bramy:(gates/n).toFixed(2),przeprawy:(cr/n).toFixed(2),napisy:(ins/n).toFixed(1),flakoniki:(fl/n).toFixed(1),krzemienie:(fk/n).toFixed(1),przejscia:(dr/n).toFixed(1),korzenie:(th/n).toFixed(0)})}
const a=X.t_gen(42,300),A=u8(0).slice(),B=u8(2).slice();X.t_gen(9,90);const b=X.t_gen(42,300);const same=a==b&&A.every((v,i)=>v==u8(0)[i])&&B.every((v,i)=>v==u8(2)[i]);console.log('powtarzalność',same);if(!same)broken.push('to samo ziarno, inna jaskinia');
if(broken.length){console.log(broken.slice(0,12).join('\n'));process.exit(1)}
