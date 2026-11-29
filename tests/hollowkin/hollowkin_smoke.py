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
# Resolve the intended source-tree directory independently of the probe.
asset_dir = Path(__file__).resolve().parents[2] / 'assets' / 'hollowkin'
# Fall back only when the entire assets directory is absent.
bundled = asset_dir.parent.exists()
species_names = ('cindrel', 'brookel', 'sparkit', 'thornet', 'craggol', 'mimkin')
background_files = ('backgrounds/draft.png', 'backgrounds/battle.png')
ui_dir = asset_dir / 'ui'
ui_total = 31


def fail(detail):
    print(f'hollowkin_smoke FAILED: {detail}')
    sys.exit(1)


def check_backgrounds(text, mode, log):
    expected = '2/2' if bundled else '0/2'
    counts = re.findall(r'hollowkin: backgrounds loaded (\d+/\d+)', text)
    if counts != [expected]:
        fail(f'{mode}: expected one background load of {expected}, got {counts}, see {log}')
    warnings = re.findall(r'hollowkin: could not load background (\S+) in ', text)
    expected_warnings = () if bundled else background_files
    if sorted(warnings) != sorted(expected_warnings):
        fail(f'{mode}: unexpected background load warnings {warnings}, see {log}')


def check_ui(text, mode, log):
    expected = f'{ui_total if bundled else 0}/{ui_total}'
    loads = re.findall(r'hollowkin: ui loaded (\d+/\d+) from ([^\r\n]+)', text)
    counts = [count for count, _ in loads]
    if counts != [expected]:
        fail(f'{mode}: expected one UI load of {expected}, got {counts}, see {log}')
    directory = Path(loads[0][1]).resolve()
    if directory != ui_dir:
        fail(f'{mode}: expected UI from {ui_dir}, got {directory}, see {log}')
    warnings = re.findall(r'hollowkin: could not load UI (\S+) in ', text)
    if bundled and warnings:
        fail(f'{mode}: unexpected UI load warnings {warnings}, see {log}')
    if not bundled and (len(warnings) != ui_total or len(set(warnings)) != ui_total):
        fail(f'{mode}: expected one warning per missing UI image, got {warnings}, see {log}')


def check_sprites(text, mode, log):
    draft = re.search(rf'hollowkin: draft locked mode={mode} player=([A-Z,]+) '
                      r'warden=([A-Z,]+) battle=1\b', text)
    if draft is None:
        fail(f'{mode}: no locked draft roster, see {log}')
    player, warden = (party.lower().split(',') for party in draft.groups())
    if set(player + warden) != set(species_names):
        fail(f'{mode}: unexpected draft roster, see {log}')
    counts = re.findall(r'hollowkin: sprites loaded (\d+/\d+)', text)
    expected = '12/12' if bundled else '0/12'
    if counts != [expected]:
        fail(f'{mode}: expected one sprite load of {expected}, got {counts}, see {log}')
    if bundled and 'hollowkin: could not load sprite ' in text:
        fail(f'{mode}: unexpected sprite load warnings, see {log}')
    active = re.findall(r'hollowkin: active sprites player=(true|false) warden=(true|false)', text)
    expected_active = ('true', 'true') if bundled else ('false', 'false')
    if active != [expected_active]:
        fail(f'{mode}: expected HUD sprites player={bundled} warden={bundled}, see {log}')


if bundled:
    sprite_files = [f'{name}_{view}.png' for name in species_names for view in ('front', 'back')]
    for kind, files in (('sprites', sprite_files), ('backgrounds', background_files)):
        missing = [name for name in files if not (asset_dir / name).is_file()]
        if missing:
            fail(f'missing {kind} in {asset_dir}: {", ".join(missing)}')
    if len(list(ui_dir.glob('*.png'))) != ui_total:
        fail(f'expected {ui_total} UI images in {ui_dir}')

for check, extra in (('result-layout', []), ('background-layer', [str(out / 'background.bmp')])):
    check_log = out / f'{check}.log'
    with check_log.open('w') as handle:
        if subprocess.run([args.probe, f'--check-{check}'] + extra, env=env, stdout=handle,
                          stderr=subprocess.STDOUT, timeout=15).returncode != 0:
            fail(f'{check} check failed, see {check_log}')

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
    check_backgrounds(text, mode, log)
    check_sprites(text, mode, log)
    check_ui(text, mode, log)
    if text.count("hollowkin: move used CINDREL EMBER LASH") != 2:
        fail(f"{mode}: expected two player moves, see {log}")
    if '[error]' in text:
        fail(f'{mode}: [error] in log, see {log}')
    print(f'{mode}: ok ({log})')
sys.exit(0)
