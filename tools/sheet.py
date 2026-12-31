"""An overview of a run's pictures: python tools/sheet.py NAME FROM TO [COLUMNS]   ->  build/NAME_sheet.png"""
import glob, sys
from PIL import Image, ImageDraw
n, a, b = sys.argv[1], float(sys.argv[2]), float(sys.argv[3]); C = int(sys.argv[4]) if len(sys.argv) > 4 else 7; t = lambda p: float(p.split('shot_')[1].split('s_')[0])
f = sorted((p for p in glob.glob(f'build/runs/{n}/shots/shot_*.png') if a <= t(p) <= b), key=t); k = max(1, -(-len(f) // 63)); f = f[::k]; W = 1960 // C; H = W * 9 // 16; im = Image.new('RGB', (W * C, H * -(-len(f) // C)))
for i, p in enumerate(f): q = Image.open(p).convert('RGB').resize((W, H)); ImageDraw.Draw(q).text((3, 3), f'{t(p):.0f}', fill=(255, 255, 0)); im.paste(q, (i % C * W, i // C * H))
im.save(f'build/{n.replace("/", "_")}_sheet.png'); print(len(f), 'pictures')
