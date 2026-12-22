# The site, its tools, and the plan for 1.7

State: Terykons 1.6.1, commit a086438. The whole site was built from a copy of the tree and measured in headless Chrome 159 against a server on 127.0.0.1. Nothing was published. "Confirmed" means seen to happen in that browser; "read" means taken from the source; what is neither is said to be so.

Two repositories: files under `base/` belong to the submodule `fm1-base`, shared with other firmwares; everything else is this one. `make_site.py`, `installer.html` and so on stand for their paths given in part 1.

## Short version

- The site is made by `base/tools/make_site.py` in one go. It has **no way to add pages of an app**, so 1.7 needs a builder of its own here, which calls make_site unchanged and then adds and changes pages.
- Four pages, four looks, five ways to choose a language. A language chosen on the front page is followed by the manual only (confirmed): the installer and Wi-Fi page look at the browser alone, the emulator and the companion have English only.
- The emulator **can** be a lesson's instrument today with no change in base: `terykons/web/lesson/bridge.js` does it, `demo.html` proves it.
- **Patterns saved in the browser emulator are lost at reload** (confirmed). One line in `terykons/fm1.toml`, `emu = ["data"]`, cures it (confirmed). An Academy needs this line.
- **Build junk is on the public site**: `emu/o2/`, 54 object files, 868 KB, and `manual/img/*.py`.
- The front page has a layout shift of 0.71 (good is under 0.1): the hero's canvas has no size until its script runs.

## 1. How the site is made today

### The chain

`base/tools/publish_site.sh APP VERSION [PACKAGE]`:

1. `build.py APP --release V`, or a package made elsewhere (lines 15 to 21);
2. `build.py APP --web --release V`: the emulator, into `APP/build/emu` (22);
3. `make_site.py APP PKG V APP/build/site` (23);
4. a new git repository in `build/site`, one commit, `push -f` to `gh-pages` (28 to 31), then GitHub is asked to build (35).

So `gh-pages` never has history, and a page missing from `build/site` is gone from the public site at the next publication.

### The pages

| URL | Source | Repository | Bytes (gzip) | Languages | Fonts |
| --- | --- | --- | --- | --- | --- |
| `/` | `terykons/site/index.html`, as it is, `{{VERSION}}` and `{{PKG}}` filled in (make_site.py:205–210) | terykons | 120,874 (39,953) | en + uk, both in the page | Barlow |
| `/install/` | `base/web/installer.html` + fm1ports, fm1pkg, fm1ota + `terykons/web/install_app.js` (make_site.py:195–203) | base + hook | 101,620 (33,357) | en + uk (ja in the code) | system |
| `/manual/` | `terykons/docs/MANUAL.md` through `base/tools/manual_html.py` (make_site.py:221–234) | text terykons, tool base | 190,548 (62,620) | en | Helvetica/Arial |
| `/manual/uk/` | `terykons/docs/MANUAL.uk.md`, the same way | the same | 297,070 (79,202) | uk | Helvetica/Arial |
| `/emu/` | `base/web/emu/` + the firmware as WebAssembly (make_site.py:235) | base | page 43,926; app.wasm 870,497 (383,196) | en | Barlow |
| `/wifi/` | `base/web/wifi/index.html`, `wifi = true` (make_site.py:120; fm1.toml:88) | base | 31,020 (11,371) | en + uk | system |
| `/companion/` | `base/web/companion/`, `companion = true` (make_site.py:126; fm1.toml:29) | base | 19,279 + JS 18,941 | en | system |

Also there: `firmware/` (package 633,271 B, licences), `fonts/`, `words/`, `fm1ports.js`, `img/` (five MP3, 1.14 MB together), `manual/img/` (80 files, 4.2 MB: GIF 2.99 MB, PNG 1.17 MB). Whole site: 8.6 MB.

`terykons/site/landing.md` is not used: make_site takes it only when there is no `index.html` (205–216). Its text is from about 0.35 and names the wrong licence. Delete it or it will mislead someone.

### Junk that is published

