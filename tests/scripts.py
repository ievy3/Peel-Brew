#!/usr/bin/env python3
"""Rules of the database and package scripts, on a throwaway copy. No network."""
import copy, json, pathlib, shutil, subprocess, sys, tempfile
ROOT = pathlib.Path(__file__).resolve().parent.parent
bad = good = 0


def check(ok, what):
    global bad, good
    good, bad = good + bool(ok), bad + (not ok)
    if not ok: print('FAIL', what)


with tempfile.TemporaryDirectory() as t:
    t = pathlib.Path(t)
    for d in ('scripts', 'src', 'packaging', 'assets', 'third_party'): shutil.copytree(ROOT / d, t / d)
    shutil.copytree(ROOT / 'database/source', t / 'database/source')
    for f in ('LICENSE', 'THIRD_PARTY.md', 'database/LICENSE'): shutil.copy(ROOT / f, t / f)
    images = t / 'database/generated/images'; images.mkdir(parents=True)
    (t / 'database/compatibility').mkdir()
    record = t / 'database/source/games/stackmill.json'
    ports = {p.stem: json.loads(p.read_text(encoding='utf-8')) for p in (t / 'database/source/games').glob('*.json')}
    ports = {k: v for k, v in ports.items() if v.get('port')}
    for k in ports: (t / f'database/source/games/{k}.json').unlink()         # back for their own checks at the end
    game = json.loads(record.read_text(encoding='utf-8'))
    for p in (t / 'database/source/games').glob('*.json'):
        for k, v in (json.loads(p.read_text(encoding='utf-8')).get('images') or {}).items():
            if v: (images / f'{p.stem}-{k}.png').write_bytes(b'png')
    for k in ('icon', 'screenshot'): (images / f'devilutionx-{k}.png').write_bytes(b'png')
    ok = dict(id='stackmill', version='v0.5.0', sha256=game['pin']['sha256'], peel='0.2.10', device='A', os='0.8.0', date='2026-12-01',
              launch=True, reached='gameplay', controls=True, graphics=True, sound=True, issues={}, grade='playable', played='a whole match')
    said = dict.fromkeys(('en', 'ko', 'zh-cn', 'zh-hant'), 'x')

    def run(script, *args): return subprocess.run([sys.executable, t / 'scripts' / script, *args], capture_output=True, text=True, encoding='utf-8')
    def build(*results, args=()):
        (t / 'database/compatibility/a.json').write_text(json.dumps({'results': results}))
        r = run('pbdb.py', 'build', *args)
        return r, json.loads((t / 'database/generated/catalog.json').read_text(encoding='utf-8'))['games'] if r.returncode == 0 and not args else []

    r, games = build(ok); check([g['id'] for g in games] == ['stackmill'] and len(games[0]['images']) == 2, 'a tested game is built: ' + r.stderr)
    online = t / 'database/online/v1'
    (t / 'program').write_bytes(b'\x7fELF'.ljust(18, b'\0') + b'\xb7\0' + b'0.1.0-dev')
    built = t / 'database/generated/catalog.json'
    first = json.loads(built.read_text(encoding='utf-8'))
    check(run('pbdb.py', 'publish').returncode == 0 and (online / 'catalog.json').read_bytes() == built.read_bytes(), 'publish')
    check(sorted(p.name for p in (online / 'images').iterdir()) == sorted(first['pictures']) == ['stackmill-icon.png', 'stackmill-screenshot.png'], 'published pictures')
    build(ok); check(built.read_bytes() == (online / 'catalog.json').read_bytes(), 'nothing new: the same list')
    run('pbdb.py', 'build', '--app', '0.2.0'); later = json.loads(built.read_text(encoding='utf-8'))
    check(later['app'] == '0.2.0' and later['revision'] > first['revision'] and later['content'] == first['content'], 'news of a new store')
    check(run('pbdb.py', 'build', '--app', 'x y').returncode, 'bad app version')
    (images / 'stackmill-icon.png').write_bytes(b'new'); check(run('pbdb.py', 'publish').returncode, 'a picture changed after the build')
    check('changed since the build' in run('package.py', t / 'program', '--out', t / 'out').stderr, 'no package with another picture')
    build(ok); check(json.loads(built.read_text(encoding='utf-8'))['content'] != first['content'], 'a new picture is a new list')
    check(run('pbdb.py', 'publish').returncode == 0 and (online / 'images/stackmill-icon.png').read_bytes() == b'new', 'the new picture is published')
    newest = json.loads(built.read_text(encoding='utf-8'))['revision']
    (online / 'catalog.json').write_text(json.dumps(first), encoding='utf-8'); (images / 'stackmill-icon.png').write_bytes(b'png')
    build(ok); check(json.loads(built.read_text(encoding='utf-8'))['revision'] > newest, 'taking a published list back needs a higher revision')
    program = t / 'program'; program.write_bytes(b'\x7fELF'.ljust(18, b'\0') + b'\xb7\0' + b'0.1.0-dev')
    z = run('package.py', program, '--out', t / 'out'); check(z.returncode == 0, 'package: ' + z.stderr)
    import zipfile
    names = zipfile.ZipFile(next((t / 'out').glob('*.zip'))).namelist()
    check('store/apps/peelbrew/database/images/stackmill-icon.png' in names, 'game images are packaged')
    check(all(n.startswith('store/') for n in names) and sum('tiles' in n for n in names) == 3, 'only our entries')

    for why, change in {'title screen only': dict(reached='title'), 'no graphics': dict(graphics=False), 'no note': dict(played=''), 'bad date': dict(date='2026-9-01'),
                        'impossible date': dict(date='2026-02-31'), 'partial without play': dict(grade='partial', reached='title', issues=said),
                        'partial without issues': dict(grade='partial'), 'issues in one language': dict(issues={'en': 'x'})}.items():
        check(build({**ok, **change})[0].returncode, why)
    broken = {**ok, 'grade': 'broken', 'reached': 'none', 'launch': False, 'issues': said}
    check(build(ok, broken)[0].returncode, 'the worse of two results of one day counts')
    check(build(broken, {**ok, 'device': 'B', 'date': '2026-12-05'})[0].returncode, 'broken on one device is not playable')
    check(build(broken, {**ok, 'date': '2026-12-05'})[0].returncode == 0, 'a later result replaces an older one')
    check(build({**ok, 'sha256': '0' * 64})[0].returncode and not (t / 'database/generated/catalog.json').exists(), 'a result for another file does not count')
    check(build(args=('--include-untested',))[0].returncode == 0 and not (t / 'database/generated/catalog.json').exists(), 'a test catalogue is a separate file')
    check(run('package.py', program, '--out', t / 'out').returncode, 'no release without tested games')
    check('-TEST-' in run('package.py', program, '--out', t / 'out', '--test-build').stdout, 'a test package says so')

    def edited(change):
        g = copy.deepcopy(game); change(g); record.write_text(json.dumps(g), encoding='utf-8')
        out = build(ok); record.write_text(json.dumps(game), encoding='utf-8'); return out
    check(edited(lambda g: g['images'].update(icon=None, screenshot=None))[1][0]['images'] == {}, 'withdrawn images are gone')
    check(edited(lambda g: g['images'].update(icon={'file': '../../LICENSE', 'license': 'x', 'basis': 'x'}))[0].returncode, 'own image outside the folder')
    (t / 'database/source/own.png').write_bytes(b'x')
    check(edited(lambda g: g['images'].update(icon={'file': 'own.png', 'license': 'x', 'basis': 'x'}))[0].returncode == 0, 'own image')
    check(edited(lambda g: g['pin'].update(url='https://evil.example/a.3dsx'))[0].returncode, 'foreign address')
    check(edited(lambda g: g.update(install_name='../a.3dsx'))[0].returncode, 'unsafe name')

    def port(change):
        g = copy.deepcopy(ports['devilutionx']); change(g)
        p = t / 'database/source/games/devilutionx.json'; p.write_text(json.dumps(g), encoding='utf-8')
        out = build(ok); p.unlink(); return out
    r, games = port(lambda g: None)
    check([g['id'] for g in games] == ['devilutionx', 'stackmill'] and games[0]['port']['is'] and games[0]['compat']['grade'] == 'untested', 'a port is listed as untested: ' + r.stderr)
    z = run('package.py', program, '--out', t / 'out'); check(z.returncode == 0, 'a release may hold untested ports: ' + z.stderr)
    for why, change in {'port without files': lambda g: g['port'].update(files=''), 'port outside the games card': lambda g: g['port'].update(folder='../x'),
                        'extra data without a name': lambda g: g['port'].update(original=''), 'extra data outside ports': lambda g: g.pop('port')}.items():
        check(port(change)[0].returncode, why)
print(f'scripts: {good} passed, {bad} failed')
sys.exit(bool(bad))
