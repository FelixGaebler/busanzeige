// node --test website/test  (uses the firmware's fixtures)
import { test } from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { berlinMs, hafasMs, parseHafasBoard, parseEfaBoard } from "../src/providers.js";
import { changelogEntries } from "../src/changelog.js";

const fixture = name => JSON.parse(readFileSync(new URL(`../../test/fixtures/${name}`, import.meta.url)));

test("Berlin wall time in winter and summer", () => {
  assert.equal(berlinMs(2026, 12, 30, 14, 5), Date.UTC(2026, 11, 30, 13, 5));
  assert.equal(berlinMs(2026, 7, 1, 14, 5), Date.UTC(2026, 6, 1, 12, 5));
  assert.equal(hafasMs("20261231", "01001500"), Date.UTC(2026, 11, 31, 23, 15));  // day prefix rolls into the next day
  assert.equal(hafasMs("2026123", "001500"), null);
});

test("HAFAS board", () => {
  const d = parseHafasBoard(fixture("stationboard_dreiecksplatz.json"));
  assert.ok(d.length > 5);
  assert.ok(d.every(x => x.line && !x.line.startsWith("Bus") && typeof x.plan === "number"));
  assert.equal(parseHafasBoard({ svcResL: [{ err: "AUTH" }] }), null);
});

test("EFA board", () => {
  const d = parseEfaBoard(fixture("efa_dm_chemnitz_zentralhaltestelle.json"));
  assert.ok(d.length > 5);
  assert.ok(d.every(x => x.line && x.plan > 0));
  assert.equal(parseEfaBoard({}), null);
});

test("changelog", () => {
  const md = "# Neuigkeiten\n\nIntro\n\n## 1.21 (30.12.2026)\n\n- Eins\n- Zwei\n  geht weiter\n\n## 1.20\n- Alt\n";
  assert.deepEqual(changelogEntries(md), [
    { version: "1.21", date: "30.12.2026", items: ["Eins", "Zwei geht weiter"] },
    { version: "1.20", date: "", items: ["Alt"] },
  ]);
});
