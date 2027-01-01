#pragma once
#include <Arduino.h>
// Interfaccia web servita dal dispositivo. Nessuna risorsa esterna: funziona anche in modalita' AP senza internet.
// Testi in inglese; la sezione "web" del file di lingua li sostituisce (attributi data-t).
const char WEB_UI[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Sensorium</title><link rel="icon" id="fav" href="data:,">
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
.cbox{margin:8px 0}.cbox .cl{display:flex;gap:10px;align-items:baseline;font-size:.9em;margin:0 2px 3px}.cbox .cl b{font-weight:600}.cbox .cl .cv{margin-left:auto;font-variant-numeric:tabular-nums}
.cwrap{position:relative}.cwrap canvas{height:150px;display:block}.cwrap canvas.ov{position:absolute;left:0;top:0;background:none;border-color:transparent;touch-action:none}
#chsw label{display:inline-flex;align-items:center;gap:5px;margin:4px 12px 4px 0;color:var(--tx)}.sw{display:inline-block;width:10px;height:10px;border-radius:2px}#ctime{font-variant-numeric:tabular-nums}
label{display:block;color:var(--mut);font-size:.85em;margin:10px 0 4px}
input,select{background:#0f1113;color:var(--tx);border:1px solid var(--line);border-radius:6px;padding:7px 9px;font-size:.95em;width:100%}
input[type=checkbox]{width:auto}
.row{display:grid;grid-template-columns:repeat(auto-fill,minmax(200px,1fr));gap:0 14px}
button.b{background:var(--acc);color:#111;border:0;border-radius:6px;padding:8px 14px;font-weight:600;cursor:pointer;margin:12px 8px 0 0}
button.s{background:var(--card);color:var(--tx);border:1px solid var(--line)}
a{color:var(--acc)}h3{margin:20px 0 6px;font-size:1em;color:var(--mut);text-transform:uppercase;letter-spacing:.05em}
table{width:100%;border-collapse:collapse;font-size:.9em}td,th{padding:5px 4px;border-bottom:1px solid var(--line);text-align:left}
td input{padding:4px 6px}pre{background:var(--card);padding:12px;border-radius:8px;overflow:auto;font-size:.85em}
.hq{display:inline-block;width:16px;height:16px;line-height:16px;text-align:center;border-radius:50%;background:var(--line);color:var(--tx);font-size:11px;cursor:pointer;margin-left:5px;vertical-align:1px;font-weight:600}
.hp{background:#0f1113;border:1px solid var(--line);border-radius:6px;padding:8px 10px;margin:4px 0;color:var(--tx);font-size:.85em;display:none}.hp.on{display:block}
#offl{display:none;background:var(--al);color:#111;padding:8px 14px;text-align:center;font-weight:600}.evl{color:#e8923a}
.msg{padding:8px 12px;border-radius:6px;background:#23303a;margin:10px 0;display:none}.mut{color:var(--mut);font-size:.9em}
</style></head><body>
<header><img src="/logo" alt="Sensorium" id="logo"><b id="dname"></b><span class="mut" id="prod"></span><span class="sp"></span><span id="clock"></span></header>
<div id="offl" data-t="offline">Device not reachable for more than 2 minutes: values on this page are not updated.</div>
<nav id="nav">
<button data-p="dash" data-t="nav_dash" class="on">Dashboard</button><button data-p="chart" data-t="nav_chart">Chart</button>
<button data-p="log" data-t="nav_log">Log</button><button data-p="set" data-t="nav_set">Settings</button><button data-p="sys" data-t="nav_sys">System</button>
</nav>
<main>
<section id="dash" class="on"><div class="grid" id="cards"></div><p class="mut" id="dashmsg"></p><p class="mut" id="evrec"></p></section>

<section id="chart"><div class="row"><div><label data-t="range">Range</label><select id="crange">
<option value="24h" data-t="r24">Last 24 hours (5 min averages)</option><option value="log" data-t="rlog">Whole log</option><option value="all" data-t="rall">Whole log + archive</option></select></div>
<div><label>&nbsp;</label><span class="mut" id="ctime"></span></div></div>
<div id="chsw"></div><div id="charts"></div>
<p class="mut" data-t="chart_note2">Move over a chart (or touch it) to read all values at the same moment. Download the CSV for analysis.</p></section>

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
<div><label><span data-t="sample_s">Sample every (s)</span><span class="hq" data-h="h_sample">?</span></label><input id="c_sample_s" type="number" min="1"></div>
<div><label data-t="log_s">Log every (s)</label><input id="c_log_s" type="number" min="1"></div><p class="hp" id="h_sample" data-t="h_sample">Sampling: how often sensors are read (display, alarms, live data). Log: how often a row is written to the flash log; a longer interval makes the log last longer.</p>
<div><label data-t="tz">Time zone (POSIX)</label><input id="c_tz"></div>
<div><label>NTP</label><input id="c_ntp"></div></div>
<h3 data-t="network">Network</h3><div class="row">
<div><label>SSID</label><input id="c_ssid"></div>
<div><label data-t="wifi_pass">WiFi password (empty = unchanged)</label><input id="c_pass" type="password" name="wifi_secret" autocomplete="new-password" readonly onfocus="this.removeAttribute('readonly')" data-lpignore="true"></div>
<div><label data-t="ap_only">Access point only</label><input id="c_ap_only" type="checkbox"></div></div>
<h4 data-t="wifi_more">More WiFi networks (joins the strongest available)</h4><div id="xnets"></div>
<button class="b s" onclick="XN.length<3&&(XN.push({ssid:'',pass:'',set:false}),drawXN())" data-t="wifi_add">Add network</button> <span class="mut" data-t="wifi_more_note">Static IP applies to the main network only; the others use DHCP.</span>
<h3 data-t="acc_h">Access from the BOOT button</h3><p class="mut" data-t="acc_note">Hold BOOT for 2 s: the display shows a QR to join the device network and one with the page address.</p>
<div class="row"><div><label><input type="radio" name="acc" id="c_acc_field" value="0"> <b data-t="acc_field">Field (closed)</b></label><p class="mut" data-t="acc_field_note">The QR codes give only the device network and the address; the admin password is asked as usual. Safer where other people can reach the board. A forgotten password can be reset only over USB with the installer.</p></div>
<div><label><input type="radio" name="acc" id="c_acc_lab" value="1"> <b data-t="acc_lab">Lab (open)</b></label><p class="mut" data-t="acc_lab_note">The admin password is also shown on the display. Anyone holding the board gets full access in seconds: handy at home or in the lab; risky where others can press BOOT (they could change settings and export the stored passwords).</p></div></div>
<h3 data-t="display">Display</h3><div class="row">
<div><label data-t="page_s">Page every (s, 0 = fixed)</label><input id="c_page_s" type="number" min="0"></div>
<div><label data-t="layout">Display pages</label><select id="c_layout"><option value="0" data-t="lay0">Live values + chart</option><option value="1" data-t="lay1">2 charts per page</option><option value="2" data-t="lay2">3 charts per page</option><option value="3" data-t="lay3">Values, then one chart per page</option><option value="4" data-t="lay4">One big value per page</option></select></div>
<div><label data-t="bright">Brightness (0-255)</label><input id="c_bright" type="number" min="0" max="255"></div>
<div><label data-t="rot">Rotation</label><select id="c_deg"><option value="0">0°</option><option value="90">90°</option><option value="180">180°</option><option value="270">270°</option></select></div>
<div><label data-t="theme">Colour theme</label><select id="c_theme"></select></div></div>
<div class="row">
<div><label><span data-t="idle_min">Dim after inactivity (min, 0 = never)</span><span class="hq" data-h="h_idle">?</span></label><input id="c_idle_min" type="number" min="0" max="240"></div>
<div><label data-t="idle_mode">When inactive</label><select id="c_idle_mode"><option value="0" data-t="idle_off">Backlight off</option><option value="1" data-t="idle_dim">Dimmed</option></select></div>
<div><label data-t="idle_bright">Dimmed brightness (0-255)</label><input id="c_idle_bright" type="number" min="0" max="255"></div>
<div><label data-t="wake_alarm">Wake up on warning or alarm</label><input id="c_wake_alarm" type="checkbox"></div>
<div><label data-t="status_rot">Status page in automatic rotation</label><input id="c_status_rot" type="checkbox"></div></div>
<p class="hp" id="h_idle" data-t="h_idle">After this time without touches the backlight turns off or dims. The first touch (or BOOT) only wakes the display, without changing page. With "wake up on warning or alarm" the display turns on by itself and jumps to the page of that channel.</p>
<div class="row">
<div><label><span data-t="night_on">Night brightness</span><span class="hq" data-h="h_night">?</span></label><input id="c_night_on" type="checkbox"></div>
<div><label data-t="night_from">From hour</label><input id="c_night_from" type="number" min="0" max="23"></div>
<div><label data-t="night_to">To hour</label><input id="c_night_to" type="number" min="0" max="23"></div>
<div><label data-t="night_bright">Night brightness (0-255)</label><input id="c_night_bright" type="number" min="0" max="255"></div></div>
<p class="hp" id="h_night" data-t="h_night">Between these hours the normal brightness is replaced by the night one (e.g. 22 to 7). It needs the clock to be set.</p>
<h3><span data-t="ev_h">Events</span><span class="hq" data-h="h_ev">?</span></h3>
<p class="hp" id="h_ev" data-t="h_ev">Up to 5 named events (e.g. "door opened", "batch poured"): they are written in the log with the values of that moment and shown as marks on the charts. Each event can have its own push-button on a GPIO (to GND): pressing it marks the event at once. IO35 has no internal pull-up and needs an external 10 kΩ resistor to 3.3 V. On the display, a long press on the "!" in the corner opens the list; a mark made there can be undone for 10 s.</p>
<table id="evt"></table>
<label><input type="checkbox" id="c_ev_area"> <span data-t="ev_area">Touch area "!" on the display (hold ~1 s)</span></label>
<h3 data-t="beep_h">Alarm beep</h3><div class="row">
<div><label data-t="beep_on">Beep when a channel enters alarm</label><input id="c_beep_on" type="checkbox"></div>
<div><label data-t="beep_vol">Volume (%)</label><input id="c_beep_vol" type="range" min="0" max="100"></div></div>
<p class="mut" data-t="beep_note">Needs a small speaker on the board's SPEAK connector.</p><button class="b s" onclick="beepTest()" data-t="beep_test">Test beep</button>
<p class="mut" id="tmsg"></p><button class="b s" onclick="touchCal()" data-t="touch_cal">Calibrate touch on the display</button>
<details><summary data-t="advanced">Advanced: mirrored display, palette editor, custom logo</summary>
<label><input type="checkbox" id="c_mirror"> <span data-t="mirror">Mirrored display</span></label>
<h3 data-t="palette">Palette</h3><p class="mut" data-t="pal_note">Saving changed colours creates a custom theme. Live preview on this page.</p><div class="pal" id="palg"></div>
<h3 data-t="logo">Logo</h3><p class="mut" data-t="logo_note">Customises this web page only: the display always shows the Sensorium emblem in the palette colours. SVG or PNG, max 32 KB. It uses log space: SVG is much smaller.</p>
<input type="file" id="lgfile" accept=".svg,.png"><button class="b s" onclick="upLogo()" data-t="logo_up">Upload logo</button><button class="b s" onclick="delLogo()" data-t="logo_reset">Default logo</button>
</details>
<h3 data-t="i2c">I2C bus</h3><div class="row">
<div><label data-t="i2c_khz">Speed (kHz)</label><input id="c_i2c_khz" type="number" min="10" max="400"></div>
<div><label data-t="i2c_swap">Swap SDA/SCL</label><input id="c_i2c_swap" type="checkbox"></div>
<div><label data-t="pwr_pin">Sensor power from GPIO</label><select id="c_pwr_pin"><option value="-1" data-t="none">none</option></select></div>
<div><label data-t="pwr_high">Sensors on when pin is high</label><input id="c_pwr_high" type="checkbox"></div>
<div><label data-t="pwr_off">Power-off time (ms)</label><input id="c_pwr_off_ms" type="number" min="100" max="10000"></div></div>
<p class="mut" data-t="pwr_note">With a power pin, a sensor that stays stuck is switched off and on automatically (at most once a minute). A GPIO can supply a few mA: enough for most I2C sensor boards.</p>
<button class="b s" onclick="pwrCycle()" data-t="pwr_now">Power-cycle sensors now</button>
<h3 data-t="watchdog">Watchdog</h3><div class="row">
<div><label data-t="wd_on">Restart automatically</label><input id="c_wd_on" type="checkbox"></div>
<div><label data-t="wd_data">…if no sensor data for (min)</label><input id="c_wd_data" type="number" min="1" max="1440"></div>
<div><label data-t="wd_wifi">…if WiFi down for (min, 0 = never)</label><input id="c_wd_wifi" type="number" min="0" max="1440"></div></div>
<div id="semsbox" style="display:none"><h3 data-t="sems">GoodWe SEMS+ (solar plants)</h3>
<p class="mut" data-t="sems_note">Reads your plants from the SEMS+ portal over the internet, read-only: PV, house, grid, battery and today's totals. Unofficial API: GoodWe may change it. Logging in from here closes the SEMS+ web page session (the phone app is not affected).</p>
<div class="row"><div><label data-t="sems_on">Enabled (reboots)</label><input id="c_sems_on" type="checkbox"></div>
<div><label data-t="sems_acc">SEMS+ account (email)</label><input id="c_sems_acc" name="sems_account_x" autocomplete="off" data-lpignore="true" spellcheck="false"></div>
<div><label data-t="sems_pw">Password</label><input id="c_sems_pw" type="password" name="sems_secret_x" autocomplete="new-password" readonly onfocus="this.removeAttribute('readonly')" data-lpignore="true"></div>
<div><label data-t="sems_poll">Live values every (s)</label><input id="c_sems_poll" type="number" min="20" max="3600"></div>
<div><label data-t="sems_stats">Totals every (s)</label><input id="c_sems_stats" type="number" min="120" max="3600"></div></div>
<p class="mut" id="semsst"></p>
<p><button class="b s" onclick="semsTest()" data-t="sems_test">Test login</button> <span id="semstest" class="mut"></span></p>
<h4 data-t="sems_plants">Plants</h4><div id="plants"></div>
<label data-t="sems_paste">Paste the address of a plant page from semsplus.goodwe.com (one per line, also several), or a plant ID</label>
<textarea id="c_sems_paste" rows="3" style="width:100%"></textarea>
<button class="b s" onclick="addPlants()" data-t="sems_add">Find plants</button> <span class="mut" id="pastemsg"></span>
</div>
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
<a href="#" onclick="exp(0);return false" data-t="export">Export</a> &middot; <a href="#" onclick="exp(1);return false" data-t="export_s">Export with passwords (personal backup)</a>
<p><input type="file" id="cfile" accept=".json"><button class="b s" onclick="imp()" data-t="import">Import</button></p>
<button class="b s" onclick="reboot()" data-t="reboot">Reboot</button>
</div></section>

<section id="sys"><div class="card" style="margin-bottom:12px"><img src="/logo" alt="" style="height:44px"><p id="about"></p>
<p class="mut"><span data-t="license">Licensed under the Apache License 2.0.</span> <span data-t="tribute">The name is a tribute to the song "Sensorium" by Epica.</span></p>
<p><a href="https://github.com/andreacolma/sensorium" target="_blank" rel="noopener">github.com/andreacolma/sensorium</a> · <a href="https://www.andreacolma.it/projects/sensorium" target="_blank" rel="noopener">andreacolma.it</a></p></div>
<div class="card" style="margin-bottom:12px"><h3 style="margin-top:0" data-t="apps_h">Paired apps</h3>
<p class="mut" data-t="apps_note">Phone apps paired with this device (WiFi). Revoke one if a phone is lost or no longer used: it will have to pair again with the admin password.</p><div id="apps"></div></div>
<div class="card" style="margin-bottom:12px"><h3 style="margin-top:0" data-t="fw_update">Firmware update</h3>
<p class="mut" data-t="fw_hint">Upload the sensorium-esp32-x.y.z-ota.bin file. Settings and log are kept. If the new firmware does not start, the device goes back to the previous one by itself.</p>
<p class="mut" id="otast"></p><input type="file" id="fwfile" accept=".bin"><button class="b" onclick="upFw()" data-t="fw_go">Update</button>
<div style="height:6px;background:var(--line);border-radius:3px;margin-top:10px"><div id="fwbar" style="height:6px;width:0;background:var(--acc);border-radius:3px"></div></div><p class="mut" id="fwmsg"></p></div>
<pre id="hw"></pre><button class="b s" onclick="navigator.clipboard.writeText(document.getElementById('hw').textContent)" data-t="copy">Copy for a bug report</button></section>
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
 if(b.dataset.p=='chart')loadChart();if(b.dataset.p=='set'){openSet();loadHw()}if(b.dataset.p=='sys')loadHw();if(b.dataset.p=='log')loadHw()});
function fmt(c){return c.v===null?'<span class="mut" style="font-size:.5em">'+t('waiting','waiting…')+'</span>':c.v}
let lastOk=Date.now(),favK='';
function setFav(){const a=cssv('var(--acc)')||'#C9A96A',b=cssv('var(--bg)')||'#151513',k=a+b+(st?st.name:'');if(k==favK)return;favK=k;const l=((st&&st.name)||'S').trim().charAt(0).toUpperCase().replace(/[<&"]/g,'');
 $('fav').href='data:image/svg+xml,'+encodeURIComponent(`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32"><circle cx="16" cy="16" r="15" fill="${b}" stroke="${a}" stroke-width="2"/><text x="16" y="22" font-family="sans-serif" font-size="17" font-weight="700" text-anchor="middle" fill="${a}">${l}</text></svg>`)}
setInterval(()=>{$('offl').style.display=Date.now()-lastOk>120000?'block':'none'},5000);
async function loadEv(){try{const j=await (await fetch('/api/v1/events')).json();const r=(j.recent||[]).slice(-3).reverse();$('evrec').innerHTML=r.length?t('ev_recent','Recent events')+': '+r.map(e=>`<b class="evl">${esc(e[1])}</b> <span class="mut">${new Date(e[0]*1000).toLocaleString()}</span>`).join(' · '):''}catch(e){}}
async function poll(){try{const r=await fetch('/api/v1/state');st=await r.json();lastOk=Date.now();$('offl').style.display='none';$('dname').textContent=st.name;document.title=st.name+' · Sensorium';setFav();
 if(!st.time_ok){fetch('/api/v1/time?e='+Math.floor(Date.now()/1000),{method:'POST'})}
 const d=new Date(st.time*1000);$('clock').textContent=st.time_ok?d.toLocaleString():t('no_time','time not set');
 const g=$('cards');if(!st.ch.length){$('dashmsg').textContent=t('no_sensors','No sensors configured. Go to Settings and scan the bus.')}else $('dashmsg').textContent='';
 g.innerHTML=st.ch.map(c=>`<div class="card st${c.st}"><div class="n">${c.name}</div><span class="v">${fmt(c)}</span><span class="u">${c.unit}</span>${c.ss&&c.ss!=='ok'?`<div class="n" style="color:var(--${c.ss==='missing'?'al':'warn'})">${t('ss_'+c.ss,c.ss==='missing'?'sensor not responding':c.ss==='wait'?'waiting for data':'sensor error')}</div>`:''}</div>`).join('');
}catch(e){}}
const CC=['var(--acc)','#5fb3d9','#7ccf8a','#e07a8a','#b48ee0','#e0c46a','#6ad0c4','#d99a5f'];let CD=null,HID=new Set();
try{HID=new Set(JSON.parse(localStorage.getItem('hid')||'[]'))}catch(e){}
function cssv(c){return c.startsWith('var(')?getComputedStyle(document.documentElement).getPropertyValue(c.slice(4,-1)).trim():c}
function parseCsv(txt){const L=txt.split('\n').filter(l=>l.trim());if(!L.length)return null;let H=L[0].split(',');const he=H[H.length-1].trim()=='event';if(he)H=H.slice(0,-1);const ev=[];const hd=H.slice(2).map(h=>{const m=h.match(/^(.*) \[(.*)\]$/);return m?{name:m[1].trim(),unit:m[2]}:{name:h.trim(),unit:''}});
 const t=[],v=hd.map(()=>[]);for(let i=1;i<L.length;i++){const f=L[i].split(',');const e=+f[0];if(!e)continue;if(he){const en=f.slice(hd.length+2).join(',').trim();if(en)ev.push([e,en])}t.push(e);for(let k=0;k<hd.length;k++){const x=f[k+2];v[k].push(x===undefined||x===''?null:+x)}}return{t,cols:hd,v,ev}}
function mergeCsv(a,b){if(!a)return b;if(!b)return a;const names=[...a.cols.map(c=>c.name)];b.cols.forEach(c=>{if(!names.includes(c.name))names.push(c.name)});
 const cols=names.map(n=>a.cols.find(c=>c.name==n)||b.cols.find(c=>c.name==n));const pick=(d,n)=>{const k=d.cols.findIndex(c=>c.name==n);return k<0?d.t.map(()=>null):d.v[k]};
 return{t:a.t.concat(b.t),cols,v:names.map(n=>pick(a,n).concat(pick(b,n))),ev:(a.ev||[]).concat(b.ev||[])}}
async function loadChart(){const r=$('crange').value;let d;
 try{if(r=='24h'){const j=await (await fetch('/api/v1/history')).json();const n=j.ch.length?j.ch[0].pts.length:0,t=[];for(let i=0;i<n;i++)t.push((j.last-(n-1-i))*j.bucket);
  d={t,ev:j.ev||[],gap:j.bucket*1.5,s:j.ch.map(c=>{const m=((st&&st.ch)||[]).find(x=>x.id==c.id)||{};return{key:c.id,name:m.name||c.id,unit:m.unit||'',v:c.pts}})}}
 else{$('charts').innerHTML='<p class="mut">...</p>';let o=null;if(r=='all'){const x=await fetch('/api/v1/log.csv?f=old');if(x.ok)o=parseCsv(await x.text())}
  const y=await fetch('/api/v1/log.csv');const c=y.ok?parseCsv(await y.text()):null;const m=mergeCsv(o,c);if(!m){$('charts').innerHTML='<p class="mut">'+t('no_data','No data yet')+'</p>';return}
  const dt=m.t.slice(1).map((x,i)=>x-m.t[i]).filter(x=>x>0).sort((p,q)=>p-q);const med=dt.length?dt[dt.length>>1]:60;
  d={t:m.t,ev:m.ev||[],gap:med*3,s:m.cols.map((c,k)=>({key:c.name,name:c.name,unit:c.unit,v:m.v[k]}))}}}catch(e){return}
 CD=d;drawAll()}
$('crange').onchange=loadChart;window.addEventListener('resize',()=>{if(CD&&$('chart').classList.contains('on'))drawAll()});
function nice(span,W){const st=[600,1800,3600,7200,10800,21600,43200,86400,172800,604800,2592000];const max=Math.max(2,Math.floor(W/80));return st.find(s=>span/s<=max)||st[st.length-1]}
function drawAll(){const d=CD,box=$('charts');if(!d||!d.t.length){box.innerHTML='<p class="mut">'+t('no_data','No data yet')+'</p>';return}
 $('chsw').innerHTML=d.s.map((s,i)=>`<label><input type="checkbox" data-k="${s.key}" ${HID.has(s.key)?'':'checked'}><span class="sw" style="background:${CC[i%8]}"></span>${s.name}</label>`).join('');
 document.querySelectorAll('#chsw input').forEach(c=>c.onchange=()=>{c.checked?HID.delete(c.dataset.k):HID.add(c.dataset.k);try{localStorage.setItem('hid',JSON.stringify([...HID]))}catch(e){}drawAll()});
 const vis=d.s.map((s,i)=>({s,i})).filter(o=>!HID.has(o.s.key));
 box.innerHTML=vis.map(o=>`<div class="cbox"><div class="cl"><span class="sw" style="background:${CC[o.i%8]}"></span><b>${o.s.name}</b><span class="mut">${o.s.unit}</span><span class="mut" id="mm${o.i}"></span><span class="cv" id="cv${o.i}"></span></div><div class="cwrap"><canvas id="cb${o.i}"></canvas><canvas class="ov" id="co${o.i}"></canvas></div></div>`).join('');
 const t0=d.t[0],t1=d.t[d.t.length-1]||t0+1,dpr=window.devicePixelRatio||1;
 vis.forEach(o=>{const cv=$('cb'+o.i),W=cv.clientWidth,H=cv.clientHeight;cv.width=W*dpr;cv.height=H*dpr;const x=cv.getContext('2d');x.scale(dpr,dpr);
  const ov=$('co'+o.i);ov.width=W*dpr;ov.height=H*dpr;ov.style.width=W+'px';ov.style.height=H+'px';
  const v=o.s.v,ok=v.filter(a=>a!==null);const L0=46,T0=8,GW=W-L0-8,GH=H-T0-20;o.g={L0,T0,GW,GH,W,H};
  x.font='11px system-ui';x.fillStyle=cssv('var(--mut)');x.strokeStyle=cssv('var(--line)');
  if(!ok.length){x.fillText(t('no_data','No data yet'),W/2-30,H/2);o.g.none=1;return}
  let mn=Math.min(...ok),mx=Math.max(...ok);$('mm'+o.i).textContent=`min ${mn} · max ${mx}`;if(mx-mn<.5){mn-=.25;mx+=.25}const pd=(mx-mn)*.08;mn-=pd;mx+=pd;o.g.mn=mn;o.g.mx=mx;
  for(let k=0;k<=3;k++){const y=T0+GH*k/3,val=mx-(mx-mn)*k/3;x.beginPath();x.moveTo(L0,y);x.lineTo(L0+GW,y);x.stroke();x.fillText(val.toFixed(mx-mn<10?1:0),4,y+4)}
  const span=t1-t0,step=nice(span,GW);const off=new Date(t0*1000).getTimezoneOffset()*60;
  for(let ts=Math.ceil((t0-off)/step)*step+off;ts<=t1;ts+=step){const X=L0+(ts-t0)*GW/(span||1),dd=new Date(ts*1000);x.beginPath();x.moveTo(X,T0);x.lineTo(X,T0+GH);x.stroke();
   const hm=String(dd.getHours()).padStart(2,'0')+':'+String(dd.getMinutes()).padStart(2,'0'),dm=dd.getDate()+'/'+(dd.getMonth()+1);x.fillText(step>=86400||hm=='00:00'&&span>86400?dm:hm,X-14,T0+GH+14)}
  (d.ev||[]).forEach((e,q)=>{if(e[0]<t0||e[0]>t1)return;const X=L0+(e[0]-t0)*GW/(span||1);x.save();x.strokeStyle='#e8923a';x.setLineDash([3,3]);x.beginPath();x.moveTo(X,T0);x.lineTo(X,T0+GH);x.stroke();x.restore();
   if(vis[0]===o){x.fillStyle='#e8923a';x.fillText(e[1],Math.min(X+3,L0+GW-x.measureText(e[1]).width),T0+10)}});
  x.strokeStyle=cssv(CC[o.i%8]);x.lineWidth=1.6;x.beginPath();let on=false,pt=0;
  for(let i=0;i<v.length;i++){if(v[i]===null||(on&&d.t[i]-pt>d.gap)){on=false;if(v[i]===null)continue}const X=L0+(d.t[i]-t0)*GW/(span||1),Y=T0+GH-(v[i]-mn)*GH/(mx-mn);on?x.lineTo(X,Y):x.moveTo(X,Y);on=true;pt=d.t[i]}x.stroke();
  const mv=e=>{const r=ov.getBoundingClientRect(),cx=(e.touches?e.touches[0].clientX:e.clientX)-r.left;cross(t0+(cx-L0)*(span||1)/GW,vis,t0,span)};
  ov.onpointermove=mv;ov.onpointerdown=mv;ov.onpointerleave=()=>cross(null,vis,t0,span)});
 cross(null,vis,t0,t1-t0)}
function near(ts){const T=CD.t;let lo=0,hi=T.length-1;while(hi-lo>1){const m=(lo+hi)>>1;T[m]<ts?lo=m:hi=m}return Math.abs(T[lo]-ts)<=Math.abs(T[hi]-ts)?lo:hi}
function cross(ts,vis,t0,span){const dpr=window.devicePixelRatio||1;let k=ts===null?-1:near(ts);
 if(k>=0&&(ts<t0||ts>t0+span))k=-1;let en='';if(k>=0&&CD.ev){const tol=Math.max(CD.gap||60,span/200);const e=CD.ev.find(e=>Math.abs(e[0]-ts)<=tol);if(e)en=' · '+e[1]}$('ctime').innerHTML=k>=0?esc(new Date(CD.t[k]*1000).toLocaleString())+(en?'<b class="evl">'+esc(en)+'</b>':''):'';
 vis.forEach(o=>{const ov=$('co'+o.i);if(!ov||!o.g)return;const x=ov.getContext('2d');x.setTransform(dpr,0,0,dpr,0,0);x.clearRect(0,0,o.g.W,o.g.H);const v=o.s.v,el=$('cv'+o.i);
  if(k<0){let j=v.length-1;while(j>=0&&v[j]===null)j--;el.textContent=j>=0?v[j]+' '+o.s.unit:'';return}
  const g=o.g,X=g.L0+(CD.t[k]-t0)*g.GW/(span||1);x.strokeStyle=cssv('var(--tx)');x.globalAlpha=.5;x.beginPath();x.moveTo(X,g.T0);x.lineTo(X,g.T0+g.GH);x.stroke();x.globalAlpha=1;
  if(v[k]!==null&&!g.none){const Y=g.T0+g.GH-(v[k]-g.mn)*g.GH/(g.mx-g.mn);x.fillStyle=cssv(CC[o.i%8]);x.beginPath();x.arc(X,Y,3.5,0,7);x.fill()}
  el.textContent=v[k]===null?'--':v[k]+' '+o.s.unit})}
function showLogin(s){$('login').style.display=s?'block':'none';$('setf').style.display=s?'none':'block'}
async function login(){auth='Basic '+btoa('admin:'+$('pw').value);const r=await fetch('/api/v1/login',{method:'POST',headers:{Authorization:auth}});
 if(r.ok){ss('auth',auth);showLogin(false);openSet()}else{auth='';alert(t('bad_pw','Wrong password'))}}
async function openSet(){if(!auth){showLogin(true);return}try{const r=await api('/api/v1/config');cfg=await r.json();showLogin(false);fill()}catch(e){}}
function fill(){$('c_name').value=cfg.name;$('c_sample_s').value=cfg.sample_s;$('c_log_s').value=cfg.log_s;$('c_tz').value=cfg.tz;$('c_ntp').value=cfg.ntp;
 $('c_ssid').value=cfg.wifi.ssid;XN=(cfg.wifi.extra||[]).map(n=>({ssid:n.ssid,pass:'',set:!!n.pass_set}));drawXN();$('c_ap_only').checked=cfg.wifi.ap_only;$((cfg.access&&cfg.access.qr_open)?'c_acc_lab':'c_acc_field').checked=true;$('c_page_s').value=cfg.display.page_s;$('c_layout').value=cfg.display.layout||0;$('c_bright').value=cfg.display.bright;{const D=cfg.display,N=D.night||{};$('c_idle_min').value=D.idle_min||0;$('c_idle_mode').value=D.idle_mode||0;$('c_idle_bright').value=D.idle_bright??20;$('c_wake_alarm').checked=D.wake_alarm!==false;$('c_status_rot').checked=D.status_rot!==false;$('c_night_on').checked=!!N.on;$('c_night_from').value=N.from??22;$('c_night_to').value=N.to??7;$('c_night_bright').value=N.bright??30}
 {const E=cfg.events||{names:[],gpio:[],pins:[]};$('c_ev_area').checked=E.area!==false;$('evt').innerHTML=`<tr><th>#</th><th>${t('name','Name')}</th><th>${t('ev_btn','Button')}</th></tr>`+[0,1,2,3,4].map(k=>`<tr><td class="mut">${k+1}</td><td><input id="c_evn${k}" maxlength="19" value="${esc(E.names[k]||'')}" placeholder="${k?'':t('ev_ph','e.g. door opened')}"></td><td><select id="c_evg${k}"><option value="-1">${t('none','none')}</option>${(E.pins||[]).map(p=>`<option value="${p}" ${E.gpio[k]==p?'selected':''}>GPIO${p}${p==35?' (10k pull-up)':' (LED)'}</option>`).join('')}</select></td></tr>`).join('');
  const B=cfg.beep||{};$('c_beep_on').checked=!!B.on;$('c_beep_vol').value=B.vol??50}
 $('c_deg').value=((cfg.display.rot-1)&3)*90;$('c_mirror').checked=!!(cfg.display.rot&4);$('tmsg').textContent=cfg.touch.ok?'':t('touch_needed','Touch is not calibrated for this rotation.');fillTheme();
 $('c_i2c_khz').value=cfg.i2c.khz;$('c_i2c_swap').checked=cfg.i2c.swap;{const sp=$('c_pwr_pin');while(sp.options.length>1)sp.remove(1);const lp=(cfg.hw&&cfg.hw.led_pins)||[4,16,17];['R','G','B'].forEach((c,k)=>{const o=document.createElement('option');o.value=lp[k];o.textContent='GPIO'+lp[k]+' (LED '+c+')';sp.appendChild(o)});const o=document.createElement('option');o.value=1;o.textContent='GPIO1 (TX: serial off)';sp.appendChild(o);sp.value=cfg.i2c.pwr_pin}$('c_pwr_high').checked=cfg.i2c.pwr_high;$('c_pwr_off_ms').value=cfg.i2c.pwr_off_ms;$('c_wd_on').checked=cfg.wd.on;$('c_wd_data').value=cfg.wd.data_min;$('c_wd_wifi').value=cfg.wd.wifi_min;if(cfg.sems){PL=(cfg.sems.plants||[]).map(p=>({id:p.id,name:p.name}));drawPlants();$('c_sems_on').checked=cfg.sems.on;$('c_sems_acc').value=cfg.sems.account;$('c_sems_poll').value=cfg.sems.poll_s;$('c_sems_stats').value=cfg.sems.stats_s;$('c_sems_pw').value='';$('c_sems_pw').placeholder=cfg.sems.pwd_set?t('unchanged','(unchanged)'):''}
 $('sensl').innerHTML=cfg.sensors.length?cfg.sensors.map(s=>`${s.model} @ 0x${s.addr.toString(16)}`).join('<br>'):t('none','none');fetch('/api/v1/hw').then(r=>r.json()).then(h=>{$('sensl').innerHTML=h.sensors.length?h.sensors.map(s=>`${s.model} @ 0x${s.addr.toString(16)} · <b style="color:var(--${s.state==='ok'?'ok':s.state==='missing'?'al':'warn'})">${t('ss_'+s.state,s.state==='wait'?'waiting for data':s.state)}</b>${s.detail?' · <span class="mut">'+esc(s.detail)+'</span>':''} · ${s.reads} ${t('reads','reads')}${s.net?'':`, ${s.errors} ${t('errors','errors')}, ${s.recoveries} ${t('recoveries','recoveries')}`}`).join('<br>')+`<br><span class="mut">${t('power_cycles','Power cycles')}: ${h.i2c.power_cycles} · ${t('bus_recoveries','Bus recoveries')}: ${h.i2c.recoveries}</span>`:t('none','none')})
 const ids=(st&&st.ch)||[];const nv=v=>v===null||v===undefined?'':v;
 $('cht').innerHTML=`<tr><th>${t('channel','Channel')}</th><th>${t('name','Name')}</th><th>${t('gain','Gain')}</th><th>${t('offset','Offset')}</th><th>${t('warn_lo','Warn <')}</th><th>${t('warn_hi','Warn >')}</th><th>${t('al_lo','Alarm <')}</th><th>${t('al_hi','Alarm >')}</th><th>Log</th></tr>`+
 ids.map(c=>{const o=cfg.ch[c.id]||{};return `<tr data-id="${c.id}"><td class="mut">${c.id}</td><td><input value="${nv(o.name)}" placeholder="${c.name}"></td><td><input value="${nv(o.cal_g??1)}"></td><td><input value="${nv(o.cal_o??0)}"></td>
 <td><input value="${nv(o.wl)}"></td><td><input value="${nv(o.wh)}"></td><td><input value="${nv(o.al)}"></td><td><input value="${nv(o.ah)}"></td><td><input type="checkbox" ${o.log!==false?'checked':''}></td></tr>`}).join('');
 fetch('/api/v1/lang').then(r=>r.json()).then(j=>$('lcur').textContent=j.name||j.lang)}
async function beepTest(){await post('/api/v1/beep',{vol:+$('c_beep_vol').value})}
document.addEventListener('click',e=>{const q=e.target.closest('.hq');if(!q)return;e.preventDefault();const p=$(q.dataset.h);if(p)p.classList.toggle('on')});
async function post(u,b){const r=await api(u,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b)});return r.json()}
async function saveCfg(){const b={name:$('c_name').value,sample_s:+$('c_sample_s').value,log_s:+$('c_log_s').value,tz:$('c_tz').value,ntp:$('c_ntp').value,
 wifi:{ssid:$('c_ssid').value,ap_only:$('c_ap_only').checked},display:{page_s:+$('c_page_s').value,layout:+$('c_layout').value,bright:+$('c_bright').value,idle_min:+$('c_idle_min').value,idle_mode:+$('c_idle_mode').value,idle_bright:+$('c_idle_bright').value,wake_alarm:$('c_wake_alarm').checked,status_rot:$('c_status_rot').checked,night:{on:$('c_night_on').checked,from:+$('c_night_from').value,to:+$('c_night_to').value,bright:+$('c_night_bright').value},rot:(((+$('c_deg').value/90)+1)&3)|($('c_mirror').checked?4:0)},theme:palChanged()?'custom':$('c_theme').value,pal:curPal(),
 i2c:{khz:+$('c_i2c_khz').value,swap:$('c_i2c_swap').checked,pwr_pin:+$('c_pwr_pin').value,pwr_high:$('c_pwr_high').checked,pwr_off_ms:+$('c_pwr_off_ms').value},wd:{on:$('c_wd_on').checked,data_min:+$('c_wd_data').value,wifi_min:+$('c_wd_wifi').value},sems:{on:$('c_sems_on').checked,account:$('c_sems_acc').value.trim(),plants:PL,poll_s:+$('c_sems_poll').value,stats_s:+$('c_sems_stats').value}};b.access={qr_open:$('c_acc_lab').checked};b.events={names:[0,1,2,3,4].map(k=>$('c_evn'+k).value.trim()),gpio:[0,1,2,3,4].map(k=>+$('c_evg'+k).value),area:$('c_ev_area').checked};b.beep={on:$('c_beep_on').checked,vol:+$('c_beep_vol').value};if($('c_pass').value)b.wifi.pass=$('c_pass').value;b.wifi.extra=XN.filter(n=>n.ssid.trim()).map(n=>{const o={ssid:n.ssid.trim()};if(n.pass)o.pass=n.pass;return o});if($('c_sems_pw').value)b.sems.pass=$('c_sems_pw').value;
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
let XN=[];
function drawXN(){$('xnets').innerHTML=XN.length?'<table>'+XN.map((n,i)=>`<tr><td><input class="xs" data-i="${i}" value="${esc(n.ssid)}" placeholder="SSID" maxlength="32" autocomplete="off" data-lpignore="true"></td><td><input class="xp" data-i="${i}" type="password" placeholder="${n.set?t('unchanged','(unchanged)'):t('password','Password')}" autocomplete="new-password" readonly onfocus="this.removeAttribute('readonly')" data-lpignore="true"></td><td><button class="b s" onclick="XN.splice(${i},1);drawXN()">✕</button></td></tr>`).join('')+'</table>':'';
 document.querySelectorAll('#xnets .xs').forEach(e=>e.oninput=()=>XN[+e.dataset.i].ssid=e.value);document.querySelectorAll('#xnets .xp').forEach(e=>e.oninput=()=>XN[+e.dataset.i].pass=e.value)}
async function semsTest(){const o=$('semstest');o.textContent='…';try{const r=await api('/api/v1/sems/test',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({account:$('c_sems_acc').value.trim(),pass:$('c_sems_pw').value})});const j=await r.json();const off=j.dev_ms?Math.round((j.dev_ms-Date.now())/1000):null;o.innerHTML=`<b style="color:var(--${j.ok?'ok':'al'})">${esc(j.msg||'')}</b>`+(j.fp?` <span class="mut">· MD5 ${esc(j.fp)}…</span>`:'')+(off!==null?` <span class="mut">· ${t('clock_off','clock offset')} ${off>0?'+':''}${off} s</span>`:'')}catch(e){o.textContent=e.message}}
async function exp(s){const r=await api('/api/v1/config/export'+(s?'?secrets=1':''));const b=await r.blob();const a=document.createElement('a');a.href=URL.createObjectURL(b);a.download=(cfg?cfg.name:'config')+'_config.json';a.click()}
async function imp(){const f=$('cfile').files[0];if(!f)return;const j=JSON.parse(await f.text());delete j.name;const r=await post('/api/v1/config',j);msg(r.reboot?t('saved_reboot','Saved. Reboot to apply.'):t('saved','Saved.'))}
async function reboot(){if(confirm(t('confirm_reboot','Reboot the device?'))){await api('/api/v1/reboot',{method:'POST'});msg(t('rebooting','Rebooting...'))}}
async function loadApps(){try{const r=await api('/api/v1/apps');if(!r.ok)return;const j=await r.json();$('apps').innerHTML=j.apps.length?'<table>'+j.apps.map(a=>`<tr><td>${esc(a.name)}</td><td class="mut">${a.at>1700000000?new Date(a.at*1000).toLocaleDateString():''}</td><td><button class="b s" onclick="revokeApp(${a.i})">${t('apps_revoke','Revoke')}</button></td></tr>`).join('')+'</table>':`<p class="mut">${t('apps_none','No paired apps.')}</p>`}catch(e){}}
async function revokeApp(i){if(!confirm(t('apps_confirm','Revoke this app?')))return;await api('/api/v1/apps/revoke',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({i})});loadApps()}
async function loadHw(){const r=await fetch('/api/v1/hw');const j=await r.json();if(j.sems&&$('semsbox')){$('semsbox').style.display=j.sems.available?'':'none';SMAX=j.sems.max_plants||4;$('semsst').textContent=j.sems.on?('SEMS+: '+(j.sems.status||'')+(j.sems.failures?' · '+t('errors','errors')+' '+j.sems.failures:'')):'';PST=j.sems.plants||[];drawPlants()}if(j.ota)$('otast').textContent=`${t('fw_running','Running')}: ${j.fw} (${j.ota.slot})`+(j.ota.trial?' · '+t('fw_trial','on trial'):'')+(j.ota.rolled_back?' · '+t('fw_rb','went back from')+' '+j.ota.rb_from:'');$('hw').textContent=JSON.stringify(j,null,2);$('prod').textContent='';{const u=j.uptime||0,dd=Math.floor(u/86400),hh=Math.floor(u%86400/3600),mi=Math.floor(u%3600/60);$('about').textContent=j.product+' '+j.fw+' · '+j.chip+' · ID '+j.id+' · '+t('uptime','up')+' '+(dd?dd+'d ':'')+hh+'h '+mi+'m'}loadApps();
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
function upFw(){const f=$('fwfile').files[0];if(!f)return;if(!auth){alert(t('login_first','Log in from Settings first'));return}
 if(!confirm(t('fw_confirm','Update the firmware now? The device reboots at the end.')))return;
 const fd=new FormData();fd.append('fw',f,f.name);const x=new XMLHttpRequest();x.open('POST','/api/v1/ota');x.setRequestHeader('Authorization',auth);
 x.upload.onprogress=e=>{if(e.lengthComputable)$('fwbar').style.width=(e.loaded*100/e.total).toFixed(0)+'%'};
 x.onload=()=>{let j={};try{j=JSON.parse(x.responseText)}catch(e){}
  if(x.status==200&&j.ok){$('fwmsg').textContent=t('fw_ok','Done, rebooting into')+' '+(j.version||'')+'...';setTimeout(()=>location.reload(),15000)}
  else{$('fwbar').style.width='0';$('fwmsg').textContent=t('fw_err','Update refused')+': '+(j.error||x.status)}};
 x.onerror=()=>{$('fwmsg').textContent=t('fw_err','Update refused')};$('fwmsg').textContent=t('fw_sending','Uploading, do not switch off...');x.send(fd)}
let PL=[],PST=[],SMAX=4;
function esc(x){return String(x).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]))}
function drawPlants(){const b=$('plants');if(!b)return;if(!PL.length){b.innerHTML='<p class="mut">'+t('sems_none','No plant yet: paste the address of its page below.')+'</p>';return}
 b.innerHTML='<table><tr><th>'+t('name','Name')+'</th><th>ID</th><th>'+t('state','State')+'</th><th></th></tr>'+PL.map((p,i)=>`<tr><td><input data-i="${i}" class="pn" value="${esc(p.name)}" maxlength="15" style="width:9em"></td><td class="mut" style="font-size:.85em">${esc(p.id)}</td><td class="mut">${esc((PST[i]&&PST[i].status)||'')}</td><td><button class="b s" onclick="PL.splice(${i},1);drawPlants()">✕</button></td></tr>`).join('')+'</table>';
 document.querySelectorAll('#plants .pn').forEach(e=>e.oninput=()=>{PL[+e.dataset.i].name=e.value})}
