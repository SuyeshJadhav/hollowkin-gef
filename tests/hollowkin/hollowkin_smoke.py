"""Headless real-app probe for Hollowkin, in pool and heap mode.

The probe binary drives the real app with synthetic keys; this script only reads the
app's own log lines. Explicit checks plus sys.exit(1); no assert.
"""
import argparse
import os
from pathlib import Path
import subprocess
import sys

parser = argparse.ArgumentParser()
parser.add_argument('--probe', required=True)
args = parser.parse_args()

out = Path('app-smoke-hollowkin')
out.mkdir(parents=True, exist_ok=True)
env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_RENDER_DRIVER='software',
           SDL_AUDIODRIVER='dummy')
asset_dir = Path(__file__).resolve().parents[2] / 'assets' / 'hollowkin'
expected_sprites = 12 if asset_dir.is_dir() else 0


def fail(detail):
    print(f'hollowkin_smoke FAILED: {detail}')
    sys.exit(1)


for mode, extra in (('pool', []), ('heap', ['--heap'])):
    log = out / f'{mode}.log'
    with log.open('w') as handle:
        child = subprocess.Popen([args.probe] + extra, env=env, stdout=handle,
                                 stderr=subprocess.STDOUT)
        try:
            code = child.wait(timeout=60)
        except subprocess.TimeoutExpired:
            child.kill()
            child.wait()
            fail(f'{mode}: no exit within 60 s, see {log}')
    text = log.read_text()
    if code != 0:
        fail(f'{mode}: exit code {code}, see {log}')
    for needle in (f'hollowkin: start mode={mode}', f'hollowkin: draft locked mode={mode} ',
                   'hollowkin: move used', 'hollowkin: restart to draft',
                   f'hollowkin: sprites loaded {expected_sprites}/12'):
        if needle not in text:
            fail(f'{mode}: log lacks "{needle}", see {log}')
    if text.count('hollowkin: sprites loaded ') != 1:
        fail(f'{mode}: expected one sprite load, see {log}')
    if text.count("hollowkin: move used CINDREL EMBER LASH") != 2:
        fail(f"{mode}: expected two player moves, see {log}")
    if '[error]' in text:
        fail(f'{mode}: [error] in log, see {log}')
    print(f'{mode}: ok ({log})')
sys.exit(0)
