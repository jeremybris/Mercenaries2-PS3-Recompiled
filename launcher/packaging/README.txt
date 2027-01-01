Mercenaries 2: World in Flames (PlayStation 3) - PC version
Version 0.1.7, an early version

WHAT THIS IS
This program makes a PC version of the game out of your own copy.
Nothing of the game is in this package. Without your own copy it does nothing.
It is not made or supported by the makers of the game.

WHAT YOU NEED
- Your own copy of Mercenaries 2: World in Flames for PlayStation 3, the North
  American edition. BLUS30056 stands on the disc and on the box. Other
  editions do not work. The copy has to be decrypted: a disc image (.iso), or
  a folder with PS3_GAME in it. The setup looks for the files that the game asks for
  at its start, and names those that are missing. The game can be played
  without most of them, but what is in them (music, voices) is missing then.
  The setup does not look for the films. In a short test the game also went on
  without any of them.
- RPCS3 with the PS3 system software. This version was made with system
  software 4.93. The setup uses RPCS3 once, to decrypt the program of the
  game. There are two ways:
  - You have RPCS3 already: choose its rpcs3.exe in the setup. If the system
    software is installed in it, you do not need PS3UPDAT.PUP. If not,
    "Get what is missing" downloads only that, from Sony, 197 MB. The setup
    works in a folder of its own and changes nothing in your RPCS3.
  - You do not have it: press "Get what is missing" in the setup. It downloads
    RPCS3 from its makers and the system software from Sony, 232 MB in all.
    If the button is not there, your Windows cannot unpack RPCS3: get it from
    rpcs3.net, unpack it with a program for .7z files, and choose its
    rpcs3.exe.
  Instead of RPCS3 you can choose a folder with the decrypted files EBOOT.elf,
  libsre.prx and flashMP3.pic.
- A controller. The keyboard has no layout made for this game yet.
- Windows 10 or 11, 64 bit.
- A processor with AVX2 and FMA (Intel from 2013, AMD from 2015).
- A graphics card with Vulkan 1.3 and a new driver.
- 8 GB of memory. With 16 GB the setup is faster.
- Free space: about 16 GB. If the game stays in your own folder and is played
  from there, about 5 GB.

This package has no keys and no game files. Please do not ask for them.

HOW TO SET IT UP
1. Unpack the whole package into a new folder. Do not start it from inside
   the zip file.
2. Put your copy of the game and RPCS3 into the same folder, if you like.
   Then the setup finds them by itself.
3. Start "Mercenaries 2.exe".
4. The window shows what was found and what is missing. If RPCS3 or the
   system software is missing, press "Get what is missing", or choose the
   rpcs3.exe that you have. Press "Install" when everything is there.
5. Wait. The program of the game is translated and compiled on your PC. You
   can stop it. The next time it goes on from there.
6. What "Get what is missing" has brought lies in the folder "Downloaded"
   (232 MB). After the setup you can delete that folder. The setup keeps an
   RPCS3 of its own in the folder of the game.
Then the game starts. The next time it starts at once. At its first start the
game installs its own data, as on the console.

Your copy of the game is only read. Nothing in it is changed.

SETTINGS AND SAVED GAMES
- Settings: in the game under Options, Recomp (main menu and pause menu).
  "Mercenaries 2 Configuration.exe" has the picture, sound and controller
  settings outside the game.
- Saved games: in the Windows folder "Saved Games", in "Mercenaries 2".
  With RecompLauncher: in its folder for the game, recompdata\user.
  They stay when you install a new version.
- Saved games of player 2 in split-screen: in recompdata\user\player2 in the
  folder of the game.
- To quit: QUIT in the main menu, or Alt+F4.

TWO PLAYERS ON ONE PC
In a level, press START on a second controller. After about half a minute
player 2 has the other half of the window. To leave: hold SELECT and START on
that controller, or use the row "Player 2" in Options, Recomp. While two play
on one PC the game runs at 60 pictures a second at most.

TWO PLAYERS ON TWO PCS
Both need the same version of this port. Options, Recomp, "Online Play": On.
Then go to the main menu and wait until the game says that it is connected.
One player starts a campaign, the other chooses JOIN GAME.
- In a local network the PCs find each other.
- Over the internet: the one who joins copies the host's address and chooses
  it in the row "Friend". The host lets UDP port 27856 through the router.
  If that port is in use, the next free one up to 27859 is taken. The row
  "Online Play" in the main menu shows it.
- Windows may ask whether the game may use the network. Allow it for private
  networks, on both PCs. The question can hide behind the game (Alt+Tab).
- While Online Play is on, anybody with this port who can reach your PC can
  join your campaign without asking you, also when the game's own privacy
  setting says Friends. Over the internet, set PRIVACY in the pause menu to
  Invitation Only, invite the other player, and close the port in the router
  afterwards.
- What the PCs say to each other is not encrypted.
- Online play is off at first.

WHAT WORKS AND WHAT DOES NOT
- This is an early version. Only the menus and the first part of the first
  mission, up to the gate, were tested. What comes after that may have faults
  or stop.
- 30, 60 or 120 pictures a second. The game keeps its speed. With 120 this was
  measured only on the water at the start.
- Tested on one PC only, with an Intel Arc graphics card.
- Online play was tested with two copies on one PC, not yet with two PCs.
- HDR was not tested with a real HDR display yet.
- Updates and downloadable content of the game were not tried.
- The first time you come to a new place the picture can stop for a moment.
  The second time it is smooth.

IF SOMETHING GOES WRONG
- "This disc image is encrypted": your copy has to be decrypted first.
- "The copy is damaged or not complete": copy your disc again.
- "The copy is not complete, but the game can be played", or the same words
  about a disc image: you can go on. For the whole game, copy your disc again.
- The title says "Press START button" and no button helps, but a film starts
  after about a minute: a file is missing in your copy. This version goes on
  without most files. Look whether you have started an older one.
- You closed the game while it copied its files at the first start: start it
  again. It copies them once more, which takes a moment. Your saves stay.
- You fall through the ground: wait a few seconds, this version puts you back
  when the ground has been loaded. If it does not, send a report, see below.
- A controller does nothing at all: connect it before you start the game, and
  close other programs that change controllers. Then send a report, see below.
- A virus scanner stops the setup: the setup makes a new program file on your
  PC, and some scanners do not like that. Read what the scanner says and
  decide for yourself.
- The game does not start any more: hold Shift while you start it. The setup
  opens again. Your saved games stay.
- To tell somebody about a fault: start the program with --report. It saves a
  file with logs and settings, without your name and folders. Nothing is sent.

TO REMOVE IT
Delete the folder of the game and the shortcuts. Your saved games are in
"Saved Games" and stay until you delete them yourself. Those of player 2 in
split-screen are in the folder of the game: copy recompdata\user\player2
first if you want to keep them.

LICENCES
See bin\licenses\READ-ME-FIRST.txt. The source code:
https://github.com/jeremybris/Mercenaries2-PS3-Recompiled
