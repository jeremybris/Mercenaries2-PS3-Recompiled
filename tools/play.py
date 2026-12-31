"""A hidden run that presses buttons when the game is ready for them: python tools/play.py NAME SECONDS "PRESSES"
Goes through the menus to a new game as Mattias, then plays PRESSES (as in TMX_PRESS; seconds count from the start of the mission). It follows the log: which film is opened. TMX_USER: tools/run.sh; TMX_SHOT_AT is every 5 s."""
import os, re, subprocess, sys, time
from pathlib import Path
name, seconds, then = sys.argv[1], int(sys.argv[2]), sys.argv[3] if len(sys.argv) > 3 else ''
o = Path('build/runs') / name; o.mkdir(parents=True, exist_ok=True); keys = o / 'press.txt'; keys.write_text(''); log = o / 'log.txt'; log.write_text('')
env = dict(os.environ, TMX_PRESS='@' + keys.as_posix(), TMX_SHOT=f'{o.as_posix()}/shots'); env.setdefault('TMX_SHOT_AT', '+5s'); env.setdefault('TMX_PRESS_MS', '100'); env.setdefault('TMX_USER', 'build/runs/menu/user')
STEPS = [('EA.BIK', '0:start,1.5:cross', 4), ('SHELL_MAINMENU.BIK', '0:cross', 4), ('SHELL_MATTIAS.BIK', '0:cross', 4), ('01_AOA_M.BIK', '0:start,1:cross', 4), ('cellAudioPortClose', then, 0)]      # what the log says; what is pressed from then on, again every so many seconds until the log says the next thing
p = subprocess.Popen([os.environ.get('SHELL_EXE', 'C:/Program Files/Git/bin/bash.exe'), 'tools/run.sh', name, str(seconds)], env=env); k = 0; due = 0
while p.poll() is None:
    time.sleep(0.2); s = log.read_text('utf8', errors='replace'); now = time.time()
    if k < len(STEPS) and re.search(STEPS[k][0], s): print(f'step {k}: {STEPS[k][0]}', flush=True); k += 1; due = now + 2 if k < len(STEPS) else now
    if k and due and now >= due:
        with open(keys, 'a') as f: f.write(STEPS[k - 1][1] + '\n')
        due = now + STEPS[k - 1][2] if STEPS[k - 1][2] else 0
p.wait(); sys.exit(0 if k == len(STEPS) else 1)