- `emu/o2/*.o`: build.py compiles into `OUT/emu/o2` and make_site copies the folder whole (make_site.py:235). 54 files on `origin/gh-pages` now (`git ls-tree`).
- `manual/img/panel.py`, `compose.py`, and 12 pictures no page uses: 976 KB (make_site.py:234 copies `docs/img` whole).

Harmless, but 1.8 MB of 8.6. The new builder should leave them out.

### Fonts

`base/web/fonts/fonts.css`: Barlow 400/600 and Barlow Semi Condensed 600/700, Latin; Cyrillic from Fira Sans under the same names, by `unicode-range`. Self-hosted, OFL. Coverage by the declared ranges: Latin U+0000–00FF has every Spanish letter (á é í ó ú ü ñ ¿ ¡); Cyrillic U+0400–045F and U+0490–0491 has Ukrainian (і ї є ґ) and Russian (ы э ъ ё). **No new font file is needed for uk, en, ru, es.** Polish, Czech or Turkish would need Latin Extended.

### Language

| Page | How it chooses | Kept |
| --- | --- | --- |
| `/` | kept choice, else uk if the browser lists Ukrainian anywhere, else en (index.html:438–453) | `terykons-lang` |
| `/manual/` | the same rule, then `location.replace("uk/" + hash)` (manual_html.py:341–349) | `terykons-lang` |
| `/install/` | the browser only (installer.html:367); two languages, the button flips them (366) | no |
| `/wifi/` | the browser only (wifi/index.html:162) | no |
| `/emu/`, `/companion/` | English | – |

Confirmed: with an English browser and Ukrainian chosen on the front page, `/manual/` goes to `/manual/uk/`, while `/install/` and `/wifi/` stay English. A browser set to `ru-RU, ru, uk` gets Ukrainian, `ru-RU` alone gets English. An anchor survives the redirect.

On the front page both languages are in the page and CSS hides one: search engines see `<html lang="en">`, an English title and description, and a mixed text.

### Analytics

GA4 `G-CTNNFBX543`. One block, the same in `terykons/site/index.html` (from 1016) and `terykons/web/install_app.js` (10–), kept equal by `terykons/tests/site_analytics_test.py`. Nothing loads before a yes; the choice is in `terykons-analytics`; a link in the footer takes it back. The event `firmware_install` with `firmware_version` is sent after an install (install_app.js:99). The bar's words are English or Ukrainian, chosen by `html[lang]`.

### What must stay

- `/`, `/install/`, `/emu/`, `/manual/`, `/manual/uk/`, `/wifi/`, `/companion/`, `/firmware/…`. They are linked from the firmware itself (`terykons/app.h:30`, `APP_COMPANION_EXTRAS "site=…"`), `firmware.json:10–12`, `fmhub.json:5–6`, the READMEs, and the release notes of every release.
- Manual anchors. Used from outside in the release notes: `#live`, `#parameter-locks`, `#pattern-home-a-third-time`, `#glue-eq-fx`, `#song-home-a-fourth-time`, `#link-glo-again`, and in Ukrainian `#параметр-локи`, `#pattern-home-утретє`, `#song-home-учетверте`, `#link-glo-ще-раз`. In all, 62 per language (17 `h2`, 45 `h3`).
- `terykons-lang`, `terykons-analytics` and the emulator's `terykons-emu-*` keys.
- The consent bar as it works now, and `firmware_install`.

## 2. The texts of each page

