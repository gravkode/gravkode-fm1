# The site of Terykons

Made by `build.py` here, put on the internet by `publish.sh`. (`landing.md` is a stand-in: `base/tools/make_site.py`, whose
installer, emulator, Companion and manual the site takes over, stops without a front page.)

    python3 terykons/site/build.py --out DIR --pkg PACKAGE.fwsc --version X.Y.Z --check
    python3 terykons/site/serve.py DIR            # http://127.0.0.1:8000/
    node terykons/site/crawl.mjs http://localhost:8000 DIR uk      # every page of a language in a browser, three widths

`DIR` is any folder outside the work tree (or in `terykons/build/`). Python's standard library is enough. `--check` fails on a link
or an anchor that leads nowhere, an address of the old site that is gone, a word missing in a language. `publish.sh` builds, checks
and, only with the word `YES` at the end, publishes.

| | |
| --- | --- |
| `site.json` | the pages, their addresses, the menu |
| `strings/LANG.json` | the header, the footer, the consent bar, short words used everywhere |
| `content/LANG/PAGE.json` | the words of a page; `tools/` those of the installer, Wi-Fi, the emulator, Companion |
| `content/changelog.json`, `content/pieces.json` | versions and dates; the music: made by `pieces.py`, see its head |
| `content/packs.json`, `packs/`, `audio/packs/` | the packs to download, made by `terykons/music/packs.py`; a pack's line taken out of the list leaves it off the site |
| `photos/` | the photos of the story page; `photos.json` has the author, the licence and the source of each, and the page prints them under it. `NAME-800.jpg` is the same photo 800 wide, for small screens, `snow-tall.jpg` the left part of the big one, for a phone held upright. `toretsk.svg` is the town's coat of arms (CC0) |
| `stage/` | the visuals: `stage.js` (WebGL 2, no library), a file for each scene (`towns.js` is off the page for now: to bring it back, its name in `SCRIPTS` of gen/pages.py and its card in content/LANG/visuals.json, as in c9a9daf0), `music.js` (the FM-1 over Web MIDI, or a song with its notes), `page.js` (the buttons and keys); `notes/` made by `pieces.py notes`, `shots/` pictures of the scenes, taken from the stage's own canvas |
| `theme/` | templates (`pages/`), one style (`site.css` and `part-*.css`), the scripts |
| `llms.md`, `root/` | the head of `llms.txt`; the files for the top of the host (`gravkode.github.io`), a repository of its own: `robots.txt` counts only there |
| `gen/` | the builder: `site.py` (addresses, marks in the words), `tpl.py` (templates), `pages.py`, `docs.py` (chapters, PDFs, search), `tools.py` (base's pages), `seo.py` (what a search engine reads), `check.py` |
| `audio/` | the sounds of the demos page, made by `pieces.py` |
| `audio/academy/`, `gen/academy.py`, `theme/academy.js`, `content/*/academy.json` | the Academy: recordings, the pages out of `docs/content/academy/*.json`, the interactive lesson, its words. How a lesson is written: `docs/DOCUMENTATION_PIPELINE.md` |

From outside: `docs/data` (engines, knobs, combinations, sounds, MIDI), `docs/content/manual` (the chapters), `docs/content/words`,
`docs/diagrams`, `docs/panels`, `docs/screens`, `docs/dist` (the PDFs), `docs/art/pick` (covers).
Numbers in the words are never typed: `{n_engines}`, `{n_sounds}` are counted from `docs/data`.

**The PDFs** of the documentation page come from `docs/dist/pdf.json`, which `docs/build.py` writes beside them: a list, a file each,

    [{"file": "Terykons_User_Manual_UA.pdf", "kind": "manual", "lang": "uk", "version": "1.7.0", "bytes": 2601234, "pages": 238, "cover": "covers/manual-uk.jpg"}]

`file` lies in `docs/dist`; `kind` is `manual`, `quick` or `cheat` (their order on the page, their names in `content/LANG/docs.json`); `lang` the
site's code (`uk`, not `UA`); `bytes` and `pages` are numbers; `cover` is the first page as a JPEG some 600 px wide, its title on it, its path from `docs/dist`, from `docs` or from the
repository, or `null` for a drawn one. A file that is not there is left out with a note. Without `pdf.json` the page reads
`Terykons_User_Manual_*.pdf`, `Terykons_Quick_Start_*.pdf` and `Terykons_Cheat_Sheet_*.pdf` themselves.

**The music** is that of `terykons/music/factory.json`. When it changes: `pieces.py facts`, `pieces.py notes`, `pieces.py compare`, then the words of the pieces
in `content/LANG/music.json`. **A release**: its lines in `content/LANG/changelog.json` and in `content/changelog.json`; `"date": null` there
says "not released yet", and `publish.sh` waits for a date.

**Words** use the marks of the manual's chapters: `[[HOME]]` a button, `` `CUTOFF` `` a word of the screen, `**bold**`, `[text](page#place)`
where a page is its id in `site.json`, `docs:ID` a heading of a chapter, `manual:#ID` the one-page manual. Tone and terms: `docs/content/STYLE.md`.

**A new language**: copy `strings/en.json` and `content/en/` to the new code, translate, and give `lang` in the strings its name, its
order and, if the letters are not in Barlow Condensed or Fira Sans Condensed, a style file with its fonts (`fonts`). Nothing in the code names a language.
Until a chapter of the manual is translated its English is offered, and said to be English.

**What a search engine reads** is made by `gen/seo.py` and looked over by `check.py`. A page's `seo` is the title in a search result (65 letters at most, 60 are better;
the heading on the page stays `title`), `description` the text under it (165 at most). A chapter and a lesson get theirs from their own words and `seo` in
`strings/LANG.json`. The sitemap's dates are those of the last commit of a page's words. `llms.txt` and `llms-full.txt` are for assistants that read them; Google
does not. `google` in `site.json` is the name of Search Console's file: while it is on the site, the site is ours there.

**A page that is told by its words alone** needs no template: `sections` in its JSON, blocks as in `gen/article.py`.

**base's pages** (installer, Wi-Fi, emulator, Companion) are not edited: `gen/tools.py` changes them after the build, each string it looks for
must be there exactly once, otherwise the build stops and names it.