// ricava l'ID impianto dall'indirizzo della pagina SEMS+: dopo il "?" c'e' il base64 di {"stationId":...,"stationName":...}
function plantsFromText(txt){const out=[],UU=/[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}/ig;
 const tryB64=s=>{try{s=decodeURIComponent(s)}catch(e){}s=s.replace(/-/g,'+').replace(/_/g,'/').replace(/\s/g,'');while(s.length%4)s+='=';try{const o=JSON.parse(decodeURIComponent(escape(atob(s))));if(o&&o.stationId)return{id:String(o.stationId),name:String(o.stationName||'').slice(0,15)}}catch(e){}return null};
 for(const line of txt.split(/\n+/).map(l=>l.trim()).filter(l=>l)){let found=null;
  const parts=line.split(/[?#&=]/).filter(x=>x.length>=8);
  for(const p of parts){found=tryB64(p);if(found)break}
  if(!found){const m=line.match(UU);if(m)m.forEach(id=>out.push({id,name:''}));continue}
  out.push(found)}
 return out}
function addPlants(){const f=plantsFromText($('c_sems_paste').value);let n=0,dup=0,full=0;
 for(const p of f){if(PL.some(x=>x.id.toLowerCase()==p.id.toLowerCase())){dup++;continue}if(PL.length>=SMAX){full++;continue}PL.push(p);n++}
 drawPlants();$('pastemsg').textContent=!f.length?t('sems_notfound','No plant ID found in the text.'):(t('sems_added','Added')+': '+n+(dup?' · '+t('sems_dup','already there')+': '+dup:'')+(full?' · '+t('sems_full','limit reached')+' ('+SMAX+')':'')+'. '+t('sems_save','Remember to Save.'));
 if(n)$('c_sems_paste').value=''}
loadTheme();
auth=sg('auth');
fetch('/api/v1/lang').then(r=>r.json()).then(j=>{L=j.web||{};tr()}).catch(()=>{});
poll();loadHw();loadEv();setInterval(poll,2000);setInterval(loadEv,10000);setInterval(()=>{if($('chart').classList.contains('on')&&$('crange').value=='24h')loadChart()},60000);
</script></body></html>
)rawliteral";
