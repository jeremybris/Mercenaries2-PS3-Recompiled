"""A short hidden run with a saved game: python tools/pause.py NAME SECONDS "PRESSES IN THE LEVEL"
It presses CROSS in the main menu, which goes on with the saved game of TMX_USER (else build/runs/menu/user: there must be one). PRESSES as in TMX_PRESS; seconds count from two seconds after the level runs. Pictures: TMX_SHOT_AT, else every second."""
import os, re, subprocess, sys, time
from pathlib import Path
name, seconds, pause = sys.argv[1], int(sys.argv[2]), sys.argv[3]
o = Path('build/runs') / name; o.mkdir(parents=True, exist_ok=True); keys = o / 'press.txt'; keys.write_text(''); log = o / 'log.txt'; log.write_text('')
for f in (o / 'shots').glob('shot_*.png'): f.unlink()
env = dict(os.environ, TMX_PRESS='@' + keys.as_posix(), TMX_SHOT=f'{o.as_posix()}/shots'); env.setdefault('TMX_SHOT_AT', '+1s'); env.setdefault('TMX_PRESS_MS', '100'); env.setdefault('TMX_USER', 'build/runs/menu/user')
STEPS = [('EA.BIK', '0:start,1.5:cross', 4), ('SHELL_MAINMENU.BIK', '0:cross', 4), ('"VoIP" starts', pause, 0)]
p = subprocess.Popen([os.environ.get('SHELL_EXE', 'C:/Program Files/Git/bin/bash.exe'), 'tools/run.sh', name, str(seconds)], env=env); k = 0; due = 0
while p.poll() is None:
    time.sleep(0.2); s = log.read_text('utf8', errors='replace'); now = time.time()
    if k < len(STEPS) and re.search(STEPS[k][0], s): print(f'step {k}: {STEPS[k][0]}', flush=True); k += 1; due = now + (4 if STEPS[k - 1][0] == 'SHELL_MAINMENU.BIK' else 2)
    if k and due and now >= due:
        with open(keys, 'a') as f: f.write(STEPS[k - 1][1] + '\n')
        due = now + STEPS[k - 1][2] if STEPS[k - 1][2] else 0
p.wait(); sys.exit(0 if k == len(STEPS) else 1)
