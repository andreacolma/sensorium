#pragma once
#include <Arduino.h>
// Interfaccia web servita dal dispositivo. Nessuna risorsa esterna: funziona anche in modalita' AP senza internet.
// Testi in inglese; la sezione "web" del file di lingua li sostituisce (attributi data-t).
const char WEB_UI[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Logger</title>
<style>
:root{--bg:#151513;--card:#201F1B;--line:#302D27;--tx:#E9E1CF;--mut:#A39A86;--acc:#C9A96A;--ok:#5cc46a;--warn:#e8c33a;--al:#e5534b}
header img{height:36px;display:block}footer{max-width:1100px;margin:30px auto 20px;padding:0 14px;color:var(--mut);font-size:.8em;opacity:.8;text-align:center}footer a{color:var(--mut)}
.pal{display:grid;grid-template-columns:repeat(auto-fill,minmax(130px,1fr));gap:8px}.pal label{margin:4px 0}.pal input{height:34px;padding:2px}details{margin-top:14px}summary{cursor:pointer;color:var(--mut)}
*{box-sizing:border-box}body{margin:0;font-family:system-ui,-apple-system,Segoe UI,sans-serif;background:var(--bg);color:var(--tx)}
header{display:flex;align-items:center;gap:12px;padding:10px 16px;background:#0c0e10;border-bottom:1px solid var(--line);flex-wrap:wrap}
header b{font-size:1.1em}header .sp{flex:1}#clock{color:var(--mut);font-variant-numeric:tabular-nums}
nav{display:flex;gap:4px;padding:8px 12px;overflow-x:auto;border-bottom:1px solid var(--line)}
nav button{background:none;border:0;color:var(--mut);padding:8px 12px;border-radius:6px;cursor:pointer;font-size:.95em;white-space:nowrap}
nav button.on{background:var(--card);color:var(--tx)}
button.b{color:var(--bg)}
main{padding:14px;max-width:1100px;margin:0 auto}section{display:none}section.on{display:block}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(190px,1fr));gap:10px}
.card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:12px 14px}
.card .n{color:var(--mut);font-size:.85em}.card .v{font-size:2em;font-weight:600;font-variant-numeric:tabular-nums}.card .u{color:var(--mut);margin-left:4px}
.st1 .v{color:var(--warn)}.st2 .v{color:var(--al)}.st3 .v{color:var(--mut)}
canvas{width:100%;height:320px;background:var(--card);border:1px solid var(--line);border-radius:10px}
label{display:block;color:var(--mut);font-size:.85em;margin:10px 0 4px}
input,select{background:#0f1113;color:var(--tx);border:1px solid var(--line);border-radius:6px;padding:7px 9px;font-size:.95em;width:100%}
input[type=checkbox]{width:auto}
.row{display:grid;grid-template-columns:repeat(auto-fill,minmax(200px,1fr));gap:0 14px}
button.b{background:var(--acc);color:#111;border:0;border-radius:6px;padding:8px 14px;font-weight:600;cursor:pointer;margin:12px 8px 0 0}
button.s{background:var(--card);color:var(--tx);border:1px solid var(--line)}
a{color:var(--acc)}h3{margin:20px 0 6px;font-size:1em;color:var(--mut);text-transform:uppercase;letter-spacing:.05em}
table{width:100%;border-collapse:collapse;font-size:.9em}td,th{padding:5px 4px;border-bottom:1px solid var(--line);text-align:left}
td input{padding:4px 6px}pre{background:var(--card);padding:12px;border-radius:8px;overflow:auto;font-size:.85em}
.msg{padding:8px 12px;border-radius:6px;background:#23303a;margin:10px 0;display:none}.mut{color:var(--mut);font-size:.9em}
</style></head><body>
<header><img src="/logo" alt="Sensorium" id="logo"><b id="dname"></b><span class="mut" id="prod"></span><span class="sp"></span><span id="clock"></span></header>
<nav id="nav">
<button data-p="dash" data-t="nav_dash" class="on">Dashboard</button><button data-p="chart" data-t="nav_chart">Chart</button>
<button data-p="log" data-t="nav_log">Log</button><button data-p="set" data-t="nav_set">Settings</button><button data-p="sys" data-t="nav_sys">System</button>
</nav>
<main>
<section id="dash" class="on"><div class="grid" id="cards"></div><p class="mut" id="dashmsg"></p></section>

<section id="chart"><label data-t="channel">Channel</label><select id="chsel"></select>
<p class="mut" id="chinfo"></p><canvas id="cv"></canvas><p class="mut" data-t="chart_note">Last 24 hours (5 minute averages). Download the CSV for the full log.</p></section>

<section id="log"><p><span data-t="log_size">Log size</span>: <b id="lsize">-</b></p>
<p><a href="/api/v1/log.csv" data-t="dl_csv">Download CSV</a> &middot; <a href="/api/v1/log.csv?x=1" data-t="dl_excel">CSV for Excel (; and decimal comma)</a></p>
<p><a href="/api/v1/log.csv?f=old" data-t="dl_old">Download archive</a> &middot; <a href="/api/v1/log.csv?f=old&x=1" data-t="dl_old_excel">Archive for Excel</a></p>
<button class="b s" onclick="clearLog()" data-t="clear_log">Clear log</button></section>

<section id="set">
<div id="login"><p data-t="login_msg">Enter the device password (shown on the display and on the serial port during setup).</p>
<label data-t="password">Password</label><input type="password" id="pw"><button class="b" onclick="login()" data-t="login">Log in</button></div>
<div id="setf" style="display:none">
<div class="msg" id="smsg"></div>
<h3 data-t="general">General</h3><div class="row">
<div><label data-t="dev_name">Device name</label><input id="c_name"></div>
<div><label data-t="sample_s">Sample every (s)</label><input id="c_sample_s" type="number" min="1"></div>
<div><label data-t="log_s">Log every (s)</label><input id="c_log_s" type="number" min="1"></div>
<div><label data-t="tz">Time zone (POSIX)</label><input id="c_tz"></div>
<div><label>NTP</label><input id="c_ntp"></div></div>
<h3 data-t="network">Network</h3><div class="row">
<div><label>SSID</label><input id="c_ssid"></div>
<div><label data-t="wifi_pass">WiFi password (empty = unchanged)</label><input id="c_pass" type="password"></div>
<div><label data-t="ap_only">Access point only</label><input id="c_ap_only" type="checkbox"></div></div>
<h3 data-t="display">Display</h3><div class="row">
<div><label data-t="page_s">Page every (s, 0 = fixed)</label><input id="c_page_s" type="number" min="0"></div>
<div><label data-t="bright">Brightness (0-255)</label><input id="c_bright" type="number" min="0" max="255"></div>
<div><label data-t="rot">Rotation</label><select id="c_deg"><option value="0">0°</option><option value="90">90°</option><option value="180">180°</option><option value="270">270°</option></select></div>
<div><label data-t="theme">Colour theme</label><select id="c_theme"></select></div></div>
<p class="mut" id="tmsg"></p><button class="b s" onclick="touchCal()" data-t="touch_cal">Calibrate touch on the display</button>
<details><summary data-t="advanced">Advanced: mirrored display, palette editor, custom logo</summary>
<label><input type="checkbox" id="c_mirror"> <span data-t="mirror">Mirrored display</span></label>
<h3 data-t="palette">Palette</h3><p class="mut" data-t="pal_note">Saving changed colours creates a custom theme. Live preview on this page.</p><div class="pal" id="palg"></div>
<h3 data-t="logo">Logo</h3><p class="mut" data-t="logo_note">SVG or PNG, max 32 KB. It uses log space: SVG is much smaller.</p>
<input type="file" id="lgfile" accept=".svg,.png"><button class="b s" onclick="upLogo()" data-t="logo_up">Upload logo</button><button class="b s" onclick="delLogo()" data-t="logo_reset">Default logo</button>
</details>
<h3 data-t="i2c">I2C bus</h3><div class="row">
<div><label data-t="i2c_khz">Speed (kHz)</label><input id="c_i2c_khz" type="number" min="10" max="400"></div>
<div><label data-t="i2c_swap">Swap SDA/SCL</label><input id="c_i2c_swap" type="checkbox"></div>
<div><label data-t="pwr_pin">Sensor power from GPIO</label><select id="c_pwr_pin"><option value="-1" data-t="none">none</option><option value="4">GPIO4 (LED R)</option><option value="16">GPIO16 (LED G)</option><option value="17">GPIO17 (LED B)</option><option value="1">GPIO1 (TX: serial off)</option></select></div>
<div><label data-t="pwr_high">Sensors on when pin is high</label><input id="c_pwr_high" type="checkbox"></div>
<div><label data-t="pwr_off">Power-off time (ms)</label><input id="c_pwr_off_ms" type="number" min="100" max="10000"></div></div>
<p class="mut" data-t="pwr_note">With a power pin, a sensor that stays stuck is switched off and on automatically (at most once a minute). A GPIO can supply a few mA: enough for most I2C sensor boards.</p>
<button class="b s" onclick="pwrCycle()" data-t="pwr_now">Power-cycle sensors now</button>
<h3 data-t="watchdog">Watchdog</h3><div class="row">
<div><label data-t="wd_on">Restart automatically</label><input id="c_wd_on" type="checkbox"></div>
<div><label data-t="wd_data">…if no sensor data for (min)</label><input id="c_wd_data" type="number" min="1" max="1440"></div>
<div><label data-t="wd_wifi">…if WiFi down for (min, 0 = never)</label><input id="c_wd_wifi" type="number" min="0" max="1440"></div></div>
<button class="b" onclick="saveCfg()" data-t="save">Save</button>

<h3 data-t="sensors">Sensors</h3><div id="sensl" class="mut"></div>
<button class="b s" onclick="scan()" data-t="scan">Scan bus</button><div id="scanr"></div>

<h3 data-t="channels">Channels</h3><p class="mut" data-t="ch_note">Value = raw &times; gain + offset. Empty thresholds are disabled.</p>
<div style="overflow-x:auto"><table id="cht"></table></div>
<button class="b" onclick="saveCh()" data-t="save">Save</button>

<h3 data-t="language">Language</h3><p class="mut"><span data-t="lang_cur">Current</span>: <b id="lcur">en</b></p>
<input type="file" id="lfile" accept=".json"><button class="b s" onclick="upLang()" data-t="lang_load">Load language file</button>
<button class="b s" onclick="delLang()" data-t="lang_en">Back to English</button>

<h3 data-t="config">Configuration</h3>
<a href="#" onclick="exp(0);return false" data-t="export">Export</a> &middot; <a href="#" onclick="exp(1);return false" data-t="export_s">Export with WiFi password</a>
<p><input type="file" id="cfile" accept=".json"><button class="b s" onclick="imp()" data-t="import">Import</button></p>
<button class="b s" onclick="reboot()" data-t="reboot">Reboot</button>
</div></section>

<section id="sys"><div class="card" style="margin-bottom:12px"><img src="/logo" alt="" style="height:44px"><p id="about"></p>
<p class="mut"><span data-t="license">Licensed under the Apache License 2.0.</span> <span data-t="tribute">The name is a tribute to the song "Sensorium" by Epica.</span></p>
<p><a href="https://github.com/andreacolma/sensorium" target="_blank" rel="noopener">github.com/andreacolma/sensorium</a> · <a href="https://www.andreacolma.it/projects/sensorium" target="_blank" rel="noopener">andreacolma.it</a></p></div><pre id="hw"></pre><button class="b s" onclick="navigator.clipboard.writeText(document.getElementById('hw').textContent)" data-t="copy">Copy for a bug report</button></section>
</main>
<footer>Powered by <a href="https://www.andreacolma.it/projects/sensorium" target="_blank" rel="noopener">Sensorium</a> · andreacolma.it</footer>
<script>
const $=i=>document.getElementById(i);let L={},auth='',st=null,cfg=null;
const t=(k,d)=>L[k]||d;
function tr(){document.querySelectorAll('[data-t]').forEach(e=>{const v=L[e.dataset.t];if(v)e.textContent=v})}
function ss(k,v){try{v===undefined?sessionStorage.removeItem(k):sessionStorage.setItem(k,v)}catch(e){}}
function sg(k){try{return sessionStorage.getItem(k)||''}catch(e){return''}}
async function api(u,o={}){o.headers=Object.assign({},o.headers||{});if(auth)o.headers.Authorization=auth;const r=await fetch(u,o);
 if(r.status==401){showLogin(true);throw new Error('auth')}return r}
function msg(s){const m=$('smsg');m.textContent=s;m.style.display='block';setTimeout(()=>m.style.display='none',5000)}
document.querySelectorAll('nav button').forEach(b=>b.onclick=()=>{document.querySelectorAll('nav button').forEach(x=>x.classList.toggle('on',x==b));
 document.querySelectorAll('section').forEach(s=>s.classList.toggle('on',s.id==b.dataset.p));
 if(b.dataset.p=='chart')loadChart();if(b.dataset.p=='set')openSet();if(b.dataset.p=='sys')loadHw();if(b.dataset.p=='log')loadHw()});
function fmt(c){return c.v===null?'--':c.v}
async function poll(){try{const r=await fetch('/api/v1/state');st=await r.json();$('dname').textContent=st.name;document.title=st.name;
 if(!st.time_ok){fetch('/api/v1/time?e='+Math.floor(Date.now()/1000),{method:'POST'})}
 const d=new Date(st.time*1000);$('clock').textContent=st.time_ok?d.toLocaleString():t('no_time','time not set');
 const g=$('cards');if(!st.ch.length){$('dashmsg').textContent=t('no_sensors','No sensors configured. Go to Settings and scan the bus.')}else $('dashmsg').textContent='';
 g.innerHTML=st.ch.map(c=>`<div class="card st${c.st}"><div class="n">${c.name}</div><span class="v">${fmt(c)}</span><span class="u">${c.unit}</span>${c.ss&&c.ss!=='ok'?`<div class="n" style="color:var(--${c.ss==='missing'?'al':'warn'})">${t('ss_'+c.ss,c.ss==='missing'?'sensor not responding':'sensor error')}</div>`:''}</div>`).join('');
 const s=$('chsel');if(s.options.length!=st.ch.filter(c=>c.log).length){s.innerHTML=st.ch.filter(c=>c.log).map(c=>`<option value="${c.id}">${c.name} [${c.unit}]</option>`).join('')}
}catch(e){}}
async function loadChart(){const id=$('chsel').value;if(!id)return;const r=await fetch('/api/v1/history?ch='+id);if(!r.ok)return;const h=await r.json();draw(h)}
$('chsel').onchange=loadChart;
function draw(h){const cv=$('cv'),dpr=window.devicePixelRatio||1,W=cv.clientWidth,H=cv.clientHeight;cv.width=W*dpr;cv.height=H*dpr;const x=cv.getContext('2d');x.scale(dpr,dpr);
 x.clearRect(0,0,W,H);const p=h.pts,n=p.length,v=p.filter(a=>a!==null);if(!v.length){x.fillStyle='#9aa3ad';x.fillText(t('no_data','No data yet'),W/2-30,H/2);return}
 let mn=Math.min(...v),mx=Math.max(...v);if(mx-mn<.5){mn-=.25;mx+=.25}const pd=(mx-mn)*.08;mn-=pd;mx+=pd;
 const L0=48,T0=10,GW=W-L0-10,GH=H-T0-26;x.font='11px system-ui';x.fillStyle='#9aa3ad';x.strokeStyle='#2c323a';
 for(let k=0;k<=4;k++){const y=T0+GH*k/4,val=mx-(mx-mn)*k/4;x.beginPath();x.moveTo(L0,y);x.lineTo(L0+GW,y);x.stroke();x.fillText(val.toFixed(mx-mn<10?1:0),4,y+4)}
 for(let i=0;i<n;i++){const ts=(h.last-(n-1-i))*h.bucket;if(ts%10800)continue;const X=L0+i*GW/(n-1),d=new Date(ts*1000);
  x.beginPath();x.moveTo(X,T0);x.lineTo(X,T0+GH);x.stroke();x.fillText(String(d.getHours()).padStart(2,'0')+':00',X-14,T0+GH+16)}
 x.strokeStyle='#f0a030';x.lineWidth=2;x.beginPath();let on=false;
 for(let i=0;i<n;i++){if(p[i]===null){on=false;continue}const X=L0+i*GW/(n-1),Y=T0+GH-(p[i]-mn)*GH/(mx-mn);on?x.lineTo(X,Y):x.moveTo(X,Y);on=true}x.stroke();
 $('chinfo').textContent=`min ${Math.min(...v).toFixed(2)} · max ${Math.max(...v).toFixed(2)}`}
function showLogin(s){$('login').style.display=s?'block':'none';$('setf').style.display=s?'none':'block'}
async function login(){auth='Basic '+btoa('admin:'+$('pw').value);const r=await fetch('/api/v1/login',{method:'POST',headers:{Authorization:auth}});
 if(r.ok){ss('auth',auth);showLogin(false);openSet()}else{auth='';alert(t('bad_pw','Wrong password'))}}
async function openSet(){if(!auth){showLogin(true);return}try{const r=await api('/api/v1/config');cfg=await r.json();showLogin(false);fill()}catch(e){}}
function fill(){$('c_name').value=cfg.name;$('c_sample_s').value=cfg.sample_s;$('c_log_s').value=cfg.log_s;$('c_tz').value=cfg.tz;$('c_ntp').value=cfg.ntp;
 $('c_ssid').value=cfg.wifi.ssid;$('c_ap_only').checked=cfg.wifi.ap_only;$('c_page_s').value=cfg.display.page_s;$('c_bright').value=cfg.display.bright;$('c_deg').value=((cfg.display.rot-1)&3)*90;$('c_mirror').checked=!!(cfg.display.rot&4);$('tmsg').textContent=cfg.touch.ok?'':t('touch_needed','Touch is not calibrated for this rotation.');fillTheme();
 $('c_i2c_khz').value=cfg.i2c.khz;$('c_i2c_swap').checked=cfg.i2c.swap;$('c_pwr_pin').value=cfg.i2c.pwr_pin;$('c_pwr_high').checked=cfg.i2c.pwr_high;$('c_pwr_off_ms').value=cfg.i2c.pwr_off_ms;$('c_wd_on').checked=cfg.wd.on;$('c_wd_data').value=cfg.wd.data_min;$('c_wd_wifi').value=cfg.wd.wifi_min;
 $('sensl').innerHTML=cfg.sensors.length?cfg.sensors.map(s=>`${s.model} @ 0x${s.addr.toString(16)}`).join('<br>'):t('none','none');fetch('/api/v1/hw').then(r=>r.json()).then(h=>{$('sensl').innerHTML=h.sensors.length?h.sensors.map(s=>`${s.model} @ 0x${s.addr.toString(16)} · <b style="color:var(--${s.state==='ok'?'ok':s.state==='missing'?'al':'warn'})">${t('ss_'+s.state,s.state)}</b> · ${s.reads} ${t('reads','reads')}, ${s.errors} ${t('errors','errors')}, ${s.recoveries} ${t('recoveries','recoveries')}`).join('<br>')+`<br><span class="mut">${t('power_cycles','Power cycles')}: ${h.i2c.power_cycles} · ${t('bus_recoveries','Bus recoveries')}: ${h.i2c.recoveries}</span>`:t('none','none')})
 const ids=(st&&st.ch)||[];const nv=v=>v===null||v===undefined?'':v;
 $('cht').innerHTML=`<tr><th>${t('channel','Channel')}</th><th>${t('name','Name')}</th><th>${t('gain','Gain')}</th><th>${t('offset','Offset')}</th><th>${t('warn_lo','Warn <')}</th><th>${t('warn_hi','Warn >')}</th><th>${t('al_lo','Alarm <')}</th><th>${t('al_hi','Alarm >')}</th><th>Log</th></tr>`+
 ids.map(c=>{const o=cfg.ch[c.id]||{};return `<tr data-id="${c.id}"><td class="mut">${c.id}</td><td><input value="${nv(o.name)}" placeholder="${c.name}"></td><td><input value="${nv(o.cal_g??1)}"></td><td><input value="${nv(o.cal_o??0)}"></td>
 <td><input value="${nv(o.wl)}"></td><td><input value="${nv(o.wh)}"></td><td><input value="${nv(o.al)}"></td><td><input value="${nv(o.ah)}"></td><td><input type="checkbox" ${o.log!==false?'checked':''}></td></tr>`}).join('');
 fetch('/api/v1/lang').then(r=>r.json()).then(j=>$('lcur').textContent=j.name||j.lang)}
async function post(u,b){const r=await api(u,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b)});return r.json()}
async function saveCfg(){const b={name:$('c_name').value,sample_s:+$('c_sample_s').value,log_s:+$('c_log_s').value,tz:$('c_tz').value,ntp:$('c_ntp').value,
 wifi:{ssid:$('c_ssid').value,ap_only:$('c_ap_only').checked},display:{page_s:+$('c_page_s').value,bright:+$('c_bright').value,rot:(((+$('c_deg').value/90)+1)&3)|($('c_mirror').checked?4:0)},theme:palChanged()?'custom':$('c_theme').value,pal:curPal(),
 i2c:{khz:+$('c_i2c_khz').value,swap:$('c_i2c_swap').checked,pwr_pin:+$('c_pwr_pin').value,pwr_high:$('c_pwr_high').checked,pwr_off_ms:+$('c_pwr_off_ms').value},wd:{on:$('c_wd_on').checked,data_min:+$('c_wd_data').value,wifi_min:+$('c_wd_wifi').value}};if($('c_pass').value)b.wifi.pass=$('c_pass').value;
 const r=await post('/api/v1/config',b);await loadTheme();document.querySelectorAll('img[src^="/logo"]').forEach(i=>i.src='/logo?'+Date.now());msg(r.reboot?t('saved_reboot','Saved. Reboot to apply network or bus changes.'):t('saved','Saved.'))}
async function saveCh(){const ch={};const num=v=>v.trim()===''?null:parseFloat(v);
 document.querySelectorAll('#cht tr[data-id]').forEach(r=>{const i=r.querySelectorAll('input');ch[r.dataset.id]={name:i[0].value,cal_g:num(i[1].value)??1,cal_o:num(i[2].value)??0,
 wl:num(i[3].value),wh:num(i[4].value),al:num(i[5].value),ah:num(i[6].value),log:i[7].checked}});await post('/api/v1/config',{ch});msg(t('saved','Saved.'))}
async function scan(){$('scanr').textContent='...';const r=await api('/api/v1/scan',{method:'POST'});const j=await r.json();
 $('scanr').innerHTML=j.found.map(f=>`0x${f.addr.toString(16)}: ${f.model?'<b>'+f.model+'</b> '+(f.desc||''):t('unknown','unknown device')}`).join('<br>')+
 (j.found.some(f=>f.model)?`<br><button class="b" id="usesc">${t('use_these','Use these sensors')}</button>`:'');
 const u=$('usesc');if(u)u.onclick=async()=>{await post('/api/v1/config',{sensors:j.found.filter(f=>f.model).map(f=>({model:f.model,addr:f.addr}))});msg(t('saved','Saved.'));setTimeout(()=>{poll().then(openSet)},800)}}
async function clearLog(){if(!confirm(t('confirm_clear','Delete the log and the archive?')))return;if(!auth){alert(t('login_first','Log in from Settings first'));return}await api('/api/v1/log/clear',{method:'POST'});loadHw()}
async function upLang(){const f=$('lfile').files[0];if(!f)return;const j=JSON.parse(await f.text());const r=await post('/api/v1/lang',j);if(r.ok)location.reload()}
async function delLang(){await api('/api/v1/lang',{method:'DELETE'});location.reload()}
async function exp(s){const r=await api('/api/v1/config/export'+(s?'?secrets=1':''));const b=await r.blob();const a=document.createElement('a');a.href=URL.createObjectURL(b);a.download=(cfg?cfg.name:'config')+'_config.json';a.click()}
async function imp(){const f=$('cfile').files[0];if(!f)return;const j=JSON.parse(await f.text());delete j.name;const r=await post('/api/v1/config',j);msg(r.reboot?t('saved_reboot','Saved. Reboot to apply.'):t('saved','Saved.'))}
async function reboot(){if(confirm(t('confirm_reboot','Reboot the device?'))){await api('/api/v1/reboot',{method:'POST'});msg(t('rebooting','Rebooting...'))}}
async function loadHw(){const r=await fetch('/api/v1/hw');const j=await r.json();$('hw').textContent=JSON.stringify(j,null,2);$('prod').textContent='';$('about').textContent=j.product+' '+j.fw+' · '+j.chip+' · ID '+j.id;
 fetch('/api/v1/log.csv',{method:'HEAD'}).catch(()=>{});$('lsize').textContent=(j.log_kb!==undefined?j.log_kb+' KB':'')}
let TH=null,palDirty=false;const PK=['bg','surface','line','text','muted','ring','wave1','wave2','accent'];
function applyPal(p){const r=document.documentElement.style;r.setProperty('--bg',p.bg);r.setProperty('--card',p.surface);r.setProperty('--line',p.line);r.setProperty('--tx',p.text);r.setProperty('--mut',p.muted);r.setProperty('--acc',p.accent)}
async function loadTheme(){try{TH=await (await fetch('/api/v1/theme')).json();applyPal(TH.pal)}catch(e){}}
function palOf(id){const x=TH.themes.find(z=>z.id===id);return x?x.pal:TH.pal}
function fillTheme(){if(!TH)return;const s=$('c_theme');s.innerHTML=TH.themes.map(x=>`<option value="${x.id}">${x.name}</option>`).join('')+`<option value="custom">${t('custom','Custom')}</option>`;s.value=TH.id;palDirty=false;drawPal(TH.pal);
 s.onchange=()=>{if(s.value!=='custom'){palDirty=false;drawPal(palOf(s.value));applyPal(palOf(s.value))}}}
function drawPal(p){$('palg').innerHTML=PK.map(k=>`<div><label>${t('pal_'+k,k)}</label><input type="color" data-k="${k}" value="${p[k]}"></div>`).join('');
 document.querySelectorAll('#palg input').forEach(i=>i.oninput=()=>{palDirty=true;applyPal(curPal())})}
function curPal(){const o={};document.querySelectorAll('#palg input').forEach(i=>o[i.dataset.k]=i.value);return o}
function palChanged(){return palDirty||$('c_theme').value==='custom'}
async function pwrCycle(){const r=await api('/api/v1/sensors/power',{method:'POST'});msg(r.ok?t('pwr_done','Sensors switched off and on.'):t('pwr_none','No power pin configured.'))}
async function touchCal(){await api('/api/v1/touch/calibrate',{method:'POST'});msg(t('touch_go','Touch the four targets on the display.'))}
async function upLogo(){const f=$('lgfile').files[0];if(!f)return;const fd=new FormData();fd.append('logo',f,f.name);const r=await api('/api/v1/logo',{method:'POST',body:fd});
 if(r.ok){document.querySelectorAll('img[src^="/logo"]').forEach(i=>i.src='/logo?'+Date.now());msg(t('saved','Saved.'))}else msg(t('logo_bad','Logo refused: SVG or PNG, max 32 KB.'))}
async function delLogo(){await api('/api/v1/logo',{method:'DELETE'});document.querySelectorAll('img[src^="/logo"]').forEach(i=>i.src='/logo?'+Date.now())}
loadTheme();
auth=sg('auth');
fetch('/api/v1/lang').then(r=>r.json()).then(j=>{L=j.web||{};tr()}).catch(()=>{});
poll();loadHw();setInterval(poll,2000);setInterval(()=>{if($('chart').classList.contains('on'))loadChart()},60000);
</script></body></html>
)rawliteral";
