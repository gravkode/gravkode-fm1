# Terykons 1.6.0 — Ableton Link

The FM-1 plays in time with Ableton Live, with music apps on a phone and with other FM-1s: one tempo, one beat, and start and stop together. GLO has a new page for it, **LINK**.

![LINK: ON, ALONE; USB CABLE, CONNECTED and the FM-1's address](img/screen-link.png)

## LINK

GLO five times. It is off until you turn it on, and off again only when you turn it off.

| Knob | | |
| --- | --- | --- |
| K1 | LINK | OFF, ON |
| K2 | OVER | USB CABLE, WI-FI (your router's), OWN WI-FI (the FM-1's own network) |

- **USB CABLE:** the computer sees a network adapter beside the FM-1's sound and MIDI. On a Mac there is nothing to install. The first link takes 10 to 20 seconds. In Live: Link on, and Start Stop Sync on in its Preferences.
- **WI-FI:** give the FM-1 your network once, on the site's new [Wi-Fi page](https://gravkode.github.io/gravkode-fm1/wifi/) (Chrome or Edge, over USB). It joins by itself from then on. 2.4 GHz networks only.
- **OWN WI-FI:** no router needed. The FM-1 makes a network; its name and password are on the page.
- **Tempo:** whoever turns it turns it for all.
- **PLAY** starts at once when the FM-1 is alone, and at the next bar when others are there (PLAY AT THE BAR); PLAY again before the bar calls it off. STOP stops everyone.
- If the network goes, the FM-1 plays on at the tempo it had and joins again when the network is back.

## Changed

- GLO has eight pages: LINK is between BT and SCREEN.
- While LINK leads, MIDI clock coming in is not followed; MIDI clock going out keeps time with the session.
- **The firmware as a whole is under GPL-3.0-only** from this version, because its Link follows the source of Ableton's own library. Terykons' own files stay under MPL-2.0.

## Compatibility

Patterns, songs, presets and settings load as before. Going back to 1.5.0 is safe: it doesn't know the LINK setting and leaves it where it is, and back on 1.6 it is there. With LINK off everything sounds as in 1.5.0.

## Verification

Stable build **90B6E9E8** passed the build's checks with 8,128 bytes of free SRAM including the 6,144-byte reserve; the image is 567,828 bytes of the 597,948 the app has. The simulator passed 81 scripts, again under the address and undefined-behaviour sanitizers, the Link and Wi-Fi tests, the companion's file test, and 1,228 single/dual-core comparisons. Random runs of tempo changes, starts, stops and lost networks kept the bar within half a millisecond of the session. All five demos sound bit for bit as in 1.5.0 with LINK off.

On an FM-1 connected to a Mac by the cable, with a Link peer running there: tempo, start and stop went both ways, and MIDI clock and notes stayed together at 90, 125.5 and 134 BPM. The five demos played with no dropouts with LINK off, over the cable and on the FM-1's own network.

Not tested yet: Ableton Live itself, joining a router's Wi-Fi, a phone on the FM-1's own network, and the cable on Windows and Linux.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [Guide](https://gravkode.github.io/gravkode-fm1/manual/#link-glo-again) · [Посібник](https://gravkode.github.io/gravkode-fm1/manual/uk/#link-glo-ще-раз)
