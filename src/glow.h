// The page at /glow. It fills a phone with what Difuse shows, so a phone inside the case can stand in for the LED panel.
#pragma once

const char GLOW[] = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><title>Difuse glow</title>
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover,user-scalable=no">
<meta name="apple-mobile-web-app-capable" content="yes"><meta name="apple-mobile-web-app-status-bar-style" content="black-translucent"><meta name="apple-mobile-web-app-title" content="Difuse glow">
<link rel="apple-touch-icon" href="/icon.png">
<style>
@font-face{font-family:Outfit;src:url(/font.woff2) format("woff2");font-weight:100 900}
*{box-sizing:border-box}html,body{margin:0;height:100%;background:#000;color:#fff;font:17px/1.5 Outfit,system-ui,sans-serif;overflow:hidden;-webkit-user-select:none;user-select:none;-webkit-tap-highlight-color:transparent}
canvas{position:fixed;inset:0;margin:auto;width:min(100vw,100vh);height:min(100vw,100vh)}
canvas.fill{width:100vw;height:100vh;height:100lvh}
#help{position:fixed;inset:0;padding:calc(28px + env(safe-area-inset-top)) 28px calc(28px + env(safe-area-inset-bottom));background:#0b0c10;overflow:auto;display:flex;flex-direction:column;justify-content:center}
#help>div{width:100%;max-width:440px;margin:auto}h1{font-size:34px;line-height:1.1;margin:0 0 8px}p{margin:0 0 18px;color:#b9bfcc}ol{margin:0 0 26px;padding-left:22px}li{margin-bottom:10px}
button{width:100%;height:58px;border:0;border-radius:29px;background:#fff;color:#0b0c10;font:600 18px Outfit,system-ui,sans-serif}
[hidden]{display:none!important}
#say{position:fixed;left:0;right:0;bottom:calc(40px + env(safe-area-inset-bottom));text-align:center;color:#b9bfcc;opacity:0;transition:opacity .4s}#say.on{opacity:1}
</style></head><body>
<canvas id="c" width="80" height="80"></canvas><div id="say" role="status"></div>
<div id="help"><div><h1>Phone as the panel</h1><p>This phone shows what Difuse is showing, live. Control it from another phone.</p>
<ol><li>Turn the screen brightness all the way up.</li><li>In iPhone Settings, set Auto-Lock to Never, so it stays on.</li><li>Tap Start, then put the phone in the case with the screen against the white front.</li></ol>
<button id="go">Start</button><p style="margin:16px 0 0">Tap the screen to switch between a square and the whole screen.</p></div></div>
<script>
const $=i=>document.getElementById(i),W=80,c=$('c').getContext('2d'),im=c.createImageData(W,W),wait=ms=>new Promise(r=>setTimeout(r,ms));
// How far each light spreads, as if it sat behind the diffuser
const K=new Float32Array(W*W*256),d=1.03;for(let y=0;y<W;y++)for(let x=0;x<W;x++)for(let i=0;i<256;i++){const a=(x+.5)/5-.5-(i&15),b=(y+.5)/5-.5-(i>>4);K[(y*W+x)*256+i]=d*d/(d*d+a*a+b*b)**2/Math.PI}
const T=new Uint8ClampedArray(32768);for(let i=0;i<32768;i++)T[i]=255*Math.pow(1-Math.exp(-Math.max(0,i/32767*7-.012)),1/2.2);   // the faintest haze goes to black
const mix=new Float32Array(768),R=new Float32Array(256),G=new Float32Array(256),B=new Float32Array(256);
function draw(){for(let i=0;i<256;i++){R[i]=mix[i*3];G[i]=mix[i*3+1];B[i]=mix[i*3+2]}
 for(let n=0,k=0;n<W*W;n++){let r=0,g=0,b=0;for(let i=0;i<256;i++,k++){const w=K[k];r+=w*R[i];g+=w*G[i];b+=w*B[i]}
  const s=5.5/255/7*32767;im.data[n*4]=T[Math.min(32767,r*s|0)];im.data[n*4+1]=T[Math.min(32767,g*s|0)];im.data[n*4+2]=T[Math.min(32767,b*s|0)];im.data[n*4+3]=255}
 c.putImageData(im,0,0)}
// Frames come in batches with the board's clock on them, and play a little late so WiFi delays don't show
const SIZE=772;let q=[],offset=null,lag=500,lost=0,drawn=0;
function say(t){if(t)$('say').textContent=t;$('say').className=t?'on':''}
(async()=>{let after=0;for(;;){if(document.hidden){q=[];offset=null;await wait(300);continue}
 try{const stop=new AbortController,t=setTimeout(()=>stop.abort(),4000);let b;try{const r=await fetch('/frames?after='+after,{signal:stop.signal,cache:'no-store'});if(!r.ok)throw 0;b=new Uint8Array(await r.arrayBuffer())}finally{clearTimeout(t)}
  const v=new DataView(b.buffer),now=performance.now();say('');
  if(b.length>=SIZE){const end=b.length-b.length%SIZE,newest=v.getUint32(end-SIZE,true);lost=0;for(let o=0;o<end;o+=SIZE)q.push({ms:v.getUint32(o,true),p:b.subarray(o+4,o+SIZE)});after=newest;const e=now-newest;offset=offset===null||Math.abs(e-offset)>3000?e:Math.min(offset+2,e)}
  else if(after&&++lost>8){after=0;q=[];offset=null;lost=0}
 }catch(e){if(++lost>2){say('Looking for Difuse');after=0;q=[];offset=null}await wait(500)}
 await wait(200)}})();
(function play(){requestAnimationFrame(play);const now=performance.now();if(offset===null||!q.length||now-drawn<28)return;
 const at=now-offset-lag;while(q.length>2&&q[1].ms<=at)q.shift();const a=q[0],b=q[1]||a;if(at<a.ms)return;
 if(at>q[q.length-1].ms+60){if(q.length<3)lag=Math.min(1200,lag+15);return}
 const k=b.ms>a.ms?Math.min(1,(at-a.ms)/(b.ms-a.ms)):0;for(let i=0;i<768;i++)mix[i]=a.p[i]+(b.p[i]-a.p[i])*k;draw();drawn=now})();
$('go').onclick=e=>{e.stopPropagation();$('help').hidden=true;try{const f=document.documentElement.requestFullscreen;if(f)f.call(document.documentElement).catch(()=>{})}catch(x){}};
$('c').onclick=()=>$('c').classList.toggle('fill');document.body.onclick=e=>{if(e.target==document.body)$('c').classList.toggle('fill')};
</script></body></html>)HTML";