| Page | Strings | Where | Difficulty |
| --- | --- | --- | --- |
| `/` | about 106 pairs | `<span lang>` pairs in the HTML, `data-alt-uk`, the title in JS | none left if the page is made from data |
| `/install/` | 91 keys, 901 words (en); ja, uk, en complete | `const TEXT`, installer.html:135–340; 44 `data-t` | easy: add a table. The footer (127) and the words "opens in a new tab" partly fixed English |
| `/wifi/` | 57 keys, 389 words; en, uk complete | `const TEXT`, wifi/index.html:107 | easy; the page's notes come from fm1.toml (`wifi_note`, `wifi_note_uk`: 105, 106) and need ru, es |
| `/emu/` | about 19 texts and 20 in JS, 210 words, plus the names of 27 keys, 14 buttons and 8 knobs for screen readers | HTML and JS of `base/web/emu/index.html`; `parts/midi.js` | medium: words sit in code, some with numbers inside |
| `/companion/` | about 14 texts and 21 templates, 330 words, plus `SERVICES`, `STATUS`, `KINDS` (companion.js:16–22) | HTML, JS templates | hard: plurals and sentences put together from parts |
| `/manual/` | 26,300 words (en), 23,800 (uk) | Markdown | translation work only; the page's own words in `WORDS` (manual_html.py:129) have en, uk |

What the FM-1's own screen shows stays English everywhere: it is the firmware's.

### How to translate base's pages without forking them

**A build step here patches the built page**, never base's source. For each page, `terykons/site/i18n/{install,wifi,emu,companion}.json`, keyed by the English text or the page's own key:

- installer, Wi-Fi: put `TEXT.ru`, `TEXT.es` after the page's table, and replace the lines that choose the language (installer.html:342–367, wifi/index.html:106 and 162) with one shared function: `?lang=`, else `terykons-lang`, else the browser, else uk. A key that is missing falls back to English.
- emulator, companion: a small script in `<head>` replaces known texts and labels, also those the page writes later (MutationObserver). Sentences with numbers need a pattern (`"On (the browser runs audio at {} Hz)."`).
- **Every string looked for must be found exactly once, or the build fails** and names it. So a new version of base cannot silently bring English back.

Confirmed as a prototype on copies of the built pages: the installer in Russian for a Russian browser, `?lang=es` obeyed and kept, the emulator's page in Ukrainian before and after Switch on, and the lesson bridge working on the translated emulator (it reads the firmware, not the page's words).

For the companion, the right long-term answer is a string table in base, offered upstream; it would serve every firmware. Until then: patch it, or leave it English and say so on the page.

## 3. The emulator as a component

### What it is

- The page is `base/web/emu/index.html`: one classic script, an SVG panel (`viewBox="0 0 1000 640"`, line 88) under transparent `.hit` elements with `role` and `aria-label`, and a canvas for the 240×240 screen.
- `app.wasm` is the firmware built for the simulator. It runs in an AudioWorklet, `worklet.js`, at 44.1 kHz or resampled (part `resample`).
- Parts, `fm1.toml emu`: resample always; Terykons also has `port` and `midi`, as `companion = true` brings them.

### Exports used (`base/web/emu/emu_web.c`)

| For | Exports | Lines |
| --- | --- | --- |
| input | `web_buttons(mask)`, `web_keys(mask)`, `web_enc(role, n)`, `web_master(0..4096)` | 156–185 |
| lights | `web_lit_buttons`, `web_lit_keys`, `web_dim_buttons`, `web_dim_keys` | 186–189 |
| screen | `web_fb` (RGB565), `web_blits`, `web_backlight` | 191, 209, 210 |
| screen reader | `web_said_buf/len/clear`, `web_sysex_buf`, `web_sysex` | 62–66 |
| files (companion) | `web_sx_in_*`, `web_sx_out_*` | 238–264 |
| settings kept | `web_store*`, `web_nobj` | 215–225 |
| flash area | `web_data*`, only with the part `data` | 267–273 |
| an app's own | `#include "web.c"` with `APP_WEB`; or files named by `web = [...]` in fm1.toml (build.py:2067–2070) | 327 |

Messages into the worklet: `load`, `buttons`, `keys`, `enc`, `master`, `log`, `sysex`, `app` (worklet.js:35–84). Out: `ready`; `frame` about 30 times a second with the lights, the screen and what was said; `log`; `app`.

### How a lesson learns the state

