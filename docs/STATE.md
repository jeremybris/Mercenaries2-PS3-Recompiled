# What the port does, and what is known about the game

Version 0.1.8. Addresses are those of the North American disc (BLUS30056, version 1.00). What was tried was tried in short runs on one PC with an Intel Arc B390.

## What the game is made of
- 39,676 PowerPC functions and 42 SPU programs, all translated, nothing unsupported. 30 of the SPU programs are raw images without a header, started by the game's own job system: [SPU_JOBS.md](SPU_JOBS.md), `images.txt`.
- Of the console's libraries only libsre is translated; the rest is the toolkit's.
- The menus are Scaleform films. "Recomp" is added to them in memory (`src/gamemenu.cpp`, scripts in `src/film`); nothing on the disc is changed.
- The functions of the game that the port takes over stand in `hooks.txt`, each with its reason. After a change there the game has to be translated again (`tools/build.sh` does it).

## Seen working
- The first mission from the boat to the gate, played by a script; saves; the menus.
- 60 frames a second on the water, 40 to 58 on land.
- **120 frames a second** at the right speed (`src/framerate.cpp`): the game's clock rounds each picture up to whole display signals and takes 60 of them a second for granted, so it is told the true rate. About 15 places that count pictures instead of time are cured. Measured on the water only; on foot, in cars and in fights 120 was not checked.
- **Pacing:** the game waits for whole display signals, so a picture that was a little late waited for the next one. It gets four short signals for each picture now.
- **HDR** (`gpu::scene_tone` of the toolkit): the scene is a picture with floats; its last draw is made a second time without cutting off at white. Measured with a pretended display.
- **Split-screen** (`src/splitscreen.cpp`, `src/shape.cpp`): two copies of the program, joined by the game's own co-op; for the player one window. Player 2's saves lie in a folder of their own, `user/player2`. While two play, 60 frames a second is the most.
- **Online co-op** (`src/ea_service.cpp`, `src/online.cpp`): the program itself answers what EA's servers used to answer, and the copies talk straight to each other over UDP 27856. No server is contacted. Quick match, custom match, friends lobby and invitations were seen between two copies on one PC. Everybody who finds the host may come in, also when the game says "Friends", unless it is set to invitation only. A host name can be written into `user/online.ini`; it is looked up through the PC's name server.
- **Vibration** (`src/shakes.cpp`): behind the three functions with which the signs on the screen watch bullets, health and the vehicle's health.

## Known and not cured
- The keyboard has no layout for this game: the names under `[keys]` and `[buttons]` in `user/settings.ini` are the toolkit's, made for another game.
- Internal resolutions below 100 % would change nothing, so they are not offered.
- Above 60 frames a second homing missiles turn up to 8 % too slowly, and some bursts of effects start closer together.
- On a graphics card without `VK_EXT_graphics_pipeline_library` the picture can stop for a moment the first time a new place is seen. `states.inc` holds what was learned so far.
- Guns whose number of bullets never goes down do not vibrate.
- The game's hints keep the names of the buttons when R1/R2 and L1/L2 are swapped.
- What two copies say to each other is not encrypted.

## Not tried
Everything after the gate of the first mission, 120 frames a second on foot, in cars and in fights, long play, aircraft and tanks, two real PCs, a real HDR display, vibration in a real controller, updates and downloadable content, graphics cards of other makers.

## Shaders are read ahead (0.1.1)

- In 0.1.0 a picture stood still for up to two seconds when shaders were met for the first time: they were built while it waited.
- The game keeps all its shaders in `USRDIR/SHADERS.BIN`: 1040 fragment and 62 vertex programs in a form of its own, described in `src/shader_file.cpp`. The port reads the file (`gpu::own_programs`, toolkit), and the setup prepares every one, so a scene nobody has seen is put together at once.
- Measured with the same recorded input, hidden, one to one and a quarter minutes, as if no scene were known: before, 247 pipelines made while pictures waited, 20.8 seconds in all; after, none, 0.18 seconds in all, the longest wait 48 ms.
- The setup step takes 30 to 58 seconds once. A graphics card without `VK_EXT_graphics_pipeline_library` still waits at first sight.
- Test: `python tests/shader_file.py`.

## The setup and RPCS3 (0.1.2)

