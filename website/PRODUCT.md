# Product

<!-- impeccable:product-schema 1 -->

Recorded from the owner's brief for the website redesign and from the repository (README, CHANGELOG, firmware). No interview took place; entries marked *(inferred)* come from the repository and were not confirmed by the owner.

## Platform

web

## Users

- People who bought the Busanzeige on Etsy and people who are thinking about buying it. German speaking, many on a phone, often arriving from the Etsy listing or from an update mail.
- Makers who build the display themselves and flash the open source firmware. *(inferred from README)*

Their questions: What is this thing, does it work for my stop and my city, how hard is the setup, what is new in the software.

## Product Purpose

A small 3D-printed model bus stop (mast, bench, bin, kerb) with a real ESP32 touch display ("Cheap Yellow Display", 2.8 inch). It shows the next departures of the buyer's own stop: minutes until departure, delays as a red "+N", cancelled trips as "fällt aus".

The website busanzeige.gaebler.dev explains the product, lets visitors try the display with live data of their own stop, links to the Etsy listing, shows the changelog with one anchor per version, and offers an e-mail subscription so nobody misses a software update.

## Positioning

A physical object for the shelf or desk that shows your own stop live, instead of an app you have to open. The firmware is open source (GPLv3) and updates itself.

## Operating Context

- Setup: plug in USB, pick the WLAN on the touchscreen, open the shown address on the phone, choose stop and lines there. No app, no account.
- Updates install themselves at night. Update mails link to `/neuigkeiten#v1-20` style anchors.
- The Mac simulator (`sim/page.h`, screenshot `docs/img/simulator.png`) runs the real firmware with real departures; the website's canvas renderer mirrors `src/display.cpp`.

## Capabilities and Constraints

- 13 providers: Kiel, Sylt, Hamburg, Berlin, Dresden, Chemnitz, Oberelbe, Rhein-Ruhr, Essen, Rhein-Sieg, Karlsruhe, Erfurt, Jena.
- Display legend: black minutes = realtime, grey minutes = timetable only, red "+N" = delay, "fällt aus" = cancelled.
- Options: several stops, lines selectable per stop, stops can alternate every 10 s with the stop name as title, a line shows at most twice per direction, night mode.
- Display colours and layout are firmware truths: header #A0302C, rows #F3EEE3 / #E6DFD0, column bar #D9D1BF, text #222, grey #8A847A, late #C81E1E.
- Site runs as a Cloudflare Worker with static assets. CSP allows only same-origin styles, scripts, images, fonts and fetches; no inline styles or scripts.
- The worker injects changelog entries into `#changes`; `app.js` depends on fixed element ids (see `src/worker.js`, `public/assets/app.js`).

## Brand Commitments

- Name: Busanzeige.
- Voice: German, "du", simple, understandable, friendly and creative. No marketing fluff.
- The owner prefers the look of the simulator scene (objects to scale on a table in front of a blue-grey wall, phone showing the setup page) over the previous website. The website should reach that quality.

## Evidence on Hand

- Live departures through `/api/board`, stop search through `/api/search`.
- Simulator screenshot `docs/img/simulator.png`, to-scale drawing of the model in `sim/page.h`.
- Changelog in `CHANGELOG.md`.
- No product photos, reviews, prices or customer numbers in the repository. Do not invent any.

## Product Principles

1. Show the display doing its job with real data before explaining it.
2. Say only what the product does today.
3. A buyer on a phone must understand every sentence at first read.
4. The model and the phone are drawn to the same scale; the drawing is honest about size.

## Accessibility & Inclusion

WCAG 2.1 AA: contrast, visible focus, keyboard use, reduced motion, usable from 360 px width. Departures on the display must stay readable on phones.
