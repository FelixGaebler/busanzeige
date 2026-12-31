// Live departures for the web simulator: the same requests the firmware makes.
// shortcut: copy of lib/busdata/providers.cpp, keep both in sync when a provider is added.
const NAHSH = { ver: "1.30", client: { type: "IPH", id: "NAHSH", v: "3000700", name: "NAHSHPROD" }, auth: { type: "AID", aid: "r0Ot9FLFNAFxijLW" } };
const NAHSH_GATE = "https://nahsh.hafas.cloud/gate";
const VMT_GATE = "https://vmt.eks-prod-euc1.hafas.cloud/bin/mgate.exe";
const VMT = { ver: "1.78", client: { id: "VMT", type: "WEB", name: "webapp", l: "vs_evag", v: 10013 }, auth: { type: "AID", aid: "web-evag-ikg6pan2ukdcv695" } };
const VBB = { ver: "1.33", ext: "VBB.1", client: { type: "WEB", id: "VBB", name: "VBB WebApp", l: "vs_webapp_vbb" }, auth: { type: "AID", aid: "hafas-vbb-webapp" } };
const VVO = "https://efa.vvo-online.de/VMSSL3/", VRR = "https://efa.vrr.de/vrr/";

export const PROVIDERS = [
  { id: "kvg-kiel", name: "KVG Kiel", hafas: NAHSH, url: NAHSH_GATE },
  { id: "svg-sylt", name: "SVG Sylt", hafas: NAHSH, url: NAHSH_GATE },
  { id: "hvv", name: "HVV Hamburg", hafas: NAHSH, url: NAHSH_GATE },
  { id: "cvag-chemnitz", name: "CVAG Chemnitz", url: VVO },
  { id: "dvb-dresden", name: "DVB Dresden", url: VVO },
  { id: "vvo", name: "VVO Oberelbe", url: VVO },
  { id: "vrr", name: "VRR", url: VRR },
  { id: "ruhrbahn", name: "Ruhrbahn Essen", url: VRR },
  { id: "rsvg", name: "RSVG Rhein-Sieg", url: VRR },
  { id: "kvv", name: "KVV Karlsruhe", url: "https://projekte.kvv-efa.de/sl3-alone/" },
  { id: "evag-erfurt", name: "EVAG Erfurt", hafas: VMT, url: VMT_GATE },
  { id: "jnv-jena", name: "JNV Jena", hafas: VMT, url: VMT_GATE },
  { id: "bvg", name: "BVG Berlin", hafas: VBB, url: "https://vbb.hafas.cloud/gate" },
];

const MAX_PLAUSIBLE_DELAY_MIN = 120;  // as the firmware: some feeds carry stale trips with +6 h estimates

// local Berlin wall time -> epoch ms
export function berlinMs(y, mo, d, h, mi) {
  const guess = Date.UTC(y, mo - 1, d, h, mi);
  const parts = new Intl.DateTimeFormat("en-US", { timeZone: "Europe/Berlin", hourCycle: "h23", year: "numeric", month: "2-digit", day: "2-digit", hour: "2-digit", minute: "2-digit" })
    .formatToParts(new Date(guess)).reduce((o, p) => (o[p.type] = +p.value, o), {});
  const shown = Date.UTC(parts.year, parts.month - 1, parts.day, parts.hour, parts.minute);
  return guess - (shown - guess);
}

// "20261230" + "HHMMSS" or "DDHHMMSS" (DD = days after date)
export function hafasMs(date, t) {
  if (!/^\d{8}$/.test(date) || !/^(\d{6}|\d{8})$/.test(t)) return null;
  const days = t.length === 8 ? +t.slice(0, 2) : 0, hm = t.slice(-6);
  return berlinMs(+date.slice(0, 4), +date.slice(4, 6), +date.slice(6, 8) + days, +hm.slice(0, 2), +hm.slice(2, 4));
}

export function parseHafasBoard(doc) {
  const r = doc?.svcResL?.[0];
  if (r?.err !== "OK") return null;
  const prods = r.res?.common?.prodL || [];
  const out = [];
  for (const j of r.res?.jnyL || []) {
    const plan = hafasMs(j.date || "", j.stbStop?.dTimeS || "");
    if (plan === null) continue;
    const real = hafasMs(j.date || "", j.stbStop?.dTimeR || "");
    if (real !== null && real - plan > MAX_PLAUSIBLE_DELAY_MIN * 60000) continue;
    const line = (prods[j.prodX]?.name || "?").replace(/^Bus\s*/, "");
    out.push({ line, dest: j.dirTxt || "", dir: j.dirFlg === "1" ? "H" : j.dirFlg === "2" ? "R" : "", plan, real, cancelled: !!(j.isCncl || j.stbStop?.dCncl) });
  }
  return out;
}

const efaDir = id => (/:([HR]):[^:]*$/.exec(id || "") || [])[1] || "";

export function parseEfaBoard(doc) {
  if (!Array.isArray(doc?.stopEvents)) return null;
  const out = [];
  for (const e of doc.stopEvents) {
    const t = e.transportation || {}, plan = Date.parse(e.departureTimePlanned || "");
    if (!t.number || isNaN(plan)) continue;
    let real = Date.parse(e.departureTimeEstimated || "");
    real = isNaN(real) ? null : real;
    if (real !== null && real - plan > MAX_PLAUSIBLE_DELAY_MIN * 60000) continue;
    out.push({ line: t.number, dest: t.destination?.name || "", dir: efaDir(t.id), plan, real,
      cancelled: !!(e.isCancelled || (e.realtimeStatus || []).includes("TRIP_CANCELLED")) });
  }
  return out;
}

async function json(url, init) {
  const res = await fetch(url, { ...init, signal: AbortSignal.timeout(8000) });
  if (!res.ok) throw new Error(`upstream ${res.status}`);
  return res.json();
}

const hafasPost = (p, req) =>
  json(p.url, { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify({ ...p.hafas, lang: "de", svcReqL: [req] }) });

export async function board(p, lid) {
  if (p.hafas) return parseHafasBoard(await hafasPost(p, { meth: "StationBoard", req: { type: "DEP", stbLoc: { lid }, maxJny: 100, dur: 90 } }));
  return parseEfaBoard(await json(`${p.url}XML_DM_REQUEST?outputFormat=rapidJSON&type_dm=stop&mode=direct&useRealtime=1&limit=100&name_dm=${encodeURIComponent(lid)}`));
}

export async function search(p, q) {
  if (p.hafas) {
    const r = (await hafasPost(p, { meth: "LocMatch", req: { input: { field: "S", loc: { type: "S", name: q }, maxLoc: 10 } } })).svcResL?.[0];
    if (r?.err !== "OK") return null;
    return (r.res?.match?.locL || []).map(l => ({ name: l.name, lid: l.lid }));
  }
  const doc = await json(`${p.url}XML_STOPFINDER_REQUEST?outputFormat=rapidJSON&type_sf=any&anyObjFilter_sf=2&name_sf=${encodeURIComponent(q)}`);
  return (doc.locations || []).filter(l => l.type === "stop" && l.id).slice(0, 10).map(l => ({ name: l.name, lid: l.id }));
}
