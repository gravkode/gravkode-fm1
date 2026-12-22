# Bluetooth MIDI {#bluetooth}

The phone is on the sofa, the FM-1 on the table, and there is no wire between them. Bluetooth MIDI carries what the cable carries: notes, CC, pressure, program changes, tempo. It carries no sound, so Bluetooth headphones will not work with the FM-1.

![What goes through the air, and how an incoming tempo is evened out](diagram:38-bluetooth-midi)

## Switching it on {#bluetooth-on}

![On, waiting for a computer or a phone](screen:bt-waiting)

::: steps On the FM-1
1. Tap [[GLO]] until `BT` is lit at the top. Or hold [[GLO]] and turn [[SELECT]] to the tab you want.
2. [[K1]] right: the screen says `BLUETOOTH ON`, with `WAITING` under it.
3. Remember the `NAME`: the word `TERYKONS` and four characters, different on each FM-1.
:::

A new FM-1 has Bluetooth off. Once on, it stays on after a restart: the FM-1 keeps the setting by itself when the sequencer has been still for a few seconds, or at once when you tap [[SAVE]].

## Connecting a Mac {#bluetooth-mac}

1. Open Audio MIDI Setup, one of the standard macOS utilities.
2. In the Window menu choose MIDI Studio.
3. Click the Bluetooth button in the window's toolbar.
4. Find Terykons with your four characters and click Connect.

From now on it is an ordinary MIDI port in every program, until you disconnect it or switch the FM-1 off.

## Connecting an iPhone or iPad {#bluetooth-phone}

![Connected: a note from the phone came in through BLE](screen:bt-connected)

Look for the FM-1 inside the music app, in its own list of Bluetooth MIDI devices. It will not be among the ordinary devices in the system's Bluetooth settings, and that is normal. In GarageBand the list is under Settings, Advanced, Bluetooth MIDI Devices.

The screen says `BLUETOOTH CONNECTED`, and every message from the phone shows at the bottom marked `BLE`.

## The limits {#bluetooth-limits}

::: limits What to expect
- One computer or phone at a time. Whoever connected first has the FM-1.
- There is no pairing code. macOS and iOS do not need one. Devices that insist on pairing do not connect: some Windows and Android ones do.
- The FM-1 waits to be connected to. It does not go looking for a Bluetooth keyboard or controller.
- Windows and Android have not been tested with this firmware.
:::

Notes fly in small bursts a few milliseconds apart. Playing by hand you will not notice; for dense drum rolls the cable is tighter.

Tempo is more interesting. The radio brings the clock's ticks in clumps, and the FM-1 lays them out evenly again. To do that it holds them back, by 120 ms at most. The tempo comes out much steadier than it arrived, but late, and single hits still wander by about 10 ms (2 ms over the cable). To play hit for hit with a DAW, use the cable or [Link](#link).

## When it does not connect {#bluetooth-trouble}

| What you see | What to do |
| --- | --- |
| The FM-1 is not in the list | The `BT` page must say `ON` and `WAITING`. Look in the list of Bluetooth MIDI devices, not among the headphones |
| `CONNECTED`, but your app is silent | Another device has the FM-1. Switch Bluetooth MIDI off there, or turn [[K1]] left and right again |
| `FAILED` | [[K1]] left, then right. If that does not help, switch the FM-1 off and on |
| A note hangs after the link broke | The FM-1 lets go of the notes, pedal and bend of whoever vanished. If it still sounds, it is the effect's tail |

## Cable, Bluetooth or Link {#bluetooth-or}

| You need | USB cable | Bluetooth MIDI | Link over Wi-Fi |
| --- | --- | --- | --- |
| Sound | 10 channels out, 2 back | none | none |
| Notes, CC | yes | yes | none |
| Tempo | one leads, exact | one leads, up to 120 ms late | shared, nobody leads |
| Who is there | one computer | one computer or phone | several devices |
| Good for | recording, tight playing | sketches, an on-screen keyboard | playing together |

They mix well: the cable records the sound, a phone plays notes over Bluetooth, and Link holds the tempo.

::: example The phone plays, the FM-1 keeps the drums
1. Put a rhythm on [[D1]]–[[D4]] and tap [[PLAY]].
2. Select [[S1]]. On the `MIDI` page leave `IN` at `SELECTED`.
3. Connect the phone and play its on-screen keyboard: you hear [[S1]] from the FM-1 itself.
4. Turn [[SELECT]] to [[S2]]. Now the phone plays that one.
:::