- Under a missing RPCS3 stands a line to choose the `rpcs3.exe` that is on the PC already. With the system software installed in it, `PS3UPDAT.PUP` is not asked for.
- "Get what is missing" downloads RPCS3 from its makers and the system software from Sony. Tried for real: both files came whole, and the installation made from them has the same decrypted files as one made with an RPCS3 that was there.
- The downloads stay in the folder `Downloaded`, unless the game is installed in the same folder.

## A title that no button gets past (0.1.3, 0.1.4)

- The game looks for 14 files before its menu (411B20, 412878). With one missing, 35FBC0 never answers the title, and nothing is said about it. A player's copy had no `AUDIOS/VO_STREAM.ENGLISH.PWS`.
- 0.1.3 refused a copy without one of them. Since 0.1.4 (`game.txt`, [disc]) the game gets something in place of 11 of them, and the setup only says so: `borrowed` is another file of the disc (`VO_STREAM.RUSSIAN.PWS` is the English one byte for byte; `FRENCH.WAD` and others for `ENGLISH.WAD`), `blank` is a file of the right length full of zeros (icons, music, voices). Nothing is written to the player's copy.
- Still refused (`needed`): a copy without `VZ.WAD`, `SHELL.WAD` or `LOADING.WAD`, the game itself (with zeros it crashes), or without `SHADERS.BIN`, which is not one of the 14: without it the game ends at once.
- An empty file in place of a missing one is not right: "Installing Game Data" then never ends. Silent MP3 in place of the music is not right either: the way into the first mission never ends.
- Zeros cannot be decoded, and the sound library says so for each piece (6475C0, what = 5). If the game has just closed that voice, the message has no owner, and the game crashed: seen once in about seven short runs. `own_sound_tells` (`src/game.cpp`) leaves it out. After that six runs of six went well, and the message came in one of them.
- After a change from an incomplete copy to a whole one (or back) the game would call its installed data broken and end. The port deletes the installed files then, and the game installs them again. Saved games are not touched.
- `EA.BIK` and `PANDEMIC.BIK` (the two logos) are not among the 14. Without them the game goes straight to the title, and a button works there. With no film at all (the whole folder `MOVIES` missing) a short run reached the first mission too.
- Some programs that make a disc image write `VO_STREAM_ENGLISH.PWS` into its first list of names. The setup now takes the right name from the second list.
- Shown by `tools/pad_discs.sh`, which needs folders with parts of the disc left out.
- The log names the first button of each controller.
- Another sign of it: after about a minute the demonstration film starts, a button ends it, and START does nothing again. With the whole disc the same presses reach the main menu.

## Controllers (0.1.3)

- The toolkit's input layer reads them with SDL 3. New: if SDL does not start, or sees no controller for two seconds although Windows' XInput has one, XInput serves until SDL sees one. The log says which way is used. Tested with made-up controllers only.
- The toolkit's motion values changed too: all four directions, and sideways tilt the right way round. This port was not tried with them.

## Falling through the world (0.1.5)

