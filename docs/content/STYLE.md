# How the documentation is written

For everybody who writes a chapter, a lesson, a card or a page of the site. The format of a chapter is in
[DOCUMENTATION_PIPELINE.md](../DOCUMENTATION_PIPELINE.md); a finished engine card, VA VCF in `words/engines.json`, shows the tone.

## The voice

A good musician who knows this box explains it to a friend at the table. Calm, exact, warm, now and then dry humour.

- Speak to one person: *ти* in Ukrainian, *ты* in Russian, *you* in English, *tú* in Spanish, *tu* in French, *du* in German.
- Each language is written, not translated. Say it as a musician of that language would, in its own order of words. The three
  chapters have the same headings, ids, tables, screens and examples; the sentences need not match one for one.
- First what it is for, then how to do it, then what it does inside. A reader who stops after the first paragraph has still learnt
  something useful.
- Short sentences, one thought each. Verbs, not nouns: "turn", not "rotation is performed".
- Give numbers to try: `CUTOFF` 35, not "a low cutoff". Give the musical reason: why a kick wants it, what one hears.
- No marketing, no "powerful", "unique", "simply", "just". No filler to make a page longer. No "it is not X, it is Y".
- No long dashes strung through the text, no exclamation marks, no emoji, no apologies.
- Terms are explained at their first use, in half a sentence, in words a beginner has. The glossary has them all.
- Nothing invented. Every function, range, default and combination comes out of `docs/data` or the simulator. What the FM-1
  does not do is said plainly where one would look for it.

## Marks

- Words on the screen of the FM-1 stay as they are, in English, in code marks: `CUTOFF`, `STEP ON`. Buttons, knobs and tracks in
  double brackets: [[EDIT]], [[K1]], [[S1]], [[HOME+SEL]].
- Do not explain a combination in words only: name the keys, and where it helps add `![…](press:HOME+SEL, K1)`.
- At least one screen or drawing on every two pages. Screens: `terykons/docs/img/screen-NAME.png`, or a new one from the
  simulator into `docs/screens/NAME.png` (240 x 240, `shot`), never drawn by hand. Drawings: `docs/diagrams`, `docs/panels`.
- `::: tip`, `note`, `warning`, `example`, `steps`, `limits` where they earn their place, at most three on a page.
- Tables of knobs come from `{{params …}}`, combinations from `{{shortcuts …}}`: never typed by hand.

## Words

| English | Українська | Русский |
| --- | --- | --- |
| track | доріжка | дорожка |
| step | крок | шаг |
| pattern | патерн | паттерн |
| song | пісня | песня (the page: `SONG`) |
| chain | ланцюжок | цепочка |
| cut, loop, tape stop | нарізка, петля, зупинка стрічки | нарезка, петля, остановка ленты |
| engine | рушій | движок |
| oscillator | осцилятор | осциллятор |
| knob | ручка | ручка |
| button, key | кнопка, клавіша | кнопка, клавиша |
| page, tab | сторінка, вкладка | страница, вкладка |
| tap, hold | натисни, затисни | нажми, зажми |
| turn right | поверни праворуч | поверни вправо |
| parameter lock, to lock | лок, залочити | лок, залочить |
| filter cutoff | частота зрізу | частота среза |
| resonance | резонанс | резонанс |
| envelope | обвідна | огибающая |
| operator, carrier, modulator | оператор, несуча, модулятор | оператор, несущая, модулятор |
| drive, saturation | перевантаження, сатурація | перегруз, сатурация |
| compressor | компресор | компрессор |
| reverb, echo | реверберація, луна | реверберация, эхо |
| mix, mixer | мікс, мікшер | микс, микшер |
| mute, solo | м'ют, соло | мьют, соло |
| swing | свінг | свинг |
| velocity | сила натиску | сила нажатия (velocity at first use) |
| kick, snare, hi-hat | бочка, малий барабан, хай-хет | бочка, малый барабан, хай-хэт |
| bass, lead, pad | бас, лід, пад | бас, лид, пэд |
| preset | пресет | пресет |
| firmware | прошивка | прошивка |
| installer | інсталятор | установщик |
| settings | налаштування | настройки |
| headroom | запас рівня | запас по уровню |
| loudness | гучність | громкость |
| latency | затримка | задержка |
| access point | точка доступу | точка доступа |

The site alone is in Spanish, French and German too:

| English | Français | Deutsch |
| --- | --- | --- |
| track | piste | Spur |
| step | pas | Step, Steps |
| pattern | pattern (le) | Pattern (das) |
| song | morceau (the page: `SONG`) | Song |
| chain | chaîne | Kette |
| cut, loop, tape stop | découpe, boucle, arrêt de bande | Schnitt, Loop, Bandstopp |
| engine | moteur | Engine (die) |
| oscillator | oscillateur | Oszillator |
| knob | potard | Regler |
| button, key | bouton, touche | Knopf, Taste |
| page, tab | page, onglet | Seite, Tab |
| tap, hold | appuie sur, maintiens | drück, halte |
| turn right | tourne à droite | dreh nach rechts |
| parameter lock, to lock | verrou (parameter lock at first use), verrouiller | Lock (Parameter-Lock at first use), locken |
| filter cutoff | fréquence de coupure | Cutoff |
| resonance | résonance | Resonanz |
| envelope | enveloppe | Hüllkurve |
| operator, carrier, modulator | opérateur, porteuse, modulateur | Operator, Träger, Modulator |
| drive, saturation | drive, saturation | Drive, Sättigung |
| compressor | compresseur | Kompressor |
| reverb, echo | réverbe, écho | Hall, Echo |
| mix, mixer | mix, mixeur | Mix, Mixer |
| mute, solo | mute, solo | Mute, Solo |
| swing | swing | Swing |
| velocity | vélocité | Velocity (Anschlagstärke at first use) |
| drum track, drums | piste de batterie, batterie | Drum-Spur, Drums |
| kick, snare, hi-hat | kick, caisse claire, charleston | Kick, Snare, Hi-Hat |
| bass, lead, pad | basse, lead, nappe | Bass, Lead, Pad |
| bar, beat | mesure, temps | Takt, Schlag |
| pitch | hauteur | Tonhöhe |
| volume, level | volume, niveau | Lautstärke, Pegel |
| preset, factory sounds | preset, sons d'usine | Preset, Werksounds |
| firmware | firmware (le) | Firmware (die) |
| installer | installateur | Installer |
| settings | réglages | Einstellungen |
| headroom | réserve de niveau | Headroom |
| loudness | volume perçu | Lautheit |
| latency | latence | Latenz |
| access point | point d'accès | Access Point |
| terricon, mine, headframe | terril, mine, chevalement | Halde, Zeche, Förderturm |
| crash report | rapport de plantage | Absturzbericht |

French: « » with a hard space (U+00A0) inside, the same space before ; : ? ! and between a number and %; the straight apostrophe (l'écran).
German: „ “, compounds with a hyphen where one part is a word of the instrument (FM-1-Display, Drum-Spur), a hard space between a number and %. Notes by their German names: H where the FM-1's
screen says `B`, B for its `A#`, Cis, Es, Fis, As; a key is h-Moll, C-Dur.

Units: ms, s, Hz, kHz, dB, BPM, % the same in every language; a decimal comma in Ukrainian, Russian, Spanish, French and German text
(2,7 kHz), a point on the FM-1's screen and in English.
