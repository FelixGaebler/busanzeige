// busanzeige.gaebler.dev: static site (public/) plus /api for the live simulator and the update newsletter.
import { PROVIDERS, board, search } from "./providers.js";
import { changelogEntries } from "./changelog.js";

const SITE = "https://busanzeige.gaebler.dev";
const CHANGELOG_URL = "https://raw.githubusercontent.com/FelixGaebler/busanzeige/main/CHANGELOG.md";
const FROM = "Busanzeige <busanzeige@gaebler.dev>", REPLY_TO = "felix@gaebler.dev";

const json = (data, status = 200, maxAge = 0) =>
  new Response(JSON.stringify(data), { status, headers: { "Content-Type": "application/json; charset=utf-8", "Cache-Control": maxAge ? `public, max-age=${maxAge}` : "no-store" } });
const redirect = path => Response.redirect(SITE + path, 303);

// Cache API needs a GET key; the upstream calls are POSTs (HAFAS) or slow, so cache our own answers
async function cached(request, ttl, make) {
  const key = new Request(new URL(request.url).toString(), { method: "GET" });
  const hit = await caches.default.match(key);
  if (hit) return hit;
  const res = await make();
  if (res.ok) {
    const copy = new Response(res.clone().body, res);
    copy.headers.set("Cache-Control", `public, max-age=${ttl}`);
    await caches.default.put(key, copy);
  }
  return res;
}

async function limited(env, request, name) {
  if (!env[name]) return false;  // binding missing locally
  const { success } = await env[name].limit({ key: request.headers.get("CF-Connecting-IP") || "?" });
  return !success;
}

const provider = id => PROVIDERS.find(p => p.id === id);

async function apiBoard(request, env, url) {
  const p = provider(url.searchParams.get("provider")), lid = url.searchParams.get("lid") || "";
  if (!p || !lid || lid.length > 200) return json({ error: "Ungültige Anfrage" }, 400);
  return cached(request, 30, async () => {
    if (await limited(env, request, "LIVE")) return json({ error: "Zu viele Anfragen, bitte kurz warten." }, 429);
    try {
      const d = await board(p, lid);
      if (!d) return json({ error: "Der Verkehrsanbieter antwortet gerade nicht." }, 502);
      const eff = x => x.real ?? x.plan;
      d.sort((a, b) => eff(a) - eff(b));
      return json({ now: Date.now(), departures: d.filter(x => eff(x) > Date.now() - 60000).slice(0, 40) });
    } catch {
      return json({ error: "Der Verkehrsanbieter antwortet gerade nicht." }, 502);
    }
  });
}

async function apiSearch(request, env, url) {
  const p = provider(url.searchParams.get("provider")), q = (url.searchParams.get("q") || "").trim();
  if (!p || q.length < 2 || q.length > 60) return json({ error: "Ungültige Anfrage" }, 400);
  return cached(request, 86400, async () => {
    if (await limited(env, request, "LIVE")) return json({ error: "Zu viele Anfragen, bitte kurz warten." }, 429);
    try {
      const r = await search(p, q);
      return r ? json(r) : json({ error: "Suche gerade nicht möglich." }, 502);
    } catch {
      return json({ error: "Suche gerade nicht möglich." }, 502);
    }
  });
}

async function changelog(env) {
  const res = await fetch(env.CHANGELOG_URL || CHANGELOG_URL, { cf: { cacheTtl: 600, cacheEverything: true } });
  if (!res.ok) throw new Error("changelog " + res.status);
  return changelogEntries(await res.text()).filter(e => e.date);  // no date yet = not released
}

const esc = s => String(s).replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" })[c]);

function mailHtml(title, paragraphs, button, footer) {
  return `<!doctype html><html lang="de"><body style="margin:0;background:#e9eef0;font:16px/1.5 -apple-system,Segoe UI,Helvetica,Arial,sans-serif;color:#222">
<div style="max-width:520px;margin:0 auto;padding:24px 16px">
<div style="background:#a0302c;color:#fff;border-radius:12px 12px 0 0;padding:16px 20px;font-weight:700;font-size:20px">🚏 ${esc(title)}</div>
<div style="background:#f3eee3;border-radius:0 0 12px 12px;padding:20px">${paragraphs.join("")}
${button ? `<p style="margin:24px 0 8px"><a href="${esc(button.href)}" style="background:#a0302c;color:#fff;text-decoration:none;font-weight:700;padding:12px 18px;border-radius:10px;display:inline-block">${esc(button.label)}</a></p>` : ""}
</div><p style="color:#5b6366;font-size:13px;margin:16px 4px">${footer}</p></div></body></html>`;
}

