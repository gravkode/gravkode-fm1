# Installing the firmware {#install}

Terykons installs straight from the browser: the page writes the firmware to the FM-1 over the cable. There is nothing to download to the computer. It takes a few minutes, and there is one real rule: while it writes, the cable stays in.

![The way in, and the ways out](diagram:ch-install)

## What to have ready {#install-before}

- The FM-1 and a USB cable that carries data. A charge-only cable will not do, and it is the most common reason an FM-1 is not found.
- A computer with Chrome or Edge. Other browsers do not give a page access to MIDI with SysEx, and that is how the page talks to the FM-1.
- A direct connection, without a hub if you have the choice.
- Programs that hold MIDI closed: the DAW, sound editors, tabs of other installers.

Want to try it first? The site has an emulator: the same Terykons code as on the FM-1, in a browser window.

## A backup first {#install-backup}

Installing may erase what is stored. Make a backup even if you think there is nothing to lose.

**Terykons is on the FM-1 already.** Stop playback, press [[SAVE]] and open the Companion page on the site. Click "Connect", allow MIDI, then "Back up all". The browser downloads one archive with the patterns, the song, your sounds and the settings. Nothing changes on the FM-1. Close the Companion tab, or it will go on holding MIDI.

**The stock firmware or another one is on it.** Terykons does not read other firmwares' projects, samples or sounds, and it writes its own to the same memory. Save what matters with that firmware's own tools. If it has none, count it as gone.

## Installing, step by step {#install-steps}

::: steps From the browser
1. Connect the FM-1 to the computer and switch it on. Another firmware on it? Leave it running: there is no need for update mode.
2. Open the installer's page in Chrome or Edge: `gravkode.github.io/gravkode-fm1/install/`.
3. The version number is in the heading. Wait until "The file is checked and ready to install" appears under the button.
4. Click **"Install"**. The window "Before installing" opens.
5. No backup yet? Click "Make a backup". Have one, or nothing to keep? Click **"Install"** in that window.
6. The browser asks once for access to MIDI. Allow it.
7. Watch the page. It goes through "Verifying", "Switching to update mode", "Writing" with a percentage, "Restarting", and says **"Done"**.
8. The FM-1 restarts by itself: the splash with the terricons, then HOME.
:::

While it is being written the FM-1's screen says `UPDATING` and a bar grows. The screen may also stay dark, and that is normal. Go by the page: until it says "Done", do not pull the cable, switch off the FM-1 or close the tab.

After an install the page tells the author the version number and nothing else.

::: note The m-bootloader line
Further down the page is an optional line, "Add m-bootloader". It is an open bootloader by Julius Vitkauskas (MIT): [[PLAY]] held at power-on opens a recovery menu, [[REC]] the update mode. It replaces M-VAVE's bootloader and stays through updates. Terykons works without it. If you do not know why you would want it, leave it closed.
:::

## Updating Terykons {#install-update}

The same again: backup, page, "Install". Your patterns, song, sounds and settings stay where they are, and the new version reads them. The backup is for the day the cable falls out.

An update does not touch the demos in your patterns. The new ones wait on the `DEMOS` page of [[GLO]]. There [[K3]] `UPDATE` replaces old demos, but only those you have not changed and that no song or chain plays. [[K1]] `LOAD` puts the missing ones into empty patterns, and [[K2]] `PICK` picks a whole song instead of the demos.

**Back to an older version** works the same way, and only with a backup. An older version cannot always read a newer one's settings: 1.0 does not read those saved by 1.1 and later, and starts from the defaults.

## If something goes wrong {#install-trouble}

Do not hurry to switch the FM-1 off. The writing is made so that it can be resumed: until it is finished, the FM-1 waits in update mode.

| The page says | What to do |
| --- | --- |
| "This browser cannot do it" | Open the page in Chrome or Edge on a computer |
| "MIDI (SysEx) access was not allowed" | Allow MIDI in the site's settings, the icon next to the address. Click "Install" again |
| "FM-1 not found" | Another cable, straight into the computer. Close the DAW and other tabs with MIDI. A list of ports appears under the button: if your FM-1 is there under another name, click "Try" next to it |
| "The connected device is not an FM-1" | Unplug other instruments and try again |
| "Stopped" or "The USB connection was lost" | Unplug the cable and plug it in again. Click "Install" again |
| "The FM-1 in update mode was not found" | The same: cable, then "Install". The FM-1 is waiting |
| "The FM-1 did not come back" | Switch it off and on |
| "The FM-1 is waiting in the update mode of M-VAVE's own firmware" | Nothing was written. Finish that update with M-VAVE's program, or go back to the stock firmware first |

No luck? Go on from the easiest to the rarest.

**The screen says `TERYKONS SAFE MODE`.** The firmware failed to start twice in a row and went into safe mode. There is no sound in it, but USB works. Install Terykons or the stock firmware from the page as usual. [[PLAY]] tries to start it once more.

**The FM-1 works but no cable and no computer makes the page see it, or it does not start at all.** The FM-1's processor has an update mode of its own that does not depend on the firmware. Terykons enters it if you hold [[REC]] while switching on: the screen says `UPDATE MODE`. The browser's installer cannot see the FM-1 there. What can is a rescue script for a Mac or Linux; the installer's page links to it under "Did it not work?". It first reads and saves the whole memory, then writes the stock firmware. After that Terykons installs from the browser as always.

**Nothing helped.** Under the error on the install page is a link, "Report the problem". It opens a form with the install log already attached. Any other bug, or an idea, goes the same way: `gravkode.github.io/gravkode-fm1/en/feedback/`. Leave an e-mail or your Instagram name if you want an answer.

::: warning What not to do
Do not pull the cable "to check". Do not run two installers at once. Do not write `.fwsc` files of unknown origin to the FM-1. The firmware is open and free and comes without a warranty: you install it at your own risk.
:::

## Back to the stock firmware {#install-stock}

M-VAVE's firmware goes back over the same cable. Make a backup of Terykons first, in case you want to return.

::: steps Back to M-VAVE
1. On the installer's page open "Back to the stock firmware".
2. Download `FM-1.fwsc` from the link. It leads to M-VAVE's server.
3. Choose the downloaded file. The page tells you that it is M-VAVE's firmware and whether its checksum matches. A file that only pretends to be it is refused.
4. Click "Install the stock firmware" and wait for "Done. The FM-1 has restarted with its original firmware."
:::

The other way is M-VAVE's own program, `M-UPGRADE`, from their downloads page. Version 3.11 finds the current Terykons. It does not see older releases of Terykons; use the button on the page for those.

## After a crash {#install-crash}

The FM-1 froze or restarted in the middle of playing? Do not switch it off. Connect the cable, open "Did it not work?" on the installer's page and click "Read the crash report". The report survives a restart but not a switch-off. Click "Send it to the author": a form opens with the report attached. Add what you were doing before it happened.

{{qr install/ The installer's page}}