1. **What the firmware says to a screen reader**: every page (`PAGE MIXER, 1 OF 5`), every value (`TEMPO 123`), `PLAY`, `STOP`, `SAVED`, `STEP 5 C2`. Asking WHERE answers with octave, engine, track, tempo, page and preset. From `app_say` (terykons/app/text.c:70), `page_said` (params.c:357), `speak` (text.c:119).
2. **The lights**: PLAY blinks on the beat only while the sequencer runs; in step mode the lit white keys are the steps that are on (keys.c:141).
3. **The files**: a pattern as SAVE kept it, over the companion protocol. Only while stopped; unsaved changes are not in it.
4. **Optional, exact**: the simulator's own checks, `app_expect` (terykons/app/host.c:200), about 200 names (`seq_playing`, `bpm`, `stepN` …). Not in the emulator now. Tried in a scratch copy: a 12-line C file named by `web = [...]` in fm1.toml, and `terykons/web/emu/app_worklet.js` that answers. **No change in base or in the firmware**, wasm +14 KB, nine values in 0.05 ms. Take it when a lesson needs what 1 to 3 cannot tell (a lock's value, a filter's exact setting).

### Patterns are lost at reload

Confirmed: steps set on pattern 9, SAVE says `SAVED`, the companion lists `pattern09`; after a reload pattern 9 is gone. Only the settings are kept (`terykons-emu-store`). Patterns live in the flash area, which the page keeps only with the part `data`.

With `emu = ["data"]` in `terykons/fm1.toml` the same test finds pattern 9 after the reload (confirmed; wasm +103 B, kept in IndexedDB). "Factory reset" clears it too (read: `parts/data.js`). Not checked: a kept area read by a later version of the firmware. It should go as on an FM-1 after an update, but test it before the release.

### Two at once, phones, sound

- Two emulators in one page, two iframes: work independently (confirmed; 2 % and 7 % of the computer's time).
- Sound starts only after a click. The bridge resumes the AudioContext inside that click, which is what Safari asks for. **Safari, iPhone and Android were not tested**: only Chrome, and Chrome acting as a phone.
- At 390 px the panel is 560 px wide and scrolls sideways in its own box; PLAY is 30×27 CSS px there. Sideways orientation is better, and the page says so.
- The page asks for `emu/reader/words.js` and gets a 404: there is no fm1-reader checkout at build time. It still offers "Built-in voice", which cannot work. Hide it in the patch step, or build with fm1-reader.

### What it is not

No USB audio, no Bluetooth, no Wi-Fi, no Ableton Link with other devices; no battery; the sound is the same code but a computer's floating point and converter. Load in per cent is the computer's, not the FM-1's. Lessons on USB, Link, Bluetooth and installing need the real FM-1 and must say so.

### The lesson bridge (done)

`terykons/web/lesson/bridge.js`, 16.8 KB, MPL-2.0, no dependency but `companion/companion.js`. It drives base's emulator page, unchanged, in an iframe of the same origin; postMessage is not needed.

| Call | Does |
| --- | --- |
| `new Lesson(iframe)`, `await start()` | loads; Switch on, from a click |
| `highlight(...controls)` | a ring round controls; on a phone the panel scrolls to the first |
| `press(c, ms)`, `down(c)`, `up(c)`, `turn(c, clicks)` | acts for the learner ("show me") |
| `waitFor(cond, {timeout, signal})` | resolves when the FM-1 is in that state, whoever did it |
| `on("said" \| "state" \| "frame" \| "ready", fn)` | events |
| `loadPattern(bytes \| url, n)`, `choosePattern(n)`, `readPattern(n)` | a prepared pattern in; the learner's out |
| `mute(on)`, `reset()`, `close()` | sound off; a new FM-1; away |
| `readSteps(bytes)` | which steps of a pattern file are on, by track |

Controls by the panel's names: `FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT- OCT+`, `MASTER SELECT PRESETS ALGORITHM KNOB1..4`, `W1..W16`, `B1..B11`. Conditions are data, so a lesson is a JSON file with no code: `{ "text": …, "show": ["PLAY"], "until": { "playing": true } }`. Fields: `playing page track stepMode recording steps light+is said match any`.

**A lesson never touches the visitor's own emulator.** It starts as a new FM-1, and neither the settings nor, with the part `data` on, the patterns are read or written (both confirmed: pattern 9 of the visitor is still there after a lesson that wrote its own).

Confirmed in the demo: nothing ticks before PLAY; a real mouse press on PLAY ticks step 1 after 94 ms; no false tick in 4 s of playing; STOP and page MIXER are seen; a pattern written, chosen and read back equal in 0.5 s; steps 1, 5, 9, 13 entered by hand on D1 are recognised, also while playing; reset in 0.13 s without another click.

Its weak side: it replaces five functions of base's page before Switch on (`loadStore`, `saveStore`, `AudioContext`, `AudioWorkletNode`, IndexedDB's `open`). If base renames its own two, or `switchOn` or `holdDown`, `prepare()` throws and the lesson does not start, rather than run on the visitor's settings. The site's tests should run the demo in Chrome. The clean alternative is base's own hook, `terykons/web/emu/app.js` with `attach({ node, ac, status })` (emu/index.html:630), which gives node and context but not a separate store.

