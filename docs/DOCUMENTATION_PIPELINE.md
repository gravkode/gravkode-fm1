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
- `{{shortcuts locks}}` every combination of a theme out of `docs/data/controls.json` (navigation, tracks, steps, timing, locks, recording, undo, patterns, chain, song, mixer, LIVE, `MUTE groups`, presets, save, system); its words: `words/shortcuts.json`.
- `{{engine VA VCF}}` an engine's card, a page long: its data from `docs/data/engines.json`, its words from `words/engines.json`, its drawing `docs/diagrams/engine-va-vcf.json`. `{{presets BASS}}` the factory's sounds of a category. `{{cc}}` the control changes.
- `![The panel](panel:overview)` the FM-1 drawn with what the view lights up (`docs/panels`); `![Hold HOME, tap SEL](press:HOME+SEL)` a little one in the margin.
- `{{qr PATH Words}}` a QR code to the site.
- `[words](#id)` a link inside; in print the page's number follows it by itself.

## A new version

1. `docs/content/version.txt`.
2. `python3 docs/tools/dump_data.py` and `python3 docs/tools/check_controls.py --host HOST`: what changed in the firmware shows in the diff of `docs/data`.
3. Change the chapters that name it, in every language; a new screen comes from the simulator.
4. `python3 docs/build.py --check` (a chapter that would leave a few lines on a page of their own is set tighter by itself: `tight` in `print.css`), then look at every page that changed: `swiftc -O docs/tools/pdfpng.swift -o /tmp/pdfpng; /tmp/pdfpng FILE.pdf OUTDIR 1.5 FROM TO` makes pictures of the pages.
