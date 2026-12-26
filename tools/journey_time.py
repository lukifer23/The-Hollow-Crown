"""Count scripted steps, never human hours. Run after ./build.sh trace."""
import argparse
from pathlib import Path


def length(path):
    with path.open('rb') as trace:
        ticks = sum(1 for _ in trace)
    if not ticks or ticks % 2:
        raise ValueError(f'{path} needs complete pairs of controller steps')
    return ticks // 2


def report(root, route):
    total = length(root / (route + '.txt'))
    marks = (root / (route + '-points.txt')).read_text().splitlines()
    endings = [int(row.split()[1]) for row in marks if row.startswith('finaleBell ')]
    if len(endings) != 1 or not 0 < endings[0] < total:
        raise ValueError(f'Check the home bell in {route}')
    bell = endings[0]
    for name, frames in [('to home bell', bell), ('after bell', total - bell), ('complete', total)]:
        print(f'{route:12s} {name:14s} {frames:7,d} frames {frames/30:9,.2f} simulated seconds')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', nargs='?', type=Path, default=Path('build'))
    args = parser.parse_args()
    print('Two 60 Hz steps per frame. Each row group starts over. Do not add routes.')
    for name in ('meeting', 'odyssey'):
        report(args.directory, name)
