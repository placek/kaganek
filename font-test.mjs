import fs from 'fs';import zlib from 'zlib';
// Czcionka: iosevka.woff2 ma każdy znak z CHARSET i z instrukcji, więc żadnego nie dorabia przeglądarka; każdy znak rysowany na mapie jest w CHARSET.
const f=fs.readFileSync('iosevka.woff2'),core=fs.readFileSync('core.c','utf8'),bad=[];
const TAGS=['cmap','head','hhea','hmtx','maxp','name','OS/2','post','cvt ','fpgm','glyf','loca','prep','CFF ','VORG','EBDT','EBLC','gasp','hdmx','kern','LTSH','PCLT','VDMX','vhea','vmtx','BASE','GDEF','GPOS','GSUB'];
let p=48,at=0,cmap;const b128=()=>{let v=0;for(;;){const b=f[p++];v=v*128+(b&127);if(!(b&128))return v}};
for(let k=f.readUInt16BE(12);k--;){const g=f[p++];let t=TAGS[g&63];if((g&63)===63){t=f.toString('latin1',p,p+4);p+=4}const n=b128(),z=t==='glyf'||t==='loca'?g>>6!==3:g>>6!==0,m=z?b128():n;if(t==='cmap')cmap=[at,m];at+=m}
const c=zlib.brotliDecompressSync(f.subarray(p,p+f.readUInt32BE(20))).subarray(cmap[0],cmap[0]+cmap[1]),has=new Set;
for(let k=0;k<c.readUInt16BE(2);k++){const o=c.readUInt32BE(8+8*k);if(c.readUInt16BE(o)!==4)continue;const n=c.readUInt16BE(o+6)/2;
 for(let i=0;i<n;i++){const e=c.readUInt16BE(o+14+2*i),s=c.readUInt16BE(o+16+2*n+2*i);for(let u=s;u<=e&&u<65535;u++)has.add(u)}}
const chars=JSON.parse(`["${core.match(/CHARSET\[\]="([^]*?)";\n/)[1].replace(/"\s*\n\s*"/,'')}"]`)[0],need=(s,w)=>{const x=[...new Set(s)].filter(q=>q>=' '&&!has.has(q.codePointAt(0)));if(x.length)bad.push(`${w}: brak w czcionce ${x.join(' ')}`)};
need(chars,'gra');need(fs.readFileSync('manual/page.html','utf8').replace(/<style[^]*?<\/style>/g,''),'instrukcja');
for(const[,x]of core.matchAll(/0x([0-9A-Fa-f]{2,4})\b(?=[,:;} ])/g)){const u=parseInt(x,16);if((u===0xA4||u===0xA7||u===0xB0||u>0x2000&&u<0x2700||u===0x192||u===0x3A9)&&![...chars].includes(String.fromCodePoint(u)))bad.push('spoza CHARSET: '+String.fromCodePoint(u))}
const story=fs.readFileSync('story.c','utf8');for(const[,g]of story.slice(story.indexOf('SG[ZN_]=')).split('}};')[0].matchAll(/^\s*\{"(.)"/gm))if(!chars.includes(g))bad.push('znak skalny spoza CHARSET: '+g);
if(/\.arc\(|bezierCurveTo/.test(fs.readFileSync('page.html','utf8').match(/function atlas[^]*?\n\n/)[0]))bad.push('atlas rysuje znaki sam, zamiast brać je z czcionki');
console.log('czcionka: znaków',has.size,'w grze',[...chars].length);if(has.size<150||bad.length){console.log(bad.join('\n'));process.exit(1)}