- **Report (v0.1.3, 120 pictures a second, a handheld PC):** the player fell through the world. The log shows no cause, only that there was little to draw for about a minute.
- **Found in the game:** what comes near the player is woken in a queue, one turn in each picture (3D3B28). The first one that is not ready is given up after 32 turns if nothing is being read, else after 2048 (count 1A42BF8, limit 0x800), and nobody asks for it again while the player stays near. At 120 pictures a second that is 0.27 s and 17 s, on the console 1.07 s and 68 s. Pieces of ground are in this queue; one that is missing has no collision. The coarse ground has none either.
- **And there is no net:** the game's own height of -2048 is only for things, and a fall hurts only who lands.
- **Done (`src/ground.cpp`):** turns count every 1/30 s; what was given up is asked for again after 1, 2, 4 ... 32 s; whoever is below loaded ground for a second with nothing solid under them is put back (on foot and in a vehicle; with two players nobody's vehicle). Where no ground is loaded nobody is moved, it may be the open sea. The log tells each of these steps.
- **Shown in short hidden runs:** with slowed reading (`TMX_SLOW_READ=40@45`) and a flight over the map (`TMX_FLY=250`) the player falls through missing ground and, as the game does it (`TMX_COUNT_PICTURES=1 TMX_NO_NET=1`), falls on below it; now they are put back. With everything given up (`TMX_GIVE_UP=2`) the ground stays away for good in the game's own way. 30, 60 and 120 pictures a second and two joined copies: no false rescue.
- **Not shown:** that this was the reporter's cause. Not tried: films, parachutes, caves, long play.
- **Falling through the villa's terrace (1 January 2027, evening; a player's log, 1080p, 120 pictures a second):** after CONTINUE, out by the door behind the player. Another cause than above: the loading screen ended too early.
  - *Found:* the state behind a loading screen (`PgWaitForStreamingGameState`, 3680A8) looks whether anything is still read or waits after ten pictures (count at +8). The game's script moves the player only 0.1 s after that state began (`TimerRelative`), and the reading begins then. Ten pictures are 0.33 s at 30, but 0.083 s at 120: if nothing else was being read, "all is loaded" came before anything had been asked for.
  - *Shown:* measured, the first reads come at 0.10 to 0.11 s. With `TMX_SHORT_WAIT=2` (the game's way, with quick pictures) the player falls at the same place as in the log (2560.3 -13.7 -926.3) and swims below the terrace. In the game's way without that help four hidden runs went well only because their first pictures were slow.
  - *Done (`own_streaming` in `src/ground.cpp`, hook 3680A8):* these pictures count only every 1/30 s, and once the player was moved the wait does not end while there is nothing under them (8 s at most). `TMX_SHORT_WAIT=1`: as the game does it.
  - *Tried in short hidden runs:* the same door with the player's settings (1080p, 120, Online Play on), at 120 and at 30; a new game; two copies joining; player 2 joining in split-screen, leaving and starting again; joining takes no longer than in the game's way (two copies, one run each). Not tried: other places the game takes the player to (fast travel, the end of missions), long play.
- **First copy interrupted (cured in 0.1.6):** if the game was closed while it copied its files at the very first start, each later start stopped (cellGameDataExitBroken). Now the toolkit does what the console tells the player to do: when the game calls its data broken, the copied files are deleted and the game copies them again, once in a start. Saves and files that the game made itself stay; a folder with an installed update is not touched. Seen in short hidden runs: closed after the pictures, in the middle of VZ.WAD and in the middle of the sound files; the next start copied anew and reached the main menu, the start after that deleted nothing, and the first mission ran on repaired data. If the copy of the disc itself is damaged so that the game never accepts it, each start copies again and then stops as before.

- **QUIT in the main menu (since 0.1.7):** the sixth name on the belt, below EXTRAS. X asks "Do you want to quit the game and go back to the desktop?" on the game's own page, NO chosen first; YES closes the window, the same way as Alt+F4. `add_quit` in `src/gamemenu.cpp` changes the belt (sprite 150) in the copy of the film in memory: each of the game's five names goes up by one bullet, because the line with the help covers the sixth place, and QUIT is a copy of EXTRAS with other pictures. Its letters are cut at run time from the game's own picture of CONTINUE (the left of C and the right of O with a small tail make the Q), so no artwork is shipped. The keys are in `src/film/shell.py` (`rcQuit...`). If the film is not as expected, the log says "QUIT is left out" and the menu stays the game's. The second copy of the split screen has no QUIT.
- **The end waits for a saved game:** the toolkit ended the program as soon as the game ended itself, even while another thread wrote a save. Now it waits for that, 20 seconds at most.

- **Films without voices (cured in 0.1.8):** the game asks for two channels and lets the system mix 8 down to 2 (byte 12 of `cellAudioOutConfigure`). The toolkit did not read that and threw the other six away; the voices of the films lie only on the middle channel. Now all are mixed in, the bass channel left out. The game is louder than before. In a short hidden run with the first film, the menus and the first mission about 40 samples touched the limit, all in the loud menu music.
- **Faster on land (since 0.1.8):** the Maracaibo villa save, 1280x720, limit 120: 46 pictures a second before, 65 now; in the villa's big hall 47 and 67 (called "outside" here at first, wrongly; the open country was not compared). What sets the pace is SPU 3, which makes the draw commands. Two things: `sizes.json` (one place had given up its quick form more than 24 million times in two minutes), and `quick_ways` in `src/game.cpp` puts that one SPU on the quick cores. The boat at the start of the first mission holds its 60 as before.
- **In version 0.1.8. Needs toolkit e77d90f or newer** (`QUICK_SPU`).
- **Tried: short hidden runs of the new game with its film, the first mission, the villa save, QUIT, split-screen (join, leave, join again, player 1 quitting) and two copies joining. A third way, `TMX_ASK_PARTS=-1`, wins another 1 to 2 % and is off: it touches how pictures are kept right.** Not tried: long play, other PCs, Linux.