To see it: build the site, copy `terykons/web/lesson/` to `site/lesson/`, serve the folder, open `/lesson/demo.html`.

## 4. The new build

### Shape

`terykons/site/build.py` (new): standard library Python, as `docs/build.py` is.

1. Calls `base/tools/make_site.py` as it is, into a temporary folder.
2. Drops the junk (`emu/o2`, `emu/web`, `*.py`, unused pictures).
3. Patches the tool pages with languages (part 2).
4. Makes the new pages from data: `terykons/site/content/{lang}/*.md`, `terykons/site/strings/{lang}.json`, templates in `terykons/site/theme/`.
5. Takes the documentation from the pipeline that is there already, `docs/content/manual/{lang}/NN-name.md`, through `docs/lib/md.py`. **Not a second Markdown converter and not a second text.** Chapter ids there are English and the same in every language, which is what the language switch needs.
6. Writes sitemap, robots, 404 page, search indexes; checks links, anchors, languages; fails on any gap.

`terykons/site/publish.sh` (new) does what base's script does with this builder in place of make_site. **Until it exists, anybody running base's `publish_site.sh` would put the old site over the new one**: the release notes for maintainers must say so.

### URLs: four ways

| | Existing URLs | Ukrainian by default | Search engines | Verdict |
| --- | --- | --- | --- | --- |
| A. `/` Ukrainian; `/en/`, `/ru/`, `/es/` | all work; `/` changes from English-first to Ukrainian | yes, without a redirect | one page a language | **recommended** |
| B. `/uk/`, `/en/` …, `/` sends on | work through a JS redirect (Pages has no server rules) | by redirect | `/` is an empty page | no |
| C. as now, every language in one page | work | by script | sees a mix | page grows with each language |
| D. `?lang=en` | work | by script | same file for all: no title or description of its own | only for the tool pages |

With A:

    /                     /en/                    /ru/        /es/
    /docs/<chapter>/      /en/docs/<chapter>/     …
    /academy/<lesson>/    /en/academy/<lesson>/   …
    /music/               /en/music/
    /install/ /emu/ /wifi/ /companion/      one address each, all languages inside: ?lang= , else kept, else browser, else uk
    /manual/ (en), /manual/uk/              as now, whole on one page

The same English slugs in every language, so the switch only changes the prefix and keeps the anchor. `hreflang` links on each page to the languages that exist, `x-default` to `/en/`, canonical to itself. A page not yet translated is not made; the switch then offers the English one and says so.

**Question for the owner:** an English visitor who opens `/` (the hubs link it) now gets English and would get Ukrainian. Recommended: no redirect, but a bar on top in the browser's language, "This page is also in English", kept once answered; and `firmware.json`'s `site` pointed at `/en/`, as hubs are international. The other way, a redirect on the first visit, is smoother for people and worse for search engines and shared links.

### Old manual addresses

