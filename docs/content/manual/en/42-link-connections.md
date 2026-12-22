# Link: three roads {#link-connections}

Link needs a network in which everyone can see each other. The FM-1 knows three ways to have one. Choose by who is playing:

| Who is playing | What to choose under `OVER` |
| --- | --- |
| The FM-1 and one computer | `USB CABLE`: nothing to set up, the most reliable |
| The FM-1, a computer, a phone, friends at home | `WI-FI`: everyone through your router |
| A rehearsal, a stage, a park with no router | `OWN WI-FI`: the FM-1 makes the network |

## USB CABLE {#link-usb}

![Link over the cable: the same wire carries sound and MIDI](diagram:39-link-usb)

![The computer gave an address: time to switch Link on in the program](screen:link-cable)

With Link on, the computer sees a network adapter beside the sound card. That network is one wire with two members, so there are no passwords. A Mac asks you to install nothing.

The first time, the computer thinks for 10–20 seconds about an address. While it thinks the screen says `WAITING FOR THE COMPUTER`, then `CONNECTED` and the address. The computer's own Internet connection works as before.

Over the cable the FM-1 reaches only this computer. A second FM-1 will not get into the session that way; that is what Wi-Fi is for.

## WI-FI: through your router {#link-router}

![Everyone on one network, nobody in charge](diagram:40-link-router)

![No network yet: the screen says where to go](screen:link-wifi-none)

The FM-1 has no letters to type a password with, so it gets the network from a computer. Once.

::: steps Give the FM-1 a network
1. Connect the FM-1 to the computer by cable. Close the programs that hold its MIDI port.
2. Open the Wi-Fi page of the Terykons site in Chrome or Edge.
3. Click "Connect to the FM-1" and allow the browser to use MIDI.
4. In "Networks nearby" pick yours, NETWORK. Type the password, PASSWORD, and click "Join".
5. Wait for "Connected to NETWORK". Link over Wi-Fi switches itself on. You can unplug the cable.
:::

{{qr wifi/ The Wi-Fi page}}

From then on the FM-1 joins by itself whenever it hears the network. It remembers up to four: home, studio, friends. It stores a key worked out from the password, and what you type never reaches a server.

- **2.4 GHz only.** The FM-1 does not hear a 5 GHz network.
- **To remove a network**: the same page, "Remembered networks", "Forget".
- **Hotels and cafés** with a password on a web page will not do.

## OWN WI-FI: a network from the FM-1 {#link-own}

![The FM-1 as its own router](diagram:41-link-own-wifi)

![Name and password on the LINK page (painted over here)](screen:link-own)

::: steps Without a router
1. [[GLO]], the `LINK` page, [[K2]] all the way right: `OWN WI-FI`. [[K1]] right: `LINK ON`.
2. Read `NAME` and `PASSWORD` on the screen. The name begins with `FM1-`; the FM-1 made the password up itself.
3. On the phone or computer, open the list of Wi-Fi networks and join this one.
4. Switch Link on in the app. The FM-1 shows `1 PEER`.
:::

Name and password stay the same after a power-off, so next time the phone joins by itself. There is room for four devices.

::: limits Keep in mind
- This network has no Internet. The phone may ask whether to stay on it: stay.
- While the computer is on the FM-1's network, it is not on your home Wi-Fi.
- The further the phone from the FM-1, the worse they hear each other. On stage, keep them close.
:::

## Several FM-1s {#link-several}

![Two ways: through a router and without one](diagram:42-several-fm1)

**With a router.** Give each FM-1 the same network once, through the site; then `WI-FI` and `LINK ON` on all of them.

**Without a router.** One becomes the access point: `OWN WI-FI`. Give the others its `NAME` and `PASSWORD` through the site's Wi-Fi page, like any other network, and set them to `WI-FI`. The host passes the messages on between all of them, so everyone sees everyone.

Each FM-1 stays itself, with its own patterns and songs. Only the bar, the tempo and the [[PLAY]] button are shared.

## Ableton Live {#link-live}

1. Open Settings, the Link tab (Link, Tempo, MIDI in Live 11 and older).
2. Switch on Show Link Toggle and Start Stop Sync.
3. At the top left, in the Control Bar, click Link. The number of neighbours appears beside it.
4. If the computer asks whether Live may use the network, allow it.

Now [[PLAY]] on the FM-1 starts Live, and the space bar in Live starts the FM-1. When exactly Live itself comes in is up to its Global Quantization.

## Other programs {#link-apps}

The first time, an iPhone asks whether the app may find devices on the local network. Without that the app sees nobody.

| Program | Where to switch it on |
| --- | --- |
| Logic Pro | Control-click the Sync button in the control bar, Ableton Link |
| Bitwig Studio | Dashboard, Settings, Synchronization: Ableton Link, then the Link button by the transport |
| Ableton Note on an iPhone | App Settings, Link & MIDI, Link. For a shared start, Sync Start/Stop |
| Other apps | Look for Ableton Link in the sync settings |

## When it does not work {#link-trouble}

| What you see | What to do |
| --- | --- |
| `CONNECTING` for over 20 s on the cable | It must be a data cable, not a charging one. Unplug it and plug it in again |
| `CONNECTING`, `LOOKING FOR NETWORK` | The router is far away, switched off, or gives only 5 GHz |
| A red line in place of the address | The reason in words: the password, no answer, not found. Give the network again from the site |
| `ALONE` though Link is on in the program | Are they on the same network? Guest networks often keep devices from seeing each other |
| `ALONE` with Live on the computer | The firewall must let Live through. Link uses UDP port 20808 |
| The tempo is shared, the start is not | Start Stop Sync is off in the program |
| A neighbour comes and goes | A weak signal: move closer to the router, or use the cable |

There is one honest indicator here: the number of peers. Until it changes, look for the trouble in the network and leave the music alone.
