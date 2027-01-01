NEW: Play the entire campaign in co-op (requires a good computer).

# Mercenaries 2: World in Flames (PlayStation 3), native PC port

An unofficial Windows build of the PlayStation 3 game (North America, BLUS30056), made by static recompilation with the
[PS3 porting toolkit](https://github.com/jeremybris/ps3-porting-playbook). The game's own PowerPC and SPU code is
translated to C++ and built as 64-bit code; the console's system functions are written anew and the picture is drawn with
Vulkan. No emulator runs. **No game files are included: you need your own copy.**

**This is an early version. Only the menus and the first part of the first mission, up to the gate, were tested.** What comes after
that may have faults or stop.

## State

Seen working in that part: sound, films, saving and loading, 30 and 60 frames a second at the game's right speed, HDR, and a
settings page inside the game's own Options. 120 frames a second can be chosen too; its speed was measured only on the water
at the start.

Added by this port:

- **Split-screen in the campaign.** Press START on a second controller while you play, and player 2 joins in the other half
  of the window. Player 2 leaves by holding SELECT and START.
- **Online co-op between two PCs with this port**, with quick match, custom match, the friends lobby and invitations. No
  server is needed.
- **Vibration** when a gun uses up bullets, and whenever your health or your vehicle's health goes down.
- HDR with paper white and peak brightness, and R1/R2 and L1/L2 can be swapped.

Not tested: everything after the gate of the first mission, long play, aircraft and tanks, 120 frames on foot and in fights, two real PCs over the internet (online play was
tested with two copies on one PC), a real HDR display, vibration with a real controller, a graphics card other than an Intel
Arc B390, and downloadable content. The picture stays 16:9.

**Play with a controller.** The keyboard has no layout made for this game yet, and the mouse does nothing useful.

## Play

You need Windows 10 or 11, a processor with AVX2, a graphics card with Vulkan 1.3, about 16 GB of free space, and:

- your own copy of **Mercenaries 2: World in Flames, BLUS30056**, decrypted: a disc image (.iso), or a folder with `PS3_GAME` in it
- [RPCS3](https://rpcs3.net) with the PS3 system software. It is used once, to decrypt the game's program. Choose the `rpcs3.exe` you have (with the system software installed in it you do not need `PS3UPDAT.PUP`), or let the setup download both with "Get what is missing", from RPCS3's makers and from Sony

Then:

1. Download the zip from [Releases](https://github.com/jeremybris/Mercenaries2-PS3-Recompiled/releases) and unpack it into a
   new folder.
2. Start `Mercenaries 2.exe`. It looks for your copy and RPCS3, and shows what is missing.
3. Press the button. The game's code is translated and built on your PC. This happens once and can be stopped and
   continued.

Your copy of the game is only read. Saved games lie in `Saved Games\Mercenaries 2` of your Windows user, those of
player 2 in split-screen in `recompdata\user\player2` inside the game's folder.

### Settings

In the game: **Options, Recomp**, in the main menu and the pause menu. Changes work at once.
`Mercenaries 2 Configuration.exe` has the picture, sound and controller settings outside the game.

The game starts in borderless fullscreen. Alt+Enter or F11 switches to a window.
To quit: **QUIT** in the main menu, or Alt+F4.

### Two players on one PC

In a level, press START on a second controller. It takes about half a minute until player 2 is in. The row **Split-Screen**
chooses side by side, top and bottom, or off. Two copies of the game run then, so the PC has twice the work, at 60 frames a second
at most.

### Two players on two PCs

Both need the same version of this port. Set **Online Play** to On in Options, Recomp, go back to the main menu and wait until the
game says that it is connected. One player starts or continues a campaign, the other chooses JOIN GAME. In a local network the PCs
find each other. Over the internet, the one who joins copies the host's address and chooses it in the row **Friend**, and the
host lets UDP port 27856 through the router. If that port is in use, the next free one up to 27859 is taken, and the row
**Online Play** in the main menu shows it.

Windows may ask whether the game may use the network: allow it for private networks on both PCs. The question can hide behind the
game (Alt+Tab).

**While Online Play is on, anybody with this port who can reach your PC can join your campaign without asking you**, also when
the game's own privacy setting says Friends. Over the internet, set PRIVACY in the pause menu to Invitation Only, invite the other player, and close
the port in the router afterwards. What the two PCs say to each other is not encrypted. Online play is off at first.

### If something goes wrong

- **The title says "Press START button" and no button helps**, but a film starts after about a minute and a button ends it: a
  file is missing in your copy of the disc. Use 0.1.4 or newer: it goes on without most files.
- **The setup says that the copy is not complete, but the game can be played**: you can go on. It names the files. What is in
  them is missing in the game, for example the music or the voices. For the whole game, copy your disc again.
- **The game stops at every start, after it was closed during its very first start**: use 0.1.6 or newer. It deletes the
  half-finished copy of its files and makes it again. Your saves stay.
- **You fall through the ground**: use 0.1.5 or newer. It waits longer for ground that is still being loaded, and puts you back if you
  fall below the world. If it happens all the same, send a report: the log now says what was missing.
- **To report a fault**, play until it happens and close the game. Then click the address bar of the game's folder, type `cmd`,
  press Enter, and type `"Mercenaries 2.exe" --report`. It saves a file with logs and settings, without your name and
  folders. Nothing is sent: attach the file to an [issue](https://github.com/jeremybris/Mercenaries2-PS3-Recompiled/issues).

### With RecompLauncher

The release carries a [recomplauncher.json](recomplauncher.json) for [RecompLauncher](https://recomplauncher.com). It has not been
tried in RecompLauncher itself yet.

## Build it from source

See [docs/BUILDING.md](docs/BUILDING.md). What the port does and what is known about the game: [docs/STATE.md](docs/STATE.md).

The game's code, the translated code and everything else made from the game never go into this repository or a release.

## Licence

GPL-3.0, with one additional permission for DLSS, XeSS and FSR, as the toolkit it is built with
([LICENSE](LICENSE), [LICENSE-ADDITIONAL-PERMISSION.txt](LICENSE-ADDITIONAL-PERMISSION.txt)). Toolkit: Copyright (C) 2026
Simon3Sarkis and contributors. The lettering `launcher/look/title.ttf` is a modified version of Anton, SIL Open Font
License 1.1 ([its text](launcher/look/title_licence.txt)). The rules quoted in `STANDARD.txt` are shortened from the
toolkit's `PLAYER_STANDARD.md`, Copyright (C) 2026 Simon3Sarkis, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

The meaning of the game's online messages was partly learned from
[loganw234/Mercenaries2](https://github.com/loganw234/Mercenaries2) (MIT), which brings back online play for the PC version. None of
its code is used here.

This project has nothing to do with the makers of the game or with Sony and is not approved by them. "Mercenaries 2: World in
Flames" and "PlayStation" belong to their owners. Most of the code was written by an AI (Claude).