async function resend(env, path, body, idempotencyKey) {
  const res = await fetch("https://api.resend.com" + path, {
    method: "POST",
    headers: { Authorization: `Bearer ${env.RESEND_API_KEY}`, "Content-Type": "application/json", ...(idempotencyKey && { "Idempotency-Key": idempotencyKey }) },
    body: JSON.stringify(body),
  });
  if (!res.ok) throw new Error(`resend ${res.status} ${await res.text()}`);
}

const EMAIL = /^[^\s@<>()",;:]+@[^\s@<>()",;:]+\.[a-z]{2,}$/i;
const DAY = 86400000;

async function apiSubscribe(request, env) {
  if (await limited(env, request, "SUBSCRIBE")) return json({ error: "Zu viele Versuche, bitte später noch einmal." }, 429);
  let body;
  try { body = await request.json(); } catch { return json({ error: "Ungültige Anfrage" }, 400); }
  const email = String(body.email || "").trim().toLowerCase();
  if (body.website) return json({ ok: true });  // honeypot field, only bots fill it
  if (email.length > 254 || !EMAIL.test(email)) return json({ error: "Bitte prüf die E-Mail-Adresse." }, 400);
  const now = Date.now();
  await env.DB.prepare("DELETE FROM subscribers WHERE confirmed = 0 AND created < ?").bind(now - 7 * DAY).run();
  const row = await env.DB.prepare("SELECT token, confirmed, mailed FROM subscribers WHERE email = ?").bind(email).first();
  // same answer in every case, so the form does not tell who is subscribed
  if (row && (row.confirmed || row.mailed > now - DAY)) return json({ ok: true });
  const token = row?.token || crypto.randomUUID().replaceAll("-", "") + crypto.randomUUID().replaceAll("-", "");
  if (row) await env.DB.prepare("UPDATE subscribers SET mailed = ? WHERE email = ?").bind(now, email).run();
  else await env.DB.prepare("INSERT INTO subscribers (email, token, confirmed, created, mailed) VALUES (?, ?, 0, ?, ?)").bind(email, token, now, now).run();
  const link = `${SITE}/api/confirm?t=${token}`;
  await resend(env, "/emails", {
    from: FROM, to: [email], reply_to: REPLY_TO, subject: "Bitte bestätige dein Busanzeige-Abo",
    html: mailHtml("Fast geschafft!", [
      "<p>Schön, dass du dabei sein willst! Bitte bestätige kurz, dass du Neuigkeiten zur Busanzeige per Mail bekommen möchtest.</p>",
      "<p>Du bekommst dann eine kurze Mail, wenn es eine neue Software-Version gibt. Mehr nicht.</p>",
    ], { href: link, label: "Ja, ich will Neuigkeiten" },
    "Du hast diese Mail nicht angefordert? Dann ignorier sie einfach, ohne Bestätigung passiert nichts und deine Adresse wird nach 7 Tagen gelöscht."),
    text: `Fast geschafft! Bitte bestätige dein Abo der Busanzeige-Neuigkeiten:\n${link}\n\nNicht angefordert? Einfach ignorieren, ohne Bestätigung passiert nichts.`,
  });
  return json({ ok: true });
}

async function confirm(env, url) {
  const t = url.searchParams.get("t") || "";
  const r = await env.DB.prepare("UPDATE subscribers SET confirmed = 1 WHERE token = ?").bind(t).run();
  return redirect(r.meta.changes ? "/abo/bestaetigt" : "/abo/fehler");
}

async function unsubscribe(env, url) {
  await env.DB.prepare("DELETE FROM subscribers WHERE token = ?").bind(url.searchParams.get("t") || "").run();
  return json({ ok: true });  // also when unknown: the address is gone either way
}

