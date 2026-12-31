"""A short hidden run through the menus: python tools/menu.py NAME SECONDS "PRESSES IN THE MAIN MENU" ["PRESSES IN THE PAUSE MENU"]
PRESSES as in TMX_PRESS; seconds count from the main menu (its film) or from the moment the first mission can be paused. With pause presses it starts a new game first. Pictures: TMX_SHOT_AT, else every second."""
import os, re, subprocess, sys, time
from pathlib import Path
name, seconds, main = sys.argv[1], int(sys.argv[2]), sys.argv[3]; pause = sys.argv[4] if len(sys.argv) > 4 else ''
o = Path('build/runs') / name; o.mkdir(parents=True, exist_ok=True); keys = o / 'press.txt'; keys.write_text(''); log = o / 'log.txt'; log.write_text('')
for f in (o / 'shots').glob('shot_*.png'): f.unlink()
env = dict(os.environ, TMX_PRESS='@' + keys.as_posix(), TMX_SHOT=f'{o.as_posix()}/shots'); env.setdefault('TMX_SHOT_AT', '+1s'); env.setdefault('TMX_PRESS_MS', '100'); env.setdefault('TMX_USER', 'build/runs/menu/user')
STEPS = [('EA.BIK', '0:start,1.5:cross', 4), ('SHELL_MAINMENU.BIK', main if main else '0:cross', 0 if main else 4)] + ([('SHELL_MATTIAS.BIK', '0:cross', 4), ('01_AOA_M.BIK', '0:start,1:cross', 4), ('cellAudioPortClose', pause, 0)] if pause else [])
p = subprocess.Popen([os.environ.get('SHELL_EXE', 'C:/Program Files/Git/bin/bash.exe'), 'tools/run.sh', name, str(seconds)], env=env); k = 0; due = 0
while p.poll() is None:
    time.sleep(0.2); s = log.read_text('utf8', errors='replace'); now = time.time()
    if k < len(STEPS) and re.search(STEPS[k][0], s): print(f'step {k}: {STEPS[k][0]}', flush=True); k += 1; due = now + (4 if STEPS[k - 1][0] == 'SHELL_MAINMENU.BIK' else 2)
    if k and due and now >= due:
        with open(keys, 'a') as f: f.write(STEPS[k - 1][1] + '\n')
        due = now + STEPS[k - 1][2] if STEPS[k - 1][2] else 0
p.wait(); sys.exit(0 if k == len(STEPS) else 1)
