// Obrazy do instrukcji, prosto z silnika. Uruchom po ./test.sh albo po budowie z -DTEST (potrzebny Playwright):
//   CFLAGS=-DTEST OUT=/tmp/kaganek-test.html ./build.sh && node manual/shots.cjs && ./build.sh
const {chromium}=require('playwright'),fs=require('fs'),path=require('path');
const START=([s,c,len=200])=>{const X=kaganek;if(X.get(5)==1){X.act(16);X.act(20)}else if(X.get(5)>1)X.act(12);const m=new Uint8Array(X.memory.buffer,X.seed_ptr(),16);m.fill(0);[...s].forEach((c,i)=>m[i]=c.charCodeAt(0));X.set_len(len);X.act(74);X.t_set(4,0);X.t_set(0,300);X.t_set(3,1);X.t_set(1,c)};
(async()=>{const b=await chromium.launch(),q=await b.newPage({viewport:{width:1500,height:1000},deviceScaleFactor:2});
 await q.goto('file:///tmp/kaganek-test.html');await q.waitForTimeout(500);for(let k=0;k<4;k++)await q.keyboard.press('Equal');
 const save=async(p,name,clip,wd)=>{const png=(await p.screenshot(clip?{clip}:{})).toString('base64');const t=await b.newPage();const w=await t.evaluate(async([d,wd])=>{const i=new Image;i.src='data:image/png;base64,'+d;await i.decode();const c=document.createElement('canvas');c.width=wd;c.height=Math.round(i.height*wd/i.width);const x=c.getContext('2d');x.imageSmoothingQuality='high';x.drawImage(i,0,0,c.width,c.height);return c.toDataURL('image/webp',.82).split(',')[1]},[png,wd]);
  fs.writeFileSync(path.join(__dirname,name+'.webp'),Buffer.from(w,'base64'));await t.close();console.log(name,Math.round(w.length*.75/1024)+' KB')};
 // wycinek o danej liczbie pól wokół gracza, przesunięty o (dx,dy)
 const around=(cols,rows,dx=0,dy=0)=>q.evaluate(([cols,rows,dx,dy])=>{const X=kaganek,cv=document.querySelector('canvas'),s=cv.getBoundingClientRect().width/cv.width,me=X.get(9)*288+X.get(8);let x0=1e9,x1=0,y0=1e9,y1=0;for(let y=0;y<cv.height;y+=2)for(let x=0;x<cv.width;x+=2)if(X.t_cell(x,y)==me){x0=Math.min(x0,x);x1=Math.max(x1,x+2);y0=Math.min(y0,y);y1=Math.max(y1,y+2)}
  const w=x1-x0,h=y1-y0;return{x:(x0+(dx-cols/2+.5)*w)*s,y:(y0+(dy-rows/2+.5)*h)*s,width:cols*w*s,height:rows*h*s}},[cols,rows,dx,dy]);
 const go=(s,c,len)=>q.evaluate(START,[s,c,len]),run=(f,a)=>q.evaluate(f,a),shot=async(n,wd,...a)=>{await q.waitForTimeout(1300);await save(q,n,await around(...a),wd)};
 await go('m12',56393);await shot('sala',1400,31,14,0,0);
 const H=['m12',56393];await go(...H);await shot('knot',560,15,11);
 await run(()=>kaganek.act(10));await shot('krotki',560,15,11);
 await run(()=>{const X=kaganek;X.act(10);X.t_set(3,0);X.t_set(2,2);X.t_set(1,56393)});await shot('grzyb',560,15,11);
 await run(()=>{const X=kaganek;X.t_set(4,0);X.t_set(3,0);X.t_set(8,15);X.t_set(1,56393)});await shot('oczy',560,15,11);
 for(const[n,o,g]of[['lampka',0,0],['grzyb',0,2],['krysztal',2,0]]){await go('zebro',30640,500);      // te same skały w trzech światłach
  if(o||g)await run(([o,g])=>{const X=kaganek,N=288*220,u=k=>new Uint8Array(X.memory.buffer,X.t_ptr(k),N),T=u(0);X.t_set(4,0);X.t_set(3,0);for(const d of[1,-1,288,-288,290,-290,3,-3])if([1,2,3,5].includes(T[30640+d])){if(o)u(1)[30640+d]=o;else u(2)[30640+d]=g}X.t_set(1,30640)},[o,g]);await shot('barwa_'+n,560,15,11,-1,1)}
 await go('m23',20099);await run(()=>{const X=kaganek;X.act(55);X.act(3)});await shot('snop',900,27,11,6,0);
 await q.keyboard.press('Minus');await run(()=>kaganek.set_mem(1));await go('m23',20099,300);await run(()=>{const X=kaganek;const r=new Int32Array(X.memory.buffer,X.t_ptr(5),X.t_n(0)).slice(),n=r.length;X.act(12);X.act(16);X.act(20);X.act(74);X.t_set(4,0);X.t_set(3,1);for(let k=n*.2|0;k<(n*.5|0);k++){X.t_set(0,300);X.t_set(1,r[k])}});await shot('szkic',1400,43,13,-9,4);await run(()=>kaganek.set_mem(0));await q.keyboard.press('Equal');
 await go('m57',36340);await run(()=>{for(const a of[8,4,4,4])kaganek.act(a)});await shot('ogien',900,21,13);
 await go('m48',20067);await shot('woda',900,21,13);
 const c=await b.newContext({viewport:{width:390,height:760},hasTouch:true,isMobile:true,deviceScaleFactor:2}),p=await c.newPage();await p.goto('file:///tmp/kaganek-test.html');await p.waitForTimeout(500);await p.evaluate(START,['m8',19380]);await p.evaluate(()=>{kaganek.t_set(5,1);kaganek.act(4)});await p.waitForTimeout(1200);await save(p,'telefon',null,640);
 await b.close()})();
