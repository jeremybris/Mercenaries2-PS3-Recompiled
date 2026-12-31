"""The kit's system tests in groups side by side: python tools/systests.py [GROUPS] [SECONDS]     (after `run.py NAME` has built them; start it through run_queue.py)
The tests of one source file stay in one group, one after the other: they share folders. Some tests measure time: run what fails once more alone, with run.py NAME."""
import os, re, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
T = Path(Path('kit.txt').read_text().strip(), 'tests/system'); n = int(sys.argv[1]) if len(sys.argv) > 1 else 4; limit = int(sys.argv[2]) if len(sys.argv) > 2 else 105; OUT = Path('build/runs/tests'); OUT.mkdir(parents=True, exist_ok=True)
sys.path.insert(0, str(T)); import run as kit      # its environment: no sound, no real controller
EXE = Path('build/tests/system', kit.EXE).resolve()
files = {}
for f in sorted(T.glob('*.cpp')):
    s = f.read_text('utf8', errors='replace'); names = [n for a in re.findall(r'\b(?:Test \w+|kTests)\[\] = \{(.*?)\};', s, re.S) for n in re.findall(r'\{ "(\w+)", [\w<>:]+ \}', a)]
    for d in re.findall(r'\bstatic Test ([^;]*);', s): names += re.findall(r'\w+\("(\w+)"', d)
    if names: files[f.stem] = list(dict.fromkeys(names))
took = {}      # from the last time, to share the work out evenly
for f in OUT.glob('sys_*.txt'):
    for m in re.finditer(r'^(\w+) +(?:right|WRONG) +([\d.]+) s', f.read_text('utf8', errors='replace'), re.M): took[m[1]] = float(m[2])
groups = [[] for _ in range(n)]; load = [0.0] * n
for f in sorted(files, key=lambda f: -sum(took.get(t, 3) for t in files[f])): i = load.index(min(load)); groups[i] += files[f]; load[i] += sum(took.get(t, 3) for t in files[f])
def run(names, log, limit):
    own = Path('build/tests/system') / log[:-4]; own.mkdir(parents=True, exist_ok=True)      # a folder of its own, else the groups disturb each other
    end = time.time() + limit; got = {}; text = ''; left = list(names)
    while left and time.time() < end:      # a test that ends the program takes those behind it along: go on behind it
        with open(OUT / log, 'w') as o:
            p = subprocess.Popen([str(EXE), *left], stdout=o, stderr=subprocess.STDOUT, env=dict(os.environ, TMX_TEST_OUT=own.as_posix()))
            try: p.wait(max(1, end - time.time()))
            except subprocess.TimeoutExpired: p.kill(); p.wait(); text += (OUT / log).read_text('utf8', errors='replace'); break
        s = (OUT / log).read_text('utf8', errors='replace'); text += s; now = dict(re.findall(r'^(\w+) +(right|WRONG) ', s, re.M)); got |= now; rest = [n for n in left if n not in now]
        if rest: first = next((n for n in ORDER if n in rest), rest[0]); got[first] = 'ENDED THE PROGRAM'; rest.remove(first)
        left = rest
    (OUT / log).write_text(text, 'utf8'); return got
ORDER = [n for f in sorted(files) for n in files[f]]
t0 = time.time(); every = [t for g in groups for t in g]; got = {}
with ThreadPoolExecutor(n) as p:
    for r in p.map(lambda i: run(groups[i], f'sys_{i}.txt', limit), range(n)): got |= r
print(f'{len(every)} tests in {n} groups, {time.time() - t0:.0f} s: {sum(v == "right" for v in got.values())} right; wrong: {[t for t in every if got.get(t) == "WRONG"]}; ended the program: {[t for t in every if got.get(t, "").startswith("ENDED")]}; not reached: {[t for t in every if t not in got]}')
