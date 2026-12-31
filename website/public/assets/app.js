// Busanzeige website: live simulator (draws like src/display.cpp), stop search, newsletter form.
"use strict";
const $ = id => document.getElementById(id);
const api = async (path, init) => {
  let r;
  // fetch() only throws when the network is gone, and browsers word that in English ("Failed to fetch")
  try { r = await fetch(path, init); } catch { throw new Error("Keine Verbindung. Prüf dein Internet und versuch es gleich noch einmal."); }
  const body = await r.json().catch(() => ({}));
  if (!r.ok) throw new Error(body.error || "Das hat nicht geklappt.");
  return body;
};

/* ---------- simulator ---------- */
const C = { red: "#a0302c", row1: "#f3eee3", row2: "#e6dfd0", head: "#d9d1bf", text: "#222222", grey: "#8a847a", late: "#c81e1e", white: "#fff" };
// u8g2 helv fonts of the firmware, in display pixels; "Busanzeige LCD" is the device's Helvetica or Arial, or the stand-in from site.css
const FACE = '"Busanzeige LCD", Helvetica, Arial, sans-serif';
const F = { title: "bold 24px " + FACE, bold: "bold 19px " + FACE, reg: "19px " + FACE, small: "13px " + FACE };
const HEAD_H = 35, COLS_Y = 35, COLS_H = 22, ROW_Y = 57, ROW_H = 36, ROWS = 5, X_LINE = 8, X_DEST = 56, X_MIN_R = 312, LINE_MAX_W = 80;
const DEFAULT = { provider: "kvg-kiel", lid: "A=1@O=Kiel Dreiecksplatz@X=10131760@Y=54330030@U=100@L=9049014@p=1795480193@", name: "Kiel Dreiecksplatz" };
const SETUP_URL = "http://192.168.178.42/";  // example address, the same one the phone in the scene shows

let stop = DEFAULT, departures = [], fetchedAt = 0, error = "", loading = true;
const off = new Set();  // lines the visitor has switched off in the phone
try { const s = JSON.parse(localStorage.getItem("stop")); if (s && s.provider && s.lid) stop = s; } catch {}

function fit(g, s, w) {
  if (g.measureText(s).width <= w) return s;
  while (s && g.measureText(s).width > w) s = s.slice(0, -1);
  return s;
}
function text(g, x, y, font, color, s, right) {
  g.font = font; g.fillStyle = color; g.textAlign = right ? "right" : "left";
  g.fillText(s, x, y);
}

const minuteOf = ms => Math.floor(ms / 60000);
const eff = d => d.real ?? d.plan;
const minutes = (d, now) => d.cancelled ? "fällt aus" : minuteOf(eff(d)) - minuteOf(now) <= 0 ? "jetzt" : String(minuteOf(eff(d)) - minuteOf(now));
// sorted like the chips on the device's setup page
const lineNames = () => [...new Set(departures.map(d => d.line))].sort((a, b) => (parseInt(a) || 1e9) - (parseInt(b) || 1e9) || a.localeCompare(b));

// every line of the stop switched off in the phone
const noLine = () => { const n = lineNames(); return !loading && !error && n.length > 0 && n.every(l => off.has(l)); };

// like pickShown(): from now on, at most two per line and direction (the firmware default)
function shown(now) {
  const out = [];
  for (const d of departures) {
    if (out.length >= ROWS) break;
    if (off.has(d.line) || minuteOf(eff(d)) < minuteOf(now)) continue;
    const same = out.filter(o => o.line === d.line && (d.dir ? o.dir === d.dir : o.dest === d.dest)).length;
    if (same < 2) out.push(d);
  }
  return out;
}

function draw() {
  const cv = $("screen"), zoom = $("zoom");
  if (!cv) return;
  paint(cv);
  // phones show the display a second time, close enough to read: a copy of the first
  if (zoom && zoom.offsetParent) zoom.getContext("2d").drawImage(cv, 0, 0);
}

