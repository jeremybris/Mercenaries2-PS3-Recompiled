"""Named system tests in groups side by side, each in a folder of its own: python tools/test_group.py GROUPS TEST ...   (after run.py NAME has built them)"""
import os,re,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0,Path('kit.txt').read_text().strip()+'/tests/system'); a=sys.argv[1:]; sys.argv=['run.py']; import run as kit
exe=Path('build/tests/system',kit.EXE).resolve(); n=int(a[0]); t=a[1:]
def go(i):
    d=Path(f'build/tests/system/g{i}'); d.mkdir(parents=True,exist_ok=True)
    r=subprocess.run([str(exe),*t[i::n]],capture_output=True,text=True,errors='replace',timeout=100,env=dict(os.environ,TMX_TEST_OUT=d.as_posix())); return f'group {i}: exit {r.returncode}\n'+'\n'.join(l for l in (r.stdout+r.stderr).split('\n') if re.search(r'^\w+ +(right|WRONG) |  WRONG in|ENDED|STOPPED',l))
with ThreadPoolExecutor(n) as p: print('\n'.join(p.map(go,range(n))))
