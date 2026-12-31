// CHANGELOG.md -> [{version, date, items}]: "## 1.21 (30.12.2026)" headings, "- " items (indented lines continue an item)
export function changelogEntries(md) {
  const out = [];
  for (const raw of md.split("\n")) {
    const h = /^##\s+(\d+\.\d+)\s*(?:\((.*)\))?/.exec(raw);
    if (h) { out.push({ version: h[1], date: h[2] || "", items: [] }); continue; }
    const cur = out[out.length - 1];
    if (!cur) continue;
    if (/^[-*]\s+/.test(raw)) cur.items.push(raw.replace(/^[-*]\s+/, "").trim());
    else if (/^\s+\S/.test(raw) && cur.items.length) cur.items[cur.items.length - 1] += " " + raw.trim();
  }
  return out;
}
