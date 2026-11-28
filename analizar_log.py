"""Resume las ventanas completas Nx2StutterSummary de un log de Lichii build 410."""
import argparse
import math
import re
from collections import Counter
from pathlib import Path

SUMMARY = re.compile(r'Nx2StutterSummary window_s=(\d+(?:\.\d+)?) frames=(\d+) over33=(\d+) over100=(\d+) hist=(\S+) cat_ms=(\S+) builds=gfx:(\d+),compute:(\d+)')

def summarize(text, skip=0):
    matches = list(SUMMARY.finditer(text))[skip:]
    if not matches:
        raise ValueError('No hay ventanas completas de diagnostico. Activa la opcion 3 y revisa el log.')
    hist, cats = Counter(), Counter()
    seconds = frames = over33 = over100 = gfx = compute = 0
    for m in matches:
        sec, n, o33, o100, h, c, g, p = m.groups()
        seconds += float(sec)
        frames += int(n)
        over33 += int(o33)
        over100 += int(o100)
        gfx += int(g)
        compute += int(p)
        if h != 'none':
            for item in h.split(','):
                k,v = item.split(':')
                hist[int(k)] += int(v)
        for item in c.split(','):
            k,v = item.split(':')
            cats[k] += float(v)
    def percentile(q):
        target = math.ceil(sum(hist.values()) * q)
        if not target:
            return 'N/D'
        count = 0
        for k,v in sorted(hist.items()):
            count += v
            if count >= target:
                return '>=299 ms' if k == 299 else f'bin {k} ms (aprox.)'
    return {'windows':len(matches), 'seconds':seconds, 'frames':frames,
            'fps':frames/seconds if seconds else 0, 'p95':percentile(.95),
            'p99':percentile(.99), 'over33':over33, 'over100':over100,
            'gfx':gfx, 'compute':compute, 'categories':cats}

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('log', type=Path)
    p.add_argument('--skip', type=int, default=0, help='Omitir N ventanas iniciales de unos 10 s')
    args = p.parse_args()
    if args.skip < 0:
        p.error('--skip debe ser no negativo')
    try:
        r = summarize(args.log.read_text(encoding='utf-8-sig', errors='replace'), args.skip)
    except (OSError, ValueError) as exc:
        p.exit(1, f'Error: {exc}\n')
    print(f"Ventanas: {r['windows']} | tiempo: {r['seconds']:.1f} s | frames: {r['frames']}")
    print(f"FPS presentados: {r['fps']:.2f} | P95: {r['p95']} | P99: {r['p99']}")
    print(f"Frames >33 ms: {r['over33']} | >100 ms: {r['over100']}")
    print(f"Pipelines construidos: graficos={r['gfx']} computo={r['compute']}")
    print('Categorias (tiempo acumulado; puede solaparse entre hilos):')
    for name, ms in r['categories'].most_common():
        print(f'  {name}: {ms:.1f} ms')

if __name__ == '__main__':
    main()
