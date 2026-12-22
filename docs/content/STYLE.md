# How the documentation is written

For everybody who writes a chapter, a lesson, a card or a page of the site. The format of a chapter is in
[DOCUMENTATION_PIPELINE.md](../DOCUMENTATION_PIPELINE.md); a finished engine card, VA VCF in `words/engines.json`, shows the tone.

## The voice

A good musician who knows this box explains it to a friend at the table. Calm, exact, warm, now and then dry humour.

- Speak to one person: *ти* in Ukrainian, *ты* in Russian, *you* in English, *tú* in Spanish.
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
| scene, morph | сцена, морф | сцена, морф |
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

Units: ms, s, Hz, kHz, dB, BPM, % the same in every language; a decimal comma in Ukrainian, Russian and Spanish text (2,7 kHz),
a point on the FM-1's screen and in English.
