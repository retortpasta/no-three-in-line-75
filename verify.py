"""Replay both finite planar no-three-in-line calculations in Python and C++17."""
import argparse
from itertools import combinations
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
SEEDS = tuple(sorted(HERE.glob('seed-*.csv')))
MAX_REMOVALS = 12


def triple_check(points, side):
    if len(points) != len(set(points)) or any(not (0 <= x < side and 0 <= y < side) for x, y in points):
        raise ValueError("Invalid point set")
    for (x, y), (u, v), (s, t) in combinations(points, 3):
        if (u-x)*(t-y) == (s-x)*(v-y):
            raise ValueError(f"Collinear triple at {(x,y)}, {(u,v)}, {(s,t)}")


def run(program, *args):
    return subprocess.check_output([str(program), *(str(a) for a in args)], text=True).strip()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--quick', action='store_true', help='limit exchanges to at most five removals')
    parser.add_argument('--full', action='store_true', help='explicitly select the default full replay')
    args = parser.parse_args()
    if args.quick and args.full:
        parser.error('Choose one replay')
    if len(SEEDS) != 4:
        raise ValueError('Expected all four source point sets')
    with tempfile.TemporaryDirectory() as tmp:
        binaries = {}
        for name in ('exchanges','splices'):
            binary = Path(tmp) / name
            subprocess.run(['c++','-O3','-std=c++17', str(HERE / (name+'.cpp')),'-o', str(binary)],check=True)
            binaries[name] = binary
        for seed in SEEDS:
            size = int(seed.stem.split('-')[1])
            coords = [tuple(map(int,line.split(','))) for line in seed.read_text().splitlines()]
            if len(coords) != 2*size:
                raise ValueError(seed)
            triple_check(coords,size)
            for mode in ('basic','all'):
                factor = 1 if mode=='basic' else 75**2
                valid = 16 if mode=='all' and size==74 else 4
                trials_148 = (75**2 if size==74 else 76**2-152)*factor
                trials_149 = (0 if size==74 else 152)*factor
                expected = f'148 {trials_148} {valid}\n149 {trials_149} 0\nextensions 0'
                got = run(binaries['splices'],seed,mode)
                if got != expected:
                    raise ValueError((seed,mode,got,expected))
            last = 5 if args.quick else MAX_REMOVALS
            for removed in range(last+1):
                result = list(map(int,run(binaries['exchanges'],seed,removed).split()))
                if len(result) != 5 or result[:2] != [removed,removed+1] or result[-1] != 0:
                    raise ValueError((seed,removed,result))
            print(f'{seed.name}: source, splice/shift counts and exchange budgets 0..{last} verified.',flush=True)


if __name__=='__main__':
    main()