`/manual/` and `/manual/uk/` stay as long as `MANUAL.md` does. When the chapters replace it: a page of the same address with all chapters in one, and the 62 old ids per language as empty anchors in front of the matching sections, from a table `terykons/site/old_anchors.json`. A test holds the list.

### Search

No server. One JSON per language, `[id, title, text]` per section, loaded when the search box is first used. Measured on today's manual: 62 sections, 141 KB (51 KB gzip) in English, 241 KB (66 KB) in Ukrainian. A plain scan of that is instant; an inverted index is not worth its code. For Ukrainian and Russian, match by the beginning of words (first five letters or so) as endings change; test this with real questions.

### PDFs and audio

- The 1.6 MP3s are 184 to 313 KB each. Full demos at 192 kbit/s take 1.44 MB a minute: ten of three minutes, 43 MB; A/B versions double that. `preload="none"`, as now, so a page costs nothing until Play.
- The pipeline's Ukrainian manual is 0.6 MB with one chapter in it. Pictures will decide its size: aim under 15 MB a language.
- Limits of GitHub Pages, **from memory, not checked again**: a published site up to 1 GB, about 100 GB a month, a file under 100 MB. A site under 150 MB is safe. WAV files and stems: GitHub Releases.
- `gh-pages` is one commit pushed anew each time, so big files do not pile up in its history. Do not put them in `main`.

### Interactive diagrams

- **Architecture**: `docs/diagrams/*.json` already holds boxes, arrows and words in every language, and `docs/lib/diagram.py` draws SVG for the PDF. It does not put the nodes' ids into the SVG: add `data-id` to each node's group, and the site can use the same drawing inline, a click opening a panel with text, a link to the chapter and "show me on the panel".
- **Control map**: `base/web/fm1panel.js` draws the panel as SVG and is made for reuse (make_site.py:70). Text per control from `docs/data`. A button "try it" opens the emulator with `highlight()`.
- Both need a plain list beside them for keyboards and screen readers, and to print.

### Look

One stylesheet, `terykons/site/theme/site.css`, for all new pages; the tool pages get its colours and the site's header by the patch step. Today dark blue, dark brown and cream follow each other within three clicks.

## 5. What is wrong with the present site

Measured at 1280×800, and as a phone at 390×844 with 1.6 Mbit/s, 150 ms, processor 4× slower, cache off, consent not given. Bytes are without compression (the local server has none; whether GitHub compresses was not checked).

| Page | Requests, KB | Largest paint, desktop / phone | Shift, desktop / phone | Height on a phone |
| --- | --- | --- | --- | --- |
| `/` | 10, 191 | 0.69 / 0.47 s | **0.712 / 0.742** | 17,194 px |
| `/install/` | 4, 737 | 0.38 / 0.71 s | 0 / 0.061 | 1,872 |
| `/manual/` | 3, 457 | 0.08 / 0.25 s | 0.053 / 0 | **117,033** |
| `/manual/uk/` | 3, 575 | 0.09 / 0.50 s | 0.049 / 0 | **131,671** |
| `/emu/` (off) | 7, 109 | 0.07 / 0.44 s | 0 / 0 | 844 |
| `/wifi/` | 1, 30 | 0.06 / 0.34 s | 0 / 0 | 844 |
| `/companion/` | 4, 45 | 0.05 / 0.26 s | 0 / 0 | 844 |

Speed is good. No page overflows sideways, no page asks an outside host before consent, no script errors, no picture without `alt`, no control without a name, no heading level skipped.

To mend, most important first:

