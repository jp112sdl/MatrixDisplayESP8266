#pragma once
#include <pgmspace.h>

const char WEB_INDEX_HTML[] PROGMEM = R"=====(<!DOCTYPE html>
<html lang="de">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>MatrixDisplay</title>
<style>
:root{--bg:#f3f4f6;--card:#fff;--text:#1f2937;--muted:#6b7280;--line:#e5e7eb;--accent:#1fa3ec;--ok:#16a34a;--err:#dc2626}
@media (prefers-color-scheme:dark){:root{--bg:#111827;--card:#1f2937;--text:#f3f4f6;--muted:#9ca3af;--line:#374151}}
*{box-sizing:border-box}
body{margin:0;font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--text)}
header{background:var(--accent);color:#fff;padding:14px 18px}
header h1{margin:0;font-size:1.25rem}
header small{opacity:.85}
main{max-width:760px;margin:0 auto;padding:14px}
.card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:14px 16px;margin-bottom:14px}
.card h2{margin:0 0 10px;font-size:1.05rem}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(160px,1fr));gap:6px 14px}
.kv span{display:block;color:var(--muted);font-size:.8rem}
.kv b{font-weight:600;word-break:break-all}
label{display:block;margin:10px 0 4px;font-size:.9rem}
.hint{color:var(--muted);font-size:.8rem;margin-top:3px}
input[type=text],input[type=password],input[type=number],input[type=url]{width:100%;padding:8px;border:1px solid var(--line);border-radius:6px;background:var(--bg);color:var(--text);font-size:1rem}
input[type=range]{width:100%}
.row{display:flex;gap:8px;align-items:center}
.row>*{flex:1}
button{border:0;border-radius:6px;background:var(--accent);color:#fff;padding:9px 14px;font-size:.95rem;cursor:pointer}
button.sec{background:var(--line);color:var(--text)}
button.danger{background:var(--err)}
button.small{padding:6px 10px;font-size:.8rem;flex:0 0 auto}
.seg{display:flex;border:1px solid var(--accent);border-radius:8px;overflow:hidden}
.seg button{flex:1;border-radius:0;background:transparent;color:var(--accent)}
.seg button.on{background:var(--accent);color:#fff}
.bar{height:10px;background:var(--line);border-radius:5px;overflow:hidden;margin-top:6px}
.bar div{height:100%;background:var(--accent);width:0;transition:width .3s}
.values{margin:6px 0 0;padding-left:18px}
.actions{display:flex;flex-wrap:wrap;gap:8px;margin-top:12px}
#toast{position:fixed;left:50%;bottom:20px;transform:translateX(-50%);padding:10px 16px;border-radius:8px;color:#fff;display:none;max-width:90%}
.hide{display:none}
</style>
</head>
<body>
<header><h1>MatrixDisplay</h1><small id="hdr">&nbsp;</small></header>
<main>

<section class="card">
  <h2>Status</h2>
  <div class="grid">
    <div class="kv"><span>Uhrzeit</span><b id="s_time">-</b></div>
    <div class="kv"><span>IP-Adresse</span><b id="s_ip">-</b></div>
    <div class="kv"><span>WLAN</span><b id="s_wifi">-</b></div>
    <div class="kv"><span>Laufzeit</span><b id="s_uptime">-</b></div>
    <div class="kv"><span>Freier Speicher</span><b id="s_heap">-</b></div>
    <div class="kv"><span>Letzter Abruf</span><b id="s_fetch">-</b></div>
  </div>
  <div class="kv" style="margin-top:8px"><span>Aktuelle Werte</span><ol class="values" id="s_values"></ol></div>
  <div class="actions"><button class="sec" onclick="post('/api/update').then(()=>toast('Daten werden neu geladen'))">Daten jetzt neu laden</button></div>
</section>

<section class="card">
  <h2>Helligkeit</h2>
  <div class="seg" id="modeSeg">
    <button data-mode="auto" onclick="setMode('auto')">Auto (Lichtsensor)</button>
    <button data-mode="manual" onclick="setMode('manual')">Manuell</button>
  </div>
  <div class="kv" style="margin-top:12px"><span>Aktuelle Helligkeit</span><b id="s_int">-</b> / 15</div>

  <div id="manualBox">
    <label for="intensity">Manuelle Helligkeit: <b id="intensityVal"></b></label>
    <input type="range" id="intensity" min="0" max="15" step="1">
    <div class="hint">Im manuellen Modus kann die Helligkeit auch mit Taste 1 umgeschaltet werden.</div>
  </div>

  <div id="autoBox">
    <label>Lichtsensor (A0): <b id="s_ldr">-</b> <span class="hint" id="s_ldrRaw"></span></label>
    <div class="bar"><div id="ldrBar"></div></div>
    <div class="row">
      <div><label for="autoMin">Helligkeit bei Dunkelheit: <b id="autoMinVal"></b></label><input type="range" id="autoMin" min="0" max="15"></div>
      <div><label for="autoMax">Helligkeit bei Tageslicht: <b id="autoMaxVal"></b></label><input type="range" id="autoMax" min="0" max="15"></div>
    </div>
    <div class="row">
      <div><label for="ldrDark">Sensorwert &bdquo;dunkel&ldquo;</label>
        <div class="row"><input type="number" id="ldrDark" min="0" max="1024"><button class="small sec" onclick="takeLdr('ldrDark')">aktuell</button></div></div>
      <div><label for="ldrBright">Sensorwert &bdquo;hell&ldquo;</label>
        <div class="row"><input type="number" id="ldrBright" min="0" max="1024"><button class="small sec" onclick="takeLdr('ldrBright')">aktuell</button></div></div>
    </div>
    <div class="hint">Raum abdunkeln bzw. hell beleuchten und jeweils &bdquo;aktuell&ldquo; drücken, um den Sensor zu kalibrieren.</div>
  </div>
</section>

<form id="cfg" onsubmit="return saveCfg(event)">
<section class="card">
  <h2>Anzeige &amp; Datenquelle</h2>
  <label for="url">Datenbezug URL</label>
  <input type="text" id="url" name="url" placeholder="http://1.2.3.4:8181/a.exe?ret=dom.GetObject(%22SV_Matrix%22).State()">
  <div class="row">
    <div><label for="refreshSeconds">Abruf alle (s)</label><input type="number" id="refreshSeconds" name="refreshSeconds" min="5" max="86400"></div>
    <div><label for="scrollPause">Anzeigedauer je Zeile (s)</label><input type="number" id="scrollPause" name="scrollPause" min="0" max="600"></div>
    <div><label for="scrollSpeed">Animation (ms/Schritt)</label><input type="number" id="scrollSpeed" name="scrollSpeed" min="1" max="1000"></div>
  </div>
  <div class="hint">Animation: kleinerer Wert = schneller.</div>
</section>

<section class="card">
  <h2>Uhrzeit</h2>
  <label for="ntpServer">NTP-Server</label>
  <input type="text" id="ntpServer" name="ntpServer">
  <label for="timezone">Zeitzone (POSIX-TZ)</label>
  <input type="text" id="timezone" name="timezone">
  <div class="hint">Deutschland: CET-1CEST,M3.5.0,M10.5.0/3</div>
</section>

<section class="card">
  <h2>Netzwerk</h2>
  <div class="row">
    <div><label for="ip">IP-Adresse</label><input type="text" id="ip" name="ip" placeholder="DHCP"></div>
    <div><label for="netmask">Netzmaske</label><input type="text" id="netmask" name="netmask" placeholder="255.255.255.0"></div>
    <div><label for="gw">Gateway</label><input type="text" id="gw" name="gw"></div>
  </div>
  <div class="hint">Leer lassen für DHCP. Änderungen werden erst nach einem Neustart wirksam.</div>
</section>

<section class="card">
  <h2>Zugriffsschutz</h2>
  <label for="webPassword">Passwort für diese Seite (Benutzer: admin)</label>
  <input type="password" id="webPassword" name="webPassword" autocomplete="new-password" maxlength="32">
  <div class="hint" id="pwHint"></div>
  <label id="clearPwBox" class="hide"><input type="checkbox" name="clearPassword" value="1"> Passwortschutz entfernen</label>
</section>

<div class="actions" style="margin-bottom:14px"><button type="submit">Speichern</button></div>
</form>

<section class="card">
  <h2>System</h2>
  <div class="actions">
    <button class="sec" onclick="sysAction('/api/restart','Gerät jetzt neu starten?')">Neustart</button>
    <button class="danger" onclick="sysAction('/api/portal','Gerät startet im Konfigurationsmodus (WLAN-Accesspoint &quot;DotMatrix-...&quot;). Fortfahren?')">WLAN neu einrichten</button>
  </div>
</section>
</main>
<div id="toast"></div>

<script>
const $=id=>document.getElementById(id);
let cfg={},tTimer;
function toast(msg,err){const t=$('toast');t.textContent=msg;t.style.background=err?'var(--err)':'var(--ok)';t.style.display='block';clearTimeout(tTimer);tTimer=setTimeout(()=>t.style.display='none',3500);}
async function req(path,data){
  const o=data!==undefined?{method:'POST',body:new URLSearchParams(data)}:{};
  const r=await fetch(path,o);let j={};try{j=await r.json();}catch(e){}
  if(!r.ok||j.ok===false)throw new Error(j.error||('HTTP '+r.status));
  return j;
}
const post=(p,d)=>req(p,d||{}).catch(e=>toast(e.message,true));

function showMode(m){
  document.querySelectorAll('#modeSeg button').forEach(b=>b.classList.toggle('on',b.dataset.mode===m));
  $('autoBox').classList.toggle('hide',m!=='auto');
  $('manualBox').classList.toggle('hide',m!=='manual');
}
function setMode(m){cfg.brightnessMode=m;showMode(m);post('/api/brightness',{mode:m});}
function bindRange(id,key){
  const el=$(id),val=$(id+'Val');
  el.oninput=()=>val.textContent=el.value;
  el.onchange=()=>post('/api/brightness',{[key]:el.value});
}
['intensity','autoMin','autoMax'].forEach(k=>bindRange(k,k));
['ldrDark','ldrBright'].forEach(k=>$(k).onchange=()=>post('/api/brightness',{[k]:$(k).value}));
let lastLdr=0;
function takeLdr(k){$(k).value=lastLdr;post('/api/brightness',{[k]:lastLdr}).then(()=>toast('Übernommen: '+lastLdr));}

async function loadCfg(){
  cfg=await req('/api/config');
  ['url','refreshSeconds','scrollPause','scrollSpeed','ntpServer','timezone','ip','netmask','gw','ldrDark','ldrBright'].forEach(k=>$(k).value=cfg[k]);
  ['intensity','autoMin','autoMax'].forEach(k=>{$(k).value=cfg[k];$(k+'Val').textContent=cfg[k];});
  $('webPassword').value='';
  $('webPassword').placeholder=cfg.passwordSet?'unverändert':'kein Passwort';
  $('pwHint').textContent=cfg.passwordSet?'Leer lassen, um das bestehende Passwort zu behalten.':'Derzeit ist kein Passwort gesetzt.';
  $('clearPwBox').classList.toggle('hide',!cfg.passwordSet);
  showMode(cfg.brightnessMode);
}
async function saveCfg(ev){
  ev.preventDefault();
  try{
    const r=await req('/api/config',new FormData($('cfg')));
    toast(r.restartRequired?'Gespeichert. Netzwerkänderung wird nach Neustart wirksam.':'Gespeichert');
    loadCfg();
  }catch(e){toast(e.message,true);}
  return false;
}
function sysAction(p,q){if(confirm(q))post(p).then(()=>toast('Gerät startet neu ...'));}

async function poll(){
  try{
    const s=await req('/api/status');
    $('hdr').textContent=s.hostname+' · Firmware '+s.version;
    $('s_time').textContent=s.time;
    $('s_ip').textContent=s.ip;
    $('s_wifi').textContent=s.ssid+' ('+s.rssi+' dBm)';
    $('s_uptime').textContent=s.uptime;
    $('s_heap').textContent=s.freeHeap+' Bytes';
    $('s_fetch').textContent=s.lastFetchAgo<0?'noch nie':'vor '+s.lastFetchAgo+' s';
    const ol=$('s_values');ol.innerHTML='';
    (s.values||[]).forEach(v=>{const li=document.createElement('li');li.textContent=v.replace(/\$/g,'°');ol.appendChild(li);});
    if(!s.values||!s.values.length){const li=document.createElement('li');li.textContent='(keine)';ol.appendChild(li);}
    $('s_int').textContent=s.intensity;
    lastLdr=s.ldrSmoothed;
    $('s_ldr').textContent=s.ldrSmoothed;
    $('s_ldrRaw').textContent='(roh '+s.ldrRaw+')';
    $('ldrBar').style.width=Math.min(100,s.ldrSmoothed/10.24)+'%';
    if(s.brightnessMode==='manual'&&document.activeElement!==$('intensity')){$('intensity').value=s.intensity;$('intensityVal').textContent=s.intensity;}
    if(s.brightnessMode!==cfg.brightnessMode){cfg.brightnessMode=s.brightnessMode;showMode(s.brightnessMode);}
  }catch(e){$('hdr').textContent='Verbindung unterbrochen ...';}
  setTimeout(poll,2000);
}
loadCfg().catch(e=>toast(e.message,true));
poll();
</script>
</body>
</html>
)=====";
