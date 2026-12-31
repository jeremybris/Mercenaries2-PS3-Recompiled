"""Planted mistakes of one list only: python tools/mutate_some.py second_v     (tests/system/NAME.mutants.py; after run.py has built the tests; start it through run_queue.py --build)
First the tests run WITHOUT a mistake under the same load: if one fails then, its mistakes prove nothing."""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
T = Path(Path('kit.txt').read_text().strip(), 'tests/system').resolve(); sys.path.insert(0, str(T)); import run as kit
mine = eval((T / f'{sys.argv[1]}.mutants.py').read_text('utf8'))[:int(sys.argv[2]) if len(sys.argv) > 2 else None]; at = [kit.MUTANTS.index(x) for x in mine]; names = list(dict.fromkeys(x[3] for x in mine))
def good(): return subprocess.run([str((kit.O / kit.EXE).resolve()), *names], capture_output=True, timeout=60).returncode
print('without a mistake: exit', good(), flush=True)
with ThreadPoolExecutor(4) as p: res = list(p.map(kit.mutant, at))
for k, why, ok in res: print('noticed    ' if ok else 'NOT NOTICED', kit.MUTANTS[k][3], kit.MUTANTS[k][1][:60], '|', why)
print(sum(ok for *_, ok in res), 'of', len(res), 'noticed; without a mistake again: exit', good())