function paint(cv) {
  const g = cv.getContext("2d");
  g.setTransform(4, 0, 0, 4, 0, 0);
  g.textBaseline = "alphabetic";
  const now = Date.now();
  const clock = new Date(now).toLocaleTimeString("de-DE", { hour: "2-digit", minute: "2-digit", timeZone: "Europe/Berlin" });
  if ($("clock")) $("clock").textContent = clock;
  g.fillStyle = C.red; g.fillRect(0, 0, 320, HEAD_H);
  if (noLine()) {  // drawMessage() of the firmware
    g.fillStyle = C.row1; g.fillRect(0, HEAD_H, 320, 240 - HEAD_H);
    text(g, 10, 26, F.title, C.white, "Keine Linie ausgewählt");
    text(g, 16, 110, F.reg, C.text, SETUP_URL);
    return label(cv, "keine Linie ausgewählt");
  }
  text(g, 10, 26, F.title, C.white, "Abfahrten");
  text(g, 310, 25, F.bold, C.white, clock, true);
  const rows = loading || error ? [] : shown(now);
  g.font = F.bold;
  let xDest = X_DEST;
  for (const d of rows) xDest = Math.max(xDest, X_LINE + Math.min(g.measureText(d.line).width, LINE_MAX_W) + 8);
  g.fillStyle = C.head; g.fillRect(0, COLS_Y, 320, COLS_H);
  text(g, X_LINE, COLS_Y + 16, F.small, C.grey, "Linie");
  text(g, xDest, COLS_Y + 16, F.small, C.grey, "Ziel");
  text(g, X_MIN_R, COLS_Y + 16, F.small, C.grey, "Min", true);
  for (let i = 0; i < ROWS; i++) {
    const y = ROW_Y + i * ROW_H, d = rows[i];
    g.fillStyle = i % 2 ? C.row2 : C.row1; g.fillRect(0, y, 320, ROW_H);
    if (!d) continue;
    const base = y + 25, mins = minutes(d, now);
    let color = C.late, mark = "";
    if (!d.cancelled) {
      color = d.real == null ? C.grey : C.text;
      const late = d.real != null ? minuteOf(d.real) - minuteOf(d.plan) : 0;
      if (late > 0) mark = "+" + late;
    }
    g.font = F.bold;
    let left = X_MIN_R - g.measureText(mins).width;
    text(g, X_MIN_R, base, F.bold, color, mins, true);
    if (mark) {
      g.font = F.small;
      const mw = g.measureText(mark).width;
      text(g, left - 6, base, F.small, C.late, mark, true);
      left -= 6 + mw;
    }
    g.font = F.bold;
    text(g, X_LINE, base, F.bold, C.text, fit(g, d.line, LINE_MAX_W));
    g.font = F.reg;
    text(g, xDest, base, F.reg, C.text, fit(g, d.dest, left - 10 - xDest));
  }
  const empty = loading ? "Lädt …" : error ? "Keine Daten" : "Keine Abfahrten";
  if (!rows.length) {
    g.font = F.reg;
    text(g, 160 - g.measureText(empty).width / 2, ROW_Y + 2 * ROW_H + 24, F.reg, C.grey, empty);
  }
  label(cv, rows.length ? rows.map(d => `Linie ${d.line} nach ${d.dest} ${d.cancelled ? "fällt aus" : minutes(d, now) === "jetzt" ? "jetzt" : `in ${minutes(d, now)} Minuten`}`).join(", ") : empty);
}

// the canvas is a picture to screen readers, so its name carries the departures
function label(cv, what) {
  const s = `Abfahrtsanzeige ${stop.name}: ${what}`;
  if (cv.getAttribute("aria-label") !== s) cv.setAttribute("aria-label", s);
}

function status() {
  const el = $("live");
  if (!el) return;
  const dark = loading || !!error || noLine();  // nothing live on the display
  const s = loading ? `Live-Daten für ${stop.name} werden geladen …` : error ? `${stop.name}: ${error}` : dark ? `${stop.name}: keine Linie ausgewählt` : `Live: ${stop.name}`;
  if (el.textContent !== s) el.textContent = s;  // role=status: speak a change of state, not every second
  el.parentElement.classList.toggle("off", dark);
  const age = Math.round((Date.now() - fetchedAt) / 1000);
  $("age").textContent = dark ? "" : `vor ${age < 5 ? "wenigen" : age} Sekunden aktualisiert`;
}

// the chosen stop with its lines, as on the device's setup page: a pressed line is shown
let chipKey = "";
function lines() {
  const box = $("lines");
  if (!box) return;
  const names = lineNames(), key = stop.lid + names.join();
  $("chosen").hidden = !names.length;
  if (key === chipKey) return;  // keep the buttons (and the focus) while nothing changed
  chipKey = key;
  $("stop-name").textContent = stop.name;
  box.replaceChildren(...names.map(l => {
    const b = document.createElement("button");
    b.type = "button"; b.className = "chip"; b.textContent = l;
    b.setAttribute("aria-pressed", String(!off.has(l)));
    b.addEventListener("click", () => {
      off.has(l) ? off.delete(l) : off.add(l);
      b.setAttribute("aria-pressed", String(!off.has(l)));
      draw(); status();
    });
    return b;
  }));
}

async function load() {
  const asked = stop;
  try {
    const r = await api(`/api/board?provider=${encodeURIComponent(stop.provider)}&lid=${encodeURIComponent(stop.lid)}`);
    if (asked !== stop) return;  // the visitor picked another stop meanwhile
    departures = r.departures; fetchedAt = Date.now(); error = "";
  } catch (e) {
    if (asked !== stop) return;
    error = e.message;
  }
  loading = false;
  $("screen").closest(".scene").classList.add("lit");  // backlight on
  draw(); status(); lines();
}

