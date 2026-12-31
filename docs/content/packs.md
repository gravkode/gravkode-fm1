# Writing a pack

A pack is a set of patterns, with a song if you like, that somebody else can put into their FM-1 from the browser. The packs
page of the site installs it: from the site's own list, or from a file with the button *Open a file*. Companion does not
install packs.

## What is in it

A zip with `pack.json` and one file a pattern. The pattern files are the FM-1's own, the same bytes Companion saves as
`files/pattern01` to `files/pattern16` in its backup.

```json
{
 "format": "terykons-pack",
 "version": 1,
 "id": "my-pack",
 "title": "MY PACK",
 "author": "YOUR NAME",
 "licence": "CC-BY-4.0",
 "needs": "1.7.0",
 "made": "2026-12-22",
 "patterns": [
  { "id": "verse", "name": "VERSE", "file": "patterns/verse", "size": 7897, "crc32": "0badc0de" }
 ],
 "song": {
  "at_end": "STOP",
  "rows": [{ "pattern": "verse", "repeats": 4, "mute": ["D1"] }]
 }
}
```

| Field | What it takes |
| --- | --- |
| `id` | Latin letters, digits, `-` and `_`, 40 at most. The browser remembers an installed pack by it, so keep it from one version of the pack to the next |
| `title`, `name` | Shown as they are: 60 and 40 characters |
| `needs` | The oldest firmware that plays the pack. The page refuses an older one |
| `patterns` | 1 to 16. Every `id` is different |
| `size`, `crc32` | Of the pattern file, the sum as eight hex digits. A file that does not match is refused |
| `song` | May be left out. 1 to 64 rows, `at_end` is `LOOP` or `STOP` |
| `rows` | `pattern` is an `id` from the list, not a number: the page finds the places. `repeats` 1 to 32, `mute` any of `S1`..`S4`, `D1`..`D4` |

Without a song the owner ticks the patterns they want. With a song the patterns go in together.

## What a pack cannot bring

- **The owner's presets.** A pattern that plays a sound from the user's own places would play whatever the other owner keeps there.
  Give the pattern sounds of its own instead: the `PATTERN` page then says `OWN`, and `patternfile.py` writes them too.
- **What `LIVE` does.** Its knobs and effects are played by hand and are not saved. The mutes are the mixer's, and that lives in the owner's settings.
- **More than fits.** A new FM-1 has ten empty patterns, its demos take six. A pack of eight goes in without deleting anything.

## Making one

`docs/tools/patternfile.py` writes pattern files from Python, and takes those out of an FM-1's backup as they are. This makes a pack
of one pattern:

```python
import json, sys, zipfile, zlib
sys.path.insert(0, "docs/tools")
from patternfile import Pattern

p = Pattern(bpm=124)
p["D1"].sound("KICK", "CLUB")
p["D1"].hits("X...X...X...X...")
p.check()
data = p.to_bytes()

about = dict(format="terykons-pack", version=1, id="my-pack", title="MY PACK", author="YOUR NAME", licence="CC-BY-4.0",
             needs="1.7.0", made="2026-12-22",
             patterns=[dict(id="kick", name="KICK", file="patterns/kick", size=len(data), crc32=f"{zlib.crc32(data):08x}")])
with zipfile.ZipFile("my-pack.zip", "w") as z:
    z.writestr("pack.json", json.dumps(about, indent=1))
    z.writestr("patterns/kick", data)
```

Look at it and try it:

1. `python3 terykons/music/packs.py open my-pack.zip` checks the file as the page does and lists what is inside.
2. Open the emulator from the site in one tab and the packs page in another, with no FM-1 connected. The page finds the emulator
   and installs into it.
3. Then your own FM-1. The page writes only into empty patterns, and *Take it out* removes the pack again.

## The site's own packs

`terykons/music/packs.py` holds them, one line each in `PACKS`: the pieces from `terykons/music`, as they are.

- `packs.py write` makes the zips, the list `terykons/site/content/packs.json` and the recordings.
- `packs.py check` makes them again and compares every byte, then puts each pack into a simulated new FM-1 and plays it to the end.
- The title is in `PACKS`; the sentence about it is in `terykons/site/content/LANGUAGE/packs.json`, under `packs`.
- To leave a pack off the site, delete its line from `terykons/site/content/packs.json`. Nothing else has to change.

What the installer does and in what order is in `terykons/web/packs/logic.js`; `terykons/tests/packs_test.py` runs it against the simulator.