1. **Front page shift 0.71.** `<canvas id="ridge">` (index.html:205) is 150 px high until its script sets the size (933–934; the CSS at 77 leaves it to the script). Give it its height in CSS, or keep it hidden until sized. The font swap adds a little: preload the two heading fonts.
2. **The manual is one page of 117,000 to 132,000 px on a phone**, without search and without a menu that stays. The documentation centre answers this.
3. **The language is not one setting** (part 1).
4. **SEO**: no page has canonical, hreflang or structured data; there is no sitemap; `/install/` has no description; `og:image` is a relative address, 240 px wide in effect, and most services want an absolute one; `og:` tags on `/` only, in English only; the installer's and tools' titles are English only.
5. **Consent bar covers a good part of a phone's first screen** (150 of 844 px), over the second button of the hero.
6. Small text in `rgb(107,116,131)` on the front page has contrast 4.30; 4.5 is needed. Ten places.
7. Manual pictures: 64 of 64 without `width` and `height`, hence its shift. `fx-lake.gif` is 1.1 MB, the two home GIFs 0.7 MB each: as video or animated WebP they would be a fraction.
8. Targets under 24 px: check boxes and radio buttons of 13 to 18 px in the installer and the emulator, though their labels can be clicked too.
9. `/favicon.ico` 404 from pages without an icon; `/emu/reader/words.js` 404 on each visit of the emulator.
10. The installer downloads the 633 KB package on opening, before anyone presses Install. Acceptable; it is what lets it check the file first.

Not tested: Safari, Firefox, real phones, a real screen reader, the live site.

## 6. Work, by feature

Size: S under 150 lines, M to 500, L over; words are for translation, per language.

| Feature | Files (N new, C changed) | Size | Risk | Needs |
| --- | --- | --- | --- | --- |
| Patterns kept in the emulator | C `terykons/fm1.toml` (`emu = ["data"]`) | 1 line | low; test an update over kept data | – |
| Builder, junk dropped, checks | N `terykons/site/build.py`, `publish.sh`, `theme/` | M | medium: replaces the way the site is published | – |
| Front page from data, uk/en/ru/es | N `site/content/`, `site/strings/`; C `site/index.html` becomes a template | L, 1,500 words | medium: the hero's script (lines 470 to 1010) must be moved whole | builder |
| Shift, contrast, metadata, pictures' sizes | in the template | S | low | front page |
| Installer and Wi-Fi in ru, es, one language setting | N `site/i18n/install.json`, `wifi.json`; C `fm1.toml` notes | S, 1,300 words | medium: the installer writes to devices: patch words and language only, test every message | builder |
| Emulator page in uk, ru, es | N `site/i18n/emu.json` | S, 300 words | low | builder |
| Companion in uk, ru, es | N `site/i18n/companion.json`, or a table in base | M, 330 words | medium: sentences from parts | builder; owner's word for a change in base |
| Consent bar in ru, es | C `site/index.html`, `web/install_app.js`, `tests/site_analytics_test.py` | S | low; both copies at once | – |
| Documentation centre | N templates; uses `docs/content`, `docs/lib/md.py` | M | low; the text is the work | builder, chapters |
| Search | N `site/theme/search.js`, index in the builder | S | low | documentation |
| Old anchors | N `site/old_anchors.json`, a test | S | low | documentation |
| Academy | done: `web/lesson/bridge.js`; N `site/academy/*.json`, page template, `lesson.js` | M + texts | medium: depends on base's page; run the demo as a test | builder, emulator data |
| Exact state for lessons | N `web/lesson/probe.c`, `web/emu/app_worklet.js`; C `fm1.toml` (`web = [...]`) | S | low, tried | Academy |
| Architecture and control map | C `docs/lib/diagram.py` (`data-id`); N `site/theme/diagram.js`, `map.js` | M | low | builder, `docs/diagrams` |
| Music page, A/B player | N `site/music.json`, `site/theme/player.js` | M | low; sizes | music |
| Song Mode and Ableton Link sections | content only; Link cannot be shown in the emulator | S | low | builder |
| Sitemap, hreflang, robots, 404 | in the builder | S | low | builder |

Order: the one-line fix and the builder first; then front page and tool languages; then documentation with search; then Academy and diagrams.

## Open questions

1. `/` in Ukrainian for everybody with a suggestion bar, or a redirect by the browser's language?
2. A string table for the companion page in base (serves every firmware), or a patch here?
3. Does the old one-page manual stay beside the chapters, or become the chapters on one page with the old anchors?
