#pragma once
static const char WEB_PAGE[] = R"rawliteral(<!doctype html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Busanzeige</title>
<style>
:root{--red:#A0302C;--red-d:#7E2522;--ink:#1C1F22;--muted:#61676C;--bg:#EEF0EE;--card:#FFFFFF;--line:#C9CDC9}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
header{background:var(--red);color:#fff;padding:18px 20px}
header h1{margin:0 auto;max-width:480px;font-size:1.6rem;font-weight:800;letter-spacing:-.01em}
main{max-width:480px;margin:0 auto;padding:20px}
h2{font-size:1.05rem;margin:28px 0 10px}
select,input[type=search],input[type=text]{width:100%;font:inherit;padding:12px 14px;border:1px solid var(--line);border-radius:10px;background:#fff}
select:focus-visible,input:focus-visible,button:focus-visible{outline:3px solid #2F6FB2;outline-offset:2px}
.results{list-style:none;margin:6px 0 0;padding:0}
.results button{width:100%;text-align:left;font:inherit;background:#fff;border:0;border-bottom:1px solid var(--bg);padding:11px 14px;cursor:pointer}
.results button:hover{background:#F6F7F6}
.results li:first-child button{border-radius:10px 10px 0 0}.results li:last-child button{border-radius:0 0 10px 10px;border:0}
.note{color:var(--muted);font-size:.9rem;margin:8px 0 0}
.stop{background:var(--card);border-radius:12px;padding:16px;margin-bottom:12px;border-left:6px solid var(--red)}
.stop-head{display:flex;justify-content:space-between;align-items:baseline;gap:12px}
.stop-name{font-weight:700;font-size:1.1rem}
.link{background:none;border:0;color:var(--muted);font:inherit;font-size:.9rem;text-decoration:underline;cursor:pointer;padding:4px}
.chips{display:flex;flex-wrap:wrap;gap:8px;margin-top:12px}
.chip{font:700 1rem/1 system-ui,sans-serif;font-variant-numeric:tabular-nums;min-width:48px;padding:10px 12px;border-radius:8px;border:2px solid var(--line);background:#fff;color:var(--ink);cursor:pointer}
.chip[aria-pressed=true]{background:var(--red);border-color:var(--red);color:#fff}
.dirs{margin-top:14px;display:grid;gap:8px}
.dirs label{display:grid;grid-template-columns:minmax(48px,auto) 1fr;align-items:center;gap:10px;font-weight:700}
.walk{display:flex;align-items:center;gap:8px;margin-top:14px;font-weight:700}
.walk input{width:76px;font:inherit;font-weight:400;padding:9px 10px;border:1px solid var(--line);border-radius:10px;background:#fff}
.dirs select{min-width:0;padding:9px 10px;font-weight:400;text-overflow:ellipsis}
.save{margin-top:24px;width:100%;font:700 1.05rem system-ui,sans-serif;padding:14px;border:0;border-radius:10px;background:var(--ink);color:#fff;cursor:pointer}
.save:disabled{opacity:.5;cursor:default}
.status{min-height:1.5em;margin-top:10px;font-weight:600}
.status.err{color:var(--red)}
.update{margin-top:40px;padding-top:16px;border-top:1px solid var(--line);display:flex;justify-content:space-between;align-items:center;gap:12px;color:var(--muted);font-size:.9rem}
.update button{font:inherit;font-weight:600;padding:8px 12px;border-radius:8px;border:1px solid var(--line);background:#fff;color:var(--ink);cursor:pointer}
.update button:disabled{opacity:.5;cursor:default}
.toggle{display:flex;align-items:center;gap:10px;font-weight:600;cursor:pointer}
.toggle input{width:22px;height:22px;accent-color:var(--red)}
.times{display:flex;gap:12px;margin-top:12px}
.times label{flex:1;display:grid;gap:4px;color:var(--muted);font-size:.9rem}
.times input{font:inherit;color:var(--ink);padding:10px 12px;border:1px solid var(--line);border-radius:10px;background:#fff}
.times input:disabled{opacity:.5}
.empty{color:var(--muted);background:var(--card);border-radius:12px;padding:16px}
@media (prefers-reduced-motion:no-preference){.chip{transition:background .12s,border-color .12s}}
</style></head>
<body>
<header><h1>Busanzeige</h1></header>
<main>
<h2>Verkehrsanbieter</h2>
<select id="provider" aria-label="Verkehrsanbieter"></select>

<h2>Haltestelle hinzufügen</h2>
<input type="search" id="q" placeholder="z. B. Dreiecksplatz" autocomplete="off" aria-label="Haltestelle suchen">
<ul class="results" id="results"></ul>
<p class="note" id="searchNote"></p>

<h2>Angezeigte Haltestellen</h2>
<div id="stops"></div>
<p class="note">Fußweg: Was du von hier aus nicht mehr erreichst, verschwindet von der Anzeige. 0 = alles anzeigen.</p>
<h2>Ziele kürzen</h2>
<input type="text" id="hide" placeholder="z. B. Bochum, Chemnitz" autocomplete="off" aria-label="Wörter, die aus den Zielen entfernt werden">
<p class="note">Diese Wörter werden aus den Zielen auf der Anzeige entfernt, mehrere mit Komma trennen. Aus „Bochum Blankensteiner Str.“ wird so „Blankensteiner Str.“.</p>
<h2>Animationen</h2>
<label class="toggle"><input type="checkbox" id="animate"> Fahrzeuge holen Abfahrten ab</label>
<p class="note">Ist eine Abfahrt vorbei, fährt das passende Fahrzeug durchs Bild und nimmt sie mit, die anderen rücken nach. Vom 23. Dezember bis 11. Januar schneit es, und es gibt noch mehr zu entdecken. Aus: Alles springt ohne Bewegung um.</p>
<h2>Nachtmodus</h2>
<label class="toggle"><input type="checkbox" id="night"> Nachts dunkler</label>
<div class="times"><label>Von<input type="time" id="nFrom" value="22:00"></label><label>Bis<input type="time" id="nTo" value="06:00"></label></div>
<p class="note">In diesem Zeitraum leuchtet die Anzeige auf der geringsten Stufe. Antippen zeigt sie kurz in normaler Helligkeit.</p>
<button class="save" id="save">Speichern</button>
<div class="status" id="status" role="status"></div>
<div class="update"><span id="upd" role="status"></span><button id="updBtn">Nach Updates suchen</button></div>
</main>
<script>
const MAX=4;let stops=[],provider="",invert=false;  // invert is set on /dev, kept as is here
const linesOf={},bare=l=>l.split(">")[0],key=l=>bare(l).replaceAll(" ","");  // "S1" and "S 1" are the same line; "S1>H" = only that direction
const $=id=>document.getElementById(id);
function el(tag,props,...kids){const e=document.createElement(tag);Object.assign(e,props||{});kids.forEach(k=>e.append(k));return e}
function setStatus(t,err){const s=$('status');s.textContent=t;s.className='status'+(err?' err':'')}

async function loadLines(s){
  try{const r=await fetch('/api/lines?provider='+encodeURIComponent(provider)+'&lid='+encodeURIComponent(s.lid));if(!r.ok)throw 0;linesOf[s.lid]=await r.json()}
  catch(e){linesOf[s.lid]=null}
  render();
}
function render(){
  const box=$('stops');box.replaceChildren();
  if(!stops.length){box.append(el('p',{className:'empty',textContent:'Noch keine Haltestelle. Suche oben nach einer Haltestelle.'}))}
  stops.forEach((s,i)=>{
    const known=linesOf[s.lid];
    const all=[...(known||[]).map(l=>l.name),...s.lines.map(bare)].filter((l,j,a)=>a.findIndex(x=>key(x)===key(l))===j).sort((a,b)=>(parseInt(a)||1e9)-(parseInt(b)||1e9)||a.localeCompare(b));
    const chips=el('div',{className:'chips'});
    all.forEach(l=>{const on=s.lines.some(x=>key(x)===key(l));
      chips.append(el('button',{className:'chip',textContent:l,ariaPressed:String(on),onclick(){s.lines=on?s.lines.filter(x=>key(x)!==key(l)):[...s.lines,l];render()}}))});
    const dirs=el('div',{className:'dirs'});
    all.forEach(l=>{const at=s.lines.findIndex(x=>key(x)===key(l));if(at<0)return;
      const info=(known||[]).find(x=>key(x.name)===key(l))||{},dir=s.lines[at].split('>')[1]||'';
      if(!dir&&!(info.H&&info.R))return;  // only one direction here: nothing to choose
      const sel=el('select',{onchange(){s.lines[at]=bare(s.lines[at])+(sel.value&&'>'+sel.value)}},el('option',{value:'',textContent:'Beide Richtungen'}),
        ...['H','R'].map(d=>el('option',{value:d,textContent:info[d]?'Nur nach '+info[d]:d===dir?'Nur gewählte Richtung':'Nur Gegenrichtung'})));
      sel.value=dir;dirs.append(el('label',{},l,sel))});
    const note=known===undefined?'Linien werden geladen …':known===null?'Linien konnten nicht geladen werden.':
      s.lines.length?'':'Keine Linie ausgewählt: Diese Haltestelle wird nicht angezeigt.';
    box.append(el('section',{className:'stop'},
      el('div',{className:'stop-head'},el('span',{className:'stop-name',textContent:s.name}),
        el('button',{className:'link',textContent:'Entfernen',onclick(){stops.splice(i,1);render()}})),
      chips,dirs,el('label',{className:'walk'},'Fußweg',el('input',{type:'number',min:0,max:60,inputMode:'numeric',value:s.walk||0,oninput(e){s.walk=Math.min(60,Math.max(0,parseInt(e.target.value)||0))}}),'Minuten'),
      el('p',{className:'note',textContent:note})));
  });
  $('q').disabled=stops.length>=MAX;
  $('searchNote').textContent=stops.length>=MAX?'Höchstens 4 Haltestellen. Entferne eine, um eine neue hinzuzufügen.':'';
}

let timer;
$('q').addEventListener('input',()=>{clearTimeout(timer);timer=setTimeout(search,300)});
async function search(){
  const q=$('q').value.trim(),ul=$('results');ul.replaceChildren();
  if(q.length<2)return;
  try{const r=await fetch('/api/search?provider='+encodeURIComponent(provider)+'&q='+encodeURIComponent(q));if(!r.ok)throw 0;
    const list=await r.json();
    if(!list.length)$('searchNote').textContent='Keine Haltestelle gefunden.';
    else $('searchNote').textContent='';
    list.forEach(h=>ul.append(el('li',{},el('button',{textContent:h.name,onclick(){
      if(stops.some(s=>s.lid===h.lid)||stops.length>=MAX)return;
      const s={lid:h.lid,name:h.name,lines:[],walk:0};stops.push(s);ul.replaceChildren();$('q').value='';render();loadLines(s)}}))));
  }catch(e){$('searchNote').textContent='Suche nicht möglich: Der Anbieter antwortet gerade nicht.'}
}

const nightUi=()=>{$('nFrom').disabled=$('nTo').disabled=!$('night').checked};
$('night').onchange=nightUi;
$('save').onclick=async()=>{
  $('save').disabled=true;setStatus('');
  try{const r=await fetch('/api/settings',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({provider,stops,hide:$('hide').value.split(',').map(w=>w.trim()).filter(Boolean),invert,animate:$('animate').checked,night:{on:$('night').checked,from:$('nFrom').value,to:$('nTo').value}})});
    if(!r.ok)throw 0;setStatus('Gespeichert. Die Anzeige aktualisiert sich gleich.')}
  catch(e){setStatus('Speichern fehlgeschlagen. Ist die Busanzeige noch im WLAN?',true)}
  $('save').disabled=false;
};

const UPD={idle:'',checking:'Suche nach Updates …',up_to_date:'Aktuell',available:'Neue Version verfügbar',installing:'Update wird installiert …',failed:'Fehler'};
let polling=null;
async function updStatus(){
  try{const r=await fetch('/api/update');const u=await r.json();
    let t='Version '+u.version+(UPD[u.state]?' · '+UPD[u.state]:'');
    if(u.state==='failed'&&u.error)t+=': '+u.error;
    if(u.state==='up_to_date'&&u.latest)t='Version '+u.version+' · Aktuell';
    $('upd').textContent=t;
    const busy=u.state==='checking'||u.state==='installing';
    $('updBtn').disabled=busy;
    if(busy&&!polling)polling=setInterval(updStatus,2000);
    if(!busy&&polling){clearInterval(polling);polling=null}
  }catch(e){if(polling)$('upd').textContent='Gerät startet neu …'}
}
$('updBtn').onclick=async()=>{
  $('updBtn').disabled=true;
  try{await fetch('/api/update',{method:'POST'})}catch(e){}
  $('upd').textContent='Suche nach Updates …';
  if(!polling)polling=setInterval(updStatus,2000);
};

$('provider').addEventListener('change',e=>{
  const next=e.target.value;
  if(stops.length&&!confirm('Die Haltestellen werden entfernt. Anbieter wechseln?')){e.target.value=provider;return}
  provider=next;stops=[];$('results').replaceChildren();$('q').value='';render();
  setStatus('Anbieter geändert. Haltestellen hinzufügen und speichern.');
});

(async()=>{
  try{const r=await fetch('/api/providers');(await r.json()).forEach(p=>$('provider').append(el('option',{value:p.id,textContent:p.name})))}catch(e){}
  try{const r=await fetch('/api/settings');const c=await r.json();stops=c.stops||[];provider=c.provider||'';$('hide').value=(c.hide||[]).join(', ');invert=!!c.invert;$('animate').checked=c.animate!==false;
    if(c.night){$('night').checked=c.night.on;$('nFrom').value=c.night.from;$('nTo').value=c.night.to}}catch(e){}
  nightUi();
  if(provider)$('provider').value=provider;else provider=$('provider').value;
  render();stops.forEach(loadLines);updStatus()})();
</script>
</body></html>)rawliteral";

// Setup page for the seller (/dev): panel variant and preparing a device for shipping.
static const char DEV_PAGE[] = R"rawliteral(<!doctype html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Busanzeige – Einrichtung</title>
<style>
body{margin:0;background:#EEF0EE;color:#1C1F22;font:16px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
header{background:#1C1F22;color:#fff;padding:18px 20px}h1{margin:0 auto;max-width:480px;font-size:1.4rem}
main{max-width:480px;margin:0 auto;padding:20px}h2{font-size:1.05rem;margin:24px 0 8px}
.note{color:#61676C;font-size:.9rem;margin:8px 0 0}
label{display:flex;align-items:center;gap:10px;font-weight:600;cursor:pointer}input{width:22px;height:22px;accent-color:#A0302C}
button{margin-top:12px;width:100%;font:700 1rem system-ui,sans-serif;padding:13px;border:0;border-radius:10px;background:#A0302C;color:#fff;cursor:pointer}
button:disabled{opacity:.5}.status{min-height:1.5em;margin-top:10px;font-weight:600}
</style></head><body>
<header><h1>Einrichtung</h1></header>
<main>
<h2>Display</h2>
<label><input type="checkbox" id="invert"> Farben umkehren</label>
<p class="note">Einschalten, wenn die Anzeige wie ein Negativ aussieht (Platine mit zwei USB-Buchsen). Gilt sofort.</p>
<h2>Für den Versand</h2>
<p class="note">Löscht die WLAN-Zugangsdaten und startet neu. Danach zeigt das Display die WLAN-Liste. Anbieter, Haltestellen und Farben bleiben erhalten.</p>
<button id="forget">WLAN löschen</button>
<div class="status" id="status" role="status"></div>
<p class="note"><a href="/">Zurück zur Anzeige-Einstellung</a></p>
</main>
<script>
const $=id=>document.getElementById(id);let cfg=null;
(async()=>{try{cfg=await (await fetch('/api/settings')).json();$('invert').checked=!!cfg.invert}catch(e){$('status').textContent='Einstellungen nicht geladen.'}})();
$('invert').onchange=async e=>{if(!cfg)return;cfg.invert=e.target.checked;
  try{const r=await fetch('/api/settings',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(cfg)});if(!r.ok)throw 0;$('status').textContent='Gespeichert.'}
  catch(_){$('status').textContent='Speichern fehlgeschlagen.'}};
$('forget').onclick=async()=>{if(!confirm('WLAN wirklich löschen? Das Gerät ist danach nicht mehr im Netz.'))return;$('forget').disabled=true;
  try{await fetch('/api/wifi/forget',{method:'POST',headers:{'Content-Type':'application/json'},body:'{}'});$('status').textContent='WLAN gelöscht. Das Gerät startet neu und zeigt die WLAN-Liste.'}
  catch(e){$('status').textContent='Fehlgeschlagen.';$('forget').disabled=false}};
</script></body></html>)rawliteral";
