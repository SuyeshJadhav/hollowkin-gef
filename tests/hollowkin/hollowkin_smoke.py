"""Check the result layout and drive the real app in pool and heap mode."""
import argparse
import os
from pathlib import Path
import re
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


def fail(detail):
    print(f'hollowkin_smoke FAILED: {detail}')
    sys.exit(1)


def check_sprites(text, mode, log):
    draft = re.search(rf'hollowkin: draft locked mode={mode} player=([A-Z,]+) '
                      r'warden=([A-Z,]+) battle=1\b', text)
    if draft is None:
        fail(f'{mode}: no locked draft roster, see {log}')
    player, warden = (party.lower().split(',') for party in draft.groups())
    expected = {f'{name}_{view}.png' for name in player + warden
                for view in ('front', 'back')}
    warnings = re.findall(r'hollowkin: could not load sprite (\S+) in ', text)
    unavailable = set(warnings)
    missing = {name for name in expected if not (asset_dir / name).is_file()}
    if (len(expected) != 12 or len(warnings) != len(unavailable)
            or not missing <= unavailable <= expected):
        fail(f'{mode}: unexpected sprite load warnings, see {log}')
    counts = re.findall(r'hollowkin: sprites loaded (\d+/\d+)', text)
    if counts != [f'{len(expected - unavailable)}/12']:
        fail(f'{mode}: expected one sprite load with a count matching the warnings, see {log}')
    active = re.findall(r'hollowkin: active sprites player=(true|false) warden=(true|false)', text)
    player_shown = f'{player[0]}_back.png' not in unavailable
    warden_shown = f'{warden[0]}_front.png' not in unavailable
    if active != [(str(player_shown).lower(), str(warden_shown).lower())]:
        fail(f'{mode}: expected HUD sprites player={player_shown} warden={warden_shown}, see {log}')


layout_log = out / 'result-layout.log'
with layout_log.open('w') as handle:
    if subprocess.run([args.probe, '--check-result-layout'], env=env, stdout=handle,
                      stderr=subprocess.STDOUT, timeout=15).returncode != 0:
        fail(f'result layout check failed, see {layout_log}')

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
    for needle in (f'hollowkin: start mode={mode}', 'hollowkin: move used',
                   'hollowkin: restart to draft'):
        if needle not in text:
            fail(f'{mode}: log lacks "{needle}", see {log}')
    check_sprites(text, mode, log)
    if text.count("hollowkin: move used CINDREL EMBER LASH") != 2:
        fail(f"{mode}: expected two player moves, see {log}")
    if '[error]' in text:
        fail(f'{mode}: [error] in log, see {log}')
    print(f'{mode}: ok ({log})')
sys.exit(0)
