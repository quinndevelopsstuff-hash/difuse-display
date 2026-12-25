#pragma once
static const char PAGE[] = R"PAGE(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><title>Tiny reactor</title>
<meta name="viewport" content="width=device-width,initial-scale=1"><meta name="apple-mobile-web-app-capable" content="yes">
<link rel="icon" href="data:,">
<style>
:root{color-scheme:dark;--ink:#eef1f3;--dim:#a4abb1;--ice:#8fdcff}
*{box-sizing:border-box;min-width:0}
body{margin:0;min-height:100vh;background:#0b0b0c;color:var(--ink);font:16px/1.5 system-ui,sans-serif}
.room{position:relative;display:grid;place-items:center;padding:36px 16px 30px;overflow:hidden;background:#17181b}
#glow{position:absolute;width:1100px;aspect-ratio:1;background:radial-gradient(closest-side,#2f9be066,#1b6fae2e 45%,#0000);opacity:0}
#panel{position:relative;width:min(400px,84vw);aspect-ratio:1;padding:12px;border:0;border-radius:26px;background:linear-gradient(160deg,#3d4146,#24272a);box-shadow:0 26px 30px -12px #000;cursor:pointer;-webkit-tap-highlight-color:transparent}
canvas{display:block;width:100%;height:100%;border-radius:16px}
main{max-width:620px;margin:auto;padding:20px 16px 40px}
h1{font-size:30px;line-height:1.1;margin:0}#say{color:var(--dim);margin:4px 0 16px}
.pick{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:6px}
.pick button{font:inherit;min-height:46px;padding:0;border:0;border-radius:8px;background:#222528;color:var(--ink)}
.pick [aria-pressed=true]{background:var(--ice);color:#04202e}
:focus-visible{outline:3px solid var(--ice);outline-offset:3px}
label{display:flex;gap:12px;align-items:center;min-height:48px}input{accent-color:var(--ice)}input[type=range]{flex:1}#hue{height:12px;border-radius:6px;appearance:none;-webkit-appearance:none;background:linear-gradient(90deg,red,#ff0,#0f0,#0ff,#00f,#f0f,red)}#hue::-webkit-slider-thumb{-webkit-appearance:none;width:26px;height:26px;border-radius:50%;background:#fff;border:3px solid #0b0b0c}#blue{font:inherit;font-size:14px;min-height:40px;padding:0 12px;border:0;border-radius:8px;background:#222528;color:var(--ink)}input[type=checkbox]{width:22px;height:22px}
h2{font-size:18px;margin:18px 0 4px}ul{list-style:none;margin:0;padding:0}
li{display:flex;gap:12px;justify-content:space-between;padding:8px 0;border-top:1px solid #26292c}li span:first-child{overflow:hidden;text-overflow:ellipsis;white-space:nowrap}li span:last-child{color:var(--dim);flex:none}
.row{display:flex;gap:10px;align-items:center;flex-wrap:wrap}.row label{min-height:0}.row select,.row button,input[type=time],input[type=text]{font:inherit;min-height:46px;border:0;border-radius:8px;padding:0 14px;background:#222528;color:var(--ink)}#focus{background:var(--ice);color:#04202e;min-width:96px}#left{font-size:22px;font-variant-numeric:tabular-nums}
#steps li{align-items:center;gap:8px;padding:4px 0}#steps label{flex:1;min-height:44px}#steps select{font:inherit;height:44px;border:0;border-radius:8px;padding:0 8px;background:#222528;color:var(--ink)}#steps button{width:44px;height:44px;border:0;border-radius:8px;background:#222528;color:var(--ink);font-size:18px}#steps button:disabled{opacity:.3}
#setup p{margin:4px 0}ol{margin:0;padding-left:20px}ol li{display:list-item;border:0;padding:6px 0}#setup button{font:inherit;min-height:44px;margin-left:8px;padding:0 14px;border:0;border-radius:8px;background:var(--ice);color:#04202e}
#facts{color:var(--dim);font-size:14px;margin-top:18px}
</style></head><body>
<div class="room"><div id="glow"></div><button id="panel" aria-label="Sleep or wake"><canvas id="c" width="480" height="480"></canvas></button></div>
<main><h1>Tiny reactor</h1><p id="say">Connecting to the board...</p>
<div class="pick" id="pick"><button data-c="a" data-v="0">Cycle</button><button data-c="d" data-v="0">Clock</button><button data-c="d" data-v="1">WiFi</button><button data-c="d" data-v="2">Orb</button><button data-c="d" data-v="3">Lava lamp</button><button data-c="d" data-v="4">Matrix rain</button><button data-c="d" data-v="5">Fireplace</button><button data-c="d" data-v="6">Ripples</button><button data-c="d" data-v="7">Heartbeat</button><button data-c="d" data-v="8">Pi core</button><button data-c="d" data-v="9">Sun path</button><button data-c="d" data-v="10">Moon</button></div>
<label>Brightness<input id="bright" type="range" min="5" max="100" value="70"></label>
<label>Color<input id="hue" type="range" min="0" max="360" value="207"><button id="blue">Reactor blue</button></label>
<label><input id="bare" type="checkbox">Show the bare LEDs</label>
<h2>Focus timer</h2>
<div class="row"><select id="mins" aria-label="Focus time"><option value="5">5 min</option><option value="10">10 min</option><option value="15">15 min</option><option value="25" selected>25 min</option><option value="45">45 min</option><option value="60">1 hour</option><option value="90">90 min</option></select><button id="focus">Start</button><span id="left"></span></div>
<h2>Night mode</h2>
<label><input id="night" type="checkbox">Dim at night</label>
<div class="row"><label for="nf">From</label><input id="nf" type="time" value="22:00"><label for="nt">to</label><input id="nt" type="time" value="07:00"></div>
<label>Night brightness<input id="nb" type="range" min="10" max="60" value="20"></label>
<h2>Cycle settings</h2>
<ul id="steps"></ul>
<label><input id="follow" type="checkbox">Lava, rain, fire and ripples use my color</label>
<h2>Location</h2>
<div class="row"><label for="lat">Latitude</label><input id="lat" type="text" inputmode="text" size="6"><label for="lon">Longitude</label><input id="lon" type="text" inputmode="text" size="7"><button id="place">Save</button><span id="placed"></span></div>
<h2>LED panel</h2>
<label><input id="lit" type="checkbox">Panel on</label>
<label><input id="test" type="checkbox">Panel test</label>
<div id="setup" hidden><p>Make the real panel match the picture above, in this order.</p>
<ol><li>Anything striped or scrambled, even just the corner squares? <button id="zigzag">Fix rows</button></li>
<li>Arrow not pointing up? <button id="turn">Turn it</button></li>
<li>Red square not at the top left? <button id="mirror">Mirror it</button></li>
<li>Red and green swapped? <button id="red">Swap colors</button></li></ol></div>
<h2>Networks nearby</h2><ul id="nets"><li><span>Waiting for the first scan</span></li></ul>
<p id="facts"></p></main>
<script>
const $=i=>document.getElementById(i),N=16,M=64,K=4*N*2,ctx=$('c').getContext('2d'),small=document.createElement('canvas');
small.width=small.height=M;const sx=small.getContext('2d'),img=sx.createImageData(M,M),kern=new Float32Array(K*K);
{const d=0.4/0.39;let sum=0;   // panel 0.4 in from LEDs that are 0.39 in apart
for(let y=0;y<K;y++)for(let x=0;x<K;x++){const a=(x-K/2+.5)/4,b=(y-K/2+.5)/4,q=d*d+a*a+b*b;sum+=kern[y*K+x]=d*d/(q*q)}
for(let i=0;i<K*K;i++)kern[i]*=16/sum}
const tone=(x,k)=>255*Math.pow(1-Math.exp(-x*k),1/2.2);
function draw(p){
 let sum=0;for(const v of p)sum+=v;$('glow').style.opacity=Math.min(1,sum/255/60);
 if($('bare').checked){ctx.fillStyle='#08090a';ctx.fillRect(0,0,480,480);
  for(let i=0;i<256;i++){ctx.fillStyle=`rgb(${[0,1,2].map(c=>tone(p[i*3+c]/255+.008,4)|0)})`;ctx.beginPath();ctx.arc((i%N)*30+15,(i>>4)*30+15,7,0,7);ctx.fill()}return}
 const on=[];for(let i=0;i<256;i++)if(p[i*3]+p[i*3+1]+p[i*3+2]>.2)on.push(i);let o=0;
 for(let y=0;y<M;y++)for(let x=0;x<M;x++){let r=0,g=0,b=0;
  for(const i of on){const k=kern[(y-(i>>4)*4-2+K/2)*K+x-(i&15)*4-2+K/2]/255;r+=p[i*3]*k;g+=p[i*3+1]*k;b+=p[i*3+2]*k}
  img.data[o++]=tone(r+.005,3.2);img.data[o++]=tone(g+.0055,3.2);img.data[o++]=tone(b+.006,3.2);img.data[o++]=255}
 sx.putImageData(img,0,0);ctx.imageSmoothingQuality='high';ctx.drawImage(small,0,0,480,480)}
const wait=ms=>new Promise(r=>setTimeout(r,ms));
async function get(u,o={}){const a=new AbortController(),t=setTimeout(()=>a.abort(),4000);try{const r=await fetch(u,{...o,signal:a.signal});if(!r.ok)throw 0;return u.startsWith('/frames')?new Uint8Array(await r.arrayBuffer()):u=='/status'?await r.json():await r.text()}finally{clearTimeout(t)}}
// Frames arrive in batches, each stamped with the board's clock. They play a moment late, so WiFi delays don't show.
const SIZE=772;let q=[],lost=0,shown=0,fps=0,sliding=0,offset=null,lag=400,drawn=0;const mix=new Float32Array(768);
setInterval(()=>{fps=shown;shown=0},1000);
(async()=>{let after=0;for(;;){if(document.hidden){q=[];offset=null;await wait(300);continue}
 try{const b=await get('/frames?after='+after),v=new DataView(b.buffer),now=performance.now();lost=0;
  if(b.length>=SIZE){const newest=v.getUint32(b.length-SIZE,true);
   for(let o=0;o+SIZE<=b.length;o+=SIZE)q.push({ms:v.getUint32(o,true),p:b.subarray(o+4,o+SIZE)});
   after=newest;const e=now-newest;offset=offset===null||Math.abs(e-offset)>3000?e:Math.min(offset+2,e)}
  else if(after>0&&++lost>8){after=0;q=[];offset=null}   // the board restarted, so its clock did too
 }catch(e){if(++lost>2){$('say').textContent='Lost the board. Trying again...';after=0;q=[];offset=null}await wait(500)}
 await wait(120)}})();
function play(now){requestAnimationFrame(play);if(offset===null||!q.length||now-drawn<28)return;
 const at=now-offset-lag;while(q.length>2&&q[1].ms<=at)q.shift();
 const a=q[0],b=q[1]||a;if(at<a.ms)return;
 if(at>q[q.length-1].ms+60){if(q.length<3)lag=Math.min(1200,lag+15);return}   // ran dry: keep a bit more in hand
 const k=b.ms>a.ms?Math.min(1,(at-a.ms)/(b.ms-a.ms)):0;for(let i=0;i<768;i++)mix[i]=a.p[i]+(b.p[i]-a.p[i])*k;
 draw(mix);drawn=now;shown++}
requestAnimationFrame(play);
const about=['Clock. The bright spot points to the hour, and the outer ring fills with the minutes.','WiFi. You are the center. Closer means stronger.','Orb. It wanders and pulses.','Lava lamp.','Matrix rain.','Fireplace.','Ripples.','Heartbeat.','Pi core.','Sun path.','Moon.'];
const NAMES=['Clock','WiFi','Orb','Lava lamp','Matrix rain','Fireplace','Ripples','Heartbeat','Pi core','Sun path','Moon'],TIMES=[10,15,30,60,120,300,600];
let cycle='',steps=[],timing=false,placing=false;
const two=n=>String(n).padStart(2,'0'),clock=m=>two(m/60|0)+':'+two(m%60),mins=v=>{const[h,m]=v.split(':');return h*60+ +m};
const secs=n=>n<60?n+' sec':n/60+' min';
function drawSteps(){$('steps').innerHTML=steps.map((s,i)=>{const t=TIMES.includes(s[2])?TIMES:[...TIMES,s[2]].sort((a,b)=>a-b),n=NAMES[s[0]];
 return `<li data-i="${i}"><label><input id="on${s[0]}" type="checkbox" ${s[1]?'checked':''}>${n}</label><select id="t${s[0]}" aria-label="Time for ${n}">${t.map(v=>`<option value="${v}" ${v==s[2]?'selected':''}>${secs(v)}</option>`).join('')}</select><button data-m="-1" aria-label="Move ${n} up" ${i?'':'disabled'}>&#8593;</button><button data-m="1" aria-label="Move ${n} down" ${i<steps.length-1?'':'disabled'}>&#8595;</button></li>`}).join('')}
function saveSteps(){sliding=performance.now();cycle=steps.map(s=>s.join('.')).join('-');drawSteps();get('/cycle?v='+cycle,{method:'POST'}).catch(()=>{cycle=''})}
$('steps').onchange=e=>{const s=steps[e.target.closest('li').dataset.i];if(e.target.type=='checkbox'){if(!e.target.checked&&steps.filter(s=>s[1]).length<2){e.target.checked=true;$('say').textContent='Keep at least one display in the cycle.';return}s[1]=+e.target.checked}else s[2]=+e.target.value;saveSteps()};
$('steps').onclick=e=>{const m=+e.target.dataset.m;if(!m)return;const i=+e.target.closest('li').dataset.i;[steps[i],steps[i+m]]=[steps[i+m],steps[i]];saveSteps()};
let layout={turns:0,mirror:0,zigzag:1,red:0};
const at=s=>new Date(s*1000).toLocaleTimeString([],{hour:'numeric',minute:'2-digit'}),span=s=>{const m=Math.max(0,Math.round(s/60));return m<60?m+' min':(m/60|0)+' h '+m%60+' min'};
const days=s=>{const d=(s-Date.now()/1000)/86400;return d<.75?'today':d<1.5?'tomorrow':'in '+Math.round(d)+' days'};
function sky(s){if(!s.rise)return s.display>8?' Still getting the time...':'';const n=Date.now()/1000;
 if(s.display==9)return n<s.rise?` Sunrise at ${at(s.rise)}, in ${span(s.rise-n)}.`:` Sunset at ${at(s.set)}, in ${span(s.set-n)}.`;
 if(s.display!=10)return'';const p=s.moon,name=p<7||p>353?'New moon':p<83?'Waxing crescent':p<97?'First quarter':p<173?'Waxing gibbous':p<187?'Full moon':p<263?'Waning gibbous':p<277?'Last quarter':'Waning crescent';
 return` ${name}, ${Math.round((1-Math.cos(p*Math.PI/180))*50)}% lit. ${s.full<s.new?'Full':'New'} moon ${days(Math.min(s.full,s.new))}.`}
async function status(){try{const s=await get('/status');if(s.mode===undefined)return;
 $('say').textContent=s.mode==0?'Asleep. Tap the panel to wake it.':s.mode==1?'Starting up...':s.mode==3?'Powering down...':s.timerShown?(s.timer>0?'Focus. The ring shows how much time is left.':'Time is up!'):about[s.display]+(s.display==0&&!s.time?' Still getting the time...':s.display==8?(s.piKnown?` fivepi is ${s.piLoad}% busy at ${Math.round(s.piTemp*1.8+32)}°F.`:' Nothing from fivepi yet.'):sky(s));
 timing=s.timer>0;$('focus').textContent=timing?'Stop':'Start';$('left').textContent=timing?(s.timer/60|0)+':'+two(s.timer%60):'';
 for(const b of $('pick').children)b.setAttribute('aria-pressed',s.cycling?b.dataset.c=='a':b.dataset.c=='d'&&b.dataset.v==s.display);
 if(performance.now()-sliding>1500){$('bright').value=s.bright;$('hue').value=s.hue;$('follow').checked=s.follow;$('night').checked=s.night==1;if(!placing){$('lat').value=s.lat;$('lon').value=s.lon}$('nb').value=s.nightBright;for(const[i,v]of[['nf',s.nightFrom],['nt',s.nightTo]])if(document.activeElement!==$(i))$(i).value=clock(v);if(s.cycle!==cycle&&!$('steps').contains(document.activeElement)){cycle=s.cycle;steps=cycle.split('-').map(x=>x.split('.').map(Number));drawSteps()}}
 if(s.nets.length)$('nets').replaceChildren(...s.nets.sort((a,b)=>b.rssi-a.rssi).map(n=>{const l=document.createElement('li'),a=document.createElement('span'),b=document.createElement('span');a.textContent=n.name||'Hidden network';b.textContent=(n.ch==s.channel?'live, ':'')+'channel '+n.ch+', '+n.rssi+' dBm';l.append(a,b);return l}));
 layout=s;if(performance.now()-sliding>1500){$('lit').checked=s.panel==1;$('test').checked=s.test==1}$('lit').disabled=s.panel==2;$('setup').hidden=!s.test;
 if(s.test)$('say').textContent='Panel test. This is what the real panel should show.';
 $('facts').textContent=`${s.panel==2?'The panel driver did not start.':s.panel?`Panel uses about ${s.watts} W.`:`Panel is off. On, it would use about ${s.watts} W.`} Frames a second: board ${s.fps}, page ${fps}. Version ${s.version}${s.nightNow?', dimmed for the night,':''} in ${s.slot}, ${s.proven?'kept':'on trial'}, up ${s.up<120?s.up+' s':Math.round(s.up/60)+' min'}.`}catch(e){}}
setInterval(()=>document.hidden||status(),1000);status();
const send=(c,v)=>get(`/do?c=${c}&v=${v}`,{method:'POST'}).then(()=>setTimeout(status,600)).catch(()=>{});
$('lat').oninput=$('lon').oninput=()=>{placing=true;$('placed').textContent=''};
$('place').onclick=()=>get(`/place?lat=${encodeURIComponent($('lat').value.trim())}&lon=${encodeURIComponent($('lon').value.trim())}`,{method:'POST'}).then(()=>{placing=false;$('placed').textContent='Saved'}).catch(()=>$('placed').textContent='Use numbers like 40 and -90');
$('focus').onclick=()=>send('S',timing?0:$('mins').value);
$('night').onchange=e=>{sliding=performance.now();send('N',+e.target.checked)};$('nb').oninput=()=>sliding=performance.now();$('nb').onchange=e=>send('W',e.target.value);
$('nf').onchange=e=>{if(e.target.value)send('U',mins(e.target.value))};$('nt').onchange=e=>{if(e.target.value)send('V',mins(e.target.value))};
$('follow').onchange=e=>{sliding=performance.now();send('F',+e.target.checked)};
$('lit').onchange=$('test').onchange=e=>{sliding=performance.now();send(e.target.id=='lit'?'P':'T',+e.target.checked)};
const setLayout=c=>{layout={...layout,...c};send('L',layout.turns|layout.mirror<<2|layout.zigzag<<3|layout.red<<4)};
$('zigzag').onclick=()=>setLayout({zigzag:+!layout.zigzag});$('turn').onclick=()=>setLayout({turns:(layout.turns+1)%4});
$('mirror').onclick=()=>setLayout({mirror:+!layout.mirror});$('red').onclick=()=>setLayout({red:+!layout.red});
$('pick').onclick=e=>{const b=e.target.closest('button');if(b)send(b.dataset.c,b.dataset.v)};
$('panel').onclick=()=>send('p',0);
$('bright').oninput=$('hue').oninput=()=>sliding=performance.now();$('bright').onchange=e=>send('b',e.target.value);
$('hue').onchange=e=>send('k',e.target.value);$('blue').onclick=()=>{$('hue').value=207;sliding=performance.now();send('k',207)};
</script></body></html>)PAGE";
