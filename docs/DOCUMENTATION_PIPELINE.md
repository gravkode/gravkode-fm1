# The documentation: how it is made

One command makes every document from its sources: `python3 docs/build.py` (`--check` fails when anything is missing). It needs Python 3.10 and Chrome or Chromium, nothing else: no packages, no network.

| What | Where |
| --- | --- |
| Text, a file a chapter | `docs/content/manual/{en,uk,ru}/NN-name.md`, the order and the parts in `manual.json` |
| Quick start, cheat sheet | `docs/content/quick/{lang}.md`, `docs/content/cheat/{lang}.md` |
| Words of the layout, of the knobs, the combinations, the engines | `docs/content/words.json`, `docs/content/words/*.json` |
| Tone and terms | `docs/content/STYLE.md` |
| Facts out of the firmware | `docs/data/*.json`, made by `docs/tools/dump_data.py`; controls checked by `docs/tools/check_controls.py` |
| Drawings | `docs/diagrams/NAME.json`: boxes and arrows as data, their words in every language; `docs/lib/diagram.py` draws them |
| Screens of the FM-1 | `docs/screens/NAME.png`, else `terykons/docs/img/screen-NAME.png`: made by the simulator, never drawn |
| Pictures | `docs/art/SET.json` (prompts, a budget), `gen.py` (fal.ai), `out/` (raw, not in git), `pick/` (chosen, in git), `ledger.json` (what was spent) |
| Look | `docs/theme/print.css`, `quick.css`, `cheat.css` |
| Lessons of the Academy | `docs/content/academy/NN-slug.json`, one file a lesson; `docs/tools/lesson.py` checks, records and photographs them |
| The result | `docs/dist/` (not in git): PDFs, the HTML they were printed from, `diagrams/*.svg` |

## Writing a chapter

The first line is `# Title {#id}`. **Ids are English and the same in every language**: links, QR codes and the site rest on them.

- `[[HOME]]`, `[[K1]]`, `[[S1]]`, `[[HOME+SEL]]`: a button, a knob, a track, a combination.
- `` `HALL` ``: words exactly as the FM-1's screen shows them. They stay English in every language.
- `![What it shows](screen:fx-hall)` a screen in the margin; `"wide"` or `"row"` after the name puts it into the text. It goes before the paragraph it belongs to.
- `![What it shows](diagram:master)` a drawing; `![…](art:name)` a picture.
- `::: tip`, `note`, `warning`, `example`, `steps`, `limits`, each with a title of its own after it if need be, closed by `:::`.
- ```` ```grid ```` a step grid: `D1 X...x...o...X---` (loud, softer, ghost, longer), or notes with spaces: `S2 C2 . . E2 - .`; `# words` under it.
- `{{params HALL}}` a page's knobs out of `docs/data/params.json`; `{{params OSC ANALOG}}` an engine's page, `{{params CLICK drum}}` the drums'. What each knob does in words: `docs/content/words/params.json`.
- `{{shortcuts locks}}` every combination of a theme out of `docs/data/controls.json` (navigation, tracks, steps, timing, locks, recording, undo, patterns, chain, song, mixer, LIVE, presets, save, system); its words: `words/shortcuts.json`.
- `{{engine VA VCF}}` an engine's card, a page long: its data from `docs/data/engines.json`, its words from `words/engines.json`, its drawing `docs/diagrams/engine-va-vcf.json`. `{{presets BASS}}` the factory's sounds of a category. `{{cc}}` the control changes.
- `![The panel](panel:overview)` the FM-1 drawn with what the view lights up (`docs/panels`); `![Hold FX, tap OCT-](press:FX+OCT-)` a little one in the margin.
- `{{qr PATH Words}}` a QR code to the site.
- `[words](#id)` a link inside; in print the page's number follows it by itself.

## A lesson of the Academy

A lesson is **one file**, `docs/content/academy/NN-slug.json`. Its page in six languages, its check, its recordings, its screens and its interactive version are all made from it. `NN` is the lesson's number of the sixty; `slug` is English and is its address: `academy/slug/`.

```json
{"n": 7, "level": 1, "minutes": 12, "hard": 2, "bpm": 132, "key": "A minor",
 "from": 6,
 "steps": [{"id": "page", "do": ["SELECT +1 = S2 VA VCF", "EDIT = PAGE OSC, 1 OF 9", "K1 -17 = CUTOFF 78", "wait 2 bars", "shot 1500"]}],
 "takes": {"closed": {"after": "save", "do": ["K1 -26"], "bars": 2}, "result": {"after": "save", "bars": 2}},
 "compare": [["closed", "result"]],
 "tries": [{"after": "save", "do": ["K3 -4 = TYPE LP"]}],
 "text": {"uk": {}, "en": {}, "ru": {}, "es": {}, "fr": {}, "de": {}}}
```

