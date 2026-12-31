// Opens the finished Porchlight.amxd and plays it: a small stand-in for the Max objects it uses, following Max's
// right-to-left order. Not a substitute for Live itself. usage: node test.js [preview.json]
const fs=require('fs'),vm=require('vm'),assert=require('assert');
const raw=fs.readFileSync(process.env.DEVICE||__dirname+'/Porchlight.amxd'); assert.equal(raw.slice(8,12).toString(),'mmmm'); assert.equal(raw.readUInt32LE(28),raw.length-32);
const P=JSON.parse(raw.slice(32,-1)).patcher;
function device(){
 const O={},by={},wires={},out=[],q=[]; let now=0,seq=0;
 const send=(id,o,m)=>{for(const [d,i] of (wires[id+':'+o]||[]))O[d].in(i,m)};
 const L=m=>Array.isArray(m)?m:[m], one=a=>a.length===1?a[0]:a;
 const ex=s=>{const c=s.replace(/\$i(\d)/g,'(v[$1]|0)').replace(/\/ 12/g,'/12|0');return new Function('v','return Number('+c+')|0')};
 for(const {patchline:l} of P.lines)(wires[l.source[0]+':'+l.source[1]]??=[]).push(l.destination);
 let ctx; const tasks=[];
 for(const {box:b} of P.boxes){
  const id=b.id,ui={},t=b.text||'',w=t.split(' '),k=b.maxclass==='newobj'?w[0]:b.maxclass; let s={}; const o={ui,b}; O[id]=o; if(b.varname)by[b.varname]=o;
  const S=(n,m)=>send(id,n,m); o.in=()=>{throw Error('unhandled '+k)};
  if(k==='t')o.in=(i,m)=>{for(let j=w.length-1;j>0;j--)S(j-1,w[j]==='b'?'bang':w[j]==='i'?L(m)[0]|0:m)};
  else if(k==='expr'){const f=ex(t.slice(5)),v=[];o.in=(i,m)=>{L(m).forEach((x,j)=>{if(i+j<b.numinlets)v[i+j+1]=x});if(!i)S(0,f(v))}}
  else if(k==='if'){const [,c,r]=t.match(/^if (.*) then (.*)$/),f=ex(c),v=[],rs=r.split(' ').map(x=>ex(x));o.in=(i,m)=>{L(m).forEach((x,j)=>{if(i+j<b.numinlets)v[i+j+1]=x});if(!i&&f(v))S(0,rs.map(g=>g(v)))}}
  else if(k==='gate'){let g=0;o.in=(i,m)=>{if(!i)g=m;else if(g)S(g-1,m)}}
  else if(k==='coll'){const d=new Map();o.d=d;o.in=(i,m)=>{m=L(m);if(m[0]==='remove')d.delete(m[1]);else if(m.length>1)d.set(m[0],m.slice(1));else if(d.has(m[0]))S(0,one(d.get(m[0])))}}
  else if(k==='iter')o.in=(i,m)=>L(m).forEach(x=>S(0,x));
  else if(k==='i'){let v=0;o.in=(i,m)=>{if(m!=='bang')v=m;if(!i)S(0,v)}}
  else if(k==='zl.join'){let r=[];o.in=(i,m)=>{if(i)r=L(m);else S(0,L(m).concat(r))}}
  else if(k==='pack'){const v=[0,0];o.in=(i,m)=>{v[i]=m;if(!i)S(0,v.slice())}}
  else if(k==='pipe'){const v=[0,0,0];o.in=(i,m)=>{v[i]=m;if(!i){const n=v[0],e=v[1];q.push({t:now+v[2],s:seq++,f(){S(1,e);S(0,n)}})}}}
  else if(k==='table'){const v=Array(128).fill(0);o.v=v;let r=null;o.in=(i,m)=>{m=L(m);assert(m[0]>=0&&m[0]<128,'note out of range '+m[0]);if(m.length>1)v[m[0]]=m[1];else S(0,v[m[0]])}}
  else if(k==='prepend')o.in=(i,m)=>S(0,w.slice(1).concat(L(m)));
  else if(k==='message')o.in=()=>S(0,w.map(x=>isNaN(x)?x:+x));
  else if(k==='midiformat')o.in=(i,m)=>{if(!i)out.push({t:now,n:m[0],v:m[1]})};
  else if(k==='midiparse'||k==='live.thisdevice'||k.startsWith('live.'))o.in=(i,m)=>{ui.v=m;S(0,m)};
  else if(k==='v8.codebox'){
   const maxobj=n=>by[n]?{message(m,...a){if(m==='int')by[n].in(0,a[0]);else by[n].ui[m]=a.length>1?a:a[0]}}:null;
   ctx=vm.createContext({outlet:(n,m)=>S(n,m),patcher:{getnamed:maxobj},Task:function(f,th){let c=null;this.schedule=ms=>{c={t:now+ms,s:seq++,f:()=>f.call(ctx)};q.push(c)};this.cancel=()=>{if(c)c.f=()=>{}}}});
   vm.runInContext(b.code,ctx);o.in=(i,m)=>{m=L(m);ctx[m[0]](...m.slice(1))}}
  o.S=S;
 }
 const run=ms=>{const e=now+ms;for(;;){q.sort((a,b)=>a.t-b.t||a.s-b.s);if(!q.length||q[0].t>e)break;const x=q.shift();now=x.t;x.f()}now=e};
 const find=c=>Object.values(O).find(o=>(o.b.text||o.b.maxclass)===c),mp=find('midiparse'),td=find('live.thisdevice');
 const D={by,out,run,tab:find('table').v,set(n,v){by[n].in(0,v);run(30)},key(p,v){mp.S(0,[p,v])},click(i){by['tile'+i].S(0,'bang')},ui:n=>by[n].ui,
  take(){run(500);return out.splice(0)},chord(p){D.key(p,90);const a=D.take().filter(x=>x.v);D.key(p,0);const r=D.take();assert(r.every(x=>!x.v));assert.deepEqual(r.map(x=>x.n).sort(),[...new Set(a.map(x=>x.n))].sort());return a.map(x=>x.n).sort((x,y)=>x-y)}};
 for(const {box:b} of P.boxes)if(b.parameter_enable&&b.saved_attribute_attributes)by[b.varname].in(0,b.saved_attribute_attributes.valueof.parameter_initial[0]);
 td.S(0,'bang');run(30); return D;
}
const pcs=a=>[...new Set(a.map(x=>x%12))].sort((a,b)=>a-b).join(),W=[0,2,4,5,7,9,11],B=[1,3,6,8,10],labels=D=>[...Array(12)].map((_,i)=>D.ui('tile'+i).text);
let D=device();
D.set('key',7); console.log('G minor triads :',labels(D).join(' ')); assert.deepEqual(labels(D).slice(0,7),['Gm','Adim','Bb','Cm','Dm','Eb','F']); assert.deepEqual(labels(D).slice(7,11),['D','C','Am','Ab']);
const gm=[[7,10,2],[9,0,3],[10,2,5],[0,3,7],[2,5,9],[3,7,10],[5,9,0]]; W.forEach((k,i)=>assert.equal(pcs(D.chord(60+k)),gm[i].sort((a,b)=>a-b).join()));
for(const t of [1,2,3,4,5,6]){D.set('type',t);console.log(['','7ths','9ths','sus2','sus4','add9','6ths'][t].padEnd(14)+' :',labels(D).join(' '))}
// smooth really is smooth, and each voicing gives the same notes laid out differently
D.set('type',0);const move=v=>{D.set('voicing',v);let m=0,p=null;for(const i of [0,3,4,0,5,6,2]){const c=D.chord(60+W[i]);if(p)c.forEach((n,j)=>m+=Math.abs(n-p[j]));p=c}return m};
const close=move(0),smooth=move(1);console.log('hand movement  : close',close,'smooth',smooth);assert(smooth<close/2);
for(const v of [0,1,2,3,4]){D.set('voicing',v);console.log(['close','smooth','open','drop 3','spread'][v].padEnd(14)+' : Gm =',D.chord(60).join(' '))}
D.set('voicing',1);D.set('bass',1);assert.equal(D.chord(60)[0]%12,7);D.set('bass',0);
const mid=D.chord(60);D.set('reg',2);assert.deepEqual(D.chord(60),mid.map(x=>x+12));D.set('reg',1);
// strum: spaced on the way in, nothing hanging even when the knob moves while a chord is down
D.set('strum',40);D.key(60,90);let a=D.take();assert.deepEqual(a.map(x=>x.t-a[0].t),[0,40,80]);D.set('strum',0);D.key(60,0);D.take();assert(D.tab.every(x=>x===0));
D.set('strum',60);D.key(60,90);D.key(60,0);D.take();assert(D.tab.every(x=>x===0));D.set('strum',0);
// left-hand taps in In Key change type and voicing, and make no sound (C2 = 48)
D.key(48+2,90);D.key(50,0);assert.equal(D.take().length,0);assert.equal(D.by.type.ui.v,1);assert.equal(labels(D)[0],'Gm7');D.key(48+6,90);D.key(54,0);D.take();assert.equal(D.by.voicing.ui.v,2);
// two chords sharing notes: letting go of one leaves the other whole
D.set('type',0);D.set('voicing',1);D.key(60,90);D.take();D.key(64,90);D.take();D.key(60,0);D.take();assert.equal(D.tab.map((x,n)=>x?n%12:-1).filter(x=>x>=0).sort((a,b)=>a-b).join(),'2,5,10');D.key(64,0);D.take();assert(D.tab.every(x=>x===0));
// clicking a tile plays and releases it
D.click(3);D.run(300);assert.equal(pcs(D.out.splice(0).map(x=>x.n)),'0,3,7');D.run(1000);D.take();assert(D.tab.every(x=>x===0));
// Hands: hold a type, play a note, with no gap at all between the two
D.set('mode',1);D.set('voicing',0);const hand=(ks,p)=>{ks.forEach(k=>D.key(48+k,90));const c=D.chord(p);ks.forEach(k=>D.key(48+k,0));D.take();return c.map(n=>n-p).join()};
for(const [ks,want] of [[[0],'0,4,7'],[[2],'0,3,7'],[[4],'0,5,7'],[[5],'0,3,6'],[[1],'0,4,8'],[[3],'0,2,7'],[[0,11],'0,4,7,11'],[[2,9],'0,3,7,10'],[[2,9,10],'0,3,7,10,14'],[[0,7],'0,4,7,9']])for(let p=60;p<72;p++)assert.equal(hand(ks,p),want);
assert.equal(pcs(D.chord(67)),'2,7,10'); // nothing held: the chord that fits the key
D.set('left',0);D.click(1);D.take();assert.equal(D.chord(60).join(),'60,63,67');D.click(1);D.take();assert.equal(pcs(D.chord(63)),'3,7,10');
// every key, scale, type, voicing and register: right note count, all in range, all let go
D=device();let count=0;for(let k=0;k<12;k++)for(let s=0;s<8;s++){D.by.key.in(0,k);D.by.scale.in(0,s);D.by.type.in(0,(k+s)%7);D.by.voicing.in(0,(k*3+s)%5);D.by.reg.in(0,(k+s)%3);D.by.bass.in(0,s%2);D.run(30);
 for(const p of [0,1,11,24,60,61,73,100,119,127]){const c=D.chord(p);count++;assert(c.length>=2&&c.every(n=>n>=0&&n<128),[k,s,p,c]+'')} assert(!labels(D).some(x=>/undefined|NaN/.test(x)));}
