# Building from source

For playing you do not need this: the release does everything itself.

You need Windows 10 or 11, Visual Studio 2022 Build Tools with C++ and Clang, Python 3.12 from python.org, MSYS2 with `mingw-w64-ucrt-x86_64-shaderc`, and your own decrypted copy of the game (BLUS30056). The toolkit's `README.md`, "What you need", says more about each. Python also needs `python -m pip install numpy capstone pillow`.

1. Put the toolkit beside this folder, at the version this port was built with:

       git clone https://github.com/jeremybris/ps3-porting-playbook
       git -C ps3-porting-playbook checkout 230e68e2e641ae5e1054d25a100ff6f593193d83
       git clone https://github.com/jeremybris/Mercenaries2-PS3-Recompiled

   `kit.txt` names the way to it. The way must not contain a space.
2. Put the files of the disc into `game/disc` (with `PS3_GAME` in it). Then, in the folder of the port, with your own RPCS3 and its system software 4.93:
   - decrypt (`rpcs3 --decrypt FILE`) `PS3_GAME/USRDIR/EBOOT.BIN` of the disc to `exe/game/EBOOT.elf`, and from RPCS3's `dev_flash/sys/external` `libsre.sprx` to `exe/system/libsre.prx`
   - copy `flashMP3.pic` from the same folder to `exe/system/flashMP3.pic`. It is not encrypted, and RPCS3 does not answer for it

   `game.txt` has the SHA-1 of each. Other files were not tried.
3. Translate and build, in Git Bash:

       K=$(cat kit.txt); export PORT_GAME="$(cygpath -m "$PWD")"
       bash $K/build_tools.sh
       python $K/tools/translate_game.py
       bash tools/build.sh

   `Mercenaries 2.exe` then starts the game.
4. The package for players: `bash tools/release.sh`. It needs LLVM's own release for Windows, 23.1.5 (another one: `LLVM=FOLDER`, and its number in `launcher/packaging/LICENCES.txt`), and Python 3.12 (`PYTHON=FOLDER`, else the folder of python.org's setup for one user). The picture `config.png` in the guide is one that `Mercenaries 2 Configuration.exe --hidden --data FOLDER --snap FOLDER` makes of an installed game. The guide for players is made with `python $K/launcher/packaging/guide/make_guide.py launcher/packaging/guide`; the finished one lies in `launcher/packaging`.

`exe/`, `generated/`, `build/` and `game/` hold the game or what was made from it. They must never be passed on, and `.gitignore` leaves them out.

## Tests
`bash tools/run.sh NAME SECONDS` runs the game hidden; the log and pictures lie in `build/runs/NAME`. `python tools/play.py` goes through the menus into the first mission, `tools/menu.py` and `tools/pause.py` through the menus of this port, `tools/duo.py` runs two copies that play together, `tools/split_run.sh` split-screen. Each says at its top how it is used. They need an installed game: `build/runs/menu/user` (after a first run called `menu`), and `build/online/user_start`, a copy of it, for two copies. `pause.py` and the plans for the campaign need a saved game in it.

`tools/fn.py`, `ppcdis.py` and `refs.py` read the decrypted program for you: a function with its constants, who calls it, who uses an address.