| Key | What it is |
| --- | --- |
| `hard` | 1 easy, 2 moderate, 3 takes some work. `key`: `null` where there are only drums; a new key needs its name in `terykons/site/content/LANG/academy.json`, `f.keys` |
| `from` | the lesson whose saved FM-1 this one starts from, or `null`: a new FM-1. A chain of lessons is replayed by itself |
| `steps` | `id` (English, one word) and `do`, the actions. A step is one idea, 1 to 8 actions, and ends with something to hear or see |
| `takes` | recordings. `after`: a step's `id` or `"start"`; `do`: actions before `PLAY`, not part of the lesson; `play`: actions while it plays, with `wait N bars` between (a key is held for ms only: `[SEL] wait 1700`); `bars`; `usb`: `"S4"` records the track's own USB channel, `gain`: so many dB louder (say it in the take's name). One named `result` is needed: it stands at the top of the page |
| `compare` | pairs of takes to switch between while they play: they are recorded once more as seamless loops |
| `tries` | what the text claims beside the steps (a mistake, an experiment), done after a step and forgotten. **A claim about the FM-1 without one is a guess**. What is round the FM-1 too: `"sim usbnet 1, wait 8000 = LINK 1 PEER"` are the simulator's own commands; with `"shot": "STEPID"` that step's screen is of the try |
| `pattern` | the pattern the lesson is about, 7 if not told. Its grid is on the page; the others of 7 to 16 a lesson fills are shown too, each under its number, and so is the song, if the lesson writes one |
| `demos` | `true` if a lesson with `from` plays the demos (patterns 1 to 6): the emulator then gets them too. A new FM-1 has them anyway |
| `unsaved` | `true` if the lesson does not end with `SAVE` |
| `text` | per language: `title`, `short`, `goal`, `lead`, `result`, `steps` (`{"id": {"h", "t", "tip"}}`, `tip` if any), `mistakes`, `more`, `takes` (their names). Marks as in a chapter: `` `CUTOFF` ``, `[[K1]]`, `**bold**` |
| `text`, `need` | if anything beside the FM-1 is needed (a computer, a cable, a program): a list, shown under the goal |
| `text`, a step's `pc` | what is done away from the FM-1, on a computer or a phone: a list of lines, a program's words in **bold**. Such a step may have an empty `do`; the interactive lesson then says so and goes on. Facts about other programs come from their own documentation, never from memory |

**An action** is what a hand does in one go, then ` = ` and what the FM-1 says at its end, word for word (its screen reader's words):

- `SEQ`, `W1 W5 W9 W13` keys one after another. `W1`..`W16` the white keys, `B1`..`B11` the black ones, the buttons by their names, `OCT-` and `OCT+` too.
- `K1 +12`, `SELECT -3`, `PRESET +7`, `ALGORITHM +1`: a knob, by clicks.
- `[HOME] W7`, `[W2] K2 -60`, `[SAVE] SELECT +3 W1`: what is in brackets is held meanwhile.
- `wait 2 bars`, `wait 1000` (ms), `[W3] wait 1000` a key held; `shot`, `shot 1500`: the screen for the page, after so many ms, when a list over it has closed.

**The way of a lesson**, with the simulator in `TERYKONS_HOST` (or `--host`; `python3 base/tools/build.py terykons --host` makes it):

1. Write `steps` without the words after ` = `. `python3 docs/tools/lesson.py show 11` tells what the FM-1 says and where it stands after each action.
2. `lesson.py fill 11` writes those words into the file. **Read them.** `fill` writes whatever was said, so a wrong turn is written down as faithfully as a right one: `PUNCH 34` where you meant `TUNE -3`.
3. `takes`, then `lesson.py audio 11` and `lesson.py levels 11`: loudness, peak, the balance of bands against the records in `terykons/music`. Nobody hears the sound here, so figures are all there is; say so in a report.
4. `text`, `uk` first. Numbers in it are those of the actions.
5. `lesson.py check --make 11` replays it all, tries the claims, looks the six languages over (the same keys, no letters of another language, every `` `WORD` `` known to the FM-1, every `[[CONTROL]]` there) and writes `made/`. Then `lesson.py shots 11`: look at every picture.
6. `terykons/site/build.py --check`, and the lesson once through on its page. The Academy's page finds a new lesson by its number.

After a change of the firmware: `lesson.py check` with no number. It names the step and the words that changed. A lesson others start `from` changes them too.

**Made, never written by hand**: `made/SLUG.json` (what each action is waited for with, the pattern before and after, the exact values, the FM-1 a lesson starts with), `screens/SLUG-STEP.png`, `terykons/site/audio/academy/SLUG-TAKE.mp3` and `-loop.mp3`.

**The interactive lesson** needs nothing of its own: `terykons/site/gen/academy.py` gives `terykons/web/lesson/player.js` the same actions, and it ticks one when the emulator's FM-1 has really done it (`until` in `made/`: a page, a track, a value near enough, steps switched on, notes recorded, words said). The emulator is the firmware itself; there is no second sound engine. What the FM-1 does not say cannot be waited for: give such an action a neighbour that is said.

**What the FM-1 taught us**: for three seconds after `PRESET`, `OCT-` and `OCT+` turn the kinds of sounds, so set the octave first. `SAVE` shows its slots after 0.3 s. Mixer and effects are one for all patterns until `MIXER` and `EFFECT` on the page `PATTERN` say `THIS PATTERN'S`. `FX` opens its page when it is let go: held, it is `LIVE`. With several steps held on the grid a knob changes the last one pressed: a turn for each step. `SEQ` goes on, then notes, then off. `HOME+SEQ` takes back a sound, not a knob's turn.

## One page to look at everything

`python3 docs/tools/preview.py`, after `docs/build.py`, makes `docs/dist/index.html` for the owner, in Russian: the books, the music, the
lessons, the pictures, the drawings, the reports, and first of all what waits for their word (`docs/content/questions.json`). It never goes
to the public site.

## A new version

1. `docs/content/version.txt`.
2. `python3 docs/tools/dump_data.py` and `python3 docs/tools/check_controls.py --host HOST`: what changed in the firmware shows in the diff of `docs/data`.
3. Change the chapters that name it, in every language; a new screen comes from the simulator.
4. `python3 docs/build.py --check` (a chapter that would leave a few lines on a page of their own is set tighter by itself: `tight` in `print.css`), then look at every page that changed: `swiftc -O docs/tools/pdfpng.swift -o /tmp/pdfpng; /tmp/pdfpng FILE.pdf OUTDIR 1.5 FROM TO` makes pictures of the pages.