// a minute of messy two-handed playing with every control moving
D.set('left',3);let r=9;const R=n=>(r=r*16807%2147483647)%n,down=new Set();for(let i=0;i<20000;i++){const p=30+R(70);if(down.has(p)){D.key(p,0);down.delete(p)}else if(down.size<9){D.key(p,1+R(126));down.add(p)}
 if(!R(60)){const [n,m]=[['key',12],['scale',8],['type',7],['voicing',5],['reg',3],['bass',2],['strum',61],['mode',2],['left',5]][R(9)];D.by[n].in(0,R(m))}D.run(R(30))}
for(const p of down)D.key(p,0);D.run(2000);const on=new Set();for(const x of D.out)x.v?on.add(x.n):on.delete(x.n);assert.equal(on.size,0,'stuck notes');assert(D.tab.every(x=>x===0));console.log('chords checked :',count,'| messy playing:',D.out.length,'notes sent, none stuck\nALL PASS');
if(process.argv[2]){D=device();D.set('key',7);D.set('left',3);const u={tiles:labels(D),romans:[...Array(12)].map((_,i)=>D.ui('roman'+i).set),lit:3,title:D.ui('title').set,hint:D.ui('hint').set,mode:0,bass:0,menus:[[12,48,'G'],[66,104,'Minor'],[176,68,'Triads'],[250,72,'Smooth'],[328,58,'Mid'],[392,58,'C2']]};fs.writeFileSync(process.argv[2],JSON.stringify(u))}
