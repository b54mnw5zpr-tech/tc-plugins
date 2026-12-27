// Draws skin.png (440x169 at 2x). usage: node skin.js FONT.woff2 [preview.png]
const {chromium}=require('playwright'),fs=require('fs');
const font=fs.readFileSync(process.argv[2]).toString('base64'),W=440,H=169;
let s=11;const R=()=>(s=(s*16807)%2147483647)/2147483647;
const orb=(x,y,r,h)=>`<g><ellipse cx="${x}" cy="${y+r*.95}" rx="${r*.8}" ry="5" fill="#012" opacity=".35" filter="url(#b3)"/>
<circle cx="${x}" cy="${y}" r="${r}" fill="url(#${h})"/><circle cx="${x}" cy="${y}" r="${r-.7}" fill="none" stroke="#fff" stroke-opacity=".75" stroke-width="1.3"/>
<ellipse cx="${x}" cy="${y+r*.72}" rx="${r*.62}" ry="${r*.24}" fill="#dffcff" opacity=".22" filter="url(#b3)"/>
<path d="M${x-r*.86} ${y-r*.2} A${r*.9} ${r*.9} 0 0 1 ${x+r*.86} ${y-r*.2} Q${x} ${y-r*.52} ${x-r*.86} ${y-r*.2}Z" fill="url(#gl)" opacity=".6"/></g>`;
const glass=(x,y,w,h,r,o=.62)=>`<rect x="${x}" y="${y+2}" width="${w}" height="${h}" rx="${r}" fill="#023" opacity=".3" filter="url(#b3)"/>
<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="url(#pane)" opacity="${o}"/><rect x="${x+1.5}" y="${y+1.5}" width="${w-3}" height="${Math.min(h*.42,22)}" rx="${r-1.5}" fill="url(#gl)" opacity=".38"/>
<rect x="${x+.6}" y="${y+.6}" width="${w-1.2}" height="${h-1.2}" rx="${r}" fill="none" stroke="#fff" stroke-opacity=".7"/>`;
let bub='';for(let i=0;i<34;i++){const r=1.5+R()*R()*9,x=R()*W,y=R()*H;bub+=`<g opacity="${.35+R()*.5}"><circle cx="${x}" cy="${y}" r="${r}" fill="url(#bub)" stroke="#fff" stroke-opacity=".7" stroke-width=".5"/><ellipse cx="${x-r*.3}" cy="${y-r*.42}" rx="${r*.36}" ry="${r*.2}" fill="#fff" opacity=".95"/></g>`}
let gr='';for(let i=0;i<260;i++){const x=R()*W,h=5+R()*13,l=(R()-.5)*9,b=170-0*x;gr+=`<path d="M${x} ${b} q${l*.2} ${-h*.6} ${l} ${-h} q${-l*.2+1.2} ${h*.5} ${1.8-l+l} ${h}z" fill="hsl(${85+R()*35} 85% ${32+R()*28}%)" opacity=".9"/>`}
const lg=(id,...st)=>`<linearGradient id="${id}" x1="0" y1="0" x2="0" y2="1">${st.map(([o,c,a=1])=>`<stop offset="${o}" stop-color="${c}" stop-opacity="${a}"/>`).join('')}</linearGradient>`;
const og=(id,a,b,c)=>`<radialGradient id="${id}" cx=".5" cy=".95" r="1"><stop offset="0" stop-color="${a}"/><stop offset=".42" stop-color="${b}"/><stop offset="1" stop-color="${c}"/></radialGradient>`;
const svg=`<svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}" viewBox="0 0 ${W} ${H}"><defs>
<filter id="b3" x="-50%" y="-50%" width="200%" height="200%"><feGaussianBlur stdDeviation="2.5"/></filter><filter id="b9" x="-50%" y="-50%" width="200%" height="200%"><feGaussianBlur stdDeviation="9"/></filter>
${lg('sky',[0,'#0a57c9'],[.4,'#17a3ee'],[.75,'#6fe3f2'],[1,'#c9ffd9'])}${lg('hill',[0,'#b6f23c'],[.5,'#3fbf2a'],[1,'#0b7d34'])}${lg('hill2',[0,'#5fe08a'],[1,'#0a9a5c'])}
${lg('gl',[0,'#fff',.95],[1,'#fff',.08])}${lg('pane',[0,'#0f6fc4'],[.5,'#063a86'],[1,'#0b6fb0'])}${lg('chrome',[0,'#fff'],[.46,'#c8f1ff'],[.5,'#3cb4f0'],[.75,'#a5efff'],[1,'#fff'])}
${og('o1','#5fe9ff','#0a78d6','#04235f')}${og('o2','#d4ff5a','#1f9a3a','#04402f')}${og('o3','#ffd27a','#ee5a3a','#6a1048')}
<radialGradient id="bub"><stop offset=".55" stop-color="#fff" stop-opacity="0"/><stop offset="1" stop-color="#e4fbff" stop-opacity=".65"/></radialGradient>
<radialGradient id="sun"><stop offset="0" stop-color="#fff"/><stop offset=".25" stop-color="#fffbe0" stop-opacity=".8"/><stop offset="1" stop-color="#fff" stop-opacity="0"/></radialGradient></defs>
<rect width="${W}" height="${H}" fill="url(#sky)"/><circle cx="222" cy="18" r="80" fill="url(#sun)" opacity=".8"/>
<path d="M-10 70 C90 10 180 120 300 60 S420 20 460 50 V80 C400 60 330 110 260 100 S90 60 -10 110Z" fill="#8effea" opacity=".35" filter="url(#b9)"/>
<path d="M-10 90 C100 40 200 130 450 40" stroke="#fff" stroke-width="1.6" fill="none" opacity=".55"/><path d="M-10 98 C110 46 210 142 450 52" stroke="#d8ff9a" stroke-width="1" fill="none" opacity=".6"/>
<path d="M0 140 Q120 108 250 138 T440 122 V169 H0Z" fill="url(#hill2)"/><path d="M0 152 Q90 128 210 150 T440 144 V169 H0Z" fill="url(#hill)"/>${gr}${bub}
<g font-family="L" font-size="25" letter-spacing="-.4"><text x="13" y="33" fill="#012a5e" opacity=".55" filter="url(#b3)" stroke="#012a5e" stroke-width="4">BIG FUCKING TC</text><text x="12" y="31" fill="url(#chrome)" stroke="#04346f" stroke-width="3.4" paint-order="stroke" stroke-linejoin="round">BIG FUCKING TC</text></g>
${orb(46,104,35,'o1')}${orb(122,104,35,'o2')}${orb(198,104,35,'o3')}
${glass(244,8,186,46,12,.8)}<rect x="250" y="14" width="174" height="34" rx="5" fill="#02163a"/>${glass(244,60,186,30,15,.7)}${glass(244,96,186,64,14,.72)}
</svg>`;
// rough stand-ins for Live's own controls, preview only
const dial=(x,y,n,v,f)=>{const a0=135,a=a0+270*f,p=(d,r)=>[x+r*Math.cos(d*Math.PI/180),y+r*Math.sin(d*Math.PI/180)].join(' ');return `<g font-family="Arial" font-weight="700" font-size="10" fill="#fff" text-anchor="middle"><text x="${x}" y="${y-15}">${n}</text><path d="M${p(a0,11)} A11 11 0 1 1 ${p(45,11)}" stroke="#0136" stroke-width="3" fill="none"/><path d="M${p(a0,11)} A11 11 0 ${a-a0>180?1:0} 1 ${p(a,11)}" stroke="#fff" stroke-width="3" fill="none"/><path d="M${x} ${y} L${p(a,11)}" stroke="#fff" stroke-width="2"/><text x="${x}" y="${y+21}">${v}</text></g>`};
let wave='M250 31';for(let i=0;i<174;i++){const e=Math.exp(-(i%44)/11);wave+=`L${250+i} ${31+13*e*Math.sin(i*1.1)}`}
const fake=`<svg style="position:absolute;left:0;top:0" width="${W}" height="${H}">${dial(46,106,'Drunk','50 %',.5)}${dial(122,106,'Blender','35 %',.35)}${dial(198,106,'Pitch','0 st',.001)}<path d="${wave}" stroke="#7dffe0" fill="none"/>
<rect x="256" y="66" width="70" height="18" rx="2" fill="#fff"/><rect x="348" y="67" width="70" height="16" fill="#02306b"/><g font-family="Arial" font-weight="700" font-size="10" text-anchor="middle"><text x="291" y="79" fill="#0453a8">SYNC</text><text x="380" y="79" fill="#fff">1/16 ▾</text></g>${dial(277,130,'Time','125 ms',.1)}${dial(337,130,'Feedback','0 %',.001)}${dial(397,130,'Mix','100 %',1)}</svg>`;
(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:W,height:H},deviceScaleFactor:2});
const go=async(x,f)=>{await p.setContent(`<style>@font-face{font-family:L;src:url(data:font/woff2;base64,${font})}body{margin:0;overflow:hidden}svg{display:block}</style>${x}`);await p.evaluate(()=>document.fonts.load('25px L').then(()=>document.fonts.ready));await p.screenshot({path:f})};
await go(svg,__dirname+'/skin.png');if(process.argv[3])await go(svg+fake,process.argv[3]);await b.close()})();
