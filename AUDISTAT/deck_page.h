// deck_page.h - the button editor at http://audistat.local/deck
// The preview draws the buttons the same way the screen does, using the same
// icon shapes (fetched from /icons), so what you see here is what you get.
#pragma once
#include <Arduino.h>

static const char DECK_PAGE[] PROGMEM = R"HTML(<!doctype html><html><head>
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>AUDISTAT buttons</title><style>
:root{--a:#a78bfa}
body{margin:0;background:#0d1117;color:#c9d1d9;font:16px -apple-system,Segoe UI,Roboto,sans-serif}
main{max-width:560px;margin:auto;padding:18px}
h1{color:#fff;font-size:26px;letter-spacing:.06em;margin:8px 0 2px}h1 span{color:var(--a)}
.sub{color:#8b949e;margin:0 0 16px}.sub a{color:var(--a)}
section{background:#161b22;border:1px solid #21262d;border-radius:12px;padding:14px 16px;margin:0 0 14px}
h2{font-size:13px;letter-spacing:.08em;text-transform:uppercase;color:var(--a);margin:0 0 10px}
label{display:block;margin:10px 0 4px;font-size:14px;color:#adbac7}
input[type=text],select,textarea{width:100%;box-sizing:border-box;padding:11px;border-radius:8px;border:1px solid #30363d;background:#0d1117;color:#fff;font-size:16px;font-family:inherit}
.hint{font-size:13px;color:#8b949e;margin:4px 0 0}
button{display:block;box-sizing:border-box;width:100%;padding:13px;border:0;border-radius:10px;background:var(--a);color:#0d1117;font-size:16px;font-weight:600;margin:6px 0;cursor:pointer}
.ghost{background:#30363d;color:#fff}.row{display:flex;gap:8px}.row>*{flex:1}
#cv{width:100%;border-radius:10px;display:block;touch-action:manipulation;cursor:pointer;background:#000}
.tabs{display:flex;gap:6px;margin:0 0 10px;flex-wrap:wrap}.tabs button{width:auto;padding:8px 14px;margin:0;background:#30363d;color:#fff;font-size:14px}
.tabs button.on{background:var(--a);color:#0d1117}
.sw{display:flex;gap:6px;flex-wrap:wrap;margin:6px 0}.sw i{width:28px;height:28px;border-radius:7px;cursor:pointer;border:2px solid transparent}
input[type=color]{width:100%;height:44px;border:1px solid #30363d;border-radius:8px;background:#0d1117;padding:3px}
.icons{display:grid;grid-template-columns:repeat(auto-fill,minmax(44px,1fr));gap:6px;max-height:150px;overflow:auto;margin:6px 0}
.icons canvas{width:44px;height:44px;border-radius:8px;background:#30363d;cursor:pointer}.icons canvas.on{outline:2px solid var(--a)}
#cap.rec{outline:2px solid var(--a)}
.check{display:flex;align-items:center;gap:10px;margin:10px 0;font-size:15px}.check input{width:20px;height:20px;accent-color:var(--a)}
.ok{color:#a4d007}.chips{display:flex;flex-wrap:wrap;gap:6px;margin:8px 0}.chips button{width:auto;margin:0;padding:7px 11px;font-size:13px;background:#30363d;color:#fff}.msg{min-height:18px}
footer{text-align:center;margin:20px 0 6px;font-size:14px;color:#8b949e}footer a{color:var(--a);margin:0 8px;text-decoration:none}
</style></head><body><main>
<h1>AUDI<span>STAT</span></h1><p class="sub">Buttons &middot; <a href="/">back to settings</a></p>
<section><h2>Status</h2><p id=bt class=hint>Checking...</p><p id=fs class=hint></p></section>
<section><div class=tabs id=tabs></div>
<canvas id=cv width=320 height=240></canvas>
<p class=hint>Tap a button to change it. Up to 10 pages. On the screen: swipe left / right, or tap the left / right end of the top bar.</p></section>
<section id=ed><h2 id=edt>Button</h2>
<label>Label</label><input type=text id=lab maxlength=19 placeholder="e.g. Mute">
<label>What it does</label><select id=kind>
<option value="">Nothing</option><option value=media>Media key</option><option value=keys>Shortcut</option>
<option value=open>Open a website, app or game</option><option value=fkey>Hotkey for Discord, OBS, games (F13-F24)</option><option value=text>Type some text</option><option value=page>Go to another page</option></select>
<div id=k_media><select id=media><option value=playpause>Play / pause</option><option value=next>Next song</option><option value=prev>Previous song</option>
<option value=volup>Volume up</option><option value=voldown>Volume down</option><option value=mute>Mute</option><option value=stop>Stop</option></select></div>
<div id=k_keys><input type=text id=cap placeholder="Click here, then press the keys (e.g. Ctrl + Shift + M)">
<p class=hint>Or type it, like <b>CTRL+SHIFT+M</b>, <b>WIN+D</b>, <b>ALT+F4</b>. Names: CTRL, SHIFT, ALT, WIN (CMD on a Mac), F1-F24, ENTER, ESC, TAB, SPACE, UP, DOWN, LEFT, RIGHT, HOME, END, DELETE, PRTSC.</p></div>
<div id=k_open><input type=text id=opn maxlength=75 placeholder="https://youtube.com, spotify, steam://rungameid/730">
<div class=chips id=chips></div>
<p class=hint>Websites open in your default browser, whichever you use (Opera, Chrome, Edge, Firefox...). On Windows it uses the Run box (Win+R), on a Mac it uses Spotlight, so set <b>Your computer</b> under Style. Games: <b>steam://rungameid/</b> plus the game's number from its Steam store link.</p></div>
<div id=k_fkey><select id=fkey></select>
<p class=hint>No keyboard has these keys, so they never clash with anything. In Discord: <b>User Settings &rarr; Keybinds &rarr; Add a keybind</b>, choose the action, click the box and press this button on the screen. OBS: <b>Settings &rarr; Hotkeys</b>, same idea.</p></div>
<div id=k_text><textarea id=txt rows=2 maxlength=70 placeholder="Text to type"></textarea>
<div class=check><input type=checkbox id=enter><span>Press Enter after</span></div></div>
<div id=k_page><select id=pg><option value=next>Next page</option><option value=prev>Previous page</option>
</select></div>
<label>Colour</label><div class=sw id=sw></div><input type=color id=col>
<label>Icon</label><div class=icons id=icons></div>
<label>Picture (instead of colour and icon)</label>
<input type=file id=pic accept="image/*"><p class=hint>Any picture. It's cropped to the button and shrunk right here in your browser.</p>
<div class=row><button type=button class=ghost id=picdel>Remove picture</button><button type=button class=ghost id=clr>Clear button</button></div>
<button type=button class=ghost id=try>Try it</button>
<p class="hint msg" id=edmsg></p></section>
<section><h2>Style</h2>
<label>Button shape</label><select id=shape><option value=0>Rounded</option><option value=1>Square</option><option value=2>Circle</option>
<option value=3>Outline</option><option value=4>Glass</option><option value=5>Neon</option></select>
<label>Background</label><select id=back><option value=0>Black</option><option value=1>Theme colours</option><option value=2>Album colours (Spotify)</option></select>
<div class=check><input type=checkbox id=labels><span>Show labels</span></div>
<label>Your computer</label><select id=os><option value=0>Windows</option><option value=1>Mac</option></select>
</section>
<section><h2>Ready-made layouts</h2><select id=starter>
<option value=media>Music + Discord</option><option value=stream>Streaming (OBS)</option><option value=win>Windows shortcuts</option>
<option value=mac>Mac shortcuts</option><option value=game>Gaming</option><option value=web>Websites and apps</option><option value=empty>Empty page</option></select>
<button type=button class=ghost id=use>Put it on this page</button>
<p class=hint>Replaces the buttons on the page you're looking at. Nothing is saved until you press Save.</p></section>
<button id=save>Save to the display</button><p class="hint msg" id=msg></p>
<section><h2>My layouts</h2><p class=hint>Save what's on the display now and switch back to it whenever you like. They're kept in this browser.</p>
<div class=row><input type=text id=myname maxlength=30 placeholder="e.g. Streaming night"><button type=button id=mysave style="flex:0 0 90px">Save</button></div>
<div id=mylist></div><p class="hint msg" id=mymsg></p></section>
<section><h2>Share a layout</h2><p class=hint>Download your buttons (pictures included) to keep or share, or load one someone sent you.</p>
<button type=button class=ghost id=exp>Download my layout</button>
<input type=file id=imp accept=".json,application/json" style="margin:8px 0"><button type=button class=ghost id=impgo>Load a layout file</button>
<p class="hint msg" id=shmsg></p></section>
<footer>AUDISTAT by DXXTHLY<br><a href=https://github.com/DXXTHLY target=_blank>GitHub</a>&middot;<a href=https://discord.com/invite/dg43fxqKPq target=_blank>Discord</a></footer>
</main><script>
const $=id=>document.getElementById(id), KW=74, KH=68, NK=12, NP=10;
let D, SH=[], NM=[], page=0, sel=0, THEME={top:'#1e2d40',bot:'#080c12',acc:'#66c0f4'}, pics={};
const SWATCH=['#2b3440','#4b5563','#c0392b','#e74c3c','#e67e22','#f1c40f','#1db954','#16a085','#2980b9','#5865f2','#8e44ad','#ff5eb4','#ecf0f1','#111111'];
const STARTERS={
 media:[['Play','media:playpause','#1db954',1],['Back','media:prev','#2b3440',3],['Skip','media:next','#2b3440',2],['Mute','media:mute','#c0392b',6],
  ['Vol -','media:voldown','#2b3440',5],['Vol +','media:volup','#2b3440',4],['Mic','keys:F13','#5865f2',8],['Deafen','keys:F14','#5865f2',9],
  ['Snip','keys:WIN+SHIFT+S','#e67e22',22],['Desktop','keys:WIN+D','#34495e',12],['Lock','keys:WIN+L','#34495e',13],['More','page:next','#4b5563',23]],
 stream:[['Scene 1','keys:F15','#8e44ad',12],['Scene 2','keys:F16','#8e44ad',12],['Scene 3','keys:F17','#8e44ad',12],['Record','keys:F18','#c0392b',11],
  ['Stream','keys:F19','#e74c3c',10],['Clip','keys:F20','#16a085',20],['BRB','keys:F21','#2c3e50',16],['Starting','keys:F22','#2c3e50',18],
  ['Mic','keys:F13','#5865f2',8],['Play','media:playpause','#1db954',1],['Skip','media:next','#2b3440',2],['Back','page:prev','#4b5563',24]],
 win:[['Copy','keys:CTRL+C','#2980b9',26],['Paste','keys:CTRL+V','#2980b9',26],['Undo','keys:CTRL+Z','#34495e',24],['Redo','keys:CTRL+Y','#34495e',23],
  ['Snip','keys:WIN+SHIFT+S','#e67e22',22],['Desktop','keys:WIN+D','#34495e',12],['Files','keys:WIN+E','#f1c40f',26],['Tasks','keys:CTRL+SHIFT+ESC','#c0392b',20],
  ['Lock','keys:WIN+L','#34495e',13],['Emoji','keys:WIN+.','#ff5eb4',19],['Browser','keys:CTRL+T','#16a085',30],['Close','keys:ALT+F4','#c0392b',25]],
 mac:[['Copy','keys:CMD+C','#2980b9',26],['Paste','keys:CMD+V','#2980b9',26],['Undo','keys:CMD+Z','#34495e',24],['Redo','keys:CMD+SHIFT+Z','#34495e',23],
  ['Shot','keys:CMD+SHIFT+4','#e67e22',22],['Spotlight','keys:CMD+SPACE','#34495e',30],['Mission','keys:CTRL+UP','#34495e',12],['Quit','keys:CMD+Q','#c0392b',25],
  ['Lock','keys:CTRL+CMD+Q','#34495e',13],['Emoji','keys:CTRL+CMD+SPACE','#ff5eb4',19],['New tab','keys:CMD+T','#16a085',30],['Close','keys:CMD+W','#c0392b',25]],
 game:[['Mic','keys:F13','#5865f2',8],['Deafen','keys:F14','#5865f2',9],['Clip','keys:ALT+F10','#16a085',20],['Record','keys:ALT+F9','#c0392b',11],
  ['Shot','keys:F12','#e67e22',10],['Overlay','keys:SHIFT+TAB','#2b3440',17],['GG','text:gg{enter}','#1db954',21],['BRB','text:brb{enter}','#e67e22',21],
  ['Play','media:playpause','#1db954',1],['Skip','media:next','#2b3440',2],['Vol -','media:voldown','#2b3440',5],['Vol +','media:volup','#2b3440',4]],
 web:[['YouTube','open:https://youtube.com','#c4302b',1],['Twitch','open:https://twitch.tv','#9146ff',10],['Kick','open:https://kick.com','#53fc18',10],['X','open:https://x.com','#14171a',16],
  ['Reddit','open:https://reddit.com','#ff4500',16],['Netflix','open:https://netflix.com','#b20710',12],['Spotify','open:spotify:','#1db954',27],['Discord','open:discord://','#5865f2',16],
  ['Steam','open:steam://open/main','#1b2838',17],['Gmail','open:https://mail.google.com','#d93025',28],['Calculator','open:calc','#34495e',21],['Files','open:explorer','#f1c40f',26]],
 empty:[]};
const CHIPS=[['YouTube','https://youtube.com',1,'#c4302b'],['Twitch','https://twitch.tv',10,'#9146ff'],['Kick','https://kick.com',10,'#53fc18'],['X','https://x.com',16,'#14171a'],
 ['Reddit','https://reddit.com',16,'#ff4500'],['Netflix','https://netflix.com',12,'#b20710'],['Spotify app','spotify:',27,'#1db954'],['Discord app','discord://',16,'#5865f2'],
 ['Steam','steam://open/main',17,'#1b2838'],['Task Manager','taskmgr',20,'#c0392b'],['Calculator','calc',21,'#34495e'],['File Explorer','explorer',26,'#f1c40f']];

// ---- drawing, the same way the screen does it
const cv=$('cv'), g=cv.getContext('2d');
const kx=k=>6+(k%4)*(KW+4), ky=k=>24+((k/4)|0)*(KH+4);
function rr(c,x,y,w,h,r){r=Math.min(r,w/2,h/2);c.beginPath();c.moveTo(x+r,y);c.arcTo(x+w,y,x+w,y+h,r);c.arcTo(x+w,y+h,x,y+h,r);c.arcTo(x,y+h,x,y,r);c.arcTo(x,y,x+w,y,r);c.closePath();}
function light(h){const v=parseInt(h.slice(1),16);return ((v>>16)*299+((v>>8)&255)*587+(v&255)*114)>165000;}
function mixc(a,b,t){const A=parseInt(a.slice(1),16),B=parseInt(b.slice(1),16);const f=s=>Math.round(((A>>s)&255)*(1-t)+((B>>s)&255)*t);return '#'+[16,8,0].map(s=>f(s).toString(16).padStart(2,'0')).join('');}
function icon(c,id,cx,cy,col,under){
  if(!id||!SH[id])return;
  for(const part of SH[id].split(';')){
    const op=part[0],v=part.slice(1).split(',').map(Number);
    c.fillStyle=(op=='B'||op=='D')?under:col; c.strokeStyle=col;
    if(op=='R'||op=='B'){rr(c,cx+v[0],cy+v[1],v[2],v[3],v[4]);c.fill();}
    else if(op=='C'||op=='D'){c.beginPath();c.arc(cx+v[0],cy+v[1],v[2],0,7);c.fill();}
    else if(op=='A'){c.lineWidth=v[3];c.beginPath();c.arc(cx+v[0],cy+v[1],v[2]-v[3]/2,v[4]/100*6.2832-1.5708,v[5]/100*6.2832-1.5708);c.stroke();}
    else if(op=='T'){c.beginPath();c.moveTo(cx+v[0],cy+v[1]);c.lineTo(cx+v[2],cy+v[3]);c.lineTo(cx+v[4],cy+v[5]);c.fill();}
    else if(op=='L'){c.lineWidth=v[4];c.lineCap='butt';c.beginPath();c.moveTo(cx+v[0],cy+v[1]);c.lineTo(cx+v[2],cy+v[3]);c.stroke();}
  }
}
function key(k){return D.keys[page][k]||{};}
function draw(){
  const st=D.style, W=320, H=240;
  if(st.back==0){g.fillStyle='#06070a';g.fillRect(0,0,W,H);}
  else{const t=THEME.acc, gr=g.createLinearGradient(0,0,0,H);gr.addColorStop(0,mixc(THEME.top,t,.12));gr.addColorStop(1,THEME.bot);g.fillStyle=gr;g.fillRect(0,0,W,H);
    const r=g.createRadialGradient(30,0,0,30,0,150);r.addColorStop(0,t+'38');r.addColorStop(1,t+'00');g.fillStyle=r;g.fillRect(0,0,W,H);}
  g.font='12px -apple-system,Segoe UI,Roboto,sans-serif';g.textBaseline='top';
  const gap=D.pages>6?9:12;for(let p=0;p<D.pages&&D.pages>1;p++){g.fillStyle=p==page?'#ebf0f5':'#58626e';g.beginPath();g.arc(12+p*gap,11,p==page?3:2,0,7);g.fill();}
  g.fillStyle='#8c98a4';g.fillText(new Date().toLocaleTimeString([], {hour:'numeric',minute:'2-digit'}),D.pages>1?14+D.pages*gap:8,4);g.textAlign='center';
  for(let k=0;k<NK;k++){
    const d=key(k), x=kx(k), y=ky(k), r=st.shape==1?3:st.shape==2?KH/2:12, cx=x+KW/2, cy=y+KH/2;
    const empty=!d.l&&!d.a&&!d.i&&!d.p;
    if(empty){g.fillStyle='rgba(235,240,245,.05)';rr(g,x,y,KW,KH,st.shape==1?3:12);g.fill();}
    else if(d.p&&pics[page+'_'+k]){g.save();rr(g,x,y,KW,KH,r);g.clip();g.drawImage(pics[page+'_'+k],x,y);g.restore();
      if(st.labels&&d.l){g.fillStyle='rgba(0,0,0,.55)';g.fillRect(x,y+KH-18,KW,18);g.fillStyle='#fff';g.fillText(d.l,cx,y+KH-16,KW-4);}}
    else{
      const c=d.c||'#2b3440'; let ink=light(c)?'#101216':'#ffffff', under=c;
      g.shadowBlur=0;
      if(st.shape==2){g.fillStyle=c;g.beginPath();g.arc(cx,cy,KH/2,0,7);g.fill();}
      else if(st.shape==3){g.fillStyle=c;rr(g,x,y,KW,KH,r);g.fill();under=mixc(c,'#000000',.84);g.fillStyle=under;rr(g,x+2,y+2,KW-4,KH-4,r-2);g.fill();ink=mixc(c,'#ffffff',.43);}
      else if(st.shape==4){g.globalAlpha=.47;g.fillStyle=c;rr(g,x,y,KW,KH,r);g.fill();g.globalAlpha=.11;g.fillStyle='#fff';rr(g,x+1,y+1,KW-2,KH/2,r-1);g.fill();g.globalAlpha=1;ink='#ffffff';}
      else if(st.shape==5){g.fillStyle=mixc(c,'#ffffff',.55);rr(g,x,y,KW,KH,r);g.fill();g.fillStyle=c;rr(g,x+1,y+1,KW-2,KH-2,r-1);g.fill();under=mixc(c,'#000000',.75);g.fillStyle=under;rr(g,x+3,y+3,KW-6,KH-6,r-3);g.fill();ink=mixc(c,'#ffffff',.59);}
      else{g.fillStyle=c;rr(g,x,y,KW,KH,r);g.fill();}
      const lab=st.labels&&d.l;
      icon(g,d.i,cx,lab?cy-8:cy,ink,under);
      if(lab){g.fillStyle=ink;g.fillText(d.l,cx,d.i?cy+12:cy-7,KW-6);}
    }
    if(k==sel){g.strokeStyle='#a78bfa';g.lineWidth=2;rr(g,x-1,y-1,KW+2,KH+2,r+1);g.stroke();}
  }
  g.textAlign='left';
}
cv.onclick=e=>{const b=cv.getBoundingClientRect(),x=(e.clientX-b.left)*320/b.width,y=(e.clientY-b.top)*240/b.height;
  for(let k=0;k<NK;k++)if(x>=kx(k)&&x<kx(k)+KW&&y>=ky(k)&&y<ky(k)+KH){sel=k;fill();draw();}};

// ---- page tabs
function tabs(){const t=$('tabs');t.innerHTML='';for(let p=0;p<D.pages;p++){const b=document.createElement('button');b.textContent=p+1;
  b.className=p==page?'on':'';b.onclick=()=>{page=p;sel=0;tabs();fill();draw();};t.appendChild(b);}
  if(D.pages<NP){const a=document.createElement('button');a.textContent='+ Add page';a.onclick=()=>{D.keys[D.pages]=Array.from({length:NK},()=>({}));
    page=D.pages;D.pages++;sel=0;tabs();fill();draw();};t.appendChild(a);}
  if(D.pages>1){const r=document.createElement('button');r.textContent='Remove page '+(page+1);r.onclick=()=>{
    if(!confirm('Remove page '+(page+1)+' and its buttons?'))return;
    for(let k=0;k<NK;k++)fetch('/keypicdel?p='+page+'&k='+k,{method:'POST'});
    D.keys.splice(page,1);D.keys.push(Array.from({length:NK},()=>({})));D.pages--;
    // pictures belong to a page number, so pages after this one lose theirs
    for(let p=page;p<NP;p++)for(let k=0;k<NK;k++){const d=D.keys[p][k];if(d&&d.p){delete d.p;}delete pics[p+'_'+k];}
    if(page>=D.pages)page=D.pages-1;sel=0;tabs();fill();draw();};t.appendChild(r);}
  const pg=$('pg');const v=pg.value;pg.innerHTML='<option value=next>Next page</option><option value=prev>Previous page</option>';
  for(let p=1;p<=D.pages;p++)pg.add(new Option('Page '+p,String(p)));pg.value=v||'next';}

// ---- the editor
const kinds=['media','keys','open','fkey','text','page'];
// F13-F24, leaving out the ones another button already uses
function fkeys(mine){
  const used=new Set();
  D.keys.forEach((p,pi)=>p.forEach((k,ki)=>{if(!(pi==page&&ki==sel)&&k.a&&/^keys:F(1[3-9]|2[0-4])$/i.test(k.a))used.add(k.a.slice(5).toUpperCase());}));
  const f=$('fkey');f.innerHTML='';
  for(let n=13;n<=24;n++){const v='F'+n;if(!used.has(v)||v==mine)f.add(new Option(v,v));}
  if(!f.options.length)f.add(new Option('All 12 are in use','F24'));
}
function kindOf(a){if(!a)return '';if(a.startsWith('media:'))return 'media';if(a.startsWith('text:'))return 'text';if(a.startsWith('page:'))return 'page';if(a.startsWith('open:'))return 'open';
  if(/^keys:F(1[3-9]|2[0-4])$/i.test(a))return 'fkey';return 'keys';}
function showKind(){const k=$('kind').value;kinds.forEach(n=>$('k_'+n).style.display=n==k?'':'none');}
function fill(){
  const d=key(sel), a=d.a||'', k=kindOf(a);
  $('edt').textContent='Button '+(sel+1)+' on page '+(page+1);
  $('lab').value=d.l||''; $('kind').value=k; showKind();
  if(k=='media')$('media').value=a.slice(6);
  if(k=='keys')$('cap').value=a.slice(5);
  fkeys(k=='fkey'?a.slice(5).toUpperCase():'');
  if(k=='fkey')$('fkey').value=a.slice(5).toUpperCase();
  if(k=='open')$('opn').value=a.slice(5);
  if(k=='text'){let t=a.slice(5);$('enter').checked=t.endsWith('{enter}');$('txt').value=t.replace(/\{enter\}$/,'');}
  if(k=='page')$('pg').value=a.slice(5);
  $('col').value=d.c||'#2b3440';
  document.querySelectorAll('#icons canvas').forEach((c,i)=>c.className=i==(d.i||0)?'on':'');
  $('edmsg').textContent='';
}
function store(){
  const d=D.keys[page][sel]=D.keys[page][sel]||{}, k=$('kind').value;
  d.l=$('lab').value.trim(); d.c=$('col').value;
  d.a=k=='media'?'media:'+$('media').value:k=='keys'?($('cap').value.trim()?'keys:'+$('cap').value.trim().replace(/\s*\+\s*/g,'+'):'')
     :k=='open'?($('opn').value.trim()?'open:'+$('opn').value.trim():''):k=='fkey'?'keys:'+$('fkey').value:k=='text'?($('txt').value?'text:'+$('txt').value+($('enter').checked?'{enter}':''):''):k=='page'?'page:'+$('pg').value:'';
  draw();
}
['lab','media','cap','opn','fkey','txt','enter','pg','col'].forEach(id=>{$(id).oninput=store;$(id).onchange=store;});
$('kind').onchange=()=>{if($('kind').value=='fkey')fkeys('');showKind();store();};
CHIPS.forEach(([n,v,i,c])=>{const b=document.createElement('button');b.type='button';b.textContent=n;b.onclick=()=>{$('opn').value=v;
  if(!$('lab').value)$('lab').value=n.replace(' app','');const d=D.keys[page][sel]=D.keys[page][sel]||{};if(!d.i)d.i=i;if(!d.c||d.c=='#2b3440')$('col').value=c;store();fill();};$('chips').appendChild(b);});
SWATCH.forEach(c=>{const i=document.createElement('i');i.style.background=c;i.onclick=()=>{$('col').value=c;store();};$('sw').appendChild(i);});

// shortcut recorder: click the box and press the keys
const NAMEKEY={Control:'CTRL',Shift:'SHIFT',Alt:'ALT',Meta:'WIN',' ':'SPACE',Enter:'ENTER',Escape:'ESC',Tab:'TAB',Backspace:'BACKSPACE',Delete:'DELETE',
  ArrowUp:'UP',ArrowDown:'DOWN',ArrowLeft:'LEFT',ArrowRight:'RIGHT',Home:'HOME',End:'END',PageUp:'PGUP',PageDown:'PGDN',Insert:'INSERT',PrintScreen:'PRTSC'};
$('cap').onfocus=()=>$('cap').classList.add('rec'); $('cap').onblur=()=>$('cap').classList.remove('rec');
$('cap').onkeydown=e=>{
  if(['Control','Shift','Alt','Meta'].includes(e.key))return;
  if(e.key=='Backspace'&&!e.ctrlKey&&!e.altKey&&!e.metaKey){return;}       // let them edit by hand
  e.preventDefault();
  const p=[];if(e.ctrlKey)p.push('CTRL');if(e.shiftKey)p.push('SHIFT');if(e.altKey)p.push('ALT');if(e.metaKey)p.push('WIN');
  let k=NAMEKEY[e.key]||(/^F\d+$/.test(e.key)?e.key:(e.code.startsWith('Key')?e.code.slice(3):e.code.startsWith('Digit')?e.code.slice(5):e.key.length==1?e.key.toUpperCase():''));
  if(!k)return; p.push(k); $('cap').value=p.join('+'); store();
};

// ---- pictures: cropped to the button and turned into the screen's own colour format
async function toPixels(file){
  const img=await createImageBitmap(file), c=document.createElement('canvas');c.width=KW;c.height=KH;
  const x=c.getContext('2d'), s=Math.max(KW/img.width,KH/img.height), w=img.width*s, h=img.height*s;
  x.drawImage(img,(KW-w)/2,(KH-h)/2,w,h);
  const px=x.getImageData(0,0,KW,KH).data, out=new Uint16Array(KW*KH);
  for(let i=0;i<KW*KH;i++)out[i]=((px[i*4]&0xF8)<<8)|((px[i*4+1]&0xFC)<<3)|(px[i*4+2]>>3);
  return {raw:out,bmp:await createImageBitmap(c)};
}
function rawToBitmap(buf){const u=new Uint16Array(buf),c=document.createElement('canvas');c.width=KW;c.height=KH;const x=c.getContext('2d'),im=x.createImageData(KW,KH);
  for(let i=0;i<KW*KH;i++){const v=u[i];im.data[i*4]=(v>>11)<<3;im.data[i*4+1]=((v>>5)&63)<<2;im.data[i*4+2]=(v&31)<<3;im.data[i*4+3]=255;}
  x.putImageData(im,0,0);return createImageBitmap(c);}
async function sendPic(p,k,raw){
  const f=new FormData();f.append('f',new Blob([raw.buffer]),'k.raw');
  const r=await fetch('/keypic?p='+p+'&k='+k,{method:'POST',body:f}); if(!r.ok)throw await r.text();
}
$('pic').onchange=async()=>{
  const f=$('pic').files[0]; if(!f)return; $('edmsg').textContent='Shrinking...';
  try{const {raw,bmp}=await toPixels(f); $('edmsg').textContent='Uploading...';
    await sendPic(page,sel,raw); pics[page+'_'+sel]=bmp; (D.keys[page][sel]=D.keys[page][sel]||{}).p=1; draw(); await save(true);
    $('edmsg').textContent='Picture added.';}
  catch(e){$('edmsg').textContent=typeof e=='string'&&e?e:'That picture couldn\'t be used. Try another.';}
  $('pic').value='';
};
$('picdel').onclick=async()=>{await fetch('/keypicdel?p='+page+'&k='+sel,{method:'POST'});const d=key(sel);delete d.p;delete pics[page+'_'+sel];draw();save(true);$('edmsg').textContent='Picture removed.';};
$('clr').onclick=()=>{D.keys[page][sel]={};fetch('/keypicdel?p='+page+'&k='+sel,{method:'POST'});delete pics[page+'_'+sel];fill();draw();};
$('try').onclick=async()=>{await save(true);fetch('/deckpress?p='+page+'&k='+sel,{method:'POST'});$('edmsg').textContent='Pressed it on the display.';};

// ---- style, starters, saving
['shape','back'].forEach(id=>$(id).onchange=()=>{D.style.shape=+$('shape').value;D.style.back=+$('back').value;draw();});
$('labels').onchange=()=>{D.style.labels=$('labels').checked?1:0;draw();};
$('os').onchange=()=>{D.style.os=+$('os').value;};
$('use').onclick=()=>{const s=STARTERS[$('starter').value];
  D.keys[page]=Array.from({length:NK},(_,i)=>s[i]?{l:s[i][0],a:s[i][1],c:s[i][2],i:s[i][3]}:{});
  for(let k=0;k<NK;k++){fetch('/keypicdel?p='+page+'&k='+k,{method:'POST'});delete pics[page+'_'+k];}
  fill();draw();};
function clean(){for(const p of D.keys)for(const k of p)for(const f in k)if(k[f]===''||k[f]===0)delete k[f];return D;}
async function save(quiet){
  try{clean();
    const post=async(part,j)=>{const r=await fetch('/decksave?part='+part,{method:'POST',body:new URLSearchParams({j:JSON.stringify(j)})});if(!r.ok)throw 0;};
    for(let p=0;p<D.pages;p++)await post(p,D.keys[p]);
    await post('style',{style:D.style,pages:D.pages});
    if(!quiet)$('msg').innerHTML='<span class=ok>Saved! The display has your buttons.</span>';}
  catch(e){$('msg').textContent='Couldn\'t save. Is the display still on?';}
}
$('save').onclick=()=>save(false);

// ---- sharing
async function collect(){                      // the whole layout, pictures included
  const out=JSON.parse(JSON.stringify(clean())); out.pics={};
  for(let p=0;p<NP;p++)for(let k=0;k<NK;k++)if((D.keys[p][k]||{}).p){
    const r=await fetch('/keypic?p='+p+'&k='+k); if(!r.ok)continue;
    const b=new Uint8Array(await r.arrayBuffer());let s='';for(const c of b)s+=String.fromCharCode(c);out.pics[p+'_'+k]=btoa(s);}
  return out;
}
async function apply(j,msg){                   // put a layout on the display
  if(!j||!j.keys)throw 0;
  const p=j.pics||{}; j=JSON.parse(JSON.stringify(j)); delete j.pics; D=norm(j);
  for(let pp=0;pp<NP;pp++)for(let kk=0;kk<NK;kk++){fetch('/keypicdel?p='+pp+'&k='+kk,{method:'POST'});delete pics[pp+'_'+kk];}
  for(const id in p){const [pp,kk]=id.split('_').map(Number);const bin=Uint8Array.from(atob(p[id]),c=>c.charCodeAt(0));
    msg.textContent='Sending pictures...';await sendPic(pp,kk,new Uint16Array(bin.buffer));pics[id]=await rawToBitmap(bin.buffer);}
  await save(true); page=0; sel=0; ui();
}
$('exp').onclick=async()=>{
  $('shmsg').textContent='Collecting pictures...';
  const out=await collect();
  const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([JSON.stringify(out)],{type:'application/json'}));
  a.download='audistat-buttons.json';a.click();$('shmsg').textContent='Downloaded.';
};
$('impgo').onclick=async()=>{
  const f=$('imp').files[0]; if(!f){$('shmsg').textContent='Choose a layout file first.';return;}
  try{await apply(JSON.parse(await f.text()),$('shmsg'));$('shmsg').innerHTML='<span class=ok>Layout loaded and saved.</span>';}
  catch(e){$('shmsg').textContent='That file isn\'t an AUDISTAT layout.';}
};

// ---- my layouts: kept in this browser, so you can switch back any time
const LKEY='audistat-layouts';
function mine(){try{return JSON.parse(localStorage.getItem(LKEY)||'{}');}catch(e){return {};}}
function listMine(){
  const m=mine(), l=$('mylist'); l.innerHTML='';
  const names=Object.keys(m); if(!names.length){l.innerHTML='<p class=hint>None saved yet.</p>';return;}
  names.forEach(n=>{const r=document.createElement('div');r.className='row';r.style.alignItems='center';
    const t=document.createElement('span');t.textContent=n;t.style.flex='2';
    const ld=document.createElement('button');ld.type='button';ld.textContent='Use';ld.onclick=async()=>{
      try{await apply(mine()[n],$('mymsg'));$('mymsg').innerHTML='<span class=ok>"'+n.replace(/</g,'')+'" is on the display.</span>';}catch(e){$('mymsg').textContent='Couldn\'t load that one.';}};
    const del=document.createElement('button');del.type='button';del.className='ghost';del.textContent='Delete';del.onclick=()=>{
      if(!confirm('Delete "'+n+'"?'))return;const m2=mine();delete m2[n];localStorage.setItem(LKEY,JSON.stringify(m2));listMine();};
    r.append(t,ld,del);l.appendChild(r);});
}
$('mysave').onclick=async()=>{
  const n=$('myname').value.trim(); if(!n){$('mymsg').textContent='Give it a name first.';return;}
  $('mymsg').textContent='Saving...';
  try{const m=mine();m[n]=await collect();localStorage.setItem(LKEY,JSON.stringify(m));$('myname').value='';listMine();
    $('mymsg').innerHTML='<span class=ok>Saved as "'+n.replace(/</g,'')+'".</span>';}
  catch(e){$('mymsg').textContent='This browser is out of room for layouts. Delete one, or use Download instead.';}
};

// ---- start
function norm(j){j.style=j.style||{};j.style.shape=j.style.shape|0;j.style.back=j.style.back==null?1:j.style.back;j.style.labels=j.style.labels==null?1:j.style.labels;
  j.pages=Math.min(NP,Math.max(1,j.pages||j.keys.length));j.keys=j.keys.slice(0,NP);while(j.keys.length<NP)j.keys.push([]);
  for(const p of j.keys)while(p.length<NK)p.push({});for(let i=0;i<NP;i++)j.keys[i]=j.keys[i].slice(0,NK).map(k=>k||{});return j;}
function ui(){$('os').value=D.style.os|0;$('shape').value=D.style.shape;$('back').value=D.style.back;$('labels').checked=!!D.style.labels;tabs();fill();draw();}
async function status(){try{const s=await (await fetch('/status')).json();
  $('bt').innerHTML=s.bton?(s.btc?'<span class=ok>&#9679; Connected to your computer.</span>':'Not connected yet. On your computer open <b>Bluetooth settings &rarr; Add device</b> and pick <b>AUDISTAT Deck</b>.')
    :'The buttons are off. Pick <b>Buttons</b> on the <a href="/">settings page</a> to use them.';
  if(s.mtotal)$('fs').textContent=s.sd?'SD card: '+Math.round(s.mfree/1024)+' MB free. Pictures are kept on the card.':'Storage: '+s.mfree+' KB free of '+s.mtotal+' KB (each button picture uses 10 KB). An SD card in the screen gives lots more room.';
  if(s.ttop){THEME={top:s.ttop,bot:s.tbot,acc:s.tacc};draw();}}catch(e){}}
(async()=>{
  const ic=await (await fetch('/icons')).json(); SH=ic.s; NM=ic.n;
  SH.forEach((_,i)=>{const c=document.createElement('canvas');c.width=c.height=44;c.title=NM[i];const x=c.getContext('2d');
    if(i)icon(x,i,22,22,'#ffffff','#30363d');else{x.fillStyle='#8b949e';x.font='11px sans-serif';x.textAlign='center';x.fillText('none',22,26);}
    c.onclick=()=>{(D.keys[page][sel]=D.keys[page][sel]||{}).i=i;fill();draw();};$('icons').appendChild(c);});
  D=norm(await (await fetch('/deck.json')).json());
  for(let p=0;p<NP;p++)for(let k=0;k<NK;k++)if(D.keys[p][k].p){
    fetch('/keypic?p='+p+'&k='+k).then(r=>r.ok?r.arrayBuffer():null).then(async b=>{if(b){pics[p+'_'+k]=await rawToBitmap(b);draw();}});}
  ui(); listMine(); status(); setInterval(status,4000);
})();
</script></body></html>)HTML";
