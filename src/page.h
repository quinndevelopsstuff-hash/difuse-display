#pragma once
static const char PAGE[] = R"PAGE(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><title>Difuse</title>
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#0c0c12"><meta name="apple-mobile-web-app-capable" content="yes"><meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-title" content="Difuse"><meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<link rel="manifest" href="/manifest.json"><link rel="apple-touch-icon" href="/icon.png"><link rel="icon" href="/icon.png">
<style>
@font-face{font-family:Outfit;src:url(/font.woff2) format("woff2");font-weight:400 600;font-display:swap}
:root{color-scheme:dark;--bg:#0c0c12;--card:#181923eb;--key:#2a2c38;--dim:#d5d7e0;--top:env(safe-area-inset-top,0px);--low:max(16px,env(safe-area-inset-bottom,0px))}
*{box-sizing:border-box;min-width:0}[hidden]{display:none!important}
html{background:var(--bg)}
body{margin:0;min-height:100vh;color:#fff;font:17px/1.35 Outfit,system-ui,sans-serif;-webkit-text-size-adjust:100%;overflow-x:hidden}
button{font:inherit;color:#fff;border:0;padding:0;background:var(--key);cursor:pointer;touch-action:manipulation;-webkit-tap-highlight-color:transparent;-webkit-user-select:none;user-select:none}
button:disabled{opacity:.3}:focus-visible{outline:3px solid #fff;outline-offset:3px}h1:focus{outline:0}
#wash{position:fixed;left:0;top:0;width:100%;height:100vh;height:100lvh;pointer-events:none}
.view{position:relative;max-width:460px;margin:auto;padding:calc(var(--top) + 22px) 20px calc(var(--low) + 88px)}
h1{margin:0;font-size:38px;line-height:1.05;font-weight:600}p{margin:0}
#title{font-size:33px}.dim{color:var(--dim)}.small{font-size:14px}
.head{display:flex;justify-content:space-between;align-items:center;gap:12px;margin-bottom:16px}
nav{position:fixed;left:0;right:0;bottom:var(--low);width:calc(100% - 40px);max-width:420px;margin:auto;height:64px;padding:6px;border-radius:32px;background:#22232e;display:grid;grid-template-columns:repeat(4,minmax(0,1fr))}
nav button{border-radius:26px;background:none;font-size:clamp(14px,4vw,16px);font-weight:500}nav [aria-current]{background:#fff;color:var(--bg)}
#toast{position:fixed;left:0;right:0;bottom:calc(var(--low) + 76px);width:max-content;max-width:calc(100% - 40px);margin:auto;padding:12px 20px;border-radius:24px;background:#fff;color:var(--bg);text-align:center}
#panel{display:block;width:100%;aspect-ratio:1;border-radius:44px;overflow:hidden;background:#101217}canvas{display:block;width:100%;height:100%}
#panel:active,.tile:active,.set:active{transform:scale(.985)}
.name{display:flex;justify-content:space-between;align-items:flex-end;gap:12px;margin:18px 0}.name p{margin-top:4px;min-height:23px}
.round{flex:none;width:56px;height:56px;border-radius:28px;display:grid;place-items:center}.round+.round{margin-left:10px}
.white,[aria-pressed=true].flip{background:#fff;color:var(--bg)}
svg{fill:none;stroke:currentColor;stroke-width:2.2;stroke-linecap:round;stroke-linejoin:round}
.card{background:var(--card);border-radius:28px;padding:14px 20px 16px}.card+.card,.card+p,p+.card{margin-top:14px}
.line{display:flex;justify-content:space-between;align-items:center;gap:12px;min-height:56px}
input[type=range]{display:block;width:100%;height:44px;margin:0;background:none;-webkit-appearance:none;appearance:none;touch-action:pan-y}
input[type=range]::-webkit-slider-runnable-track{height:8px;border-radius:4px;background:linear-gradient(90deg,#fff var(--at,50%),#454756 0)}
input[type=range]::-moz-range-track{height:8px;border-radius:4px;background:linear-gradient(90deg,#fff var(--at,50%),#454756 0)}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:28px;height:28px;margin-top:-10px;border-radius:50%;background:#fff;border:0;box-shadow:0 1px 5px #0008}
input[type=range]::-moz-range-thumb{width:28px;height:28px;border-radius:50%;background:#fff;border:0}
#hue::-webkit-slider-runnable-track{height:14px;border-radius:7px;background:linear-gradient(90deg,red,#ff0,#0f0,#0ff,#00f,#f0f,red)}#hue::-moz-range-track{height:14px;border-radius:7px;background:linear-gradient(90deg,red,#ff0,#0f0,#0ff,#00f,#f0f,red)}#hue::-webkit-slider-thumb{margin-top:-7px}
.dots{display:flex;justify-content:space-between}.dots button{width:44px;height:44px;border-radius:22px;border:3px solid #0000;padding:3px;background:none}.dots i{display:block;height:100%;border-radius:16px}.dots [aria-pressed=true]{border-color:#fff}
.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:14px}
.tile{position:relative;aspect-ratio:1;border-radius:30px;overflow:hidden;background:#101217;text-align:left}
#tiles h2{grid-column:1/-1;margin:18px 4px 0;font-size:20px;font-weight:600}#tiles h2:first-child{margin-top:4px}.tile canvas{position:absolute;inset:0}.tile[aria-pressed=true]:after{content:"";position:absolute;inset:0;border:3px solid #fff;border-radius:30px}
.tile span{position:absolute;left:0;right:0;bottom:0;padding:24px 16px 13px;background:linear-gradient(#0000,#08080ce0 55%)}b{display:block;font-weight:600}.tile small,.set small{display:block;font-size:14px;color:#dcdde5}
#play,#make{display:flex;justify-content:space-between;align-items:center;width:100%;min-height:72px;padding:12px 22px 12px 20px;margin-bottom:14px;border-radius:28px;background:var(--card);text-align:left}#play small,#make small{display:block;font-size:14px;color:#dcdde5}
@keyframes blink{0%,93%,100%{transform:none}96%{transform:scaleY(.1)}}
.look{display:grid;grid-template-columns:auto auto 1fr;align-items:center;gap:8px;min-height:96px;padding:18px 24px;margin-bottom:14px;border-radius:28px;background:var(--card)}.look i{width:17px;height:30px;border-radius:8px;background:#37a5f0;animation:blink 4s infinite}.look b{margin-left:14px;font-size:20px;line-height:1.25}
.pads button,#drop{touch-action:none;-webkit-user-select:none;user-select:none;-webkit-touch-callout:none}#drop{width:100%;height:clamp(200px,42vh,380px);border-radius:40px;font-size:30px;font-weight:600;margin-bottom:14px}#drop:active{transform:scale(.98)}
.pads{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:12px;margin-bottom:14px}.pads button{height:clamp(76px,13.5vh,120px);border-radius:28px;background:var(--key);font-size:14px;font-weight:500;display:grid;place-items:center;align-content:center;gap:6px}.pads button:active{background:#fff;color:var(--bg)}.pads svg,.pads span{pointer-events:none}.pads .wide{grid-column:span 2}
@media (prefers-reduced-motion:reduce){.look i{animation:none}}
#beats{display:grid;grid-template-columns:44px repeat(8,minmax(0,1fr));gap:6px;align-items:center;margin-bottom:14px;touch-action:manipulation}#beats span{font-size:13px;color:var(--dim)}#beats button{height:clamp(38px,6.200vh,50px);border-radius:12px;background:var(--key);padding:0}#beats [aria-pressed=true]{background:var(--c)}#beats .now{box-shadow:inset 0 0 0 2px #ffffff90}#beats [aria-pressed=true].now{background:#fff}
#feelBar{position:relative;height:14px;margin:4px 0 14px;border-radius:7px;background:var(--key);overflow:hidden}#feelBar i{display:block;height:100%;width:0;border-radius:7px;background:#37a5f0;transition:width .15s}#feelBar i.on{background:#35d96b}#feelBar:after{content:'';position:absolute;left:50%;top:0;width:2px;height:100%;background:#fff}
#answer{min-height:90px;display:grid;place-items:center;text-align:center;font-size:30px;font-weight:600;margin-bottom:14px}
.shot.board{position:relative;width:min(100%,max(180px,calc(100vh - var(--used))));width:min(100%,max(180px,calc(100svh - var(--used) - var(--top) - var(--low))));touch-action:manipulation}.gameSay{text-align:center;min-height:23px;margin-bottom:14px}
#floodKeys{display:grid;grid-template-columns:repeat(5,1fr);gap:10px;margin-bottom:16px}#floodKeys button{height:60px;border-radius:22px;background:var(--c)}#floodKeys button:disabled{opacity:.22}
.mix{display:grid;grid-template-columns:54px 1fr 84px;align-items:center;gap:10px;min-height:48px}.mix output{text-align:right;font-size:14px;color:var(--dim)}.mix input::-webkit-slider-runnable-track{background:linear-gradient(90deg,var(--c) var(--at,50%),#454756 0)}.mix input::-moz-range-track{background:linear-gradient(90deg,var(--c) var(--at,50%),#454756 0)}#mixers{margin-bottom:10px}
#lightPads{position:absolute;inset:0;display:grid;grid-template:repeat(4,1fr)/repeat(4,1fr)}#lightPads{gap:10px}#lightPads button{background:var(--key);border-radius:22px}#lightPads button:active{background:#fff}
#feelings{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:4px;margin-top:14px;padding:10px;border-radius:28px;background:var(--card)}#feelings button{height:50px;padding:0;border-radius:22px;background:none;font-size:27px;line-height:1}#feelings button:active{background:var(--key);transform:scale(1.15)}
#kinds{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:10px}#kinds button{height:56px;padding:0}
#gameSay{text-align:center;min-height:23px;margin-bottom:14px}#pads{display:grid;grid-template-columns:1fr 1fr;gap:12px;margin-bottom:16px}#pads button{height:clamp(56px,10.5vh,110px);border-radius:26px;background:var(--c);opacity:.28;transition:opacity .12s}#pads.on button{opacity:.62}#pads button.lit,#pads.on button:active{opacity:1}
.flip{flex:none;height:46px;padding:0 18px;border-radius:28px;font-weight:500}
.set{min-height:124px;border-radius:28px;background:var(--card);text-align:left;padding:16px;display:flex;flex-direction:column;justify-content:space-between;gap:8px}.set em{font-style:normal;font-size:24px;line-height:1.1;font-weight:500}
#dial{position:relative;width:min(290px,76vw);aspect-ratio:1;margin:30px auto;display:grid;place-items:center;text-align:center;border-radius:50%;touch-action:none;cursor:pointer;-webkit-user-select:none;user-select:none}#dial svg{position:absolute;inset:0;width:100%;height:100%;stroke-width:16}
#mins{font-size:76px;line-height:1;font-weight:500;font-variant-numeric:tabular-nums}#mins.long{font-size:62px}
.keys{display:flex;justify-content:space-between;gap:8px;margin-bottom:28px}.keys button{flex:1;height:50px;border-radius:25px}
#easel{aspect-ratio:1;width:min(100%,max(240px,calc(100vh - 506px)));width:min(100%,max(240px,calc(100svh - 506px - var(--top) - var(--low))));height:auto;margin:auto;border-radius:14px;background:#101217;touch-action:none;cursor:crosshair;-webkit-user-select:none;user-select:none;-webkit-touch-callout:none}
#words form{display:flex;gap:10px}#words input{flex:1;width:0;height:58px;border-radius:29px;padding:0 22px;background:var(--card)}#words form button{flex:none;height:58px;padding:0 22px;border-radius:29px;font-weight:600}#inks,#beams{display:grid;grid-template-columns:repeat(9,minmax(0,1fr));margin:12px 0}#inks button,#beams button{height:44px;padding:0;background:none;display:grid;place-items:center}#inks i,#beams i{width:min(30px,8vw);aspect-ratio:1;border-radius:50%}#inks [aria-pressed=true] i,#beams [aria-pressed=true] i{box-shadow:0 0 0 3px var(--bg),0 0 0 6px #fff}
#live,#photo,#lamp{aspect-ratio:1;width:min(100%,max(220px,calc(100vh - 464px)));width:min(100%,max(220px,calc(100svh - 464px - var(--top) - var(--low))));height:auto;margin:auto;border-radius:32px;background:#101217;-webkit-user-select:none;user-select:none;-webkit-touch-callout:none}#photo.moving{touch-action:none;cursor:move}
#d-draw .head{flex-wrap:wrap}#kind{width:100%}#kind button{flex:1;padding:0}#d-draw .head>div:first-child{display:flex;width:100%;justify-content:space-between;align-items:baseline}#d-draw #lamp{display:block;width:min(100%,max(200px,calc(100vh - 542px)));width:min(100%,max(200px,calc(100svh - 542px - var(--top) - var(--low))))}#beams{grid-template-columns:repeat(9,minmax(0,1fr))}#light .card{margin-bottom:14px}#d-draw #lightOn{height:58px;border-radius:29px;font-weight:600}#warm::-webkit-slider-runnable-track{background:linear-gradient(90deg,#f4f7ff,#ffd9a8 50%,#ff9a3c)}#warm::-moz-range-track{background:linear-gradient(90deg,#f4f7ff,#ffd9a8 50%,#ff9a3c)}.two{display:flex;padding:4px;border-radius:26px;background:var(--card)}.two button{height:44px;padding:0 clamp(7px,3.3vw,14px);font-size:clamp(14px,4.2vw,16px);border-radius:22px;background:none;font-weight:500}.two [aria-pressed=true]{background:#fff;color:var(--bg)}
#roll{display:grid;grid-template-columns:repeat(6,minmax(0,1fr));gap:8px;margin-bottom:14px}#roll button{aspect-ratio:1;border-radius:14px;overflow:hidden;background:var(--card)}#roll [aria-pressed=true]{box-shadow:0 0 0 3px var(--bg),0 0 0 6px #fff}
#photos .gameSay{margin:12px 0}#photos .keys{margin:0;gap:10px}#photos .keys button{height:58px;border-radius:29px;font-weight:600}
#paints{display:grid;grid-template-columns:repeat(5,1fr);justify-items:center;gap:8px 0;padding:12px 8px;margin:14px 0;border-radius:28px;background:var(--card)}#paints button{width:48px;height:48px;border-radius:24px;border:3px solid #0000;padding:4px;background:none}#paints i{display:grid;place-items:center;height:100%;border-radius:18px;background:var(--key)}#paints [aria-pressed=true]{border-color:#fff}#d-draw .keys button{padding:0;border-radius:25px;height:50px}
.big{width:100%;height:62px;border-radius:31px;font-size:19px;font-weight:600}
.back{display:inline-flex;align-items:center;gap:6px;height:44px;padding:0 18px 0 12px;border-radius:22px;margin:-4px 0 16px -4px;background:var(--key)}
input[type=checkbox]{-webkit-appearance:none;appearance:none;flex:none;position:relative;width:54px;height:32px;margin:0;border-radius:16px;background:#565967;cursor:pointer;-webkit-tap-highlight-color:transparent}
input[type=checkbox]:before{content:"";position:absolute;left:3px;top:3px;width:26px;height:26px;border-radius:13px;background:#fff;transition:transform .15s}input[type=checkbox]:checked{background:#fff}input[type=checkbox]:checked:before{background:var(--bg);transform:translateX(22px)}input:disabled{opacity:.4}
select,input[type=time],input[type=text]{font:inherit;color:#fff;background:var(--key);border:0;border-radius:14px;height:46px;padding:0 14px}input[type=text]{width:110px}
.act{flex:none;height:44px;padding:0 18px;border-radius:22px;background:#fff;color:var(--bg);font-weight:500}
ul,ol{list-style:none;margin:0;padding:0}li{display:flex;align-items:center;justify-content:space-between;gap:12px;min-height:52px}li+li{border-top:1px solid #2f313e}
ol li{padding:10px 0}#steps li{min-height:88px;gap:6px}#steps li>div{flex:1}#steps select{height:36px;padding:0 8px;margin-top:4px;border-radius:10px;max-width:100%;font-size:16px}#steps .mv{flex:none;width:44px;height:44px;border-radius:22px;background:none}#steps canvas{flex:none;width:44px;height:44px;border-radius:12px}
#nets span:first-child{overflow:hidden;text-overflow:ellipsis;white-space:nowrap}#nets span:last-child{flex:none}
.shot{width:min(260px,70vw);aspect-ratio:1;margin:0 auto 14px;border-radius:32px;overflow:hidden;background:#101217}
@media (prefers-reduced-motion:reduce){*{transition:none!important}}
</style></head><body>
<canvas id="wash" width="20" height="40" aria-hidden="true"></canvas>

<section class="view" id="now">
<button id="panel" aria-label="Sleep or wake"><canvas id="c" width="480" height="480"></canvas></button>
<div class="name"><div><h1 id="title" tabindex="-1">Difuse</h1><p class="dim" id="say">Connecting...</p></div>
<div style="display:flex;flex:none"><button class="round flip" id="cycling" style="height:56px;padding:0" aria-label="Cycle through the displays" aria-pressed="false"><svg width="24" height="24" viewBox="0 0 24 24"><path d="M4 11a8 8 0 0 1 14-4l2 2M20 4v5h-5M20 13a8 8 0 0 1-14 4l-2-2M4 20v-5h5"/></svg></button><button class="round white" id="next" aria-label="Next display"><svg width="22" height="22" viewBox="0 0 22 22"><path d="M4 11h13M12 5.500l5.500 5.500-5.500 5.500"/></svg></button></div></div>
<div class="card"><label for="bright" style="display:flex;justify-content:space-between"><span>Brightness</span><span id="brightNow">70%</span></label>
<input id="bright" type="range" min="5" max="100" value="70"><div class="dots" id="dots"></div></div>
<div id="feelings" role="group" aria-label="Send a feeling"></div>
</section>

<section class="view" id="displays" hidden><div class="head"><h1 tabindex="-1">Displays</h1><button class="flip" id="cycling2" aria-pressed="false">Cycle</button></div><button id="play"><span><b>Games</b><small>Play, make a beat or ask a question</small></span><svg width="22" height="22" viewBox="0 0 22 22" aria-hidden="true"><path d="M7 4.500v13l10-6.500z"/></svg></button><button id="make"><span><b>Draw</b><small>Drawings, photos, text and a floodlight</small></span><svg width="22" height="22" viewBox="0 0 22 22" aria-hidden="true"><path d="M4 18l1-4.500L14.500 4a2.120 2.120 0 0 1 3 3L8 16.500z"/></svg></button><div class="grid" id="tiles"></div></section>

<section class="view" id="d-games" hidden><h1 tabindex="-1" style="margin-bottom:16px">Games</h1><div class="grid" id="games"></div></section>

<section class="view" id="d-flood" hidden><div class="head" style="margin-bottom:12px"><h1 tabindex="-1">Flood</h1><span class="dim" id="floodPar" style="text-align:right"></span></div>
<div class="look"><i></i><i></i><b>Look at Difuse to play</b></div><p class="gameSay" id="floodSay" role="status"></p><div id="floodKeys"></div><button class="big white" id="floodNew">New board</button></section>

<section class="view" id="d-match" hidden><div class="head" style="margin-bottom:12px"><h1 tabindex="-1">Color match</h1><span class="dim" id="matchBest" style="text-align:right"></span></div>
<div class="look"><i></i><i></i><b>Look at Difuse to play</b></div><p class="gameSay" id="matchSay" role="status"></p><div id="mixers"></div><button class="big white" id="matchGo">Check</button></section>

<section class="view" id="d-lights" hidden><div class="head" style="margin-bottom:12px"><h1 tabindex="-1">Lights out</h1><span class="dim" id="lightsLevel" style="text-align:right"></span></div>
<div class="look"><i></i><i></i><b>Look at Difuse to play</b></div><div class="shot board" style="--used:460px;background:none"><div id="lightPads"></div></div><p class="gameSay" id="lightsSay" role="status"></p><button class="big white" id="lightsGo">Start over</button></section>

<section class="view" id="d-game" hidden><div class="head" style="margin-bottom:12px"><h1 tabindex="-1">Color memory</h1><span class="dim" id="best" style="text-align:right"></span></div>
<div class="look"><i></i><i></i><b>Look at Difuse to play</b></div><p id="gameSay" role="status">Watch Difuse, then repeat the pattern.</p>
<div id="pads"><button aria-label="Blue, top left" style="--c:#2f9bff"></button><button aria-label="Pink, top right" style="--c:#ff4f93"></button><button aria-label="Orange, bottom left" style="--c:#ffa22e"></button><button aria-label="Green, bottom right" style="--c:#35d96b"></button></div>
<button class="big white" id="gameGo">Start</button></section>

<section class="view" id="d-stack" hidden><div class="head" style="margin-bottom:12px"><h1 tabindex="-1">Stacker</h1><span class="dim" id="stackBest" style="text-align:right"></span></div><div class="look"><i></i><i></i><b>Look at Difuse to play</b></div>
<p class="gameSay" id="stackSay" role="status"></p><button class="white" id="drop">Start</button></section>

<section class="view" id="d-blocks" hidden><div class="head" style="margin-bottom:12px"><h1 tabindex="-1">Blocks</h1><span class="dim" id="blocksBest" style="text-align:right"></span></div><div class="look"><i></i><i></i><b>Look at Difuse to play</b></div>
<p class="gameSay" id="blocksSay" role="status"></p><div class="pads" id="blockPads"><button data-m="0"><svg width="30" height="30" viewBox="0 0 24 24" aria-hidden="true"><path d="M20 12H5M11 5l-7 7 7 7"/></svg><span>Left</span></button><button data-m="2"><svg width="30" height="30" viewBox="0 0 24 24" aria-hidden="true"><path d="M20 12a8 8 0 1 1-2.500-5.800M20 3v5h-5"/></svg><span>Turn</span></button><button data-m="1"><svg width="30" height="30" viewBox="0 0 24 24" aria-hidden="true"><path d="M4 12h15M13 5l7 7-7 7"/></svg><span>Right</span></button><button data-m="4"><svg width="30" height="30" viewBox="0 0 24 24" aria-hidden="true"><path d="M12 5v13M6 13l6 6 6-6"/></svg><span>Down</span></button><button data-m="3" class="wide"><svg width="30" height="30" viewBox="0 0 24 24" aria-hidden="true"><path d="M12 3v11M7 9l5 5 5-5M5 20h14"/></svg><span>Drop</span></button></div><button class="big white" id="blocksGo">Start</button></section>

<section class="view" id="d-beat" hidden><h1 tabindex="-1" style="margin-bottom:14px">Beat maker</h1><div id="beats"></div>
<div class="card" style="margin-bottom:14px"><label for="tempo" style="display:flex;justify-content:space-between"><span>Speed</span><span id="tempoNow"></span></label><input id="tempo" type="range" min="60" max="160" value="92"></div>
<div class="keys" style="margin-bottom:14px"><button id="beatClear">Clear</button><button id="beatNew">Surprise me</button></div><button class="big white" id="beatGo">Play</button><p class="gameSay" style="margin-top:12px">No sound? Turn off silent mode.</p></section>

<section class="view" id="d-ask" hidden><h1 tabindex="-1" style="margin-bottom:12px">Ask Difuse</h1><div class="look"><i></i><i></i><b>Look at Difuse</b></div>
<p class="gameSay" id="askSay">Ask a yes or no question out loud, then tap.</p><p id="answer" role="status"></p><button class="big white" id="askGo">Ask</button></section>

<section class="view" id="d-draw" hidden><div class="head" style="margin-bottom:12px"><div><h1 tabindex="-1">Draw</h1><span class="dim small" id="where"></span></div><div class="two" id="kind" role="group" aria-label="What to make"><button data-k="0" aria-pressed="true">Drawing</button><button data-k="1" aria-pressed="false">Photos</button><button data-k="2" aria-pressed="false">Text</button><button data-k="3" aria-pressed="false">Light</button></div></div>
<div id="drawing">
<canvas id="easel" width="480" height="480" role="img" aria-label="Your drawing. Drag a finger to draw."></canvas>
<div id="paints"></div>
<div class="keys" style="margin:0"><button id="big" class="flip" aria-pressed="false">Big</button><button id="dots16" class="flip" aria-pressed="false">Dots</button><button id="undo" disabled>Undo</button><button id="wipe">Clear</button></div></div>
<div id="photos" hidden><canvas id="photo" width="480" height="480" role="img" aria-label="Your photo on Difuse"></canvas><p class="gameSay" id="photoSay" role="status"></p>
<div id="album"><div id="roll"></div><div class="keys"><button id="unphoto">Remove</button><button class="white" id="addPhoto">Add a photo</button></div></div>
<div id="crop" hidden><label for="zoom" class="dim small">Zoom</label><input id="zoom" type="range" min="1" max="5" step="0.02" value="1"><div class="keys"><button id="cropNo">Cancel</button><button class="white" id="cropYes">Put it on Difuse</button></div></div>
<input id="file" type="file" accept="image/*" aria-label="Choose a photo" hidden></div>
<div id="words" hidden><form id="say_"><input id="message" type="text" maxlength="60" autocomplete="off" enterkeyhint="send" placeholder="Type a message" aria-label="Your message"><button class="white" id="sayIt">Show it</button></form>
<div id="inks"></div><canvas id="live" width="480" height="480" role="img" aria-label="What Difuse shows now"></canvas><p class="gameSay" id="textSay" role="status"></p></div>
<div id="light" hidden><canvas id="lamp" width="480" height="480" role="img" aria-label="What Difuse shows now"></canvas><div id="beams" role="group" aria-label="Floodlight color"></div>
<div class="card" id="warmBox"><label for="warm" style="display:flex;justify-content:space-between"><span>Warmth</span><span id="warmNow"></span></label><input id="warm" type="range" min="0" max="100" value="50"></div>
<div class="keys" style="margin:0"><button class="white" id="lightOn">Turn on</button></div></div></section>

<section class="view" id="focus" hidden><h1 tabindex="-1">Focus</h1>
<div id="dial" role="slider" tabindex="0" aria-label="Focus minutes" aria-valuemin="5" aria-valuemax="90"><svg viewBox="0 0 290 290" aria-hidden="true"><circle cx="145" cy="145" r="130" stroke="#2a2c38"/><circle id="arc" cx="145" cy="145" r="130" stroke="#fff" pathLength="100" stroke-dasharray="28 100" transform="rotate(-90 145 145)"/></svg><div><div id="mins">25</div><div class="dim" id="unit">minutes</div></div></div>
<div class="keys" id="keys"></div><button class="big white" id="start">Start</button></section>

<section class="view" id="settings" hidden><h1 tabindex="-1" style="margin-bottom:16px">Settings</h1><div class="grid" id="sets"></div>
<p class="card" id="install" hidden style="margin-top:14px"><b>Get the app</b><span class="dim">In Safari, tap Share, then Add to Home Screen. Keep Open as Web App on.</span></p></section>

<section class="view" id="d-cycle" hidden><h1 tabindex="-1">Cycle</h1><p class="dim" style="margin:6px 0 14px">Plays from the top, then starts over.</p><div class="card" style="padding:4px 14px"><ul id="steps"></ul></div></section>

<section class="view" id="d-night" hidden><h1 tabindex="-1">Night mode</h1>
<div class="card" style="margin-top:16px"><label class="line">Dim at night<input id="night" type="checkbox"></label><label class="line">From<input id="nf" type="time" value="22:00"></label><label class="line">To<input id="nt" type="time" value="07:00"></label><p class="dim small" style="margin:10px 0 4px">The Eyes get sleepy at night too, each in their own way.</p></div>
<div class="card"><label for="nb" style="display:flex;justify-content:space-between"><span>Night brightness</span><span id="nbNow">20%</span></label><input id="nb" type="range" min="10" max="60" value="20"></div>
<div class="card"><label class="line">Red Tint<input id="redTint" type="checkbox"></label><p class="dim small" style="margin:10px 0 4px">Turns the clock, orb, eyes and other one-color displays red at night. Photos, WiFi, the ant farm and anything else that needs its colors keeps them.</p></div></section>

<section class="view" id="d-color" hidden><h1 tabindex="-1">Color</h1>
<div class="card" style="margin-top:16px"><div class="line"><label for="hue">Any color</label><button class="act" id="blue">Difuse blue</button></div><input id="hue" type="range" min="0" max="360" value="207"></div>
<div class="card"><label class="line">Use it for lava, rain, fire and ripples<input id="follow" type="checkbox"></label></div></section>

<section class="view" id="d-clock" hidden><h1 tabindex="-1" style="margin-bottom:16px">Clock</h1>
<div class="shot"><canvas id="c5" width="480" height="480"></canvas></div>
<div class="keys" id="faces" role="group" aria-label="Clock style"><button class="flip" data-i="0" aria-pressed="false">Rings</button><button class="flip" data-i="1" aria-pressed="false">Digital</button></div></section>

<section class="view" id="d-eyes" hidden><h1 tabindex="-1" style="margin-bottom:16px">Eyes</h1>
<div class="shot"><canvas id="c4" width="480" height="480"></canvas></div>
<div id="kinds" role="group" aria-label="Character"></div>
<div class="card" style="margin-top:14px"><label class="line">Keep me company in Focus<input id="buddy" type="checkbox"></label><label class="line">Peek-a-boo<select id="peek"><option value="0">Off</option><option value="1">Rarely</option><option value="2">Sometimes</option><option value="3">Often</option></select></label><div class="line"><span class="dim small" id="peekSay"></span><button class="act" id="boo">Try it</button></div></div></section>

<section class="view" id="d-touch" hidden><h1 tabindex="-1" style="margin-bottom:16px">Touch spot</h1>
<div class="card"><label class="line">Touch spot<select id="feel"><option value="0">Off</option><option value="1">Firm touch</option><option value="2">Normal</option><option value="3">Light touch</option><option value="4">Extra light</option></select></label>
<div id="feelNow" hidden><div class="line" style="border:0"><span id="feelSay" role="status">Not touched</span><span class="dim" id="feelNum"></span></div><div id="feelBar"><i></i></div></div></div>
<p class="dim small" style="margin:14px 8px">It's the circle on the back, and it needs foil behind it and a wire to pin 12. Keep your hand off it for 2 seconds after you turn it on.</p>
<div class="card"><div class="line"><span>Tap</span><span class="dim">Next in the cycle</span></div><div class="line"><span>Tap twice</span><span class="dim">A random feeling</span></div><div class="line"><span>Hold</span><span class="dim">Sleep</span></div><div class="line"><span>In Stacker</span><span class="dim">Drop</span></div></div></section>

<section class="view" id="d-panel" hidden><h1 tabindex="-1" style="margin-bottom:16px">LED panel</h1>
<div class="shot"><canvas id="c2" width="480" height="480"></canvas></div>
<div class="card"><label class="line">Panel on<input id="lit" type="checkbox"></label><label class="line">Show the bare LEDs here<input id="bare" type="checkbox"></label><label class="line">Panel test<input id="test" type="checkbox"></label></div>
<div class="card" id="setup" hidden><p>Make the real panel match the picture above, in this order.</p>
<ol style="margin-top:8px"><li>Anything striped or scrambled, even just the corner squares?<button class="act" id="zigzag">Fix rows</button></li><li>Arrow not pointing up?<button class="act" id="turn">Turn it</button></li><li>Red square not at the top left?<button class="act" id="mirror">Mirror it</button></li><li>Red and green swapped?<button class="act" id="red">Swap colors</button></li></ol></div></section>

<section class="view" id="d-place" hidden><h1 tabindex="-1">Location</h1><p class="dim" style="margin:6px 0 14px">For sunrise and sunset. A rough spot is fine, and it stays on Difuse.</p>
<div class="card"><label class="line">Latitude<input id="lat" type="text" autocomplete="off"></label><label class="line">Longitude<input id="lon" type="text" autocomplete="off"></label><div class="line"><span class="dim">Like 40 and -90</span><button class="act" id="place">Save</button></div></div></section>

<section class="view" id="d-nets" hidden><h1 tabindex="-1">Networks</h1><p class="dim" style="margin:6px 0 14px">Strongest first.</p><div class="card" style="padding:4px 20px"><ul id="nets"><li>Waiting for the first scan</li></ul></div></section>

<section class="view" id="d-pi" hidden><h1 tabindex="-1">Pi core</h1><p class="card" id="pi" style="margin-top:16px"></p></section>

<section class="view" id="d-about" hidden><h1 tabindex="-1" style="margin-bottom:16px">About</h1><div class="card" style="padding:4px 20px"><ul id="facts"></ul></div><div class="card" style="padding:4px 20px"><div class="line"><span>Show the address on Difuse</span><button class="act" id="address">Show</button></div></div></section>

<div id="toast" role="status" hidden></div>
<nav aria-label="Main" id="nav"><button data-t="now">Now</button><button data-t="displays">Displays</button><button data-t="focus">Focus</button><button data-t="settings">Settings</button></nav>
<script>
const $=i=>document.getElementById(i),N=16,M=64,K=4*N*2,make=(w,h=w)=>Object.assign(document.createElement('canvas'),{width:w,height:h});
const NAMES=['Clock','WiFi','Orb','Lava lamp','Matrix rain','Fireplace','Ripples','Heartbeat','Pi core','Sun path','Moon','Drawing','Ember','Game of Life','Black hole','Supernova','Fireworks','Fireflies','Falling sand','Photos','Text','Eyes','Hyperspace','Aquarium','Ant farm','City','Scuffle','Floodlight'],TIMES=[10,15,30,60,120,300,600];
// ---------- tabs ----------
let tab='now',open='';
const BACK='<button class="back"><svg width="20" height="20" viewBox="0 0 20 20" aria-hidden="true"><path d="M12.500 4 6.500 10l6 6"/></svg>Settings</button>';
const UP={games:'',draw:'',game:'games',flood:'games',match:'games',lights:'games',stack:'games',blocks:'games',ask:'games',beat:'games'};   // where Back goes from each game
for(const v of document.querySelectorAll('[id^=d-]'))v.insertAdjacentHTML('afterbegin',BACK.replace('Settings',UP[v.id.slice(2)]===''?'Displays':UP[v.id.slice(2)]!=null?'Games':'Settings'));
function go(t,d=''){if(open=='game'&&d!='game')stopGame();if(PLAY[open]&&d!=open)quitBoard();if(LIVE[open]&&d!=open)stopLive();tab=t;open=d;if(d=='touch')setTimeout(watchTouch);for(const v of document.querySelectorAll('.view'))v.hidden=v.id!=(d?'d-'+d:t);
 for(const b of $('nav').children)b.dataset.t==t?b.setAttribute('aria-current','page'):b.removeAttribute('aria-current');
 scrollTo(0,0);if(t=='displays')drawTiles();if(d=='draw'){loadArt();loadPhotos()}else stopCrop();if(d=='cycle')drawSteps();if(last)show(last)}
$('nav').onclick=e=>{const t=e.target.dataset.t;if(t){go(t)}};
document.addEventListener('click',e=>{if(e.target.closest('.back'))history.back()});
addEventListener('popstate',()=>{if(UP[open]!=null){const was=open;go('displays',UP[was]);(was=='games'?$('play'):was=='draw'?$('make'):$('games').querySelector(`[data-d=${was}]`)).focus({preventScroll:true})}else if(open){const was=open;go('settings');$('sets').querySelector(`[data-d=${was}]`).focus({preventScroll:true})}});
let toastTimer;function toast(s,stay){clearTimeout(toastTimer);$('toast').textContent=s;$('toast').hidden=!s;if(s&&!stay)toastTimer=setTimeout(()=>$('toast').hidden=true,3500)}
// ---------- the picture behind the diffuser ----------
// Every canvas gets its own small copy. iPhones copy a picture a moment late, so with a shared one each icon got the next one's picture.
const smalls=new WeakMap(),smallFor=c=>{if(!smalls.has(c))smalls.set(c,make(M));return smalls.get(c)},img=new ImageData(M,M),kern=new Float32Array(K*K);
{const d=0.4/0.39;let sum=0;   // panel 0.4 in from LEDs that are 0.39 in apart
for(let y=0;y<K;y++)for(let x=0;x<K;x++){const a=(x-K/2+.5)/4,b=(y-K/2+.5)/4,q=d*d+a*a+b*b;sum+=kern[y*K+x]=d*d/(q*q)}
for(let i=0;i<K*K;i++)kern[i]*=16/sum}
const tone=(x,k)=>255*Math.pow(1-Math.exp(-x*k),1/2.2);
function draw(p,canvas,bare){const ctx=canvas.getContext('2d'),W=canvas.width;
 if(bare){const s=W/N;ctx.fillStyle='#08090a';ctx.fillRect(0,0,W,W);
  for(let i=0;i<256;i++){ctx.fillStyle=`rgb(${[0,1,2].map(c=>tone(p[i*3+c]/255+.008,4)|0)})`;ctx.beginPath();ctx.arc((i%N+.5)*s,((i>>4)+.5)*s,s*.23,0,7);ctx.fill()}return}
 const on=[];for(let i=0;i<256;i++)if(p[i*3]+p[i*3+1]+p[i*3+2]>.2)on.push(i);let o=0;
 for(let y=0;y<M;y++)for(let x=0;x<M;x++){let r=0,g=0,b=0;
  for(const i of on){const k=kern[(y-(i>>4)*4-2+K/2)*K+x-(i&15)*4-2+K/2]/255;r+=p[i*3]*k;g+=p[i*3+1]*k;b+=p[i*3+2]*k}
  img.data[o++]=tone(r+.005,3.2);img.data[o++]=tone(g+.0055,3.2);img.data[o++]=tone(b+.006,3.2);img.data[o++]=255}
 const small=smallFor(canvas);small.getContext('2d').putImageData(img,0,0);ctx.imageSmoothingQuality='high';ctx.drawImage(small,0,0,W,W)}
// ---------- the glow behind the page: the same picture, spread very wide ----------
const WW=20,WH=40,wx=$('wash').getContext('2d'),wimg=wx.createImageData(WW,WH),glow=new Float32Array(WW*WH*3),spread=new Float32Array(WW*WH*16);
for(let y=0,n=0;y<WH;y++)for(let x=0;x<WW;x++)for(let j=0;j<4;j++)for(let i=0;i<4;i++){const a=(x+.5)/WW-(i-1.5)*.36-.5,b=((y+.5)/WH-.27)*2.1-(j-1.5)*.36;spread[n++]=Math.exp(-(a*a+b*b)/.075)*Math.max(0,1-Math.pow(y/WH/.86,3))}
const lin=v=>v<=.04045?v/12.92:Math.pow((v+.055)/1.055,2.4);
function wash(p){const cells=new Float32Array(48);
 for(let i=0;i<256;i++){const c=((i>>6)*4+((i&15)>>2))*3;for(let k=0;k<3;k++)cells[c+k]+=p[i*3+k]/255/16}
 for(let i=0,n=0;i<WW*WH;i++){let r=0,g=0,b=0;for(let c=0;c<48;c+=3,n++){const s=spread[n];r+=cells[c]*s;g+=cells[c+1]*s;b+=cells[c+2]*s}
  const v=[r,g,b].map((x,k)=>glow[i*3+k]+=(x-glow[i*3+k])*.12).map(x=>Math.pow(1-Math.exp(-x*3.2),1/2.2));
  const l=.2126*lin(v[0])+.7152*lin(v[1])+.0722*lin(v[2]),m=l>.08?Math.pow(.08/l,1/2.3):1;   // never too bright to read white text on
  wimg.data[i*4]=12+v[0]*m*243;wimg.data[i*4+1]=12+v[1]*m*243;wimg.data[i*4+2]=18+v[2]*m*237;wimg.data[i*4+3]=255}
 wx.putImageData(wimg,0,0)}
// ---------- live frames ----------
const wait=ms=>new Promise(r=>setTimeout(r,ms));
async function get(u,o={}){const a=new AbortController(),t=setTimeout(()=>a.abort(),4000);try{const r=await fetch(u,{...o,signal:a.signal});if(!r.ok)throw 0;return u.startsWith('/frames')||(u=='/draw'||u=='/photos')&&!o.method?new Uint8Array(await r.arrayBuffer()):u=='/status'?await r.json():await r.text()}finally{clearTimeout(t)}}
// Frames arrive in batches, each stamped with the board's clock. They play a moment late, so WiFi delays don't show.
const SIZE=772;let q=[],lost=0,shown=0,fps=0,sliding=-9999,offset=null,lag=400,drawn=0,gone=false;const mix=new Float32Array(768);
setInterval(()=>{fps=shown;shown=0},1000);
(async()=>{let after=0,empty=0;for(;;){if(document.hidden){q=[];offset=null;await wait(300);continue}
 try{const b=await get('/frames?after='+after),v=new DataView(b.buffer),now=performance.now();lost=0;if(gone){gone=false;toast('')}
  if(b.length>=SIZE){empty=0;const newest=v.getUint32(b.length-SIZE,true);
   for(let o=0;o+SIZE<=b.length;o+=SIZE)q.push({ms:v.getUint32(o,true),p:b.subarray(o+4,o+SIZE)});
   after=newest;const e=now-newest;offset=offset===null||Math.abs(e-offset)>3000?e:Math.min(offset+2,e)}
  else if(after>0&&++empty>8){empty=0;after=0;q=[];offset=null}   // the board restarted, so its clock did too
 }catch(e){if(++lost>2){gone=true;toast('Lost Difuse. Trying again...',true);after=0;q=[];offset=null}await wait(500)}
 await wait(120)}})();
function play(now){requestAnimationFrame(play);if(offset===null||!q.length||now-drawn<28)return;
 const at=now-offset-lag;while(q.length>2&&q[1].ms<=at)q.shift();
 const a=q[0],b=q[1]||a;if(at<a.ms)return;
 if(at>q[q.length-1].ms+60){if(q.length<3)lag=Math.min(1200,lag+15);return}   // ran dry: keep a bit more in hand
 const k=b.ms>a.ms?Math.min(1,(at-a.ms)/(b.ms-a.ms)):0;for(let i=0;i<768;i++)mix[i]=a.p[i]+(b.p[i]-a.p[i])*k;
 if(flooding(last)&&last.flood==0xffffff){const s=white(warm),l=white(warm,LEDS);for(let i=0;i<768;i++)mix[i]*=s[i%3]/l[i%3]}
 if(tab=='now')draw(mix,$('c'));else if(open=='draw'){if(making==2)draw(mix,$('live'));if(making==3)draw(mix,$('lamp'))}else if(open=='panel')draw(mix,$('c2'),$('bare').checked);else if(open=='eyes')draw(mix,$('c4'));else if(open=='clock')draw(mix,$('c5'));else if(tab=='displays'&&last&&last.mode==2&&!last.timerShown&&!last.test)draw(mix,tiles[last.display].firstChild);
 if(shown%3==0)wash(mix);drawn=now;shown++}
requestAnimationFrame(play);
// ---------- drawing ----------
const ART=11,PAINTS=[['White',200,190,170],['Red',255,0,0],['Orange',255,60,0],['Yellow',255,150,0],['Green',0,210,20],['Difuse blue',0,140,255],['Blue',0,20,255],['Violet',110,0,255],['Pink',255,20,110],['Eraser',0,0,0]];
let art=new Uint8Array(768),loaded=false,paint=5,undos=[],pen=null,penAt=null,artDirty=false,sending=false,easelDirty=false;
// The drawing as the board sends it to the LEDs: brightness first, then the power limit
function lit(b,from=art){const p=Float32Array.from(from,v=>v*b*b),a=p.reduce((s,v)=>s+v,0)/255*.016;return a>.7?p.map(v=>v*.7/a):p}
const blank=()=>art.every(v=>!v);
function drawEasel(){easelDirty=false;draw(lit(Math.max(.6,last?last.bright/100:.7)),$('easel'),$('dots16').getAttribute('aria-pressed')=='true')}
function artChanged(){thumbs[ART]=null;if(!easelDirty){easelDirty=true;requestAnimationFrame(drawEasel)}$('undo').disabled=!undos.length;$('wipe').disabled=blank()}
async function loadArt(){artChanged();if(pen!==null||artDirty||sending)return;try{const a=await get('/draw');if(a.length==768&&pen===null&&!artDirty&&!sending){if(a.some((v,i)=>v!=art[i]))undos=[];art=a;loaded=true;artChanged();if(tab=='displays')drawTiles()}}catch(e){setTimeout(()=>loaded||loadArt(),1500)}}
// The whole picture is only 768 bytes, so send all of it, one at a time. A lost one is fixed by the next.
async function sendArt(){artDirty=true;hold();if(last){last={...last,display:ART,cycling:false,mode:2,timerShown:0};show(last,true)}if(sending)return;sending=true;
 while(artDirty){artDirty=false;try{await get('/draw',{method:'POST',body:art.slice()});await wait(60)}catch(e){artDirty=true;await wait(500)}}sending=false}
function dab(x,y){const c=PAINTS[paint],r=$('big').getAttribute('aria-pressed')=='true'?1.2:0,put=(i,j)=>{if(i>=0&&j>=0&&i<N&&j<N)art.set(c.slice(1),(j*N+i)*3)};
 if(!r)return put(Math.floor(x),Math.floor(y));for(let j=0;j<N;j++)for(let i=0;i<N;i++)if(Math.hypot(i+.5-x,j+.5-y)<=r)put(i,j)}
function stroke(e){const b=$('easel').getBoundingClientRect(),x=(e.clientX-b.left)/b.width*N,y=(e.clientY-b.top)/b.height*N,[u,v]=penAt||[x,y],n=Math.max(1,Math.ceil(Math.hypot(x-u,y-v)*4));
 for(let i=1;i<=n;i++)dab(u+(x-u)*i/n,v+(y-v)*i/n);penAt=[x,y]}
const remember=()=>{undos.push(art.slice());if(undos.length>30)undos.shift()};
$('easel').onpointerdown=e=>{if(pen!==null||e.button)return;if(!loaded){toast('Still loading your drawing...');loadArt();return}e.preventDefault();pen=e.pointerId;$('easel').setPointerCapture(pen);remember();penAt=null;stroke(e);artChanged();sendArt()};
$('easel').onpointermove=e=>{if(e.pointerId!==pen)return;const all=e.getCoalescedEvents?e.getCoalescedEvents():[];for(const c of all.length?all:[e])stroke(c);artChanged();sendArt()};
$('easel').onpointerup=$('easel').onpointercancel=e=>{if(e.pointerId===pen)pen=null};
$('undo').onclick=()=>{if(undos.length){art=undos.pop();artChanged();sendArt()}};$('wipe').onclick=()=>{if(!loaded||blank())return;remember();art=new Uint8Array(768);artChanged();sendArt()};
for(const i of['big','dots16'])$(i).onclick=()=>{$(i).setAttribute('aria-pressed',$(i).getAttribute('aria-pressed')!='true');artChanged()};
$('paints').innerHTML=PAINTS.map(([n,...c],i)=>`<button data-i="${i}" aria-label="${n}" aria-pressed="${i==paint}"><i ${n=='Eraser'?'':`style="background:rgb(${c.map(v=>Math.round(255*Math.pow(v/255,1/2.2)))})"`}>${n=='Eraser'?'<svg width="22" height="22" viewBox="0 0 24 24" aria-hidden="true"><path d="M8 20 3.500 15.500 14 5l6 6-9 9zM9 10l6 6M11 20h9"/></svg>':''}</i></button>`).join('');
$('paints').onclick=e=>{const b=e.target.closest('button');if(!b)return;paint=+b.dataset.i;for(const o of $('paints').children)o.setAttribute('aria-pressed',o==b)};
// ---------- photos ----------
// The phone shrinks a photo to 16x16 and sends that, so the photo itself never leaves it.
const ALBUM=19,MOST=6,SAMPLE=new Uint8Array(768);
for(let i=0;i<256;i++){const x=i&15,y=i>>4,sun=Math.hypot(x-11,y-4),hill=Math.min(5+Math.abs(x-5)*1.1,8+Math.abs(x-12)*.9);SAMPLE.set(y>hill?[2,14+y*2,18]:sun<2.3?[120,70,16]:[10+y*5,12+y*2,34],i*3)}
let photos=[],making=0,album=0,at=0,crop=null,photosBusy=false;
const same=(a,b)=>a.length==b.length&&a.every((v,i)=>v==b[i]);
function kind(k){making=k;album=+(k==1);stopCrop();$('drawing').hidden=k!=0;$('photos').hidden=k!=1;$('words').hidden=k!=2;$('light').hidden=k!=3;for(const b of $('kind').children)b.setAttribute('aria-pressed',b.dataset.k==k);drawAlbum();if(last)show(last,true)}
$('kind').onclick=e=>{if(e.target.dataset.k)kind(+e.target.dataset.k)};
function drawAlbum(){thumbs[ALBUM]=null;at=Math.max(0,Math.min(at,photos.length-1));const n=photos.length,p=crop?crop.out:photos[at]||SAMPLE;
 if(album)draw(lit(Math.max(.6,last?last.bright/100:.7),p),$('photo'));$('photo').style.opacity=n||crop?1:.35;$('photo').classList.toggle('moving',!!crop);$('photo').tabIndex=crop?0:-1;
 $('album').hidden=!!crop;$('crop').hidden=!crop;$('unphoto').disabled=!n||photosBusy;$('addPhoto').disabled=n>=MOST||photosBusy;$('roll').hidden=!n;
 $('photoSay').textContent=crop?'Drag to move it. Zoom in on one thing.':!n?'Close-ups work best, like a face, a pet or a logo.':n>=MOST?"That's all six. Remove one to add another.":n>1?'They take turns, 10 seconds each.':'Add more and they take turns.'}
function drawRoll(){$('roll').innerHTML=photos.map((_,i)=>`<button data-i="${i}" aria-label="Photo ${i+1}" aria-pressed="${i==at}"><canvas width="96" height="96"></canvas></button>`).join('');[...$('roll').children].forEach((b,i)=>draw(lit(.7,photos[i]),b.firstChild));drawAlbum()}
async function loadPhotos(){if(photosBusy)return;try{const a=await get('/photos');if(photosBusy||a.length%768)return;const got=[];for(let i=0;i<a.length;i+=768)got.push(a.slice(i,i+768));
  if(got.length!=photos.length||got.some((p,i)=>!same(p,photos[i]))){photos=got;drawRoll();if(tab=='displays')drawTiles()}else if(album)drawAlbum()}catch(e){}}
// Sends the whole album. If that fails, everything goes back to how it was.
async function saveAlbum(next,show_){if(photosBusy)return false;photosBusy=true;hold();drawAlbum();const body=new Uint8Array(next.length*768);next.forEach((p,i)=>body.set(p,i*768));let ok=true;
 try{await get('/photos?show='+show_,{method:'POST',body});photos=next;at=show_;if(last){last={...last,photos:next.length};if(next.length)last={...last,display:ALBUM,cycling:false,mode:2,timerShown:0}}}catch(e){ok=false;toast("That didn't reach Difuse. Try again.")}
 photosBusy=false;if(ok)crop=null;drawRoll();if(last)show(last,true);return ok}
$('roll').onclick=e=>{const b=e.target.closest('button');if(!b||photosBusy)return;at=+b.dataset.i;drawRoll();hold();if(last){last={...last,display:ALBUM,cycling:false,mode:2,timerShown:0};show(last,true)}send('I',at);$('roll').children[at].focus({preventScroll:true})};
$('unphoto').onclick=()=>{if(photos.length)saveAlbum(photos.filter((_,i)=>i!=at),Math.max(0,Math.min(at,photos.length-2)))};
$('addPhoto').onclick=()=>$('file').click();
$('file').onchange=async e=>{const f=e.target.files[0];e.target.value='';if(!f)return;const url=URL.createObjectURL(f),im=new Image();
 try{im.src=url;await im.decode();const w=im.naturalWidth,h=im.naturalHeight,k=Math.min(1,900/Math.min(w,h));if(!w||!h)throw 0;
  const src=make(Math.max(1,Math.round(w*k)),Math.max(1,Math.round(h*k))),c=src.getContext('2d');c.imageSmoothingQuality='high';c.drawImage(im,0,0,src.width,src.height);
  crop={src,x:src.width/2,y:src.height/2,out:SAMPLE};$('zoom').value=1;recrop();if(last)show(last,true)}catch(x){crop=null;drawAlbum();toast("Couldn't open that one. Try another photo.")}finally{URL.revokeObjectURL(url)}};
function stopCrop(){if(crop){crop=null;drawAlbum();if(last)show(last,true)}}
$('cropNo').onclick=()=>{stopCrop();$('addPhoto').focus({preventScroll:true})};$('cropYes').onclick=async()=>{if(crop&&await saveAlbum([...photos,crop.out],photos.length))toast('On Difuse now')};
const cell=make(N*8),cellx=cell.getContext('2d',{willReadFrequently:true});let cropping=false;
function recrop(){if(!cropping){cropping=true;requestAnimationFrame(()=>{cropping=false;if(crop){fill($('zoom'));shrink();drawAlbum()}})}}
function shrink(){const c=crop,side=c.side=Math.min(c.src.width,c.src.height)/$('zoom').value;c.x=Math.max(side/2,Math.min(c.src.width-side/2,c.x));c.y=Math.max(side/2,Math.min(c.src.height-side/2,c.y));
 cellx.fillStyle='#000';cellx.fillRect(0,0,128,128);cellx.imageSmoothingQuality='high';cellx.drawImage(c.src,c.x-side/2,c.y-side/2,side,side,0,0,128,128);const d=cellx.getImageData(0,0,128,128).data,p=new Float32Array(768);
 for(let y=0;y<128;y++)for(let x=0;x<128;x++)for(let k=0;k<3;k++)p[((y>>3)*N+(x>>3))*3+k]+=lin(d[(y*128+x)*4+k]/255)/64;   // average real light, not color codes
 for(let i=0;i<768;i++)p[i]=Math.pow(p[i],1/2.2);
 const gray=i=>.3*p[i*3]+.59*p[i*3+1]+.11*p[i*3+2],g=Array.from({length:256},(_,i)=>gray(i)),o=[...g].sort((a,b)=>a-b),hi=o[249],gain=Math.max(1,Math.min(1.7,.95/Math.max(.05,hi-o[6]))),base=Math.max(0,Math.min(o[6],hi-.95/gain));   // more contrast, with the brightest part kept bright
 const out=new Uint8Array(768),WARM=[1,.95,.85];   // plain LED white looks blue
 for(let i=0;i<256;i++){const x=i&15,y=i>>4;for(let k=0;k<3;k++){let sum=0,n=0;for(let b=-1;b<2;b++)for(let a=-1;a<2;a++)if(x+a>=0&&x+a<N&&y+b>=0&&y+b<N){sum+=p[((y+b)*N+x+a)*3+k];n++}
   const v=p[i*3+k],crisp=v+.7*(v-sum/n),rich=g[i]+(crisp-g[i])*1.25,f=Math.max(0,Math.min(1,(rich-base)*gain));   // crisper, because the diffuser blurs it again
   out[i*3+k]=Math.round(255*Math.pow(f,2.2)*WARM[k])}}c.out=out}
$('zoom').oninput=recrop;let grab=null;
$('photo').onpointerdown=e=>{if(!crop||grab||e.button)return;e.preventDefault();grab={id:e.pointerId,x:e.clientX,y:e.clientY};$('photo').setPointerCapture(e.pointerId)};
$('photo').onpointermove=e=>{if(!crop||!grab||e.pointerId!=grab.id)return;const w=$('photo').clientWidth;crop.x-=(e.clientX-grab.x)/w*crop.side;crop.y-=(e.clientY-grab.y)/w*crop.side;grab.x=e.clientX;grab.y=e.clientY;recrop()};
$('photo').onpointerup=$('photo').onpointercancel=e=>{if(grab&&e.pointerId==grab.id)grab=null};
$('photo').onkeydown=e=>{const d={ArrowLeft:[-1,0],ArrowRight:[1,0],ArrowUp:[0,-1],ArrowDown:[0,1]}[e.key];if(crop&&d){e.preventDefault();crop.x+=d[0]*crop.side/16;crop.y+=d[1]*crop.side/16;recrop()}};
// ---------- text ----------
const WORDS=20,HI=new Uint8Array(768);[0x7f,8,8,8,0x7f,0,0x7d,0,0x5f].forEach((c,x)=>{for(let y=0;y<7;y++)if(c>>y&1)HI.set([0,110,200],((y+4)*N+x+3)*3)});
const INKS=PAINTS.slice(0,9).map(([n,...c])=>[n,c,c.map(v=>v.toString(16).padStart(2,'0')).join('')]);let ink=5,typed=false,saying=false;
$('inks').innerHTML=INKS.map(([n,c],i)=>`<button type="button" data-i="${i}" aria-label="${n}" aria-pressed="${i==ink}"><i style="background:rgb(${c.map(v=>Math.round(255*Math.pow(v/255,1/2.2)))})"></i></button>`).join('');
function drawInks(){[...$('inks').children].forEach((b,i)=>b.setAttribute('aria-pressed',i==ink))}
// Difuse knows plain letters. Curly quotes and accents become the nearest plain ones, and emoji are left out.
const swap=s=>s.replace(/[\u2018\u2019]/g,"'").replace(/[\u201c\u201d]/g,'"').replace(/[\u2013\u2014]/g,'-').replace(/\u2026/g,'...').replace(/\u00a0/g,' ').normalize('NFD').replace(/[\u0300-\u036f]/g,'');
const plain=s=>swap(s).replace(/[^ -~]/g,'').replace(/ +/g,' ').trim().slice(0,60);
function showText(s){if(!typed&&!saying&&!held()&&document.activeElement!==$('message')){$('message').value=s.text||'';const i=INKS.findIndex(k=>k[2]==s.textColor);if(i>=0&&i!=ink){ink=i;drawInks()}}
 $('sayIt').textContent=!$('message').value.trim()&&s.text?'Clear':'Show it'}
async function sayText(){const raw=$('message').value.trim(),words=plain(raw);if(raw&&!words){$('textSay').textContent="Difuse can't show those. Use letters, numbers and punctuation.";return}
 if(saying||!words&&!(last&&last.text))return;saying=true;hold();
 try{await get('/text?c='+INKS[ink][2],{method:'POST',body:words});typed=false;$('message').value=words;$('textSay').textContent=/[^ -~]/.test(swap(raw))?'Emoji and special symbols were left out.':'';
  if(last){last={...last,text:words,textColor:INKS[ink][2]};if(words)last={...last,display:WORDS,cycling:false,mode:2,timerShown:0};saying=false;show(last,true)}}catch(e){toast("That didn't reach Difuse. Try again.")}saying=false}
$('say_').onsubmit=e=>{e.preventDefault();$('message').blur();sayText()};
$('message').oninput=()=>{typed=true;$('textSay').textContent='';if(last)showText(last)};
$('inks').onclick=e=>{const b=e.target.closest('button');if(!b)return;ink=+b.dataset.i;drawInks();if(last&&last.text&&last.display==WORDS&&!typed)sayText();else typed=true};
// ---------- the floodlight ----------
const LIGHT=27,BEAMS=[['White',255,255,255],...PAINTS.slice(1,9)].map(([n,...c])=>[n,c,c[0]<<16|c[1]<<8|c[2]]);let beam=0xffffff,warm=50,before=null,warmAt=0;
const LEDS=[[.86,1,.68],[1,.7,.18],[1,.38,.02]],SCREEN=[[1,1,1],[1,.62,.27],[1,.36,.04]];   // the mix the LEDs need, and how it looks on a phone
const white=(w,W=SCREEN)=>{const a=Math.min(1.999,w/50),i=a|0;return[0,1,2].map(k=>W[i][k]*(1-a+i)+W[i+1][k]*(a-i))};
function beamPicture(){let c=beam==0xffffff?white(warm):[beam>>16,beam>>8&255,beam&255];const p=new Uint8Array(768),k=.7/.016/256*255/(c[0]+c[1]+c[2]);for(let i=0;i<768;i++)p[i]=c[i%3]*k;return p}
$('beams').innerHTML=BEAMS.map(([n,c,v])=>`<button type="button" data-v="${v}" aria-label="${n}"><i style="background:rgb(${c.map(v=>Math.round(255*Math.pow(v/255,1/2.2)))})"></i></button>`).join('');
const flooding=s=>s&&s.mode==2&&s.display==LIGHT&&!s.timerShown&&!s.test&&!(s.game>0);
function drawLight(s){if(!held()&&(beam!=s.flood||warm!=s.warmth)){beam=s.flood;warm=s.warmth;thumbs[LIGHT]=null}
 for(const b of $('beams').children)b.setAttribute('aria-pressed',b.dataset.v==beam);$('warmBox').hidden=beam!=0xffffff;write('warm',warm);$('warmNow').textContent=warm<25?'Cool':warm<65?'Soft':warm<90?'Warm':'Candle';$('lightOn').textContent=flooding(s)?'Turn off':'Turn on'}
function shine(v){hold();if(!last)return;if(!flooding(last))before=last.mode==2?[last.display,last.cycling]:null;beam=v;thumbs[LIGHT]=null;last={...last,flood:v,display:LIGHT,cycling:false,mode:2,timerShown:0,game:0};show(last,true);send('f',v)}
$('beams').onclick=e=>{const b=e.target.closest('button');if(b)shine(+b.dataset.v)};
$('lightOn').onclick=()=>{if(!flooding(last))return shine(beam);const[d,c]=before&&before[0]!=LIGHT?before:[0,true];pick(d,c)};
$('warm').oninput=()=>{hold();warm=+$('warm').value;thumbs[LIGHT]=null;if(last){last={...last,warmth:warm};drawLight(last)}if(performance.now()-warmAt>150){warmAt=performance.now();send('w',warm)}};$('warm').onchange=()=>{hold();send('w',warm)};
// ---------- displays ----------
const pics=Uint8Array.from(atob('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AAsTAAQGAAECAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAEBAAMFAAYLAAoSAAoSAAYMAAMFAAEBAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABAAECAAIDAAIDAAECAAEBAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAATwoBUgwBUhUCUhUCUhUCUhUCUhMCUgoBOAcEBgAJBQAJBQAJBQAJBQAJBQAJBQAJQggDUgsBUhQCUhYCUhYCUhYCUhICUgoBMQYEBQAJBQAJBQAJBQAJBQAJBQAJBQAJJQQGUgoBUg0BUhUCUhgDUhcCUgwBUgoBIAMGBQAJBQAJBQAJBQAJBQAJBQAJBQAJCwAIQAgDUgoBUgwBUg0BUgwBUgoBQQgDDwEIBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJEgEHPAcDUgoBUgoBUgoBQggDGwIHBgAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJDAAIHQMGKAQFIwQGFAIHCAAIBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBwAIBwAIBgAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJBQAJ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SgYAMwAAHQAAEQAAQQEASgYAWRIAbyQAdiwBeDACeDQDeDQDeDQDeDQDbiMAaiAAXxcATAcAQgEAOwAARwMATwoAXhYAeDECeDQDeDQDeDQDeDQDeDQDeDQDeDMDayAAVxEATQkARgMAQQEAAAMNAAILAAILAAILAAILAAILAAILAAILAAILAAILAAILAAQNAAUPAAQNAAMMAAcSAAMMAAILAAILAAILAAILAAILAAILAAILAAILAAILAAILAAMMAAUPAAUOAAMMAAUQAAILAAILAAILAAILAAILAAILAAILAAILAAILAAILAAILAAMMAAUOAAUPAAMMAAUPAAILAAILAAILAAILAAILAAILAAILAAILAAILAAILAAILAAMMAAQOAAUPAAMMAAQOAAMLAAILAAILAAMMAAQOAAYQAAcSAAYRAAQOAAMMAAILAAMMAAUPAAUPAAMMAAUPAAMMAAILAAQOAAsXARYnAh81AiM6AiE3ARgrAA0bAAUPAAMNAAUPAAQOAAMMAAYRAAQNAAUPABEhAyU+BC5LAytGAydBAylEBC5KAylDARYoAAgUAAUQAAMNAAMMAAgTAAYRABEgAylEAypFARgrAA0aAAkWAAsYARQlAydABC5LARgrAAcSAAMMAAQOAAoXAAsYAyU9BC1JARMkAAYRAAYRAAcTAAcRAAYRABAeAypEBCtGAA0bAAQNAAcTAAsYABEhBC9NAiA2AAkVAAkVABAgARMjARIiAAwZAAgUARgqBC9MARcqAAgTAAsXAAgUARcpBC9MARQlAAgTABAgARQlAA4cARIiARIiAAgTAA0bBCxHAiI5AA0bAAoWAAQOARwwBC9MABEgAAYRABAfABAfAAYRAA0bABEhAAcTAAwaBC5KAylDAA4bAAUPAAMMAh0yBTVUARksAAcTAA0aARMjABAfARMjABAfAAoWARYnBjVVAiM6AAgTAAMMAAILARIiBTJQBCtHABEhAA0bARIiARUmARQkAA8eAA8eAiM6BTJQARQlAAQNAAILAAILAAcRAh0yBTJQAiE4ABAgAA0aAAwaAAwZAA0bARktBC5KAiM6AAkVAAMMAAILAAILAAMMAAoXAiE4BC9MAyQ9ARgrARQkARYoAiE3BC1KAyY/AA4dAAMNAAILAAILAAILAAAAAAAAAAAAAAAAAAAAAAABAAEBAAECAAECAAEBAAABAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABAAECAAIEAAMFAAMHAAMHAAMFAAIEAAECAAABAAAAAAAAAAAAAAAAAAAAAAABAAEDAAMHAAcNAAsUAA0YAA0YAAsUAAcNAAMHAAEDAAABAAAAAAAAAAAAAAABAAEDAAQIAAsUABMjABktABsyABsyABktABMjAAsUAAQIAAEDAAABAAAAAAAAAAECAAMHAAsUABYoAB01AB84ACA5ACA5AB84AB01ABYoAAsUAAMHAAECAAAAAAABAAIEAAcNABMjAB01ACA5AyVBBitKBitKAyVBACA5AB01ABMjAAcNAAIEAAABAAEBAAMFAAsUABktAB84AyVBDDZYF0dvF0dvDDZYAyVBAB84ABktAAsUAAMFAAEBAAECAAMHAA0YABsyACA5BitKF0dvLmWSLmWSF0dvBitKACA5ABsyAA0YAAMHAAECAAECAAMHAA0YABsyACA5BitKF0dvLmWSLmWSF0dvBitKACA5ABsyAA0YAAMHAAECAAEBAAMFAAsUABktAB84AyVBDDZYF0dvF0dvDDZYAyVBAB84ABktAAsUAAMFAAEBAAABAAIEAAcNABMjAB01ACA5AyVBBitKBitKAyVBACA5AB01ABMjAAcNAAIEAAABAAAAAAECAAMHAAsUABYoAB01AB84ACA5ACA5AB84AB01ABYoAAsUAAMHAAECAAAAAAAAAAABAAEDAAQIAAsUABMjABktABsyABsyABktABMjAAsUAAQIAAEDAAABAAAAAAAAAAAAAAABAAEDAAMHAAcNAAsUAA0YAA0YAAsUAAcNAAMHAAEDAAABAAAAAAAAAAAAAAAAAAAAAAABAAECAAIEAAMFAAMHAAMHAAMFAAIEAAECAAABAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABAAEBAAECAAECAAEBAAABAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAMHAAYLAAYMAAUKAAMGAAECAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAECAAgQAAsVAAkSAAgPAAYMAAQJAAMGAAEDAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAYLAAoTAAQJAAIEAAEDAAIDAAIEAAECAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAMGAAkSAAkSAAMGAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAMGAhMjCRorCRorAhMjAAMGAAAAAAAAAAAAAAECAAAAAAAAAAECAAEDAAABAAAAAAkSCRorDR4uDR4uCRorAAkSAAAAAAIDAAgQAAcNAAAAAAAAAAIEAAMGAAEBAAAAAAkSCRorDR4uDR4uCRorAAkSAAAAAAIFAAsVAAgRAAAAAAAAAAMFAAQJAAIEAAAAAAMGAhMjCRorCRorAhMjAAMGAAAAAAQIAAkSAAYMAAAAAAAAAAIEAAYMAAYLAAAAAAAAAAMGAAkSAAkSAAMGAAAAAAAAAAYMAAgPAAMFAAAAAAAAAAAAAAYLAAgQAAYMAAAAAAAAAAAAAAAAAAAAAAAAAAMGAAYLAAUKAAAAAAAAAAAAAAAAAAIDAAkRAAoUAAoTAAECAAAAAAAAAAAAAAIDAAMHAAQIAAECAAAAAAAAAAAAAAAAAAAAAAIEAAkRAAgPAAAAAAAAAAAAAAAAAAEDAAIEAAEBAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAIDAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAQkhAQkhAQkhAQkhAQkhAQkhAQkhAQkhAgkhAgohAgohAgohAgohAgohAgohAgkhAQogAQogAQogAQogAQogAQogAQogAgogAgogAwsgBAsgBAwgBAwgBAsgAwsgAgogAQofAQofAQofAQofAQofAQofAgsfAwsfBAwfBg0fBw4fCQ8fCA8fBw4fBQ0fBAwfAQseAQseAQseAQseAQseAgseAgweBAweBg4eChAdDhMdERUdERQdDhIdCRAdBg4eAQscAQscAQscAQscAQscAgwcAw0cBQ4cChAcERUcHRwbJiEaJSEaGxobEBQcCRAcAQwbAQwbAQwbAQwbAQwbAg0bBA0bBw8bDRMbGxsaNCoXSjcVSDUVLycYGBkaDBIbAQwaAQwaAQwaAQ0aAg0aAg0aBA4aCBAaDxUaIiAYRTQVUEcSUEUSPzAWHh0ZDhQaAQ0ZAQ0ZAQ0ZAQ0ZAQ0ZAg4ZBA8ZBxEZDxUZHx8YPjAVUEETUD8TOS0WHB0YDRQZAQ4YAQ4YAQ4YAQ4YAQ4YAg4YAw8YBhEYCxQYFhoXJyMWNywVNSsVJCIWFBgXChMYAQ4XAQ4XAQ4XAQ4XAQ4XAg8XAw8XBRAXCBIXDRUWFBkWGhwWGRwWExgWDBUWBxIXAQ8VAQ8VAQ8VAQ8VAQ8VAQ8VAg8VAxAVBREVBxIVChQVDBUVDBUVChQVBxIVBREVAQ8UAQ8UAQ8UAQ8UAQ8UAQ8UAhAUAhAUAxAUBBEUBRIUBhIUBhIUBRIUBBEUAxAUAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAQQAAQUAAgUAAgUAAQUAAQQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAQAAAAAAAABAAABAAABAQEBAQEBAQECAgECBgYHAgECAQEBAQEBAAABAAABAAAAAAAAAAABAwMEAQEBAQEBAgECAgIDAwIDAwMDAwMEAwIDAgIDAgECAQEBAQABAAABAAAAAAABAQEBAQECAgICAwMDFRIOIR0WKCIaKCMaIh0WBgYFAwMDAgICAQECBAMFAAABAAABAQEBAgICCAcHIBsVJSAYJSAYJyEZJyEZJyEZKCIaFBEOAwMDAgICAQECAAABAQEBAgECAwMDIBsVIh0WHhoUHxsUIh0WIRwVIBsUJB8XKCMaDw0KAwMDAgECAQEBAQEBAgIDFRIOJiAYHxsUGhYRGxcSHxsUHRkTGxcSIRwVJyIZJSAYAwIDAgIDAQEBAQECAwIDIR0WJSAYHxsUGxgSHRkTIh0WIR0VHxsUHxoUIx4WKCIaCwkIAwIDAQECAQECAwMDJyEZJB8XHxsUHxoUIh0WJiEYJyEZIx4XHBgSHhoTJiEZEQ8MAwMDAQECAQECAwMDJiEYIR0WHRkTHxsUJSAYKCIaKSMaJyEZIR0WIh4WKCIZEQ8MAwMDAQECAQECAwIDIBwVIx4WHxsUIh0WJiEZKSMaKSQaKSMaKCIaKCIaKSMaCwkIAwIDAQECAQEBAgIDFRIOJyEZJSAYJiEYKCMaKSQbKiQbKiQbKSQbKSQbJSAYAwIDAgIDAQEBAQEBAgECAwMDIh0WKSMaKSMaKSMaKyUcMisgLSYcKiQbKiQbDw0KAwMDAgECAQEBAAABAQEBAgICCQcHIh0WKSQbKiQbKyUbMCkfLCYcKiQbFBIOAwMDAgICAQEBAAABAAABAQABAQECAgICAwMDFRIPIh0WKSMaKSMaIh0WBgYFAwMDAgICBAQFAwMEAAABAAAAAAABBAQFAQECAgECAgIDAwIDAwMDAwMDAwIDAgIDAgECAQEBAwMEAwMEAAAAAAAAAAAAAAABAAABAQEBAQEBAQECAQECAQECAQECAQEBAQEBAAABAAABAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAALgkAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAKQgAIgYAIQYAGgQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAGAMAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAACwEAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAACgEAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAACgEAAQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAALwkAAAAAAAAACwEAEQIAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAFQMADAEAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAPA4AHwUALAkAAAAAAAAAEwMANgwAAAAAAAAAAAAAAAAAAAAAAAAAIQYAAAAAAAAAAAAAAAAAMQoAAAAAAAAAJAYAAAAAAAAAQQ8BWRkBAAAAAAAAFwMAGgQAAAAAAAAAVxgBQQ8BAAAAAAAAAAAAAAAAIAUANQsAQQ8BXxsCayEDCAEAEgIALAgAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAVRcBVxgBYRwCZx8CVhgBIQYABAAAYBwCAAAAAAAAAAAAAAAAAAAAaB8CAAAAmDcHVxgBfioEAAAAUhYBJAYABQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAdSUDAAAAAAAALgkAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABAAAAAAAAAAAfioEAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABAAAAAAAAAAAAAAAAAAAq0IKAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAwYIBydCAAAAAAAAAAAAAwYIAAAAAQEBAQEBBydCByhCAAAAAAAAAAAAAAAABEZ9BydCBydCBEd9AQEBAwYIAQEBAQEBAAAAAQEBBydCByhCBEZ9AAAAAAAAAAAABydCByhCAwYIAFumAAAAAAAAAQEBAQEBBEd/BydCByhCBydCAAAAAQEBAQEBAwYIAFumAFumAwYIAFumBEZ9AAAAAwYIBydCAwYIBydCByhCAAAAAAAAAAAAAQEBAQEBAAAAAAAABEd/BydCAAAAAAAAAAAAByhCBEZ9BEd9AFumAwYIAFumAQEBAQEBAQEBAQEBAQEBAQEBAwYIAAAAAAAAAAAAAAAAAAAAAAAAAAAAAFumAFumAAAAAAAAAQEBAAAAAQEBAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAwYIAwYIAAAAAAAAAAAAAAAAAQEBAQEBAAAAAQEBAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAFumAFumAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAFumAFumAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAQEBAQEBAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAFumAFumAAAAAAAAAAAAAAAAAAAAAFumBEZ9AAAAAAAAAAAAAAAAAAAAAAAABEZ9ByhCByhCAQEBAAAAAAAAAAAAAwYIAFumByhCBEZ9AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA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BwoCKDQHJC8GCg0DGB8EEhgEBAUCCw8DDhIDAwQBAAABAAABAgMBAQEBAAABAAABAQEBAwQBAgMBAQEBAgIBAQIBBAYCHigFJTAGBwoCAAABAAABAAABAAABAAABAAABAAABAAABAAABAAABAAABAAABAgMBDRIDEBUDAwQCAAEBAAABAAEBAAEBAAEBAAEBAAEBAAEBAAEBAAEBAAEBAAEBAAEBAQICAQICAAEBAAEBAAEBAQMCBQcCAwUCAAECAAECAAECAAICAwUCBQgCAQMCAAECAAECAAECAAECAAECAAECCAwDHCYGEBcEAgQCAAICAAICAQMCDhQEFh8FBgkDAAICAAECAAECAAECAAECAAECCAwDHCcGEBcEAgQCAAICAAICAQMCCQ4DDxYEBAcCAAICAAICAAICAAICAAICAAICAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAYBAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAASsHAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAoAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAASoDAjACASsDAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAASsEAjACAjACAjADAjADAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAjADAjACAjACAjACAjACAjADAjADAAAAAAAAAAAAAAAAAAAAAAAAEjACGTACEzACDDACBDACAjACAjACAjACAjADAjACAjAFAAAAAAAAAAAAAAAAIDACIzACIDACEjACCTACBzACCjACBjACAjACAjACAjACAjAEAjADAAAAAAAAGjACIDACJzACHjACGjACGTACDjACCzACCjACBjACBTACAjACAjACAjACAAAAFjACHjACKzACMCkCMC8CHjACJTACEDACFjACDDACBTACBTACAjACAjACAjACITACITACMC8CKTACMC8CMCECMCUCJzACHjACEzACCzACCDACBTACAzACBDACAzACJTACMC8CKzACLTACMCMCMCcCMBUCMBACMAsCMBACGTACDzACCjACBDACBDACAjAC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'),c=>c.charCodeAt(0)),thumbs=[];   // a real frame of each display
function thumb(d){if(!thumbs[d]){thumbs[d]=make(200);draw(d==ART?lit(.7):d==ALBUM?photos.length?lit(.7,photos[0]):SAMPLE:d==WORDS?HI:d==LIGHT?beamPicture():pics.subarray((d>WORDS?d-2:d)*768,(d>WORDS?d-1:d+1)*768),thumbs[d])}return thumbs[d]}
const GROUPS=[['Characters',21,26],['Little worlds',23,24,25,13],['Time and sky',0,9,10],['Space',14,15,22],['Calm',2,3,6,18],['Fire and light',5,12,16,17],['Tech',4,1,8,7],['Yours',11,19,20,27]],ORDER=GROUPS.flatMap(g=>g.slice(1));
$('tiles').innerHTML=GROUPS.map(([g,...ds])=>`<h2>${g}</h2>`+ds.map(d=>`<button class="tile" data-d="${d}" aria-pressed="false"><canvas width="200" height="200"></canvas><span><b>${NAMES[d]}</b><small></small></span></button>`).join('')).join('');
const tiles=[];for(const t of $('tiles').querySelectorAll('.tile'))tiles[t.dataset.d]=t;
function drawTiles(){tiles.forEach((t,d)=>t.firstChild.getContext('2d').drawImage(thumb(d),0,0))}
let last=null,steps=[],cycle='',busy=Promise.resolve();
const send=(c,v)=>busy=busy.then(()=>get(`/do?c=${c}&v=${v}`,{method:'POST'})).then(()=>setTimeout(status,600)).catch(()=>{});
const hold=()=>sliding=performance.now(),held=()=>performance.now()-sliding<1500;
function pick(d,cycling){hold();if(last){last={...last,display:d,cycling,mode:2,timerShown:0};show(last)}send('d',d);if(cycling)send('a',0)}
$('tiles').onclick=e=>{const t=e.target.closest('.tile');if(!t)return;const d=+t.dataset.d;if(d==LIGHT){if(!flooding(last))shine(beam);openDraw(3)}else if(d==ALBUM&&!photos.length||d==WORDS&&last&&!last.text){openDraw(d==ALBUM?1:2)}else{pick(d,false);go('now')}};
$('cycling').onclick=$('cycling2').onclick=()=>{if(last)last.cycling?pick(last.display,false):pick(last.display,true)};
$('next').onclick=()=>{if(!last)return;const on=steps.filter(s=>s[1]).map(s=>s[0]),i=on.indexOf(last.display);if(last.cycling&&on.length)return pick(on[(i+1)%on.length],true);let d=last.display;do d=ORDER[(ORDER.indexOf(d)+1)%ORDER.length];while(d==LIGHT||d==ART&&blank()||d==ALBUM&&!photos.length||d==WORDS&&!last.text);pick(d,false)};
$('panel').onclick=()=>send('p',0);
// ---------- brightness and color ----------
const fill=i=>i.style.setProperty('--at',(i.value-i.min)/(i.max-i.min)*100+'%');
let sentAt=0;function slide(id,c,label){const i=$(id);i.oninput=()=>{hold();fill(i);if(label)$(label).textContent=i.value+'%';if(c!='W'&&performance.now()-sentAt>150){sentAt=performance.now();send(c,i.value)}};i.onchange=()=>{hold();send(c,i.value)}}
slide('bright','b','brightNow');slide('nb','W','nbNow');slide('hue','k');
const COLORS=[['Difuse blue','#37a5f0',207],['Green','#3fd07c',145],['Gold','#ffc23d',42],['Red','#ff4d3d',5],['Violet','#a06bff',260],['White','#f4f1ea',-1]];
$('dots').innerHTML=COLORS.map(([n,x],i)=>`<button data-i="${i}" aria-label="${n}" aria-pressed="false"><i style="background:${x}"></i></button>`).join('');
function color(h){hold();if(last){last.sat=h<0?0:100;if(h>=0)last.hue=h;show(last,true)}h<0?send('s',0):send('k',h)}
$('dots').onclick=e=>{const b=e.target.closest('button');if(b)color(COLORS[b.dataset.i][2])};$('blue').onclick=()=>color(207);
// ---------- eyes ----------
const EYES=21,KINDS=['Robot','Round','Cat','Cyclops','Angry','Sleepy'];
$('kinds').innerHTML=KINDS.map((n,i)=>`<button class="flip" data-i="${i}" aria-pressed="false">${n}</button>`).join('');
$('kinds').onclick=e=>{const i=e.target.dataset.i;if(!i)return;if(last)last.eyes=+i;send('C',i);pick(EYES,false)};   // shows them right away
$('buddy').onchange=e=>{hold();send('B',+e.target.checked)};
const FEEL=[['❤️','Love',3],['🤩','Starstruck',4],['😂','Laughing',5],['😢','Crying',6],['😡','Mad',7],['😵‍💫','Dizzy',8],['😱','Shocked',9],['😉','Wink',10],['😴','Asleep',11],['😎','Cool',12]];
$('feelings').innerHTML=FEEL.map(([e,n,v])=>`<button data-v="${v}" aria-label="${n}">${e}</button>`).join('');
const act=v=>{if(last&&last.mode!=2)return toast('Difuse is asleep. Tap the picture to wake it.');send('E',v)};
$('feelings').onclick=e=>{const v=e.target.dataset.v;if(v)act(v)};$('boo').onclick=()=>act(13);
const PEEKS=['The eyes stay out of other displays.','About every 15 minutes','About every 5 minutes','About every minute and a half'];
$('peek').onchange=e=>{hold();const v=+e.target.value;$('peekSay').textContent=PEEKS[v];if(last)last.peek=v;send('J',v)};
$('faces').onclick=e=>{const i=e.target.dataset.i;if(!i)return;if(last)last.digital=+i;send('D',i);pick(0,false)};
$('feel').onchange=e=>{hold();const v=+e.target.value;if(last)last.touch=v;$('feelNow').hidden=!v;send('Y',v)};
let watching=false;async function watchTouch(){if(watching)return;watching=true;while(open=='touch'){if(!document.hidden)try{const s=await get('/status');$('feelNow').hidden=!s.touch;const on=s.touching>=100,b=$('feelBar').firstChild;b.style.width=Math.min(100,s.touching/2)+'%';b.className=on?'on':'';$('feelSay').textContent=on?'Touched':'Not touched';$('feelNum').textContent=s.touching+'%'}catch(e){}await wait(150)}watching=false}
let reactIn=0;function react(won,after){clearTimeout(reactIn);reactIn=setTimeout(()=>boardOn&&send('E',won?1:2),after)}
$('follow').onchange=e=>{hold();send('F',+e.target.checked)};
// ---------- focus timer ----------
let minutes=25;const two=n=>String(n).padStart(2,'0'),left=s=>s>=3600?(s/3600|0)+':'+two(s%3600/60|0)+':'+two(s%60):(s/60|0)+':'+two(s%60);
$('keys').innerHTML=[5,15,25,45,90].map(n=>`<button data-n="${n}" aria-label="${n} minutes">${n}</button>`).join('');
function drawFocus(){const s=last&&last.timer>0?last.timer:0,m=s?s/60:minutes;$('arc').style.strokeDasharray=`${Math.min(100,m/.9)} 100`;
 $('mins').textContent=s?left(s):minutes;$('mins').className=s?'long':'';$('unit').textContent=s?'left':'minutes';
 $('start').textContent=s?'Stop':'Start';$('keys').style.visibility=s?'hidden':'';$('dial').setAttribute('aria-valuenow',Math.round(m));$('dial').setAttribute('aria-disabled',!!s);$('dial').setAttribute('aria-valuetext',s?left(s)+' left':minutes+' minutes');
 for(const b of $('keys').children){const on=b.dataset.n==minutes;b.classList.toggle('white',on);b.setAttribute('aria-pressed',on)}}
$('keys').onclick=e=>{const n=e.target.dataset.n;if(n){minutes=+n;drawFocus()}};
const setMinutes=n=>{if(last&&last.timer>0)return;minutes=Math.max(5,Math.min(90,n));drawFocus()};
function turn(e,start){const b=$('dial').getBoundingClientRect(),x=e.clientX-b.left-b.width/2,y=e.clientY-b.top-b.height/2;if(start&&Math.hypot(x,y)<b.width*.3)return false;
 let n=Math.round((Math.atan2(x,-y)/2/Math.PI+1)%1*18)*5;if(!start&&Math.abs(n-minutes)>45)n=minutes>45?90:5;setMinutes(n||(start?90:5));return true}
let turning=false;$('dial').onpointerdown=e=>{turning=turn(e,true);if(turning)$('dial').setPointerCapture(e.pointerId)};$('dial').onpointermove=e=>turning&&turn(e);$('dial').onpointerup=$('dial').onpointercancel=()=>turning=false;
$('dial').onkeydown=e=>{const d={ArrowUp:5,ArrowRight:5,ArrowDown:-5,ArrowLeft:-5}[e.key];if(d){e.preventDefault();setMinutes(minutes+d)}};
$('start').onclick=()=>{const on=last&&last.timer>0;if(last){last.timer=on?0:minutes*60;drawFocus()}hold();send('S',on?0:minutes)};drawFocus();
// ---------- color memory ----------
// The board runs the game. The page only asks how it's going, and passes on the taps.
const pads=[...$('pads').children];let game={state:0,round:0,got:0,best:0},tapped=0,playing=false;
function drawGame(){const g=game,mine=g.state==3,go=playing&&g.state>0&&g.state<5;$('pads').className=mine?'on':'';
 $('best').textContent=g.best?'Best: '+g.best:'';$('gameGo').textContent=go?'Stop':g.state==5?'Play again':'Start';
 const s=!playing||!g.state?'Watch Difuse, then repeat the pattern.':g.state==1?'Get ready':g.state==2?'Watch':mine?`Your turn, ${tapped} of ${g.round}`:g.state==4?`Round ${g.round} done`:g.round>1?`Game over. You finished ${g.round-1} ${g.round==2?'round':'rounds'}.`:'Game over. Try again!';
 if($('gameSay').textContent!=s)$('gameSay').textContent=s}
async function watchGame(){if(playing)return;playing=true;while(playing&&open=='game'){if(!document.hidden)try{const was=game.state+'.'+game.round;game=JSON.parse(await get('/game'));if(game.state+'.'+game.round!=was)tapped=0;drawGame()}catch(e){}await wait(120)}}
function stopGame(){if(playing&&game.state)send('G',0);playing=false;game.state=0;drawGame()}
// ---------- games that run here on the phone ----------
// Each one draws its own 16x16 picture. It shows here right away, and the board shows the same thing.
const PLAY={beat:()=>openBeat(),flood:()=>newFlood(),match:()=>newMatch(),lights:()=>newLights()};
let board=new Uint8Array(768),boardDirty=false,boardSending=false,boardOn=false;
const spot16=(p,x,y,c)=>p.set(c,(y*N+x)*3),keep=(k,v)=>{try{if(v===undefined)return+localStorage.getItem(k)||0;localStorage.setItem(k,v)}catch(e){return 0}};
async function showBoard(p){board=p;boardOn=true;boardDirty=true;if(boardSending)return;boardSending=true;
 while(boardDirty&&boardOn){boardDirty=false;try{await get('/play',{method:'POST',body:board.slice()});await wait(50)}catch(e){boardDirty=true;await wait(500)}}
 boardSending=false;if(!boardOn)send('G',0)}
function quitBoard(){stopBeat();clearTimeout(party);clearTimeout(reactIn);if(boardOn){boardOn=false;if(!boardSending)send('G',0)}}
setInterval(()=>{if(boardOn&&!document.hidden)get('/do?c=K&v=1',{method:'POST'}).catch(()=>{})},8000);
document.addEventListener('visibilitychange',()=>{if(!document.hidden&&boardOn)showBoard(board)});
let party=0;function cheer(p){let k=0;clearTimeout(party);const ring=()=>{if(!boardOn)return;const q=p.slice();if(k<9){for(let i=0;i<256;i++){const d=Math.hypot(i%N-7.5,(i>>4)-7.5),v=Math.max(0,1-Math.abs(d-k*1.4)/1.6)*200;for(let c=0;c<3;c++)q[i*3+c]=Math.max(q[i*3+c],v)}k++;party=setTimeout(ring,90)}showBoard(q)};ring()}   // a ring of light sweeps out
const any=n=>Math.floor(Math.random()*n);
// Flood: 8x8 tiles, 2x2 LEDs each
const FLOOD=[['Red',[235,8,8]],['Amber',[255,120,0]],['Green',[0,190,25]],['Blue',[0,60,255]],['Pink',[225,0,150]]],T=8;
let tilesNow=[],moves=0,parMoves=0;
function floodTo(g,to){const from=g[0],out=g.slice(),stack=[0],own=new Uint8Array(T*T);own[0]=1;let size=0;   // everything joined to the top left turns this color
 while(stack.length){const i=stack.pop(),x=i%T,y=i/T|0;size++;out[i]=to;for(const j of[x?i-1:-1,x<T-1?i+1:-1,y?i-T:-1,y<T-1?i+T:-1])if(j>=0&&!own[j]&&(g[j]==from||g[j]==to)&&(g[i]==from||g[j]==to)){own[j]=1;stack.push(j)}}return[out,size]}
// A good player's score: try every color, keep the 60 most promising boards, repeat
function solveFlood(g){let set=[[g,0,[]]];for(let n=1;n<40;n++){const next=new Map();for(const[b,,path]of set)for(let c=0;c<5;c++)if(c!=b[0]){const[o]=floodTo(b,c),size=floodTo(o,c)[1],left=new Set(o).size;if(size==T*T)return[...path,c];const key=o.join('');if(!next.has(key))next.set(key,[o,size-left*2,[...path,c]])}set=[...next.values()].sort((a,b)=>b[1]-a[1]).slice(0,60)}return[]}
const floodPicture=g=>{const p=new Uint8Array(768);for(let i=0;i<256;i++)p.set(FLOOD[g[(i>>5)*T+((i&15)>>1)]][1],i*3);return p};
function newFlood(){clearTimeout(reactIn);do tilesNow=Array.from({length:T*T},()=>any(5));while(new Set(tilesNow).size<5);moves=0;parMoves=solveFlood(tilesNow).length;drawFlood();showBoard(floodPicture(tilesNow))}
function drawFlood(){const done=tilesNow.every(c=>c==tilesNow[0]);$('floodPar').textContent=`Par ${parMoves}`;[...$('floodKeys').children].forEach((b,i)=>b.disabled=done||i==tilesNow[0]);
 $('floodSay').textContent=done?`Filled in ${moves}. `+(moves<parMoves?'You beat par!':moves==parMoves?'Right on par!':`${moves-parMoves} over par.`):moves?`${moves} ${moves==1?'move':'moves'}`:'Spread from the top left corner.'}
$('floodKeys').innerHTML=FLOOD.map(([n,c],i)=>`<button data-i="${i}" aria-label="${n}" style="--c:rgb(${c.map(v=>Math.round(255*Math.pow(v/255,1/2.2)))})"></button>`).join('');
function flood(c){clearTimeout(reactIn);if(c==tilesNow[0]||tilesNow.every(x=>x==tilesNow[0]))return;tilesNow=floodTo(tilesNow,c)[0];moves++;drawFlood();const p=floodPicture(tilesNow);if(tilesNow.every(x=>x==c)){cheer(p);react(moves<=parMoves+2,1100)}else showBoard(p)}
$('floodKeys').onclick=e=>{if(e.target.dataset.i)flood(+e.target.dataset.i)};$('floodNew').onclick=newFlood;
// Color match: the top half is the target, the bottom half is your mix
const lamp=v=>Math.pow(v/100,2.2),MIX=[['Red','#ff5a4d'],['Green','#35d96b'],['Blue','#4d9bff']];let goal=[0,0,0],mixed=[50,50,50],turnNo=0,points=0,checked=false;
$('mixers').innerHTML=MIX.map(([n,c],i)=>`<div class="mix" style="--c:${c}"><label for="mix${i}">${n}</label><input id="mix${i}" type="range" min="0" max="100" step="5" value="50"><output for="mix${i}"></output></div>`).join('');
const sliders=[0,1,2].map(i=>$('mix'+i));
// How different two colors look to an eye, as a distance in the CIELAB color space
function lab(c){const[r,g,b]=c.map(lamp),f=v=>v>.008856?Math.cbrt(v):7.787*v+16/116,x=f((.4124*r+.3576*g+.1805*b)/.9505),y=f(.2126*r+.7152*g+.0722*b),z=f((.0193*r+.1192*g+.9505*b)/1.089);return[116*y-16,500*(x-y),200*(y-z)]}
const closeness=(a,b)=>{const p=lab(a),q=lab(b);return Math.round(100*Math.exp(-Math.hypot(p[0]-q[0],p[1]-q[1],p[2]-q[2])/40))};
function matchPicture(){const p=new Uint8Array(768),a=goal.map(v=>lamp(v)*200),b=mixed.map(v=>lamp(v)*200);for(let i=0;i<256;i++)p.set((i>>4)<8?a:b,i*3);return p}
function newMatch(){turnNo=0;points=0;nextMatch()}
function nextMatch(){clearTimeout(reactIn);turnNo++;checked=false;const was=goal;do goal=[0,1,2].map(()=>any(21)*5);while(Math.max(...goal)<60||closeness(goal,[50,50,50])>45||closeness(goal,was)>45);mixed=[50,50,50];sliders.forEach(s=>{s.value=50;s.disabled=false;fill(s)});drawMatch();showBoard(matchPicture())}
function drawMatch(){const best=keep('matchBest');$('matchBest').textContent=best?`Best: ${best}`:'';const got=closeness(goal,mixed);
 document.querySelectorAll('.mix output').forEach((o,i)=>o.textContent=checked?`${mixed[i]}, was ${goal[i]}`:'');
 $('matchSay').textContent=!checked?`Color ${turnNo} of 5. Make the bottom match the top.`:turnNo<5?`${got} out of 100. Total ${points}.`:`${got} out of 100. You got ${points} of 500${points>=best?', your best yet!':'.'}`;
 $('matchGo').textContent=!checked?'Check':turnNo<5?'Next color':'Play again'}
sliders.forEach((s,i)=>s.oninput=()=>{mixed[i]=+s.value;fill(s);showBoard(matchPicture())});
$('matchGo').onclick=()=>{if(checked)return turnNo<5?nextMatch():newMatch();checked=true;sliders.forEach(s=>s.disabled=true);const got=closeness(goal,mixed);points+=got;if(turnNo==5&&points>keep('matchBest'))keep('matchBest',points);drawMatch();if(got>=90)cheer(matchPicture());if(got>=90||got<50)react(got>=90,1800)};
// Lights out: 4x4 lights, each 3x3 LEDs. A tap flips one and its neighbors.
let lights=0,startLights=0,taps=0,parTaps=0,level=1;
const flips=i=>[[0,0],[1,0],[-1,0],[0,1],[0,-1]].reduce((m,[a,b])=>{const x=i%4+a,y=(i>>2)+b;return x>=0&&y>=0&&x<4&&y<4?m|1<<y*4+x:m},0),FLIPS=Array.from({length:16},(_,i)=>flips(i));
// The first row's taps decide the rest, so 16 tries find the shortest answer
function solveLights(l){let best=null;for(let row=0;row<16;row++){let s=l,set=[];for(let i=0;i<16;i++)if(i<4?row>>i&1:s>>i-4&1){s^=FLIPS[i];set.push(i)}if(!s&&(!best||set.length<best.length))best=set}return best}
function newLights(){level=Math.max(1,keep('lightsLevel'));dealLights()}
function dealLights(){clearTimeout(reactIn);const want=Math.min(7,level+1);do{lights=0;const set=new Set();while(set.size<want)set.add(any(16));for(const i of set)lights^=FLIPS[i]}while(!lights||solveLights(lights).length!=want);parTaps=want;startLights=lights;taps=0;drawLights();showBoard(lightsPicture())}
function lightsPicture(){const p=new Uint8Array(768);for(let i=0;i<256;i++){const x=i&15,y=i>>4;if((x&3)<3&&(y&3)<3)spot16(p,x,y,lights>>(y>>2)*4+(x>>2)&1?[255,120,10]:[3,5,14])}return p}
function drawLights(){$('lightsLevel').textContent='Level '+level;const n=`${taps} ${taps==1?'tap':'taps'}`;$('lightsSay').textContent=!lights?`All out in ${n}. `+(taps<=parTaps?'Perfect!':`${parTaps} was possible.`):taps?n:`Turn them all off. It takes ${parTaps} taps.`;$('lightsGo').textContent=lights?'Start over':'Next level';
 [...$('lightPads').children].forEach((b,i)=>b.setAttribute('aria-label',`Row ${(i>>2)+1}, column ${i%4+1}, ${lights>>i&1?'on':'off'}`))}
$('lightPads').innerHTML='<button></button>'.repeat(16);
$('lightPads').onclick=e=>{const i=[...$('lightPads').children].indexOf(e.target);if(i<0||!lights)return;lights^=FLIPS[i];taps++;if(!lights)keep('lightsLevel',level+1);drawLights();if(lights)showBoard(lightsPicture());else{cheer(lightsPicture());react(true,1100)}};
$('lightsGo').onclick=()=>{if(lights){lights=startLights;taps=0;drawLights();showBoard(lightsPicture())}else{level++;dealLights()}};
// ---------- games that run on Difuse, with this phone as the controller ----------
const LIVE={stack:{n:2,state:7,say:(r,o)=>o?`It fell. You stacked ${r}.`:`${r} high`,idle:'Tap to drop. Line it up with the tower.'},blocks:{n:3,state:8,say:(r,o)=>(o?'Game over. ':'')+(r==1?'1 line':r+' lines'),idle:'Fill a row to clear it.'}};
let live=null,overSince=0,tapsWaiting=0;   // live: what the board last said about the game it's running
const liveOn=()=>live&&!live.got;
function drawLive(){const k=LIVE[open];if(!k)return;const on=liveOn();$(open+'Say').textContent=live?k.say(live.round,live.got):k.idle;if(live&&live.best||best_[open])$(open+'Best').textContent='Best: '+(best_[open]=Math.max(best_[open]||0,live?live.best:0));
 if(open=='stack')$('drop').textContent=on?'Drop':live?'Play again':'Start';else $('blocksGo').textContent=on?'Stop':live?'Play again':'Start'}
const best_={};
async function startLive(){const mine=open,k=LIVE[mine];live={round:0,got:0,best:best_[mine]||0};drawLive();const run=live;
 try{await get('/do?c=G&v='+k.n,{method:'POST'})}catch(e){live=null;drawLive();return toast("That didn't reach Difuse. Try again.")}
 await wait(250);while(live&&open==mine&&(live===run||live.of===run)){if(!document.hidden)try{const g=JSON.parse(await get('/game'));if(!live||open!=mine||live!==run&&live.of!==run)return;if(g.state!=k.state){live=live.got?live:null;drawLive();return}if(g.got&&!live.got)overSince=performance.now();live={...g,of:run};drawLive();if(g.got)return}catch(e){}await wait(250)}}
function stopLive(){if(live)send('G',0);live=null;clearInterval(repeat)}
const press=m=>{tapsWaiting++;get('/do?c=X&v='+m,{method:'POST'}).catch(()=>{}).finally(()=>tapsWaiting--)};
const fresh=()=>performance.now()-overSince>900;   // so a late tap doesn't start a new game
function dropIt(){if(liveOn())press(0);else if(fresh())startLive()}
$('drop').onpointerdown=e=>{e.preventDefault();dropIt()};$('drop').onclick=e=>{if(!e.detail)dropIt()};
$('blocksGo').onclick=()=>{if(liveOn()){stopLive();drawLive()}else if(fresh())startLive()};
let repeat=0;   // left, right and down repeat while held
for(const b of $('blockPads').children){const m=+b.dataset.m;b.onpointerdown=e=>{e.preventDefault();clearInterval(repeat);if(!liveOn())return;press(m);if(m==2||m==3)return;const at=performance.now();repeat=setInterval(()=>{if(performance.now()-at>230&&tapsWaiting<2)liveOn()?press(m):clearInterval(repeat)},m==4?60:85)};b.onpointerup=b.onpointerleave=b.onpointercancel=()=>clearInterval(repeat);b.onclick=e=>{if(!e.detail&&liveOn())press(m)}}
addEventListener('keydown',e=>{if(open!='blocks'||!liveOn())return;const m={ArrowLeft:0,ArrowRight:1,ArrowUp:2,ArrowDown:4,' ':3}[e.key];if(m!=null&&!(e.target.closest('button')&&e.key==' ')){e.preventDefault();press(m)}});
// Ask Difuse. The same list as ANSWER in displays.h.
const ANSWER=['Yes','Yep','For sure','Totally','Oh yeah','No','Nah','No way','Nope','As if','Maybe','Who knows','Try again'];let asking=0,lastAnswer=-1;
$('askGo').onclick=()=>{if(last&&last.mode!=2)return toast('Difuse is asleep. Tap the picture on Now to wake it.');let i;do{const r=Math.random();i=r<.42?any(5):r<.84?5+any(5):10+any(3)}while(i==lastAnswer);lastAnswer=i;const mine=++asking;$('askGo').disabled=true;$('answer').textContent='';$('askSay').textContent='Thinking...';send('Q',i);
 setTimeout(()=>{if(mine!=asking)return;$('answer').textContent=ANSWER[i];$('askSay').textContent='Ask a yes or no question out loud, then tap.';$('askGo').disabled=false},5200)};
// ---------- beat maker ----------
// The phone makes the sound. Difuse gets a picture for every step, a little early, so the light lands with the beat.
const TRACKS=[['Kick','#a06bff',[90,20,255]],['Snare','#ff4f93',[255,15,90]],['Hat','#ffd23d',[255,150,5]],['Clap','#ff8a2e',[255,60,0]],['Bass','#2f9bff',[0,80,255]],['Keys','#35d96b',[10,220,40]]],LEAD=90;
const FIRST=['x...x..x','..x...x.','x.x.x.xx','......x.','x..x..x.','x.x..x.x'],readBeat=a=>a.map(r=>[...r].map(c=>+(c=='x')));
let beat=readBeat(FIRST),tempo=92,sound=null,noise=null,out=null,beatTimer=0,stepAt=0,stepNo=0,beatShown=-1;
try{const b=JSON.parse(localStorage.getItem('beat'));if(b&&b.g.length==6&&b.g.every(r=>/^[x.]{8}$/.test(r))){beat=readBeat(b.g);tempo=Math.max(60,Math.min(160,+b.t||92))}}catch(e){}
const keepBeat=()=>{try{localStorage.setItem('beat',JSON.stringify({g:beat.map(r=>r.map(v=>v?'x':'.').join('')),t:tempo}))}catch(e){}};
$('beats').innerHTML=TRACKS.map(([n,c],y)=>`<span>${n}</span>`+Array.from({length:8},(_,x)=>`<button data-y="${y}" data-x="${x}" style="--c:${c}" aria-label="${n}, step ${x+1}" aria-pressed="false"></button>`).join('')).join('');
const beatKeys=[...$('beats').querySelectorAll('button')];
function drawBeat(){beatKeys.forEach(b=>{b.setAttribute('aria-pressed',!!beat[b.dataset.y][b.dataset.x]);b.classList.toggle('now',b.dataset.x==beatShown)});$('beatGo').textContent=beatTimer?'Stop':'Play';$('tempo').value=tempo;$('tempoNow').textContent=tempo+' beats a minute';fill($('tempo'))}
function beatPicture(now){const p=new Uint8Array(768);
 for(let y=0;y<6;y++)for(let x=0;x<8;x++){const on=beat[y][x],hit=on&&x==now,c=TRACKS[y][2],k=hit?1:on?.16:x==now?.05:0;for(let j=0;j<4;j++)spot16(p,x*2+(j&1),y*2+2+(j>>1),hit?c.map(v=>Math.min(255,v+60)):on?c.map(v=>v*k):[255*k,255*k,255*k])}
 if(now>=0)for(const[y,rows]of[[0,[0,15]],[1,[1,14]]])if(beat[y][now])for(const r of rows)for(let x=0;x<16;x++)spot16(p,x,r,TRACKS[y][2]);   // the kick and snare flash the edges
 return p}
function wakeSound(){if(!sound){sound=new(window.AudioContext||window.webkitAudioContext)();out=sound.createDynamicsCompressor();const g=sound.createGain();g.gain.value=.8;out.connect(g).connect(sound.destination);noise=sound.createBuffer(1,sound.sampleRate/2,sound.sampleRate);const d=noise.getChannelData(0);for(let i=0;i<d.length;i++)d[i]=Math.random()*2-1}sound.resume()}
function env(t,peak,long){const g=sound.createGain();g.gain.setValueAtTime(peak,t);g.gain.exponentialRampToValueAtTime(.001,t+long);g.connect(out);return g}
function tone_(t,type,from,to,long,peak,cut){const o=sound.createOscillator(),g=env(t,peak,long);o.type=type;o.frequency.setValueAtTime(from,t);if(to!=from)o.frequency.exponentialRampToValueAtTime(to,t+long*.4);if(cut){const f=sound.createBiquadFilter();f.type='lowpass';f.frequency.value=cut;o.connect(f).connect(g)}else o.connect(g);o.start(t);o.stop(t+long+.05)}
function hiss(t,type,freq,long,peak){const s=sound.createBufferSource(),f=sound.createBiquadFilter();s.buffer=noise;f.type=type;f.frequency.value=freq;s.connect(f).connect(env(t,peak,long));s.start(t,Math.random()*.2);s.stop(t+long+.05)}
// The bass and keys always follow the same four chords, so any squares sound good together
const CHORDS=[[45,60,64,67,72],[41,57,60,64,69],[48,60,64,67,71],[43,59,62,67,71]],hz=m=>440*Math.pow(2,(m-69)/12);
function hitTrack(y,x,t,bar){const c=CHORDS[bar%4];if(y==0)tone_(t,'sine',150,46,.38,1);if(y==1){hiss(t,'highpass',1600,.17,.45);tone_(t,'triangle',210,160,.12,.5)}if(y==2)hiss(t,'highpass',7500,x%2?.05:.08,.22);if(y==3)for(const d of[0,.012,.026])hiss(t+d,'bandpass',1500,d>.02?.18:.03,.7);
 if(y==4)tone_(t,'sawtooth',hz(c[0]-(c[0]>46?12:0)),hz(c[0]-(c[0]>46?12:0)),.34,.5,420);if(y==5){const m=c[1+(x*3+bar)%4];tone_(t,'triangle',hz(m),hz(m),.5,.26);tone_(t+.004,'sine',hz(m+12),hz(m+12),.3,.09)}}
function beatTick(){while(stepAt<sound.currentTime+.18){const x=stepNo%8,bar=stepNo/8|0,t=stepAt,mine=beatTimer;for(let y=0;y<6;y++)if(beat[y][x])hitTrack(y,x,t,bar);const ms=(t-sound.currentTime)*1000;
  setTimeout(()=>{if(beatTimer&&open=='beat')showBoard(beatPicture(x))},Math.max(0,ms-LEAD));setTimeout(()=>{if(beatTimer){beatShown=x;drawBeat()}},Math.max(0,ms));
  stepNo++;stepAt+=30/tempo}}
function playBeat(){wakeSound();stepNo=0;stepAt=sound.currentTime+.2;beatTimer=setInterval(beatTick,40);beatTick();drawBeat()}
function stopBeat(){clearInterval(beatTimer);beatTimer=0;beatShown=-1;drawBeat()}
function openBeat(){drawBeat();showBoard(beatPicture(-1))}
const beatChanged=()=>{keepBeat();drawBeat();if(!beatTimer)showBoard(beatPicture(-1))};
$('beats').onclick=e=>{const b=e.target.closest('button');if(!b)return;const{x,y}=b.dataset;beat[y][x]^=1;if(beat[y][x]&&!beatTimer){wakeSound();hitTrack(+y,+x,sound.currentTime+.02,0)}beatChanged()};
$('beatGo').onclick=()=>{if(beatTimer){stopBeat();showBoard(beatPicture(-1))}else playBeat()};
$('tempo').oninput=e=>{tempo=+e.target.value;keepBeat();$('tempoNow').textContent=tempo+' beats a minute';fill(e.target)};
$('beatClear').onclick=()=>{beat=beat.map(r=>r.map(()=>0));beatChanged()};
$('beatNew').onclick=()=>{const odds=[[1,.1,.15,.35,.6,.2,.3,.3],[.02,.05,.95,.05,.05,.12,.95,.15],[.9,.5,.9,.5,.9,.5,.9,.7],[.03,.05,.1,.2,.05,.05,.35,.2],[.9,.15,.3,.55,.35,.2,.6,.3],[.6,.35,.5,.4,.35,.5,.4,.5]];beat=odds.map(r=>r.map(p=>+(Math.random()<p)));beatChanged()};
document.addEventListener('visibilitychange',()=>{if(document.hidden&&beatTimer)stopBeat()});
// The list
const GAMES=[['stack','Stacker','Drop it on the tower'],['blocks','Blocks','Fill a row to clear it'],['game','Color memory','Repeat the pattern'],['flood','Flood','Fill it with one color'],['match','Color match','Mix the same color'],['lights','Lights out','Turn them all off'],['ask','Ask Difuse','Yes, no or maybe'],['beat','Beat maker','Build a loop']];
$('games').innerHTML=GAMES.map(([d,n,s])=>`<button class="tile" data-d="${d}"><canvas width="200" height="200"></canvas><span><b>${n}</b><small>${s}</small></span></button>`).join('');
let listed=false;function drawGames(){if(listed)return;listed=true;const box=(p,x,y,s,c)=>{for(let j=0;j<s;j++)for(let i=0;i<s;i++)spot16(p,x+i,y+j,c)};
 const a=new Uint8Array(768);[[0,30,75],[70,6,26],[255,122,0],[4,60,12]].forEach((c,i)=>box(a,i%2*8+1,(i>>1)*8+1,6,i==2?c:c.map(v=>v*.5)));
 const f=floodPicture([0,0,0,3,1,1,4,2, 0,0,0,0,3,1,4,4, 2,0,0,0,0,3,3,1, 2,2,4,0,0,0,1,1, 1,2,4,4,0,3,2,2, 1,1,3,4,2,2,2,0, 4,1,3,3,1,4,0,0, 4,4,2,3,3,4,4,1]);
 const m=new Uint8Array(768);for(let i=0;i<256;i++)m.set(i>>4<7?[200,60,8]:[190,90,60],i*3);
 const l=new Uint8Array(768);for(let i=0;i<16;i++)box(l,i%4*4,(i>>2)*4,3,0x04e4>>i&1?[255,120,10]:[3,5,14]);
 const k=new Uint8Array(768),row=(y,x,w,c)=>{for(let j=0;j<2;j++)for(let i=0;i<w;i++)spot16(k,x+i,y+j,c)};[[14,3,9,[0,110,150]],[12,3,9,[20,70,220]],[10,4,8,[80,20,220]],[8,4,7,[190,0,190]],[6,5,6,[230,20,110]],[3,9,6,[235,90,40]]].forEach(r=>row(...r));
 const o=new Uint8Array(768);[[0,12,4,[8,40,235]],[0,14,2,[8,40,235]],[4,12,4,[235,130,0]],[4,14,4,[235,130,0]],[8,12,2,[10,190,20]],[8,14,4,[235,10,12]],[14,12,2,[0,140,190]],[14,14,2,[0,140,190]],[8,3,6,[125,8,230]],[10,5,2,[125,8,230]]].forEach(([x,y,w,c])=>{for(let j=0;j<2;j++)for(let i=0;i<w;i++)spot16(o,x+i,y+j,c)});
 const q=new Uint8Array(768);['.####.','##..##','....##','...##.','..##..','......','..##..'].forEach((r,y)=>[...r].forEach((c,x)=>{if(c=='#')spot16(q,x+5,y+4,[90,40,235])}));
 const bt=new Uint8Array(768);['x...x...','..x...x.','x.xxx.xx','......x.','x..x..x.','.x..x..x'].forEach((r,y)=>[...r].forEach((c,x)=>{if(c=='x')for(let j=0;j<4;j++)spot16(bt,x*2+(j&1),y*2+2+(j>>1),TRACKS[y][2])}));
 [k,o,a,f,m,l,q,bt].forEach((p,i)=>draw(Float32Array.from(p,v=>v*.55),$('games').children[i].firstChild))}
function openDraw(k){if(k!=null)kind(k);history.pushState(0,'');go('displays','draw');document.querySelector('#d-draw h1').focus({preventScroll:true})}
$('make').onclick=()=>openDraw();
$('play').onclick=()=>{history.pushState(0,'');go('displays','games');drawGames();document.querySelector('#d-games h1').focus({preventScroll:true})};
$('games').onclick=e=>{const b=e.target.closest('.tile');if(!b)return;const d=b.dataset.d;history.pushState(0,'');go('displays',d);document.querySelector('#d-'+d+' h1').focus({preventScroll:true});
 if(PLAY[d])PLAY[d]();else if(LIVE[d]){live=null;drawLive()}else if(d=='ask'){asking++;$('askGo').disabled=false;$('answer').textContent=''}else get('/game').then(t=>{game.best=JSON.parse(t).best;drawGame()}).catch(()=>{})};
$('gameGo').onclick=async()=>{if(playing&&game.state>0&&game.state<5)return stopGame();playing=false;game={...game,state:1,round:0};tapped=0;try{await get('/do?c=G&v=1',{method:'POST'});await wait(120)}catch(e){return}watchGame()};
pads.forEach((b,i)=>b.onpointerdown=()=>tap(i));$('pads').onclick=e=>{if(!e.detail){const i=pads.indexOf(e.target);if(i>=0)tap(i)}};   // detail is 0 when it's the keyboard
function tap(i){if(!playing||game.state!=3||tapped>=game.round)return;tapped++;pads[i].classList.add('lit');setTimeout(()=>pads[i].classList.remove('lit'),180);drawGame();busy=busy.then(()=>get('/do?c=H&v='+i,{method:'POST'})).catch(()=>{})}
// ---------- settings ----------
const SETS=[['cycle','Cycle','Order and times'],['night','Night mode',''],['color','Color','Any color'],['clock','Clock','Rings or digital'],['eyes','Eyes','Pick a character'],['touch','Touch spot','On the back'],['panel','LED panel','Power and setup'],['place','Location','For the sun path'],['nets','Networks','Nearby'],['pi','Pi core',''],['about','About','Version']];
$('sets').innerHTML=SETS.map(([d,n,s])=>`<button class="set" data-d="${d}"><em>-</em><span><b>${n}</b><small>${s}</small></span></button>`).join('');
$('sets').onclick=e=>{const b=e.target.closest('.set');if(b){history.pushState(0,'');go('settings',b.dataset.d);document.querySelector('#d-'+b.dataset.d+' h1').focus({preventScroll:true})}};
const set=(d,v,s)=>{const b=$('sets').querySelector(`[data-d=${d}]`);b.querySelector('em').textContent=v;if(s)b.querySelector('small').textContent=s};
$('install').hidden=!!navigator.standalone||matchMedia('(display-mode:standalone)').matches||!/iPhone|iPad/.test(navigator.userAgent);
const secs=n=>n<60?n+' sec':n/60+' min',arrow=d=>`<svg width="20" height="20" viewBox="0 0 20 20" aria-hidden="true"><path d="${d}"/></svg>`;
function drawSteps(){$('steps').innerHTML=steps.map((s,i)=>{const t=TIMES.includes(s[2])?TIMES:[...TIMES,s[2]].sort((a,b)=>a-b),n=NAMES[s[0]];
 return `<li data-i="${i}"><canvas width="100" height="100"></canvas><div>${n}<br><select id="t${s[0]}" aria-label="Time for ${n}">${t.map(v=>`<option value="${v}" ${v==s[2]?'selected':''}>${secs(v)}</option>`).join('')}</select></div><button class="mv" data-m="-1" aria-label="Move ${n} up" ${i?'':'disabled'}>${arrow('M10 16V4M5 9l5-5 5 5')}</button><button class="mv" data-m="1" aria-label="Move ${n} down" ${i<steps.length-1?'':'disabled'}>${arrow('M10 4v12M5 11l5 5 5-5')}</button><input id="on${s[0]}" type="checkbox" aria-label="${n} in the cycle" ${s[1]?'checked':''}></li>`}).join('');
 if(open=='cycle')[...$('steps').children].forEach((li,i)=>li.firstChild.getContext('2d').drawImage(thumb(steps[i][0]),0,0,100,100))}
function saveSteps(){hold();cycle=steps.map(s=>s.join('.')).join('-');if(last)last.cycle=cycle;drawSteps();if(last)show(last,true);get('/cycle?v='+cycle,{method:'POST'}).catch(()=>{cycle='';toast("That didn't save. Try again.")})}
$('steps').onchange=e=>{const s=steps[e.target.closest('li').dataset.i];if(e.target.type=='checkbox'){if(!e.target.checked&&steps.filter(s=>s[1]).length<2){e.target.checked=true;toast('Keep at least one display in the cycle.');return}s[1]=+e.target.checked}else s[2]=+e.target.value;const id=e.target.id;saveSteps();$(id).focus()};
$('steps').onclick=e=>{const b=e.target.closest('.mv');if(!b)return;const m=+b.dataset.m,i=+b.closest('li').dataset.i;[steps[i],steps[i+m]]=[steps[i+m],steps[i]];saveSteps();const row=$('steps').children[i+m];(row.querySelector(`[data-m="${m}"]:enabled`)||row.querySelector('.mv:enabled')).focus()};
$('night').onchange=e=>{hold();send('N',+e.target.checked)};$('redTint').onchange=e=>{hold();send('R',+e.target.checked)};
const mins=v=>{const[h,m]=v.split(':');return h*60+ +m},clock=m=>two(m/60|0)+':'+two(m%60),hour=m=>new Date(2026,0,1,m/60|0,m%60).toLocaleTimeString([],{hour:'numeric',minute:m%60?'2-digit':undefined});
$('nf').onchange=e=>{if(e.target.value)send('U',mins(e.target.value))};$('nt').onchange=e=>{if(e.target.value)send('V',mins(e.target.value))};
let placing=false;$('lat').oninput=$('lon').oninput=()=>placing=true;
$('place').onclick=()=>[$('lat').value,$('lon').value].some(v=>!/^\s*-?\d+(\.\d+)?\s*$/.test(v))?toast('Use numbers like 40 and -90'):get(`/place?lat=${encodeURIComponent($('lat').value.trim())}&lon=${encodeURIComponent($('lon').value.trim())}`,{method:'POST'}).then(()=>{placing=false;toast('Saved')}).catch(()=>toast('Use numbers like 40 and -90'));
$('lit').onchange=$('test').onchange=e=>{hold();send(e.target.id=='lit'?'P':'T',+e.target.checked);if(e.target.id=='test')$('setup').hidden=!e.target.checked};
let layout={turns:0,mirror:0,zigzag:1,red:0};const setLayout=c=>{layout={...layout,...c};hold();send('L',layout.turns|layout.mirror<<2|layout.zigzag<<3|layout.red<<4)};
$('zigzag').onclick=()=>setLayout({zigzag:+!layout.zigzag});$('turn').onclick=()=>setLayout({turns:(layout.turns+1)%4});
$('mirror').onclick=()=>setLayout({mirror:+!layout.mirror});$('red').onclick=()=>setLayout({red:+!layout.red});
// ---------- what the board says ----------
const time=s=>new Date(s*1000).toLocaleTimeString([],{hour:'numeric',minute:'2-digit'}),days=s=>{const d=(s-Date.now()/1000)/86400;return d<.75?'today':d<1.5?'tomorrow':'in '+Math.round(d)+' days'};
const heat=s=>Math.round(s.piTemp*1.8+32)+'°F';
function info(s){switch(s.display){
 case 0:return s.time?new Date().toLocaleTimeString([],{hour:'numeric',minute:'2-digit'}):'Still getting the time';
 case 1:return s.nets.length+(s.nets.length==1?' network':' networks')+' nearby';case 2:return'Wandering';case 3:return'Slow and warm';case 4:return'Falling';case 5:return'Crackling';case 6:return'Dark water';case 7:return'Steady';
 case 8:return s.piKnown?`fivepi is ${s.piLoad}% busy, ${heat(s)}`:'Nothing from fivepi yet';
 case 9:return!s.rise?'Still getting the time':Date.now()/1000<s.rise?'Sunrise at '+time(s.rise):'Sunset at '+time(s.set);
 case 10:{if(!s.rise)return'Still getting the time';const p=s.moon,n=p<7||p>353?'New moon':p<83?'Waxing crescent':p<97?'First quarter':p<173?'Waxing gibbous':p<187?'Full moon':p<263?'Waning gibbous':p<277?'Last quarter':'Waning crescent';
  return`${n}, ${Math.round((1-Math.cos(p*Math.PI/180))*50)}% lit. ${s.full<s.new?'Full':'New'} moon ${days(Math.min(s.full,s.new))}.`}
 case 11:return blank()?'Nothing yet. Make one in Displays, Draw.':'Made by you';case 12:return'Steel wool and a 9 volt';case 13:return'Always a new game';case 14:return'Gas spiraling in';case 15:return'A star in its nebula';case 16:return'Up and away';case 17:return'Finding their rhythm';case 18:return'Pouring';case 19:return s.photos?s.photos==1?'One photo':s.photos+' photos, taking turns':'None yet. Add some in Displays, Draw.';case 20:return s.text||'Nothing yet. Write it in Displays, Draw.';case 21:return KINDS[s.eyes]+(s.nightNow?', half asleep':', looking around');case 22:return'Hold on tight';case 23:return'Please don\'t tap the glass';case 24:return'Digging day and night';case 25:return'Somebody is always up';case 26:return'Orange started it';case 27:return'As bright as it can go, day or night'}return''}
const write=(id,v)=>{const e=$(id);if(document.activeElement!==e)e.value=v};
function show(s,mine){last=s;const run=s.mode==2;
 const[t,i]=s.updating>=0?['Updating',s.updating<100?s.updating+'% done':'Restarting']:s.party?['Happy New Year',String(new Date().getFullYear())]:s.game==200?['Playing','A game from a phone']:s.game==201?['Stacker','Playing now']:s.game==202?['Blocks','Playing now']:s.game?['Color memory','Round '+Math.max(1,s.game-1)]:s.test?['Panel test','What the real panel should show']:s.mode==0?['Asleep','Tap the panel to wake it']:s.mode==1?['Waking','Starting up']:s.mode==3?['Good night','Powering down']:s.address?['Hello','Open difuse.local on your phone']:s.timerShown?['Focus',s.timer>0?left(s.timer)+' left':'Time is up']:[NAMES[s.display],info(s)];
 if($('title').textContent!=t)$('title').textContent=t;if($('say').textContent!=i)$('say').textContent=i;
 for(const b of[$('cycling'),$('cycling2')])b.setAttribute('aria-pressed',!!s.cycling);$('cycling2').textContent=s.cycling?'Cycling':'Cycle';
 COLORS.forEach((c,i)=>$('dots').children[i].setAttribute('aria-pressed',c[2]<0?s.sat<6:s.sat>94&&Math.abs(s.hue-c[2])<3));
 if(!steps.length||(s.cycle!==cycle&&!mine&&!held()&&!$('steps').contains(document.activeElement))){cycle=s.cycle;steps=cycle.split('-').map(x=>x.split('.').map(Number));drawSteps()}
 for(const k of steps){const b=tiles[k[0]];b.setAttribute('aria-pressed',k[0]==s.display&&run);b.querySelector('small').textContent=k[0]==ALBUM&&!s.photos||k[0]==WORDS&&!s.text?'None yet':k[0]==LIGHT&&!k[1]?'As bright as it can go':k[1]?'Cycles for '+secs(k[2]):'Not in the cycle'}
 showText(s);drawLight(s);drawFocus();$('where').textContent=crop?'Not on Difuse yet':run&&s.display==[ART,ALBUM,WORDS,LIGHT][making]&&!s.timerShown&&!s.test?'On Difuse now':making==3?'As bright as it can go':making==2?'Up to 60 letters':!album?'Draw to show it':photos.length?'Tap one to show it':'Up to six';
 const on=steps.filter(k=>k[1]).length;set('cycle',on+' of '+steps.length);set('night',s.night?'On':'Off',hour(s.nightFrom)+' to '+hour(s.nightTo));set('color',s.sat<6?'White':(COLORS.find(c=>c[2]>=0&&Math.abs(s.hue-c[2])<3)||['Custom'])[0]);
 set('panel',s.panel==2?'Error':s.panel?'On':'Off');set('place',s.lat==40&&s.lon==-90?'Not set':'Set');set('nets',s.nets.length);set('pi',s.piKnown?s.piLoad+'%':'Quiet',s.piKnown?heat(s):'No news from fivepi');set('about',s.version);set('eyes',KINDS[s.eyes]);[...$('kinds').children].forEach((b,i)=>b.setAttribute('aria-pressed',i==s.eyes&&s.display==EYES));
 if(mine||held())return;
 write('bright',s.bright);$('brightNow').textContent=$('bright').value+'%';fill($('bright'));write('hue',s.hue);write('nb',s.nightBright);$('nbNow').textContent=$('nb').value+'%';fill($('nb'));
 $('follow').checked=s.follow;$('redTint').checked=s.redTint==1;$('buddy').checked=s.focusEyes==1;set('clock',s.digital?'Digital':'Rings');[...$('faces').children].forEach((b,i)=>b.setAttribute('aria-pressed',i==s.digital));write('peek',s.peek);write('feel',s.touch);$('feelNow').hidden=!s.touch;set('touch',['Off','Firm touch','Normal','Light touch','Extra light'][s.touch]);$('peekSay').textContent=PEEKS[s.peek];$('night').checked=s.night==1;$('lit').checked=s.panel==1;$('test').checked=s.test==1;$('lit').disabled=s.panel==2;$('setup').hidden=!s.test;layout=s;
 write('nf',clock(s.nightFrom));write('nt',clock(s.nightTo));if(!placing){write('lat',s.lat);write('lon',s.lon)}}
function details(s){
 if(open=='nets'&&s.nets.length)$('nets').replaceChildren(...[...s.nets].sort((a,b)=>b.rssi-a.rssi).map(n=>{const l=document.createElement('li'),a=document.createElement('span'),b=document.createElement('span');a.textContent=n.name||'Hidden network';b.textContent='Channel '+n.ch+', '+n.rssi+' dBm';b.className='dim small';l.append(a,b);return l}));
 if(open=='pi')$('pi').textContent=s.piKnown?`fivepi is ${s.piLoad}% busy at ${heat(s)}. The display spins faster and turns red as it works harder.`:'Nothing from fivepi yet. On the Pi, run ./pi/install.sh in the Difuse folder once.';
 if(open=='about')$('facts').innerHTML=[['Version',s.version+(s.proven?'':', on trial')],['Running from',s.slot],['Up for',s.up<120?s.up+' sec':s.up<7200?Math.round(s.up/60)+' min':s.up<172800?Math.round(s.up/3600)+' hours':Math.round(s.up/86400)+' days'],[s.panel==1?'Power':'Power if the panel were on',s.watts+' W'],['Frames a second',`Board ${s.fps}, page ${fps}`],['Night mode',s.nightNow?'Dimmed now':'Not dimmed now'],['WiFi signal',s.rssi+' dBm'],['Lost WiFi',s.drops==1?'Once':s.drops+' times'],['Free memory',Math.round(s.free/1024)+' KB, least '+Math.round(s.least/1024)],['Last start',{1:'Plugged in',3:'Restarted itself',4:'Crashed',5:'Stuck',6:'Stuck',7:'Stuck',9:'Low power'}[s.why]||'Code '+s.why]].map(([a,b])=>`<li><span>${a}</span><span class="dim">${b}</span></li>`).join('')}
$('address').onclick=()=>{send('A',1);toast('Scrolling difuse.local across the panel')};
let version='';
async function status(){try{const s=await get('/status');if(s.mode===undefined)return;
 if(version&&s.version!=version)return location.reload();version=s.version;   // the board was updated, so get its new page
 if(held()&&last)s.display=last.display,s.cycling=last.cycling,s.hue=last.hue,s.sat=last.sat,s.mode=last.mode==2&&s.mode!=0?2:s.mode;
 if(s.photos!==photos.length&&!held()&&!photosBusy)loadPhotos();
 show(s);details(s)}catch(e){}}
setInterval(()=>document.hidden||status(),1000);status();document.addEventListener('visibilitychange',()=>document.hidden||status());
go('now');loadArt();loadPhotos();
</script></body></html>)PAGE";