let timer;
function choose(s) {
  stop = s;
  try { localStorage.setItem("stop", JSON.stringify(s)); } catch {}
  loading = true; departures = []; off.clear();
  $("screen").closest(".scene").classList.remove("lit");  // dims until the new stop has answered
  draw(); status(); lines();
  clearInterval(timer);
  load();
  timer = setInterval(load, 30000);  // the device also refreshes every 30 s
}

async function initPicker() {
  const sel = $("provider"), q = $("q"), list = $("results");
  if (!sel) return;
  const note = s => list.replaceChildren(Object.assign(document.createElement("li"), { textContent: s }));
  try {
    for (const p of await api("/api/providers")) sel.append(new Option(p.name, p.id));
  } catch {}
  sel.value = stop.provider;
  sel.addEventListener("change", () => { list.replaceChildren(); q.value = ""; q.focus(); });
  let wait, seq = 0;
  q.addEventListener("input", () => {
    clearTimeout(wait);
    const term = q.value.trim(), mine = ++seq;
    if (term.length < 2) return list.replaceChildren();
    if (!list.querySelector("button")) note("Suche …");
    wait = setTimeout(async () => {
      try {
        const hits = await api(`/api/search?provider=${encodeURIComponent(sel.value)}&q=${encodeURIComponent(term)}`);
        if (mine !== seq) return;
        if (!hits.length) return note("Nichts gefunden. Anderer Name oder anderer Anbieter?");
        list.replaceChildren(...hits.map(h => {
          const li = document.createElement("li"), b = document.createElement("button");
          b.type = "button"; b.textContent = h.name;
          b.addEventListener("click", () => { choose({ provider: sel.value, lid: h.lid, name: h.name }); list.replaceChildren(); q.value = ""; });
          li.append(b);
          return li;
        }));
      } catch (e) {
        if (mine === seq) note(e.message);
      }
    }, 350);
  });
  q.addEventListener("keydown", ev => { if (ev.key === "Escape") list.replaceChildren(); });
  // "ausprobieren" in the hero leads straight into the search field
  document.querySelector(".try")?.addEventListener("click", () => setTimeout(() => q.focus({ preventScroll: true }), 0));
}

/* ---------- newsletter ---------- */
function initSubscribe() {
  const form = $("subscribe");
  if (!form) return;
  const msg = $("sub-msg"), btn = form.querySelector("button"), idle = btn.textContent;
  const say = (s, err) => { msg.textContent = s; msg.classList.toggle("err", !!err); };
  form.email.addEventListener("input", () => form.email.removeAttribute("aria-invalid"));
  form.addEventListener("submit", async ev => {
    ev.preventDefault();
    const email = form.email.value.trim();
    if (!email || !form.email.checkValidity()) {
      form.email.setAttribute("aria-invalid", "true");
      say("Bitte prüf die E-Mail-Adresse.", true);
      form.email.focus();
      return;
    }
    btn.disabled = true; btn.textContent = "Wird gesendet …"; say("");
    try {
      await api("/api/subscribe", { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify({ email, website: form.website.value }) });
      say("Fast geschafft! Schau in dein Postfach und bestätige kurz per Klick.");
      form.email.value = "";
    } catch (e) {
      say(e.message, true);
    }
    btn.disabled = false; btn.textContent = idle;
  });
}

/* ---------- unsubscribe page ---------- */
function initUnsubscribe() {
  const btn = $("unsub");
  if (!btn) return;
  const t = new URLSearchParams(location.search).get("t") || "";
  const msg = $("unsub-msg");
  // once there is nothing left to ask, the question and its button go
  const done = (title, s) => { $("unsub-title").textContent = title; $("unsub-ask").hidden = btn.parentElement.hidden = true; msg.textContent = s; };
  if (!t) return done("Dieser Link ist unvollständig", "Nimm bitte den Link aus der letzten Mail.");
  btn.addEventListener("click", async () => {
    btn.disabled = true; msg.classList.remove("err");
    try {
      await api("/api/unsubscribe?t=" + encodeURIComponent(t), { method: "POST" });
      done("Du bist abgemeldet", "Du bekommst keine Mails mehr von uns. Gute Fahrt!");
    } catch (e) {
      btn.disabled = false; msg.classList.add("err"); msg.textContent = e.message;
    }
  });
}

initPicker();
initSubscribe();
initUnsubscribe();
if ($("screen")) {
  choose(stop);
  setInterval(() => { draw(); status(); }, 1000);
  // where the display's face comes from the server, draw again as soon as it is there
  for (const f of [F.reg, F.bold]) document.fonts.load(f).then(draw, () => {});
}
