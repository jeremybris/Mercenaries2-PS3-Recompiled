"""How evenly the pictures came: python tools/pace.py FILE FROM TO [FILE FROM TO ...]     FILE: from TMX_PICTURES (number, second, ms, waited labels, commands, screen, draws, own work, pipelines, ms for them and shaders)
jumps: how much the time of a picture differs from that of the one before it, in ms (the middle one, and the slowest 5 %): what the eye sees as small stutters. hitches: over 1.5 times the middle one of the 15 before, and over 25 ms"""
import sys, statistics as st
a = sys.argv[1:]
for f, lo, hi in zip(a[::3], a[1::3], a[2::3]):
    R = [list(map(float, l.split())) for l in open(f) if len(l.split()) == 10]; T = [r[2] for r in R if float(lo) <= r[1] < float(hi) and r[2] < 2000]
    if len(T) < 20: print(f, 'too few pictures'); continue
    s = sorted(T); J = sorted(abs(x - y) for x, y in zip(T, T[1:])); n = len(T); q = lambda v, p: v[min(len(v) - 1, int(len(v) * p))]
    W = [r for i, r in enumerate(R) if i > 15 and float(lo) <= r[1] < float(hi) and 25 < r[2] < 2000 and r[2] > 1.5 * st.median(x[2] for x in R[i - 15:i])]
    print(f'{f} {lo}..{hi}: {n} pictures, {n / sum(T) * 1000:.1f} a second; middle {q(s, .5):.1f} ms, 95 % {q(s, .95):.1f}, 99 % {q(s, .99):.1f}, longest {s[-1]:.1f}; jumps: mean {sum(J) / len(J):.2f}, middle {q(J, .5):.2f}, 95 % {q(J, .95):.2f}; {len(W)} hitches')
    for r in sorted(W, key=lambda r: -r[2])[:12]: print(f'     {r[1]:.2f} s: {r[2]:.0f} ms, waited labels {r[3]:.0f} commands {r[4]:.0f} screen {r[5]:.0f}; {r[6]:.0f} draws, own work {r[7]:.0f}, {r[8]:.0f} pipelines, {r[9]:.1f} ms making')