async function notify(request, env) {
  const auth = request.headers.get("Authorization") || "";
  if (!env.NOTIFY_TOKEN || auth !== `Bearer ${env.NOTIFY_TOKEN}`) return json({ error: "forbidden" }, 403);
  const { version, items } = await request.json().catch(() => ({}));
  if (!/^\d+\.\d+$/.test(version || "") || !Array.isArray(items) || !items.length) return json({ error: "version und items nötig" }, 400);
  const done = await env.DB.prepare("INSERT OR IGNORE INTO notified (version, at) VALUES (?, ?)").bind(version, Date.now()).run();
  if (!done.meta.changes) return json({ ok: true, sent: 0, note: "schon verschickt" });
  const { results } = await env.DB.prepare("SELECT email, token FROM subscribers WHERE confirmed = 1").all();
  const list = items.map(i => `<li style="margin:0 0 8px">${esc(i)}</li>`).join("");
  for (let i = 0; i < results.length; i += 100) {
    const batch = results.slice(i, i + 100).map(s => {
      const off = `${SITE}/abo/abmelden?t=${s.token}`, oneClick = `${SITE}/api/unsubscribe?t=${s.token}`;
      return {
        from: FROM, to: [s.email], reply_to: REPLY_TO, subject: `Busanzeige ${version}: Das ist neu`,
        headers: { "List-Unsubscribe": `<${oneClick}>`, "List-Unsubscribe-Post": "List-Unsubscribe=One-Click" },
        html: mailHtml(`Version ${version} ist da`, [
          "<p>Hallo! Für deine Busanzeige gibt es eine neue Version. Das ist neu:</p>",
          `<ul style="padding-left:20px">${list}</ul>`,
          "<p><strong>Du musst nichts tun:</strong> Deine Anzeige holt sich das Update von selbst in der Nacht. Wer nicht warten mag: Anzeige antippen, „Nach Updates suchen“ auf der Einrichtungsseite.</p>",
        ], { href: `${SITE}/neuigkeiten#${anchor(version)}`, label: "Alle Neuigkeiten ansehen" },
        `Du bekommst diese Mail, weil du die Neuigkeiten zur Busanzeige abonniert hast. <a href="${esc(off)}" style="color:#5b6366">Abmelden</a>`),
        text: `Version ${version} ist da. Das ist neu:\n\n${items.map(i => "- " + i).join("\n")}\n\nDu musst nichts tun, die Anzeige holt sich das Update nachts von selbst.\n\nAbmelden: ${off}`,
      };
    });
    await resend(env, "/emails/batch", batch, `busanzeige-${version}-${i}`);
  }
  return json({ ok: true, sent: results.length });
}

const anchor = v => "v" + v.replace(".", "-");

function entriesHtml(list, withIds) {
  return list.map(e => `<li class="entry"${withIds ? ` id="${anchor(e.version)}"` : ""}><h3><a class="ver" href="/neuigkeiten#${anchor(e.version)}">Version ${esc(e.version)}</a>${e.date ? `<time>${esc(e.date)}</time>` : ""}</h3><ul>${e.items.map(i => `<li>${esc(i)}</li>`).join("")}</ul></li>`).join("");
}

// fill the changelog into the static page; if GitHub is unreachable the placeholder in the page stays
async function withChangelog(request, env, all) {
  const page = await env.ASSETS.fetch(request);
  if (!page.ok || !(page.headers.get("Content-Type") || "").includes("text/html")) return page;
  let list;
  try { list = await changelog(env); } catch { return page; }
  return new HTMLRewriter().on("#changes", { element: el => { el.setInnerContent(entriesHtml(all ? list : list.slice(0, 3), all), { html: true }); } }).transform(page);
}

export default {
  async fetch(request, env) {
    const url = new URL(request.url), m = request.method, path = url.pathname;
    try {
      if (path === "/" && (m === "GET" || m === "HEAD")) return await withChangelog(request, env, false);
      if (path === "/neuigkeiten" && (m === "GET" || m === "HEAD")) return await withChangelog(request, env, true);
      if (path === "/api/providers" && m === "GET") return json(PROVIDERS.map(p => ({ id: p.id, name: p.name })), 200, 3600);
      if (path === "/api/board" && m === "GET") return await apiBoard(request, env, url);
      if (path === "/api/search" && m === "GET") return await apiSearch(request, env, url);
      if (path === "/api/changelog" && m === "GET") return json(await changelog(env), 200, 600);
      if (path === "/api/subscribe" && m === "POST") return await apiSubscribe(request, env);
      if (path === "/api/confirm" && m === "GET") return await confirm(env, url);
      // GET from mail link scanners must not unsubscribe: the page asks first, then POSTs
      if (path === "/api/unsubscribe" && m === "GET") return redirect("/abo/abmelden" + url.search);
      if (path === "/api/unsubscribe" && m === "POST") return await unsubscribe(env, url);
      if (path === "/api/notify" && m === "POST") return await notify(request, env);
      return json({ error: "Nicht gefunden" }, 404);
    } catch (e) {
      console.error(e);
      return json({ error: "Da ist etwas schiefgelaufen. Bitte versuch es gleich noch einmal." }, 500);
    }
  },
};
