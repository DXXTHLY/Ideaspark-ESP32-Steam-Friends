// portal.cpp - the settings page, the setup hotspot, Spotify login and uploads
// (background picture and screensaver GIF).
#include "portal.h"
#include "settings.h"
#include "steam.h"
#include "spotify.h"
#include "net.h"
#include "gif.h"
#include "display.h"
#include "deck.h"
#include "keys.h"
#include "deck_page.h"
#include "gameserver.h"
#include "edition.h"
#include "store.h"
#include "upgrade.h"
extern const char* const AUDISTAT_VER;
#include "ui_kit.h"
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <LittleFS.h>

volatile bool settings_changed, background_changed, gif_changed;
volatile uint32_t restart_at;

static WebServer server(80);
static DNSServer dns;
static bool setup_mode;
static String networks;           // <option> list from a Wi-Fi scan

// ---------------------------------------------------------------- page
static const char PAGE_TOP[] PROGMEM = R"HTML(<!doctype html><html><head>
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>AUDISTAT</title><style>
:root{--a:#66c0f4}body[data-mode="1"]{--a:#1ed760}body[data-mode="2"]{--a:#a78bfa}
body[data-mode="2"] .m0,body[data-mode="2"] .m1:not(.sv){display:none}body:not([data-mode="2"]) .m2{display:none}
body[data-mode="3"]{--a:#ff7ab6}body[data-mode="3"] .m0,body[data-mode="3"] .m1{display:none}body:not([data-mode="3"]) .m3{display:none}
body{margin:0;background:#0d1117;color:#c9d1d9;font:16px -apple-system,Segoe UI,Roboto,sans-serif}
body[data-mode="0"] .m1,body[data-mode="1"] .m0{display:none}
main{max-width:520px;margin:auto;padding:18px}
h1{color:#fff;font-size:26px;letter-spacing:.06em;margin:8px 0 2px}h1 span{color:var(--a)}
.sub{color:#8b949e;margin:0 0 16px}
section{background:#161b22;border:1px solid #21262d;border-radius:12px;padding:14px 16px;margin:0 0 14px}
h2{font-size:13px;letter-spacing:.08em;text-transform:uppercase;color:var(--a);margin:0 0 10px}
label{display:block;margin:10px 0 4px;font-size:14px;color:#adbac7}
input[type=text],input[type=password],select,textarea{width:100%;box-sizing:border-box;padding:11px;border-radius:8px;border:1px solid #30363d;background:#0d1117;color:#fff;font-size:16px}
textarea{font-family:inherit;line-height:1.5;resize:vertical}
input[type=range]{width:100%;accent-color:var(--a)}
.row{display:flex;gap:10px}.row>div{flex:1}
.check{display:flex;align-items:center;gap:10px;margin:10px 0;font-size:15px}
.check input{width:20px;height:20px;accent-color:var(--a)}
.hint{font-size:13px;color:#8b949e;margin:4px 0 0}
a{color:var(--a)}
button,.btn{display:block;box-sizing:border-box;width:100%;padding:14px;border:0;border-radius:10px;background:var(--a);color:#0d1117;font-size:17px;font-weight:600;margin:6px 0;cursor:pointer;text-align:center;text-decoration:none}
.ghost{background:#30363d;color:#fff}.danger{background:transparent;color:#f47067;border:1px solid #5a2a2a}
.ok{background:#1f3d1f;color:#b4f0a8;padding:12px;border-radius:10px;margin-bottom:14px}
.priv{border-color:#2d4a2d;background:#12201a;font-size:14px;color:#a8c7b0}.priv b{color:#d2f5d8}
.modes{display:flex;gap:10px}.modes label{flex:1;margin:0;padding:14px 10px;border:2px solid #30363d;border-radius:10px;text-align:center;cursor:pointer;color:#fff;font-weight:600}
.modes input{display:none}.modes input:checked+span{color:var(--a)}.modes label:has(input:checked){border-color:var(--a)}
.modes small{display:block;font-weight:400;color:#8b949e;font-size:12px;margin-top:3px}
ol.steps{padding-left:20px;margin:6px 0}ol.steps li{margin:8px 0;font-size:14px;color:#adbac7}
.sec{position:relative}.sec input{padding-right:52px}.blur{color:transparent!important;text-shadow:0 0 9px rgba(255,255,255,.85)}
.eye{position:absolute;right:6px;top:5px;width:40px;height:36px;padding:0;margin:0;background:#30363d;border-radius:8px;font-size:17px;line-height:36px}
code{background:#0d1117;border:1px solid #30363d;border-radius:6px;padding:2px 6px;color:#fff;user-select:all}
#st{border-left:4px solid var(--a)}#st.good{border-left-color:#a4d007}#st.warn{border-left-color:#e8b23a}#st.bad{border-left-color:#f47067}
#st .t{display:block;color:#fff;font-size:17px}
details{margin:8px 0;border-top:1px solid #30363d;padding-top:8px}summary{cursor:pointer;color:#fff;font-weight:600}
details p,details ol{color:#adbac7;font-size:14px;margin:6px 0}
footer{text-align:center;margin:20px 0 6px;font-size:14px;color:#8b949e}footer a{margin:0 8px;text-decoration:none}
</style></head><body><main>
<h1>AUDI<span>STAT</span></h1><p class="sub">Display settings &middot; by DXXTHLY</p>
<section class=priv><b>&#128274; Private by design.</b> AUDISTAT logs nothing and has no accounts, tracking or analytics.
Your Wi-Fi password, keys and logins are saved only on this display, and it only ever talks to the services you pick here, directly.
<b>Reset everything</b> at the bottom of this page wipes it all.
<br><br>&#128065; Personal details on this page are <b>blurred</b>, so it's safe to show on stream or in a video. Tap the eye next to a box to see it.</section>
<section id=st style="display:none"><h2>Display status</h2><div id=stx></div></section>
)HTML";

static const char PAGE_BOTTOM[] PROGMEM = R"HTML(
<script>
// Shrinks an animated GIF to fit the AUDISTAT screen (320 x 170) and its storage,
// right in the browser: decode every frame, scale it down, re-encode with one shared
// palette and only the changed part of each frame.
function gifDecode(buf){
  const d=new Uint8Array(buf); let p=6;
  const u16=()=>{const v=d[p]|d[p+1]<<8;p+=2;return v;};
  if(d[0]!=71||d[1]!=73||d[2]!=70) throw 'not a GIF';
  const W=u16(),H=u16(),f=d[p++]; p+=2;
  let gct=null; if(f&0x80){const n=2<<(f&7); gct=d.subarray(p,p+n*3); p+=n*3;}
  const cv=new Uint8ClampedArray(W*H*4), frames=[];
  let g={delay:10,disp:0,ti:-1}, prev=null;
  while(p<d.length){
    const b=d[p++];
    if(b==0x3B) break;
    if(b==0x21){
      const lab=d[p++];
      if(lab==0xF9&&d[p]==4){p++; const pk=d[p++]; g.disp=(pk>>2)&7; g.delay=u16(); const ti=d[p++]; g.ti=(pk&1)?ti:-1; p++;}
      else{while(p<d.length&&d[p]) p+=d[p]+1; p++;}
      continue;
    }
    if(b!=0x2C) break;
    const x=u16(),y=u16(),w=u16(),h=u16(),pk=d[p++];
    let ct=gct; if(pk&0x80){const n=2<<(pk&7); ct=d.subarray(p,p+n*3); p+=n*3;}
    const mcs=d[p++]; let len=0,q=p;
    while(q<d.length&&d[q]){len+=d[q]; q+=d[q]+1;}
    const data=new Uint8Array(len); let o=0;
    while(p<d.length&&d[p]){data.set(d.subarray(p+1,p+1+d[p]),o); o+=d[p]; p+=d[p]+1;} p++;
    const px=lzwDecode(data,mcs,w*h);
    const rows=[];
    if(pk&0x40){for(const [s,st] of [[0,8],[4,8],[2,4],[1,2]]) for(let r=s;r<h;r+=st) rows.push(r);}
    else for(let r=0;r<h;r++) rows.push(r);
    if(g.disp==3) prev=cv.slice();
    for(let i=0;i<h;i++){
      const yy=y+rows[i]; if(yy>=H) continue;
      for(let c=0;c<w;c++){
        const xx=x+c; if(xx>=W) continue;
        const k=px[i*w+c]; if(k===g.ti||!ct||k*3+2>=ct.length) continue;
        const o4=(yy*W+xx)*4; cv[o4]=ct[k*3]; cv[o4+1]=ct[k*3+1]; cv[o4+2]=ct[k*3+2]; cv[o4+3]=255;
      }
    }
    frames.push({rgba:cv.slice(),delay:(g.delay<2?10:g.delay)*10});
    if(g.disp==2){for(let yy=y;yy<Math.min(H,y+h);yy++) cv.fill(0,(yy*W+x)*4,(yy*W+Math.min(W,x+w))*4);}
    else if(g.disp==3&&prev) cv.set(prev);
    g={delay:10,disp:0,ti:-1};
  }
  return {w:W,h:H,frames};
}

function lzwDecode(data,mcs,n){
  const out=new Uint8Array(n), clear=1<<mcs, eoi=clear+1;
  const pre=new Int16Array(4096), suf=new Uint8Array(4096), stack=new Uint8Array(4097);
  for(let i=0;i<clear;i++){pre[i]=-1; suf[i]=i;}
  let size=mcs+1, mask=(1<<size)-1, next=eoi+1, old=-1, first=0, acc=0, bits=0, ip=0, op=0;
  while(op<n){
    while(bits<size){ if(ip>=data.length) return out; acc|=data[ip++]<<bits; bits+=8; }
    const code=acc&mask; acc>>>=size; bits-=size;
    if(code==clear){size=mcs+1; mask=(1<<size)-1; next=eoi+1; old=-1; continue;}
    if(code==eoi) break;
    if(old<0){ out[op++]=suf[code]; old=first=code; continue; }
    let c=code, sp=0;
    if(code>=next){ stack[sp++]=first; c=old; }
    while(c>=clear){ stack[sp++]=suf[c]; c=pre[c]; }
    stack[sp++]=c; first=c;
    while(sp&&op<n) out[op++]=stack[--sp];
    if(next<4096){ pre[next]=old; suf[next]=first; next++; if(next>mask&&size<12){size++; mask=(1<<size)-1;} }
    old=code;
  }
  return out;
}

function lzwEncode(idx,mcs,out){
  const clear=1<<mcs, eoi=clear+1; let size=mcs+1, next=eoi+1, acc=0, bits=0;
  const bytes=[]; const emit=c=>{acc|=c<<bits; bits+=size; while(bits>=8){bytes.push(acc&255); acc>>>=8; bits-=8;}};
  const dict=new Map(); emit(clear);
  let w=idx[0];
  for(let i=1;i<idx.length;i++){
    const k=idx[i], key=(w<<8)|k, v=dict.get(key);
    if(v!==undefined){w=v; continue;}
    emit(w);
    if(next<4096){ dict.set(key,next++); if(next>(1<<size)&&size<12) size++; }
    else { emit(clear); dict.clear(); size=mcs+1; next=eoi+1; }
    w=k;
  }
  emit(w); emit(eoi); if(bits>0) bytes.push(acc&255);
  out.push(mcs);
  for(let i=0;i<bytes.length;i+=255){const n=Math.min(255,bytes.length-i); out.push(n); for(let j=0;j<n;j++) out.push(bytes[i+j]);}
  out.push(0);
}

// box-filter scale of a whole frame to tw x th
function scaleFrame(src,W,H,tw,th){
  const out=new Uint8Array(tw*th*3);
  for(let y=0;y<th;y++){
    const y0=Math.floor(y*H/th), y1=Math.max(y0+1,Math.floor((y+1)*H/th));
    for(let x=0;x<tw;x++){
      const x0=Math.floor(x*W/tw), x1=Math.max(x0+1,Math.floor((x+1)*W/tw));
      let r=0,g=0,b=0,n=0;
      for(let yy=y0;yy<y1;yy++) for(let xx=x0;xx<x1;xx++){const o=(yy*W+xx)*4; r+=src[o]; g+=src[o+1]; b+=src[o+2]; n++;}
      const o=(y*tw+x)*3; out[o]=r/n; out[o+1]=g/n; out[o+2]=b/n;
    }
  }
  return out;
}

// 255 colours: the most common ones (in 4-bit-per-channel buckets), averaged
function makePalette(frames){
  const cnt=new Float64Array(4096), sr=new Float64Array(4096), sg=new Float64Array(4096), sb=new Float64Array(4096);
  const step=Math.max(1,Math.floor(frames.length/24));
  for(let f=0;f<frames.length;f+=step){ const px=frames[f];
    for(let i=0;i<px.length;i+=9){ const r=px[i],g=px[i+1],b=px[i+2], k=(r>>4)<<8|(g>>4)<<4|(b>>4); cnt[k]++; sr[k]+=r; sg[k]+=g; sb[k]+=b; } }
  const order=[...cnt.keys()].filter(k=>cnt[k]>0).sort((a,b)=>cnt[b]-cnt[a]).slice(0,255);
  const pal=order.map(k=>[sr[k]/cnt[k],sg[k]/cnt[k],sb[k]/cnt[k]].map(Math.round));
  while(pal.length<255) pal.push([0,0,0]);
  return pal;
}

function encodeGif(frames,tw,th,delays,pal){
  const cache=new Int16Array(32768).fill(-1);
  const near=(r,g,b)=>{const k=(r>>3)<<10|(g>>3)<<5|(b>>3); let v=cache[k];
    if(v<0){let best=1e9; for(let i=0;i<255;i++){const p=pal[i],dr=p[0]-r,dg=p[1]-g,db=p[2]-b,e=dr*dr*3+dg*dg*4+db*db*2; if(e<best){best=e;v=i;}} cache[k]=v;}
    return v;};
  const out=[...'GIF89a'].map(c=>c.charCodeAt(0));
  const u16=v=>out.push(v&255,v>>8);
  u16(tw); u16(th); out.push(0xF7,0,0);
  for(let i=0;i<256;i++){const p=pal[i]||[0,0,0]; out.push(p[0],p[1],p[2]);}
  out.push(0x21,0xFF,11,...[...'NETSCAPE2.0'].map(c=>c.charCodeAt(0)),3,1,0,0,0);
  let prevIdx=null;
  for(let f=0;f<frames.length;f++){
    const px=frames[f], idx=new Uint8Array(tw*th);
    for(let i=0,j=0;i<idx.length;i++,j+=3) idx[i]=near(px[j],px[j+1],px[j+2]);
    // only the part that changed since the previous frame
    let x0=0,y0=0,x1=tw-1,y1=th-1;
    if(prevIdx){ x0=tw;y0=th;x1=-1;y1=-1;
      for(let y=0;y<th;y++) for(let x=0;x<tw;x++) if(idx[y*tw+x]!==prevIdx[y*tw+x]){if(x<x0)x0=x;if(x>x1)x1=x;if(y<y0)y0=y;if(y>y1)y1=y;}
      if(x1<0){x0=y0=0;x1=y1=0;} }
    const w=x1-x0+1,h=y1-y0+1, sub=new Uint8Array(w*h);
    for(let y=0;y<h;y++) for(let x=0;x<w;x++){const k=(y+y0)*tw+x+x0; sub[y*w+x]=(prevIdx&&idx[k]===prevIdx[k])?255:idx[k];}
    out.push(0x21,0xF9,4,(1<<2)|(prevIdx?1:0)); u16(Math.max(2,Math.round(delays[f]/10))); out.push(255,0);
    out.push(0x2C); u16(x0); u16(y0); u16(w); u16(h); out.push(0);
    lzwEncode(sub,8,out);
    prevIdx=idx;
  }
  out.push(0x3B);
  return new Uint8Array(out);
}

// the whole job; progress(text) gets updates
async function shrinkGif(buf,maxBytes,progress){
  progress('Reading the GIF...');
  const g=gifDecode(buf);
  if(!g.frames.length) throw 'no frames';
  const H=+(document.getElementById('gifh')||{value:170}).value;
  let s=Math.min(1,320/g.w,H/g.h), drop=1;
  for(let tries=0;tries<8;tries++){
    const tw=Math.max(8,Math.round(g.w*s)), th=Math.max(8,Math.round(g.h*s));
    const frames=[],delays=[];
    for(let i=0;i<g.frames.length&&frames.length<(maxBytes>1500000?600:200);i+=drop){
      let dl=0; for(let j=i;j<Math.min(i+drop,g.frames.length);j++) dl+=g.frames[j].delay;
      frames.push(scaleFrame(g.frames[i].rgba,g.w,g.h,tw,th)); delays.push(dl);
      if(frames.length%10==0){progress('Shrinking to fit the screen... frame '+frames.length); await new Promise(r=>setTimeout(r,0));}
    }
    progress('Packing it up...'); await new Promise(r=>setTimeout(r,0));
    const out=encodeGif(frames,tw,th,delays,makePalette(frames));
    if(out.length<=maxBytes) return out;
    if(drop<4) drop*=2; else s*=0.8;          // too big: fewer frames first, then smaller
  }
  throw 'too big';
}
</script>
<script>
const $=id=>document.getElementById(id), q=s=>document.querySelector(s);
const esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
// blurred boxes: the eye shows or hides what's in them
document.querySelectorAll('.eye').forEach(b=>b.onclick=()=>{const i=b.previousElementSibling;
  if(i.type=='password'){i.type='text';i.dataset.pw=1;} else if(i.dataset.pw){i.type='password';}
  else i.classList.toggle('blur');});
if($('netpick')){ if(!$('netpick').options[1]) $('netpick').style.display=$('netpick').previousElementSibling.style.display='none';
  $('netpick').onchange=e=>{if(e.target.value) q('[name=ssid]').value=e.target.value;}; }
// show only what belongs to the chosen mode
if($('btforget'))$('btforget').onclick=()=>{if(confirm('Forget every computer paired with the buttons? You will need to pair again.'))fetch('/btforget',{method:'POST'}).then(()=>alert('Done. Pair again from your computer\'s Bluetooth settings.'));};
if($('updgo'))$('updgo').onclick=()=>{const f=$('updf').files[0],m=$('updmsg');if(!f){m.textContent='Choose the update file first.';return;}
  const x=new XMLHttpRequest(),d=new FormData();d.append('f',f);
  x.upload.onprogress=e=>{if(e.lengthComputable)m.textContent='Sending... '+Math.round(e.loaded*100/e.total)+'% (keep this page open)';};
  x.onload=()=>{m.innerHTML=x.status==200?'<b>Updated!</b> The display is restarting. Reload this page in 20 seconds.':x.responseText;};
  x.onerror=()=>{m.textContent='The connection dropped. If the screen says Updating, wait for it; otherwise try again.';};
  x.open('POST','/update');x.send(d);};
if($('recal'))$('recal').onclick=()=>{if(confirm('The display will restart and ask you to tap 3 dots.'))fetch('/recal',{method:'POST'});};
function mode(){const m=q('[name=mode]:checked'); document.body.dataset.mode=m?m.value:'0';}
document.querySelectorAll('[name=mode]').forEach(r=>r.onchange=mode); mode();
const sp=document.getElementById('srvpick');
if(sp)sp.onchange=()=>document.querySelectorAll('.srvh').forEach(e=>e.style.display=e.dataset.s==sp.value?'':'none');

// live status, with what to do about it
const ST=[
 ['','Loading your friends...','It can take up to a minute after starting.'],
 ['good','Working',''],
 ['warn','Wi-Fi disconnected','Reconnecting by itself. If it keeps happening, move the display closer to the router.'],
 ['bad','Steam rejected the API key','Your key is wrong or was revoked. See <b>Help</b> below.'],
 ['bad','Your friends list is private','Set Friends List to Public on Steam. See <b>Help</b> below.'],
 ['bad','Couldn\'t find that Steam profile','Paste your full profile link above. See <b>Help</b> below.'],
 ['bad','Can\'t reach Steam','Retrying by itself. See <b>Help</b> below.']];
const SP=[
 ['warn','Not logged in to Spotify','Follow the steps in the <b>Spotify</b> box below.'],
 ['','Logging in...',''],
 ['','Connecting to Spotify...','Play something on any device.'],
 ['good','Working',''],
 ['warn','Wi-Fi disconnected','Reconnecting by itself.'],
 ['bad','Can\'t reach Spotify','Retrying by itself. See <b>Help</b> below.'],
 ['bad','Spotify said no','It needs Spotify Premium, and the app must be made with the same Spotify account. See <b>Help</b> below.']];
function ago(s){return s<60?'just now':s<3600?Math.round(s/60)+' min ago':Math.round(s/3600)+' h ago'}
function status(){fetch('/status').then(r=>r.json()).then(d=>{
  if(d.spmsg!==undefined&&$('spmsg'))$('spmsg').textContent=d.spmsg;
  if($('spout'))$('spout').style.display=d.login?'':'none';
  if(d.setup)return;
  const box=$('st'); box.style.display='';
  const tech='<p class=hint style="opacity:.75">Now: '+esc(d.stage||'starting')+' ('+d.for+' s) &middot; running '+d.up+' s &middot; memory '+d.mem+'K / '+d.blk+'K</p>';
  let h, t;
  if($('btst'))$('btst').innerHTML=!d.bton?'Bluetooth keys are off.':d.btc?'&#9679; Connected to your computer.':'Not paired yet: on your computer open <b>Bluetooth settings &rarr; Add device</b> and pick <b>AUDISTAT Deck</b>.';
  if(d.mode==3){ const V=[['','Loading players...','Fetching stats for everyone you follow.'],['good','Working',''],['bad','No Wi-Fi','Check the Wi-Fi name and password.'],
      ['bad','Add your API key','Paste the server\'s API key in Server stats below and press Save.'],['bad','That API key didn\'t work','Make a new one in the game and paste it again.'],
      ['bad','No players yet','Add some players to follow below.'],['bad','Can\'t reach the server','Retrying by itself. '+(d.diag?'Check: '+esc(d.diag):'')],
      ['warn','Waiting for the hourly limit','The key used all its lookups for this hour. It carries on by itself in a few minutes.']];
    t=V[d.vs]||V[0]; h='<b class=t>'+t[1]+'</b><p class=hint>'+t[2]+(d.vs==1?d.nl+' of '+d.np+' players loaded, '+d.non+' online, '+d.nh+' heads':'')+'</p>'+(d.stage?'<p class=hint>Now: '+esc(d.stage)+'</p>':''); }
  else if(d.mode==2){ t=['good','Working','']; h='<b class=t>Working</b><p class=hint>Buttons only. Free storage: '+d.fsfree+' KB &middot; memory '+d.mem+'K / '+d.blk+'K</p>'; }
  else if(d.mode==1){ t=SP[d.sp]||SP[2]; h='<b class=t>'+t[1]+'</b><p class=hint>'+t[2]+'</p>';
    if(d.sp==3) h='<b class=t>'+(d.playing?'Playing':'Working')+'</b><p class=hint>'+(d.title?esc(d.title)+' &middot; '+esc(d.artist):'Nothing playing right now.')+'</p>'
      +(d.fresh>=0?'<p class=hint style="opacity:.75">Checked Spotify '+(d.fresh<2?'just now':d.fresh+' s ago')+' (took '+d.pollms+' ms)</p>':'');
    if(d.sp==5&&d.diag) h+='<p class=hint>Check: '+esc(d.diag)+'</p>';
    if(d.sp!=3) h+=tech;
  } else { t=ST[d.s]||ST[0]; h='<b class=t>'+t[1]+'</b><p class=hint>'+t[2]+'</p>';
    if(d.s==1)h='<b class=t>Working</b><p class=hint>'+d.online+' of '+d.friends+' friends online'+(d.ago>=0?', updated '+ago(d.ago):'')+'.</p>'
      +'<p class=hint style="opacity:.75">Profile pictures: '+d.pics+' loaded, Steam listed '+d.known+'. Last one: '+esc(d.pic)+' &middot; memory '+d.mem+'K / '+d.blk+'K</p>';
    if(d.s==6){h+='<p class=hint>'+(d.code==-100?'Steam\'s reply was cut short.':d.code>0?'Steam answered with code '+d.code+'.':'Connection error '+d.code+'.')+'</p>';
      if(d.diag)h+='<p class=hint>Check: '+esc(d.diag)+'</p>';}
    if(d.s!=1)h+=tech; }
  box.className=t[0]; $('stx').innerHTML=h;}).catch(()=>{});}
status(); setInterval(status,4000);

// Spotify login
if($('splogin')){
  $('splogin').onclick=e=>{const id=$('spid').value.trim();
    if(id.length<20){e.preventDefault(); $('spmsg').textContent='Paste your Client ID above first.'; return;}
    $('splogin').href='/splogin?id='+encodeURIComponent(id);};
  $('spgo').onclick=()=>{const u=$('spurl').value.trim(); if(!u){$('spmsg').textContent='Paste the address first.';return;}
    $('spmsg').textContent='Sending...';
    fetch('/spcode',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'u='+encodeURIComponent(u)})
      .then(()=>{$('spurl').value='';setTimeout(status,1500);}).catch(()=>$('spmsg').textContent='The display didn\'t answer. Try again.');};
  $('spout').onclick=()=>fetch('/splogout',{method:'POST'}).then(()=>setTimeout(status,500));
}

// pictures and GIFs talk to the display directly, so nothing typed above is lost
const msg=t=>$('bgmsg').textContent=t, theme=q('[name=theme]'), ss=q('[name=sstype]');
const showDim=()=>$('dimv').textContent=Math.round($('dim').value/2.2)+'%';
showDim(); $('dim').oninput=showDim;
$('dim').onchange=()=>fetch('/dim?v='+$('dim').value,{method:'POST'}).then(()=>msg('Darkness updated.')).catch(()=>msg('The display didn\'t answer. Try again.'));
$('del').onclick=()=>fetch('/bgdel?js=1',{method:'POST'}).then(()=>{msg('Picture removed.');if(theme.value=='6')theme.value='0';});
$('up').onsubmit=e=>{
  e.preventDefault(); const f=$('pic').files[0]; if(!f){msg('Choose a picture first.');return;}
  if(/\.gif$/i.test(f.name)||f.type=='image/gif'){                 // a GIF belongs in the screensaver box, where it moves
    if($('gifup')){ const dt=new DataTransfer(); dt.items.add(f); $('giff').files=dt.files; $('gifup').requestSubmit();
      msg('That\'s a GIF, so it went to the Screensaver GIF box, where it animates.'); $('gifbox').scrollIntoView({behavior:'smooth'}); return; }
    msg('GIFs can only move as the Spotify screensaver. As a background, only its first picture is used.');
  }
  msg('Preparing picture...');
  const img=new Image(); img.onload=()=>{
    const W=640,H=340,c=document.createElement('canvas'); c.width=W; c.height=H;
    const s=Math.max(W/img.width,H/img.height), w=img.width*s, h=img.height*s;
    c.getContext('2d').drawImage(img,(W-w)/2,(H-h)/2,w,h); URL.revokeObjectURL(img.src);
    c.toBlob(b=>{const d=new FormData(); d.append('f',b,'bg.jpg'); msg('Uploading...');
      fetch('/bg?js=1',{method:'POST',body:d}).then(r=>{if(!r.ok)throw 0; msg('Picture uploaded! It\'s on the screen now.'); theme.value='6';})
      .catch(()=>msg('Upload failed. Try again.'));},'image/jpeg',0.85);
  };
  img.onerror=()=>msg('That file isn\'t a picture this browser can open. Try a JPG or PNG.');
  img.src=URL.createObjectURL(f);
};
if($('gifup')){
  const gm=t=>$('gifmsg').textContent=t;
  $('gifup').onsubmit=async e=>{e.preventDefault(); const f=$('giff').files[0];
    if(!f){gm('Choose a GIF first.');return;}
    if(!/\.gif$/i.test(f.name)&&f.type!='image/gif'){gm('That isn\'t a GIF file.');return;}
    let data=await f.arrayBuffer(); const v=new DataView(data), w=v.getUint16(6,true), h=v.getUint16(8,true);
    const MAX=+$('gifmax').value, H=+$('gifh').value;
    if(MAX<20000){gm('The display\'s storage is full. Remove some button pictures, or put in an SD card.');return;}
    if(data.byteLength>MAX||w>320||h>H){                   // too big for the screen or the storage: shrink it here first
      try{ data=await shrinkGif(data,MAX,gm); }
      catch(x){ gm(x=='too big'?'That GIF is too long to fit, even shrunk. Try a shorter one.':'That GIF couldn\'t be read. Try another one.'); return; }
    }
    const d=new FormData(); d.append('f',new Blob([data],{type:'image/gif'}),'saver.gif');
    gm('Uploading '+Math.round(data.byteLength/1024)+' KB...');
    fetch('/gif',{method:'POST',body:d}).then(r=>r.text().then(t=>{if(!r.ok)throw t;
      gm($('gifh').value=='240'?'GIF uploaded! Hold your finger on the screen for 1 second to preview it.':'GIF uploaded! Hold BOOT for 1 second to preview it.'); ss.value='4';}))
    .catch(t=>gm(typeof t=='string'&&t?t:'Upload failed. Try again.'));};
  $('gifdel').onclick=()=>fetch('/gifdel',{method:'POST'}).then(()=>{gm('GIF removed.'); if(ss.value=='4')ss.value='0';});
}
</script>
<section><h2>Help</h2>
<div class=m1>
<details><summary>The page after logging in to Spotify doesn't load</summary>
<p>That's normal! The address bar now holds a one-time code. Copy the <b>whole address</b> (it starts with http://127.0.0.1:8888/callback?code=...), paste it into the <b>Spotify</b> box above and press <b>Connect</b>.</p></details>
<details><summary>Spotify says "INVALID_CLIENT: Invalid redirect URI"</summary><ol>
<li>Open your app on <a href=https://developer.spotify.com/dashboard target=_blank>developer.spotify.com/dashboard</a> and press <b>Edit</b>.</li>
<li>Under <b>Redirect URIs</b> add exactly <code>http://127.0.0.1:8888/callback</code> and press <b>Save</b>.</li>
<li>Press <b>Log in with Spotify</b> again.</li></ol></details>
<details><summary>"Spotify said no"</summary><ol>
<li>Spotify only lets apps like this work with <b>Spotify Premium</b>.</li>
<li>Log in with the <b>same Spotify account</b> you made the app with. (Or add the other account under your app's <b>User Management</b>; Spotify allows up to 5.)</li></ol></details>
<details><summary>"Can't reach Spotify"</summary>
<p>Look at the <b>Check</b> line in the status box: <b>signal</b> lower than -75 means move closer to the router; <b>server FAIL</b> with <b>web ok</b> means your network blocks Spotify; both FAIL means nothing gets through, so restart the router.</p></details>
<details><summary>Music is playing but the display says nothing is</summary>
<p>A Spotify <b>Private session</b> hides what you play from apps. Turn it off in Spotify's settings. Some speakers and TVs also don't report what they play.</p></details>
</div>
<div class=m0>
<details><summary>"Steam rejected the API key"</summary><ol>
<li>Open <a href=https://steamcommunity.com/dev/apikey target=_blank>steamcommunity.com/dev/apikey</a> and log in.</li>
<li>Copy the key (32 letters and numbers). If you revoked it, make a new one.</li>
<li>Paste it into <b>Steam Web API key</b> above and press Save.</li></ol></details>
<details><summary>"Your friends list is private"</summary><ol>
<li>On Steam: your profile &rarr; <b>Edit Profile</b> &rarr; <b>Privacy Settings</b>.</li>
<li>Set <b>Friends List</b> to <b>Public</b>. (Game details should be Public too, or games won't show.)</li>
<li>The display picks it up within a minute.</li></ol></details>
<details><summary>"Couldn't find that Steam profile"</summary><ol>
<li>On Steam, open your profile, right-click the page and choose <b>Copy Page URL</b>.</li>
<li>Paste the whole link into <b>Your Steam profile</b> above and press Save.</li></ol></details>
<details><summary>"Can't reach Steam"</summary>
<p>The display couldn't open a secure connection to Steam. It retries by itself. Look at the <b>Check</b> line in the status box:</p><ol>
<li><b>signal</b> lower than -75: the display is too far from the router. Move it closer.</li>
<li><b>name FAIL</b>: your router can't look up Steam's address. Check the Wi-Fi has internet, or restart the router.</li>
<li><b>server FAIL</b> but <b>web ok</b>: your network blocks Steam (school or work Wi-Fi often does). Try another network or a phone hotspot.</li>
<li><b>server FAIL</b> and <b>web FAIL</b>: the display can't get anything through. Move it closer to the router, or restart the router.</li>
<li><b>memory</b> second number under 50K: remove the background picture and unplug and replug the display.</li></ol></details>
<details><summary>Friends show as offline, or games don't show</summary>
<p>Friends set to <b>Invisible</b> always look offline. Friends whose <b>Game details</b> are private won't show a game. That's Steam's rule, not the display.</p></details>
</div>
<details><summary>Can't open this page</summary>
<ul><li>After saving or updating, the display restarts. Give it <b>about 30 seconds</b> before reloading.</li>
<li><b>audistat.local</b> doesn't work on every phone, PC or network. Use the display's <b>number address</b> instead (like <b>http://192.168.1.42</b>). It shows in the pop-up for a few seconds when the display starts, and at the bottom of this page. Bookmark it.</li>
<li>Turn off any VPN in your browser or on your computer. A VPN hides devices on your home network.</li>
<li>Your phone or computer has to be on the same Wi-Fi as the display.</li>
<li>Still nothing after a minute? Unplug the display, plug it back in, and wait 30 seconds.</li>
<li>During setup it's at <b>192.168.4.1</b> while you're joined to <b>AUDISTAT-Setup</b>. Hold the BOOT button for 5 seconds to go back to setup.</li></ul></details>
</section>
<footer><span id=addr></span>AUDISTAT <span id=ver></span> by DXXTHLY &middot; logs nothing, shares nothing<br><a href=https://github.com/DXXTHLY target=_blank>GitHub</a>&middot;<a href=https://discord.com/invite/dg43fxqKPq target=_blank>Discord</a></footer>
</main></body></html>)HTML";

static String esc(const String& s) {
  String o;
  for (char c : s) { if (c == '<') o += "&lt;"; else if (c == '"') o += "&quot;"; else if (c == '&') o += "&amp;"; else o += c; }
  return o;
}
static void jstr(String& o, const char* key, const char* v) {       // "key":"value" with JSON escaping
  o += '"'; o += key; o += "\":\"";
  for (const char* p = v; *p; p++) {
    char c = *p;
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  o += "\",";
}
static void jnum(String& o, const char* key, long v) { o += '"'; o += key; o += "\":"; o += String(v); o += ','; }

static String opt(const char* value, const char* label, bool sel) {
  return String("<option value=\"") + value + "\"" + (sel ? " selected" : "") + ">" + label + "</option>";
}
// a text box whose contents are blurred until the eye next to it is tapped
static String secret(const char* name, const char* id, const String& value, const char* placeholder, bool password = false) {
  return String("<div class=sec><input type=") + (password ? "password" : "text class=blur") + " name=" + name +
         (id ? String(" id=") + id : String("")) + " autocomplete=off placeholder=\"" + placeholder + "\" value=\"" + esc(value) +
         "\"><button type=button class=eye title=\"Show / hide\">&#128065;</button></div>";
}
static String check(const char* name, const char* label, bool on, const char* cls = nullptr) {
  return String("<label class=\"check") + (cls ? String(" ") + cls : String("")) + "\"><input type=checkbox name=" + name + (on ? " checked" : "") + ">" + label + "</label>";
}
static String hours(const char* name, uint8_t sel) {
  String s = String("<select name=") + name + ">";
  for (uint8_t h = 0; h < 24; h++) { char b[12]; snprintf(b, sizeof(b), "%02u:00", h); s += opt(String(h).c_str(), b, h == sel); }
  return s + "</select>";
}

static const char* const ZONES[][2] = {
  { "EST5EDT,M3.2.0,M11.1.0", "US Eastern" },          { "CST6CDT,M3.2.0,M11.1.0", "US Central" },
  { "MST7MDT,M3.2.0,M11.1.0", "US Mountain" },         { "MST7", "US Arizona" },
  { "PST8PDT,M3.2.0,M11.1.0", "US Pacific" },          { "AKST9AKDT,M3.2.0,M11.1.0", "Alaska" },
  { "HST10", "Hawaii" },                                { "<-03>3", "Brazil (Sao Paulo)" },
  { "GMT0BST,M3.5.0/1,M10.5.0", "UK / Ireland" },       { "CET-1CEST,M3.5.0,M10.5.0/3", "Central Europe" },
  { "EET-2EEST,M3.5.0/3,M10.5.0/4", "Eastern Europe" }, { "MSK-3", "Moscow" },
  { "IST-5:30", "India" },                              { "<+07>-7", "Thailand / Vietnam" },
  { "CST-8", "China / Singapore / Philippines" },       { "JST-9", "Japan / Korea" },
  { "AEST-10AEDT,M10.1.0,M4.1.0/3", "Australia East" }, { "NZST-12NZDT,M9.5.0,M4.1.0/3", "New Zealand" },
  { "UTC0", "UTC" },
};
static const char* const THEME_LIST[] = { "Steam blue", "Midnight", "Synthwave", "Ocean", "Ember", "Mono", "My picture" };
static const char* const SAVER_LIST[] = { "Stars + clock", "Bouncing clock", "Matrix rain", "Floating album art", "My GIF", "Nothing (screen off)" };

struct Piece {                                    // collects a little HTML, then sends it on
  String b;
  Piece& operator+=(const String& s) { b += s; if (b.length() > 900) flush(); return *this; }
  Piece& operator+=(const char* s) { b += s; if (b.length() > 900) flush(); return *this; }
  void flush() { if (b.length()) server.sendContent(b); b = ""; }
};

static void send_page(const char* notice = nullptr) {
  // Sent in small pieces as it's built, so the page never needs a big block of memory
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html", "");
  server.sendContent_P(PAGE_TOP);
  Piece h;
  if (notice) h += String("<div class=ok>") + notice + "</div>";
  h += "<form method=post action=/save>";

  h += "<section><h2>What should AUDISTAT show?</h2><div class=modes>";
  h += String("<label><input type=radio name=mode value=0") + (cfg.mode == MODE_STEAM ? " checked" : "") + "><span>Steam Friends<small>who's online and playing</small></span></label>";
  h += String("<label><input type=radio name=mode value=1") + (cfg.mode == MODE_SPOTIFY ? " checked" : "") + "><span>Spotify<small>what you're listening to</small></span></label>";
  if (has_touch())
    h += String("<label><input type=radio name=mode value=2") + (cfg.mode == MODE_NONE ? " checked" : "") + "><span>Buttons<small>like a Stream Deck</small></span></label>";
#if AUDISTAT_SERVER_EDITION
  h += String("<label><input type=radio name=mode value=3") + (cfg.mode == MODE_SERVER ? " checked" : "") + "><span>Server stats<small>players you follow</small></span></label>";
#endif
  h += "</div>";
  if (has_touch()) h += "<p class=hint>Pick one. This ESP32 doesn't have the memory to run the buttons (Bluetooth) at the same time as Steam or Spotify. "
                       "With Steam or Spotify, tapping the screen does what the BOOT button does.</p>";
  h += "</section>";
  if (has_touch() && !setup_mode) {
    h += "<section class=m2><h2>Buttons</h2><p class=hint>Tap the screen and your buttons show up. They press keys on your computer over Bluetooth: media keys, shortcuts, F13-F24 for Discord or OBS, or typed text.</p>";
    h += "<a class=btn href=/deck>Edit your buttons</a>";
    h += "<p class=hint>Your computer sees it as a Bluetooth keyboard called <b>" KEYS_NAME "</b>.</p>";
    h += "<label>Go back from the buttons after</label><select name=dback>";
    for (int t : { 5, 10, 20, 60, 0 }) h += opt(String(t).c_str(), t ? (String(t) + " seconds").c_str() : "Never (tap BOOT to hide)", cfg.deck_back == t);
    h += "</select><p class=hint>How long your buttons stay up after your last touch, before the screen goes back to Steam, Spotify or the clock. This is separate from the screensaver.</p><p class=hint id=btst></p>";
    h += "<button type=button class=ghost id=btforget>Forget paired computers</button></section>";
  }

  h += "<section><h2>Wi-Fi</h2><label>Network name</label>" + secret("ssid", nullptr, cfg.ssid, "");
  h += "<p class=hint>Networks nearby:</p><select id=netpick><option value=\"\">choose...</option>" + networks + "</select>";
  h += String("<label>Password</label>") + secret("pass", nullptr, "", cfg.pass.length() ? "saved - leave empty to keep" : "", true);
  h += "<p class=hint>2.4 GHz networks only.</p></section>";

  h += "<section class=m0><h2>Steam</h2><label>Your Steam profile</label>";
  h += secret("profile", nullptr, cfg.profile, "profile link, custom URL name or 17-digit ID");
  h += "<p class=hint>Paste your profile link from Steam, e.g. steamcommunity.com/id/yourname</p>";
  h += String("<label>Steam Web API key</label>") + secret("key", nullptr, "", cfg.key.length() ? "saved - leave empty to keep" : "32 letters and numbers", true);
  h += "<p class=hint>Get one free at <a href=https://steamcommunity.com/dev/apikey target=_blank>steamcommunity.com/dev/apikey</a> (any domain name works, e.g. localhost).</p></section>";

#if AUDISTAT_SERVER_EDITION
  h += "<section class=m3><h2>Server stats</h2><label>Server</label><select name=srv id=srvpick>";
  for (int i = 0; i < NSERVERS; i++) h += opt(String(i).c_str(), SERVERS[i].label, cfg.srv == i);
  h += "</select><label>API key</label>" + secret("srvkey", nullptr, "", cfg.srv_key.length() ? "saved - leave empty to keep" : "paste it here", true);
  for (int i = 0; i < NSERVERS; i++)              // how to get a key, for each choice (the list above picks which one shows)
    h += String("<p class=\"hint srvh\" data-s=") + i + (cfg.srv == i ? "" : " style=display:none") + ">" + SERVERS[i].key_help + " It stays on this display.</p>";
  h += "<div class=srvh data-s=0" + String(cfg.srv == 0 ? "" : " style=display:none") + "><label>Your DonutStats plan</label><select name=srvrate>";
  for (int r : { 60, 1000, 10000 }) h += opt(String(r).c_str(), r == 60 ? "Free (60 lookups an hour)" : r == 1000 ? "Basic (1,000 an hour)" : "Pro (10,000 an hour)", cfg.srv_rate == r);
  h += "</select><p class=hint>Each player is one lookup. AUDISTAT spreads them out so you never go over";
  if (cfg.srv == 0 && running_mode == MODE_SERVER && nsplayers) {
    uint32_t m = (srv_cycle_secs() + 30) / 60;
    h += String(": right now each of your ") + nsplayers + " players updates about every " + (m <= 1 ? String("minute") : String(m) + " minutes");
  }
  h += ".</p></div>";
  h += "<label>Players to follow (up to 16)</label><textarea name=srvpl rows=8 spellcheck=false autocapitalize=off placeholder=\"one per line: Nickname username\">" + esc(cfg.srv_players) + "</textarea>";
  h += "<p class=hint>One per line. Their Minecraft username, or a name to show and then the username, like <b>DXXTHLY contactx</b>.</p>";
  h += "<label>Seconds per player</label><select name=srvsecs>";
  for (int t : { 5, 8, 12, 20, 30 }) h += opt(String(t).c_str(), (String(t) + " seconds").c_str(), cfg.srv_secs == t);
  h += "</select><label>Leaderboard ranks by</label><select name=srvrank>";
  const uint8_t RANKS[] = { ST_MONEY, ST_SHARDS, ST_KILLS, ST_COUNT, ST_PLAYTIME, ST_MOBS, ST_BROKEN, ST_PLACED };
  for (uint8_t r : RANKS)
    if (r == ST_COUNT ? (srv_def().stats & 1 << ST_KILLS) && (srv_def().stats & 1 << ST_DEATHS) : srv_def().stats & 1 << r)
      h += opt(String(r).c_str(), r == ST_COUNT ? "K/D" : stat_label(r), cfg.srv_rank == r);
  h += "</select>";
  h += check("srvakill", "Pop-up when someone gets kills", cfg.srv_al_kill);
  h += check("srvaon", "Pop-up when someone comes online", cfg.srv_al_on);
  h += check("srvaoff", "Pop-up when someone goes offline", cfg.srv_al_off);
  h += "<p class=hint>Online and offline pop-ups only work with a key from <b>/api</b> in the game. DonutStats doesn't say who's online.</p>";
  h += "<p class=hint>Fan-made. Not affiliated with or endorsed by any server.</p></section>";
#endif
  h += "<section class=m1><h2>Spotify</h2><p class=hint>One-time setup, about 3 minutes. Spotify only allows this with <b>Spotify Premium</b>.</p><ol class=steps>";
  h += "<li>Open <a href=https://developer.spotify.com/dashboard target=_blank>developer.spotify.com/dashboard</a>, log in and press <b>Create app</b>.</li>";
  h += "<li>Name and description: anything (like <i>AUDISTAT</i>). Under <b>Redirect URIs</b> add exactly <code>" SP_REDIRECT "</code> and press <b>Add</b>.</li>";
  h += "<li>Tick <b>Web API</b>, agree to the terms and press <b>Save</b>.</li>";
  h += "<li>Copy the app's <b>Client ID</b> and paste it here:</li></ol>";
  h += secret("spid", "spid", cfg.sp_client, "Client ID (32 letters and numbers)");
  h += "<p class=hint>That's all Spotify needs: no client secret, no outside websites. The login stays on this display.</p>";
  if (setup_mode) {
    h += "<p class=hint><b>Log in after setup:</b> press Save below. Once AUDISTAT is on your Wi-Fi, open <b>http://" HOST_NAME ".local</b> and come back to this box to log in.</p>";
  } else {
    h += "<ol class=steps start=5><li>Press the button, then <b>Agree</b> on Spotify:</li></ol>";
    h += "<a class=btn id=splogin href=/splogin target=_blank>Log in with Spotify</a>";
    h += "<ol class=steps start=6><li>You'll land on a page that <b>doesn't load</b> - that's normal! Copy the <b>whole address</b> from the address bar and paste it here:</li></ol>";
    h += "<div class=sec><input type=text class=blur id=spurl autocomplete=off placeholder=\"http://127.0.0.1:8888/callback?code=...\"><button type=button class=eye title=\"Show / hide\">&#128065;</button></div>";
    h += "<button type=button id=spgo>Connect</button><p class=hint id=spmsg></p>";
    h += "<button type=button class=ghost id=spout style=\"display:none\">Log out of Spotify</button>";
  }
  h += "</section>";

  if (!setup_mode) {
    h += "<section><h2>Screen</h2><p class=hint>Found: <b>" + String(lcd_name()) + "</b></p><label>Screen type</label><select name=lcd>";
    h += opt("0", "Find it by itself", cfg.lcd_type == LCD_AUTO);
    h += opt("1", "1.9\" built-in screen", cfg.lcd_type == LCD_19);
    h += opt("2", "2.8\" touch screen", cfg.lcd_type == LCD_28);
    h += "</select>";
    if (has_touch()) {
      h += "<label>Colours look wrong?</label><select name=lcdfix>";
      const char* FIX[] = { "They look right", "Inverted (like a negative)", "Red and blue swapped", "Both" };
      for (int i = 0; i < 4; i++) h += opt(String(i).c_str(), FIX[i], (cfg.lcd_fix & 3) == i);
      h += "</select>" + check("lcdmir", "The picture is mirrored (writing backwards)", cfg.lcd_fix & 4);
      h += "<button type=button class=ghost id=recal>Redo the touch setup</button>";
      h += store_sd() ? "<p class=hint>SD card: <b>" + String((uint32_t)(media_free() >> 20)) + " MB free</b>. Button pictures and the GIF are kept on it.</p>"
                      : String("<p class=hint>No SD card. Put one in the screen's slot (FAT32, up to 32 GB) for lots more room for button pictures and GIFs. Restart after putting it in.</p>");
    }
    h += "</section>";
  }
  if (upd_possible() && !setup_mode) {
    h += "<section><h2>Update AUDISTAT</h2><p class=hint>No cable or BOOT button needed. Pick the update file "
         "(<b>AUDISTAT.ino.bin</b> from Arduino's <b>Sketch &rarr; Export Compiled Binary</b>, or from the AUDISTAT website). "
         "Your settings and buttons stay.</p><input type=file id=updf accept=\".bin\"><button type=button id=updgo>Install update</button>"
         "<p class=hint id=updmsg></p>";
    if (has_touch()) h += "<p class=hint>Or copy the file onto the SD card, put the card in and restart, or use the update page on the AUDISTAT website over USB.</p>";
    h += "</section>";
  }
  h += "<section><h2>Look</h2><label>Colours</label><select name=theme>";
  for (int i = 0; i < 7; i++) h += opt(String(i).c_str(), THEME_LIST[i], cfg.theme == i);
  h += "</select>";
  h += check("spcol", "Take the colours from the album art", cfg.sp_colors, "m1");
  h += "<label>Brightness</label><input type=range name=bright min=10 max=255 value=" + String(cfg.bright) + ">";
  h += "<div class=m0><label>Seconds per page</label><select name=page>";
  for (int s : { 5, 8, 12, 20, 30 }) h += opt(String(s).c_str(), (String(s) + " s").c_str(), cfg.page_secs == s);
  h += "</select></div>";
  h += check("h24", "24-hour clock", cfg.h24);
  h += check("flip", "Turn screen upside down", cfg.flip);
  h += check("recent", "Show a \"recently online\" page", cfg.show_recent, "m0");
  h += check("night", "Dim the screen at night", cfg.night);
  h += "<div class=row><div><label>Night from</label>" + hours("nfrom", cfg.night_from) + "</div><div><label>until</label>" + hours("nto", cfg.night_to) + "</div></div>";
  h += "<label>Time zone</label><select name=tz>";
  for (auto& z : ZONES) h += opt(z[0], z[1], cfg.tz == z[0]);
  h += "</select></section>";

  h += "<section class=\"m1 sv\"><h2>Screensaver</h2><p class=hint>For Spotify and Just buttons (Steam always shows your friends). When nothing is playing a clock shows, then after the time below the screensaver takes over. Tap the screen any time for your buttons.</p>";
  h += "<label>Screensaver after</label><select name=ssafter>";
  for (int m : { 1, 2, 5, 10, 30, 0 }) h += opt(String(m).c_str(), m ? (String(m) + (m == 1 ? " minute" : " minutes")).c_str() : "Never (just the clock)", cfg.ss_after == m);
  h += "</select><label>Screensaver</label><select name=sstype>";
  for (int i = 0; i < 6; i++) h += opt(String(i).c_str(), SAVER_LIST[i], cfg.ss_type == i);
  h += has_touch() ? "</select><p class=hint>To preview it, hold your finger on the screen for 1 second.</p></section>"
                   : "</select><p class=hint>To preview it, hold the BOOT button for 1 second.</p></section>";

  h += "<section class=m0><h2>Pop-ups</h2>";
  h += check("aon", "A friend comes online", cfg.al_online);
  h += check("aplay", "A friend starts playing", cfg.al_play);
  h += check("astop", "A friend stops playing", cfg.al_stop);
  h += check("aoff", "A friend goes offline", cfg.al_offline);
  h += "</section><button>Save</button></form>";

  if (cfg.mode != MODE_STEAM || setup_mode) {
    h += "<section class=\"m1 sv\" id=gifbox><h2>Screensaver GIF</h2>";
    {
      // what fits: the browser shrinks the GIF to this before sending it
      size_t room = (size_t)min(media_free(), (uint64_t)GIF_MAX_SD);
      size_t limit = store_sd() ? min((size_t)GIF_MAX_SD, room) : min((size_t)GIF_MAX_BYTES, room > 40000 ? room - 40000 : 0);
      if (gif_available()) limit = store_sd() ? GIF_MAX_SD : GIF_MAX_BYTES;   // the old one is replaced, so its space comes back
      h += "<p class=hint>Any GIF, from GIPHY or anywhere. Big ones are shrunk to fit the screen (320 x " + String(gif_height()) +
           ") and up to " + String(limit / 1024) + " KB right here in your browser before they're sent." +
           (store_sd() ? " It's kept on the SD card." : has_touch() ? " Put an SD card in for much longer GIFs." : "") + "</p>";
      h += "<input type=hidden id=gifmax value=" + String(limit * 97 / 100) + "><input type=hidden id=gifh value=" + String(gif_height()) + ">";
    }
    h += "<form id=gifup><input type=file id=giff accept=\".gif,image/gif\" style=\"margin:10px 0\"><button class=ghost>Upload GIF</button></form>";
    h += "<button class=ghost id=gifdel type=button>Remove GIF</button><p class=hint id=gifmsg></p></section>";
  }

  h += "<section><h2>Background picture</h2><p class=hint>Any photo from your phone or computer. It's resized and fitted to the screen for you. Choose <b>My picture</b> under Colours to use it.</p>";
  h += "<form id=up method=post action=/bg enctype=multipart/form-data><input type=file id=pic name=f accept=\"image/*\" style=\"margin:10px 0\"><button class=ghost>Upload picture</button></form>";
  h += "<label>Darken picture <span id=dimv></span></label><input type=range id=dim min=0 max=220 value=" + String(cfg.bg_dim) + ">";
  h += "<button class=ghost id=del type=button>Remove picture</button><p class=hint id=bgmsg></p></section>";

  h += "<form method=post action=/reset onsubmit=\"return confirm('Erase all settings, logins and pictures from this display?')\"><button class=danger>Reset everything</button></form>";
  h.flush();
  server.sendContent_P(PAGE_BOTTOM);
  String ip = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String("");
  String tail = String("<script>document.getElementById('ver').textContent='v") + AUDISTAT_VER + "';";
  if (ip.length()) {
    tail += "document.getElementById('addr').innerHTML='This display: <a href=\"http://" + ip + "/\">http://" + ip + "</a> (bookmark it)<br>';";
    if (restart_at) tail += "setTimeout(()=>location.href='http://" + ip + "/',30000);";   // come back by itself after the restart
  }
  server.sendContent(tail + "</script>");
  server.sendContent("");
}

// ---------------------------------------------------------------- handlers
static void on_status() {
  String o = "{";
  jnum(o, "setup", setup_mode);
  jnum(o, "mode", setup_mode ? cfg.mode : running_mode);
  jstr(o, "stage", net_stage);
  jnum(o, "for", (millis() - net_stage_at) / 1000);
  jnum(o, "up", millis() / 1000);
  jnum(o, "mem", ESP.getFreeHeap() / 1024);
  jnum(o, "blk", ESP.getMaxAllocHeap() / 1024);
  jnum(o, "code", net_last_code);
  jstr(o, "diag", net_diag);
  jstr(o, "spmsg", sp_login_msg);
  jnum(o, "login", cfg.sp_refresh.length() > 0);
  jnum(o, "fsfree", (LittleFS.totalBytes() - LittleFS.usedBytes()) / 1024);
  jnum(o, "fstotal", LittleFS.totalBytes() / 1024);
  jnum(o, "sd", store_sd());
  jnum(o, "mfree", (uint32_t)(media_free() / 1024));
  jnum(o, "mtotal", (uint32_t)(media_total() / 1024));
  jnum(o, "upd", upd_possible());
  if (has_touch()) {
    jnum(o, "bton", keys_on());
    jnum(o, "btc", keys_connected());
    char c[8];
    auto hex = [&](const char* k, uint16_t v) { snprintf(c, sizeof(c), "#%02x%02x%02x", (v >> 11) << 3, ((v >> 5) & 63) << 2, (v & 31) << 3); jstr(o, k, c); };
    hex("ttop", theme().top); hex("tbot", theme().bottom); hex("tacc", accent());
  }
  if (running_mode == MODE_SPOTIFY && !setup_mode) {
    jnum(o, "sp", sp_status);
    {
      sp_lock();
      jstr(o, "title", np.active ? np.title : "");
      jstr(o, "artist", np.active ? np.artist : "");
      jnum(o, "playing", np.playing);
      jnum(o, "fresh", sp_last_ok ? (millis() - sp_last_ok) / 1000 : -1);
      jnum(o, "pollms", sp_poll_ms);
      sp_unlock();
    }
  } else if (running_mode == MODE_SERVER) {
    jnum(o, "vs", srv_status);
    int loaded = 0, on = 0, heads = 0;
    for (int i = 0; i < nsplayers; i++) { loaded += splayers[i].have; on += splayers[i].online; heads += splayers[i].head_ok; }
    jnum(o, "np", nsplayers); jnum(o, "nl", loaded); jnum(o, "non", on); jnum(o, "nh", heads);
  } else if (running_mode == MODE_STEAM || setup_mode) {
    uint32_t now = now_unix();
    jnum(o, "s", steam_status);
    jnum(o, "friends", nfriends);
    jnum(o, "online", norder);
    jnum(o, "ago", have_data && last_update && now >= last_update ? (long)(now - last_update) : -1);
    jnum(o, "pics", pictures_loaded());
    jnum(o, "known", pictures_known());
    jstr(o, "pic", pic_info);
  }
  o.remove(o.length() - 1);
  o += "}";
  server.send(200, "application/json", o);
}

static void on_dim() {
  cfg.bg_dim = constrain(server.arg("v").toInt(), 0, 220);
  cfg_save(); settings_changed = background_changed = true;
  server.send(200, "text/plain", "ok");
}

static void on_save() {
  bool restart = false;
  int m = server.arg("mode").toInt();
  uint8_t mode = m == 1 ? MODE_SPOTIFY : m == 2 && has_touch() ? MODE_NONE : m == 3 && AUDISTAT_SERVER_EDITION ? MODE_SERVER : MODE_STEAM;
  if (mode != cfg.mode) { cfg.mode = mode; restart = true; }          // the other mode starts fresh
  String ssid = server.arg("ssid"); ssid.trim();
  if (ssid.length() && ssid != cfg.ssid) { cfg.ssid = ssid; cfg.pass = server.arg("pass"); restart = true; }
  else if (server.arg("pass").length()) { cfg.pass = server.arg("pass"); restart = true; }
  String key = server.arg("key"); key.trim();
  if (key.length() && key != cfg.key) { cfg.key = key; restart |= cfg.mode == MODE_STEAM; }
  String profile = server.arg("profile"); profile.trim();
  if (profile.length() && profile != cfg.profile) { cfg.profile = profile; cfg.steamid = ""; restart |= cfg.mode == MODE_STEAM; }
  String spid = server.arg("spid"); spid.trim();
  if (spid != cfg.sp_client && server.hasArg("spid")) { cfg.sp_client = spid; cfg.sp_refresh = ""; }   // a different app needs a new login
  if (server.arg("tz") != cfg.tz) { cfg.tz = server.arg("tz"); restart = true; }
  cfg.theme      = constrain(server.arg("theme").toInt(), 0, 6);
  cfg.bright     = constrain(server.arg("bright").toInt(), 10, 255);
  if (server.hasArg("page")) cfg.page_secs = constrain(server.arg("page").toInt(), 3, 60);
  cfg.h24        = server.hasArg("h24");
  cfg.flip       = server.hasArg("flip");
  cfg.show_recent = server.hasArg("recent");
  cfg.night      = server.hasArg("night");
  cfg.night_from = server.arg("nfrom").toInt();
  cfg.night_to   = server.arg("nto").toInt();
  cfg.al_online  = server.hasArg("aon");
  cfg.al_play    = server.hasArg("aplay");
  cfg.al_stop    = server.hasArg("astop");
  cfg.al_offline = server.hasArg("aoff");
  cfg.sp_colors  = server.hasArg("spcol");
  if (server.hasArg("ssafter")) cfg.ss_after = constrain(server.arg("ssafter").toInt(), 0, 60);
#if AUDISTAT_SERVER_EDITION
  if (server.hasArg("srvpl")) {
    String pl = server.arg("srvpl"); pl.trim();
    String key = server.arg("srvkey"); key.trim();
    uint8_t sv = constrain(server.arg("srv").toInt(), 0, NSERVERS - 1);
    if (key.length() && key != cfg.srv_key) { cfg.srv_key = key; restart = true; }
    if (pl != cfg.srv_players || sv != cfg.srv) { cfg.srv_players = pl.length() ? pl : String(SRV_DEFAULT_PLAYERS); cfg.srv = sv; restart = true; }
    cfg.srv_secs = constrain(server.arg("srvsecs").toInt(), 3, 60);
    cfg.srv_rank = constrain(server.arg("srvrank").toInt(), 0, (int)ST_COUNT);
    if (server.hasArg("srvrate")) { uint16_t r = constrain(server.arg("srvrate").toInt(), 10, 10000); if (r != cfg.srv_rate) { cfg.srv_rate = r; restart = true; } }
    cfg.srv_al_on = server.hasArg("srvaon"); cfg.srv_al_off = server.hasArg("srvaoff"); cfg.srv_al_kill = server.hasArg("srvakill");
  }
#endif
  if (server.hasArg("sstype"))  cfg.ss_type  = constrain(server.arg("sstype").toInt(), 0, 5);
  if (server.hasArg("lcd")) {
    uint8_t t = constrain(server.arg("lcd").toInt(), 0, 2);
    if (t != cfg.lcd_type) { cfg.lcd_type = t; restart = true; }
  }
  if (server.hasArg("lcdfix")) {
    uint8_t f = constrain(server.arg("lcdfix").toInt(), 0, 3) | (server.hasArg("lcdmir") ? 4 : 0);
    if (f != cfg.lcd_fix) { cfg.lcd_fix = f; restart = true; }
  }
  if (server.hasArg("dback")) {
    cfg.deck_back = constrain(server.arg("dback").toInt(), 0, 60);

  }
  cfg_save();
  settings_changed = true;
  if (setup_mode || restart) {
    if (!cfg_ready()) {
      send_page(cfg.mode == MODE_NONE ? "Saved. Fill in your Wi-Fi to finish."
                : cfg.mode == MODE_SPOTIFY ? "Saved. Fill in your Wi-Fi and the Spotify Client ID to finish."
                                         : "Saved. Fill in your Wi-Fi, Steam profile and API key to finish.");
      return;
    }
    restart_at = millis() + 2500;
    send_page(setup_mode && cfg.mode == MODE_SPOTIFY
              ? "Saved! The display is restarting. Rejoin your normal Wi-Fi, then open http://" HOST_NAME ".local to log in to Spotify. "
                "If that doesn't load within a minute, use the number address the display shows when it starts."
              : "Saved! The display is restarting. This page comes back by itself in about 30 seconds. "
                "If it doesn't, use the address at the bottom of this page (or the one the display shows when it starts).");
  } else send_page("Saved!");
}

// ---- Spotify login
static void on_sp_login() {
  String id = server.arg("id"); id.trim();
  if (id.length() && id != cfg.sp_client) { cfg.sp_client = id; cfg.sp_refresh = ""; cfg_save(); }
  if (cfg.sp_client.length() < 20) {
    server.send(200, "text/html", "<body style='background:#0d1117;color:#fff;font:18px sans-serif;padding:30px'>Paste your Spotify Client ID into the settings page first.</body>");
    return;
  }
  server.sendHeader("Location", sp_login_url());
  server.send(302);
}
static void on_sp_code() { sp_submit(server.arg("u")); server.send(200, "text/plain", "ok"); }
static void on_sp_logout() { sp_logout(); strcpy(sp_login_msg, "Logged out."); server.send(200, "text/plain", "ok"); }

// ---- uploads
static File upload_file;
static void on_upload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) upload_file = LittleFS.open("/bg.jpg", "w");
  else if (up.status == UPLOAD_FILE_WRITE && upload_file) upload_file.write(up.buf, up.currentSize);
  else if (up.status == UPLOAD_FILE_END && upload_file) upload_file.close();
}
static void on_upload_done() {
  cfg.theme = 6;                                 // switch to "My picture"
  cfg_save();
  background_changed = settings_changed = true;
  if (server.hasArg("js")) server.send(200, "text/plain", "ok");
  else send_page("Picture uploaded!");
}
static void on_bg_delete() {
  LittleFS.remove("/bg.jpg");
  if (cfg.theme == 6) { cfg.theme = 0; cfg_save(); }
  background_changed = settings_changed = true;
  if (server.hasArg("js")) server.send(200, "text/plain", "ok");
  else send_page("Picture removed.");
}

static size_t gif_limit, gif_got;
static bool gif_too_big;
static void on_gif_upload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    gif_stop();                                  // the old one may be playing
    gif_changed = true;
    media().remove(gif_path());
    size_t free_now = (size_t)min(media_free(), (uint64_t)GIF_MAX_SD);
    gif_limit = store_sd() ? min((size_t)GIF_MAX_SD, free_now) : min((size_t)GIF_MAX_BYTES, free_now > 40000 ? free_now - 40000 : 0);   // leave room for album art
    gif_got = 0; gif_too_big = false;
    upload_file = media().open(gif_path(), "w");
  } else if (up.status == UPLOAD_FILE_WRITE && upload_file && !gif_too_big) {
    gif_got += up.currentSize;
    if (gif_got > gif_limit) { gif_too_big = true; upload_file.close(); media().remove(gif_path()); }
    else upload_file.write(up.buf, up.currentSize);
  } else if (up.status == UPLOAD_FILE_END && upload_file) upload_file.close();
}
static void on_gif_done() {
  if (gif_too_big || !gif_available()) {
    server.send(413, "text/plain", gif_too_big ? "That GIF doesn't fit in the display's storage. Try a shorter or smaller one."
                                               : "The upload didn't arrive. Try again.");
    return;
  }
  cfg.ss_type = 4;                               // switch to "My GIF"
  cfg_save();
  gif_changed = true;
  server.send(200, "text/plain", "ok");
}
static void on_gif_delete() {
  gif_stop();
  gif_changed = true;
  media().remove(gif_path());
  if (cfg.ss_type == 4) { cfg.ss_type = 0; cfg_save(); }
  server.send(200, "text/plain", "ok");
}

// ---- updates over Wi-Fi (boards installed with room for a second copy)
static bool upd_ok;
static void how_wifi() { upd_set_how("over Wi-Fi"); }
static void on_update_upload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) { how_wifi(); upd_ok = upd_begin(0, server.clientContentLength()); }
  else if (up.status == UPLOAD_FILE_WRITE && upd_ok) upd_ok = upd_write(up.buf, up.currentSize);
  else if (up.status == UPLOAD_FILE_END && upd_ok) upd_ok = upd_end();
  else if (up.status == UPLOAD_FILE_ABORTED && upd_ok) { upd_abort(); upd_ok = false; }
}
static void on_update_done() {
  if (!upd_ok) { server.send(400, "text/plain", upd_error()[0] ? upd_error() : "That update didn't work."); return; }
  server.send(200, "text/plain", "Updated! Restarting...");
  restart_at = millis() + 800;
}

// ---- buttons (2.8" touch screen)
static int arg_page() { return constrain(server.arg("p").toInt(), 0, DECK_PAGES - 1); }
static int arg_key()  { return constrain(server.arg("k").toInt(), 0, DECK_KEYS - 1); }
static void on_deck_page() {                  // stored gzipped (see extras/pack_deck_page.py); the browser unpacks it
  server.sendHeader("Content-Encoding", "gzip");
  server.send_P(200, "text/html", (const char*)DECK_PAGE_GZ, sizeof(DECK_PAGE_GZ));
}
static void on_deck_json() {                 // put the pieces back together, one at a time
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  String st = deck_style_json();
  int brace = st.lastIndexOf('}');
  server.sendContent(brace > 0 ? st.substring(0, brace) : String("{\"style\":{}"));
  server.sendContent(",\"keys\":[");
  for (int p = 0; p < DECK_PAGES; p++) { if (p) server.sendContent(","); server.sendContent(deck_page_json(p)); }
  server.sendContent("]}");
  server.sendContent("");
}
static void on_icons() {
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  String o = "{\"s\":[";
  for (int i = 0; i < NICONS; i++) { o += i ? ",\"" : "\""; o += ICON_SHAPES[i]; o += '"'; if (o.length() > 800) { server.sendContent(o); o = ""; } }
  o += "],\"n\":[";
  for (int i = 0; i < NICONS; i++) { o += i ? ",\"" : "\""; o += ICON_NAMES[i]; o += '"'; }
  o += "]}";
  server.sendContent(o);
  server.sendContent("");
}
static void on_deck_save() {                 // ?part=style or ?part=<page number>
  String part = server.arg("part");
  bool ok = part == "style" ? deck_save_style(server.arg("j")) : deck_save_page(part.toInt(), server.arg("j"));
  if (ok) server.send(200, "text/plain", "ok");
  else server.send(400, "text/plain", "Those buttons couldn't be saved.");
}
static uint8_t pic_bad;                  // 1 storage full, 2 picture arrived damaged
static void on_keypic_upload() {
  HTTPUpload& up = server.upload();
  char path[32]; deck_pic_path(path, arg_page(), arg_key());
  if (up.status == UPLOAD_FILE_START) {
    pic_bad = media_free() < KEY_W * KEY_H * 2 + (store_sd() ? 0 : 30000) ? 1 : 0;   // keep room for album art
    if (!pic_bad) { upload_file = media().open(path, "w"); if (!upload_file) pic_bad = 1; }
  } else if (up.status == UPLOAD_FILE_WRITE && upload_file) upload_file.write(up.buf, up.currentSize);
  else if (up.status == UPLOAD_FILE_END && upload_file) {
    size_t n = upload_file.size();
    upload_file.close();
    if (n != KEY_W * KEY_H * 2) { media().remove(path); pic_bad = 2; }
  }
}
static void on_keypic_done() {
  if (pic_bad == 2) { server.send(400, "text/plain", "The picture arrived damaged. Try again."); return; }
  if (pic_bad) {
    char m[160];
    snprintf(m, sizeof(m), "Not enough storage on the display (%u KB free of %u KB). Remove the GIF or some button pictures, or put in an SD card.",
             (unsigned)(media_free() / 1024), (unsigned)(media_total() / 1024));
    server.send(413, "text/plain", m);
    return;
  }
  deck_changed = true;
  server.send(200, "text/plain", "ok");
}
static void on_keypic_get() {
  char path[32]; deck_pic_path(path, arg_page(), arg_key());
  File f = media().open(path, "r");
  if (!f) { server.send(404, "text/plain", "none"); return; }
  server.streamFile(f, "application/octet-stream");
  f.close();
}
static void on_keypic_delete() {
  char path[32]; deck_pic_path(path, arg_page(), arg_key());
  media().remove(path);
  deck_changed = true;
  server.send(200, "text/plain", "ok");
}
static void on_deck_press() { deck_press(arg_page(), arg_key()); server.send(200, "text/plain", "ok"); }
static void on_bt_forget() { keys_forget(); server.send(200, "text/plain", "ok"); }
static void on_recal() {
  cfg.tc_ok = false;
  cfg_save_touch();
  server.send(200, "text/plain", "ok");
  restart_at = millis() + 800;
}

static void on_reset() {
  cfg_reset();
  LittleFS.remove("/deck.json");
  for (int p = 0; p < DECK_PAGES; p++) { char path[16]; sprintf(path, "/dp%d.json", p); LittleFS.remove(path); }
  for (int p = 0; p < DECK_PAGES; p++)
    for (int k = 0; k < DECK_KEYS; k++) { char path[32]; deck_pic_path(path, p, k); media().remove(path); }
  gif_stop();
  LittleFS.remove("/bg.jpg");
  LittleFS.remove("/art.jpg");
  media().remove(gif_path());
  server.send(200, "text/html", "<body style='background:#0d1117;color:#fff;font:18px sans-serif;padding:30px'>Everything erased. Restarting into setup...</body>");
  restart_at = millis() + 1500;
}
// Phones check special pages to detect a hotspot login: send them all to the setup page
static void on_other() {
  if (setup_mode) { server.sendHeader("Location", "http://192.168.4.1/"); server.send(302); }
  else server.send(404, "text/plain", "Not found");
}

static void routes() {
  server.on("/", HTTP_GET, []() { send_page(); });
  server.on("/save", HTTP_POST, on_save);
  server.on("/bg", HTTP_POST, on_upload_done, on_upload);
  server.on("/bgdel", HTTP_POST, on_bg_delete);
  server.on("/dim", HTTP_POST, on_dim);
  server.on("/gif", HTTP_POST, on_gif_done, on_gif_upload);
  server.on("/gifdel", HTTP_POST, on_gif_delete);
  server.on("/splogin", HTTP_GET, on_sp_login);
  server.on("/spcode", HTTP_POST, on_sp_code);
  server.on("/splogout", HTTP_POST, on_sp_logout);
  server.on("/status", HTTP_GET, on_status);
  server.on("/reset", HTTP_POST, on_reset);
  if (upd_possible()) server.on("/update", HTTP_POST, on_update_done, on_update_upload);
  if (has_touch()) {
    server.on("/deck", HTTP_GET, on_deck_page);
    server.on("/deck.json", HTTP_GET, on_deck_json);
    server.on("/icons", HTTP_GET, on_icons);
    server.on("/decksave", HTTP_POST, on_deck_save);
    server.on("/keypic", HTTP_POST, on_keypic_done, on_keypic_upload);
    server.on("/keypic", HTTP_GET, on_keypic_get);
    server.on("/keypicdel", HTTP_POST, on_keypic_delete);
    server.on("/deckpress", HTTP_POST, on_deck_press);
    server.on("/btforget", HTTP_POST, on_bt_forget);
    server.on("/recal", HTTP_POST, on_recal);
  }
  server.onNotFound(on_other);
  server.begin();
}

void portal_setup_mode() {
  setup_mode = true;
  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  WiFi.mode(WIFI_AP_STA);
  WiFi.disconnect();                             // don't keep trying an old network: it makes the hotspot drop out
  int n = WiFi.scanNetworks();
  for (int i = 0; i < n && i < 20; i++) networks += "<option>" + esc(WiFi.SSID(i)) + "</option>";
  WiFi.scanDelete();
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  WiFi.softAP(SETUP_AP_NAME, nullptr, 1);
  WiFi.setSleep(false);                          // answer the phone straight away
  WiFi.setTxPower(WIFI_POWER_19_5dBm);
  dns.start(53, "*", WiFi.softAPIP());
  routes();
}
void portal_home_mode() {
  setup_mode = false;
  MDNS.begin(HOST_NAME);
  MDNS.addService("http", "tcp", 80);
  routes();
}
void portal_loop() {
  if (setup_mode) dns.processNextRequest();
  server.handleClient();
}
