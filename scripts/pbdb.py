#!/usr/bin/env python3
"""Peel Brew 3DS database tool. Standard library only, except `images` (Pillow).

  fetch       download Universal-DB's full.json and keep the 3DS games (database/source/universal-db.json)
  filter      list candidate games and changes upstream that need a review
  licenses    check that every LICENSE file, at the pinned release, is still the text we read (--pin ID after reading it)
  urls        check that every pinned download still answers with the pinned size
  checksums   download pinned files and compare SHA-256 (--pin ID records a reviewed file for the first time)
  compat      validate and merge the compatibility records
  images      fetch and convert licensed icons and screenshots, each pinned to a commit and a SHA-256 (--pin ID)
  build       write database/generated/catalog.json for the app package
              (--include-untested writes catalog-test.json, for tests only)
  publish     copy the built list to database/online, where installed stores look for it after a push
  all         licenses, urls, checksums, compat, images, build

Three kinds of data never mix: the upstream snapshot (replaced by fetch), our records in source/games and
our test results in compatibility/. fetch only ever writes the snapshot. Nothing here runs a UniStore script
or a downloaded program.
"""
import argparse, datetime, hashlib, json, os, pathlib, re, subprocess, sys, urllib.error, urllib.parse, urllib.request
from concurrent.futures import ThreadPoolExecutor

ROOT = pathlib.Path(__file__).resolve().parent.parent
DB = ROOT / 'database'
SNAPSHOT = DB / 'source' / 'universal-db.json'
GAMES = DB / 'source' / 'games'
COMPAT = DB / 'compatibility'
OUT = DB / 'generated'
ONLINE = DB / 'online' / 'v1'            # what installed stores read; its address is in src/database/catalog.h
CACHE = ROOT / 'build' / 'db-cache'
FULL = 'https://db.universal-team.net/data/full.json'
AGENT = 'peel-brew-db/0.1'
MAX_FILE = 128 * 1024 * 1024             # the app refuses anything larger as well (src/download)
LANGS = ('en', 'ko', 'zh-cn', 'zh-hant')
CATEGORIES = ('arcade', 'board', 'card', 'idle', 'platformer', 'puzzle', 'shooter', 'strategy', 'adventure', 'racing', 'rpg')
SDMC = 'peel/save/Azahar/sdmc'          # on SD card 1: what a homebrew sees as its own SD card in Peel 3DS
GRADES = ('playable', 'partial', 'broken', 'untested')
# where a pinned URL may point, and where those hosts may redirect to
SOURCES = ('github.com',)
REDIRECTS = SOURCES + ('release-assets.githubusercontent.com', 'objects.githubusercontent.com')
IMAGES = ('raw.githubusercontent.com',)
KEEP = ('slug', 'title', 'author', 'version', 'updated', 'created', 'description', 'categories', 'license',
        'license_name', 'github', 'source', 'download_page', 'llm_generation')
LICENSE_TEXT = {
    'MIT': ('Permission is hereby granted, free of charge',),
    'GPL-3.0-only': ('GNU GENERAL PUBLIC LICENSE', 'Version 3'),
    'GPL-3.0-or-later': ('GNU GENERAL PUBLIC LICENSE', 'Version 3'),
    'GPL-2.0-or-later': ('GNU GENERAL PUBLIC LICENSE', 'Version 2'),
    'GPL-2.0-only': ('GNU GENERAL PUBLIC LICENSE', 'Version 2'),
    'Apache-2.0': ('Apache License', 'Version 2.0'),
    'CC-BY-NC-SA-4.0': ('NonCommercial-ShareAlike 4.0',),
    'Sustainable-Use-1.0': ('Sustainable Use License',),
    'RSDK-NC': ('DECOMPILATION SOURCE CODE LICENSE',),
}
NONCOMMERCIAL = ('CC-BY-NC-SA-4.0', 'Sustainable-Use-1.0', 'RSDK-NC')     # ports only; the store is free of charge


NOT_PLAIN = ('affero', 'lesser', 'library general', 'commons clause', 'non-commercial', 'noncommercial')   # in the title lines


class Fail(Exception):
    pass


def iso_day(text):
    if not re.fullmatch(r'\d{4}-\d\d-\d\d', str(text)):
        raise Fail(f'not a date: {text}')
    try:
        day = datetime.date.fromisoformat(text)
    except ValueError:
        raise Fail(f'not a date: {text}')
    if day > datetime.date.today() + datetime.timedelta(days=1):
        raise Fail(f'a date in the future: {text}')
    return text


def check_url(url, hosts):
    u = urllib.parse.urlsplit(url)
    if u.scheme != 'https' or u.hostname not in hosts or u.port or u.username:
        raise Fail(f'address not allowed: {url.split("?")[0]}')
    return url


class Redirects(urllib.request.HTTPRedirectHandler):
    def __init__(self, hosts):
        self.hosts = hosts

    def redirect_request(self, req, fp, code, msg, headers, newurl):
        check_url(newurl, self.hosts)
        return super().redirect_request(req, fp, code, msg, headers, newurl)


def request(url, hosts, redirects=None, method='GET'):
    check_url(url, hosts)
    opener = urllib.request.build_opener(Redirects(redirects or hosts))
    return opener.open(urllib.request.Request(url, method=method, headers={'User-Agent': AGENT}), timeout=60)


def read_limited(url, hosts, limit, redirects=None):
    with request(url, hosts, redirects) as r:
        data = r.read(limit + 1)
    if len(data) > limit:
        raise Fail(f'larger than {limit} bytes: {url}')
    return data


def write(path, text):
    """Replace a file in one step, so a stopped run never leaves half of one."""
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_name(path.name + '.tmp')
    if isinstance(text, bytes):
        tmp.write_bytes(text)
    else:
        tmp.write_text(text, encoding='utf-8', newline='\n')
    os.replace(tmp, path)


def dump(path, value):
    write(path, json.dumps(value, ensure_ascii=False, indent=2) + '\n')


def load(path):
    return json.loads(path.read_text(encoding='utf-8'))


def valid_name(name):
    """A file name that is safe on exFAT and stays inside its folder."""
    return (re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9 ._'()+-]{0,79}\.3dsx", name) is not None and '..' not in name)


def validate(g, path):
    where = path.name
    def need(ok, what):
        if not ok:
            raise Fail(f'{where}: {what}')
    need(g.get('id') == path.stem and re.fullmatch(r'[a-z0-9][a-z0-9-]{0,63}', g['id']), 'id must match the file name')
    need(valid_name(g.get('install_name', '')), 'unsafe install_name')
    need(g.get('category') in CATEGORIES, 'unknown category')
    for lang in LANGS:
        need(g.get('description', {}).get(lang, '').strip(), f'description {lang} missing')
    need(g.get('license', {}).get('spdx') in LICENSE_TEXT, 'licence not in the reviewed set')
    need(g['license']['spdx'] not in NONCOMMERCIAL or g.get('port'), 'a non-commercial licence is accepted for ports only')
    check_url(g['page'], SOURCES)
    check_url(g['license']['url'], SOURCES)
    need(isinstance(g.get('extra_data'), bool), 'extra_data must be true or false')
    need('universal_db' in g, 'universal_db must be a slug, or null for a game found elsewhere')
    need(isinstance(g.get('sound', False), bool), 'sound: true when the game asks for 3ds/dspfirm.cdc')
    port = g.get('port')
    need(not g['extra_data'] or port, 'only a port may need extra data')
    if port:
        need(g['extra_data'] == bool(port.get('original')), 'a port that needs the original game must say which, and only then')
        if g['extra_data']:
            need(port.get('files', '').strip(), 'port: files missing')
            need(re.fullmatch(re.escape(SDMC) + r"(/[A-Za-z0-9 ._'-]+)*", port.get('folder', '')) and '..' not in port['folder'], 'port: unsafe folder')
        setup = port.get('setup') or {}
        need(not setup or all(setup.get(k, '').strip() for k in LANGS), 'port: setup must be empty or given in every language')
    for im in (g.get('images') or {}).values():
        if im:
            need(('url' in im) != ('file' in im), 'an image needs either url or file')
            need(im.get('license') and im.get('basis'), 'image without a licence basis')
            if 'url' in im:
                check_url(im['url'], IMAGES)
            else:
                own = (DB / 'source' / im['file']).resolve()
                need(own.is_relative_to((DB / 'source').resolve()) and own.is_file(), 'image file missing or outside database/source')
    need(set(g.get('images') or {}) <= {'icon', 'screenshot'}, 'unknown kind of image')
    pin = g.get('pin')
    if pin:
        check_url(pin['url'], SOURCES)
        need(pin['url'].startswith(g['page'] + '/releases/download/'), 'pin is not a release file of the project page')
        need(pin['url'].lower().endswith('.3dsx'), 'pin is not a .3dsx')
        need(re.fullmatch(r'[0-9a-f]{64}', pin['sha256']), 'bad sha256')
        need(isinstance(pin['size'], int) and 0 < pin['size'] <= MAX_FILE, 'bad size')
        need(pin.get('version'), 'version missing')
        iso_day(pin.get('released'))
    return g


def games():
    out = [validate(load(p), p) for p in sorted(GAMES.glob('*.json'))]
    names = [g['install_name'].lower() for g in out]
    if len(set(names)) != len(names):
        raise Fail('two records share an install_name')
    return out


def upstream():
    if not SNAPSHOT.exists():
        raise Fail('no snapshot yet: run fetch')
    return {a['slug']: a for a in load(SNAPSHOT)['apps']}


def each(items, work):
    """Run work(item) for all items, a few at a time; print each result; fail at the end if any failed."""
    def one(item):
        try:
            return item, work(item), None
        except (Fail, OSError, KeyError, ValueError) as e:
            return item, None, f'{type(e).__name__}: {e}'
    bad = 0
    with ThreadPoolExecutor(4) as pool:
        for item, result, error in pool.map(one, items):
            bad += error is not None
            print(f"{'FAIL' if error else 'ok  '} {item['id']:<22} {error or result}")
    if bad:
        raise Fail(f'{bad} of {len(items)} failed')


def cmd_fetch(a):
    raw = read_limited(FULL, ('db.universal-team.net',), 32 * 1024 * 1024)
    apps = []
    for app in json.loads(raw):
        if '3DS' not in app.get('systems', []) or 'game' not in (app.get('categories') or []):
            continue
        files = {n: {'size': d['size'], 'url': d['url']} for n, d in (app.get('downloads') or {}).items()
                 if n.lower().endswith('.3dsx')}
        if files:
            apps.append({**{k: app[k] for k in KEEP if app.get(k) is not None}, 'downloads': files})
    if len(apps) < 20:
        raise Fail(f'only {len(apps)} games: the upstream format may have changed, snapshot kept')
    apps.sort(key=lambda x: x['slug'])
    dump(SNAPSHOT, {'source': FULL, 'credit': 'Data from Universal-DB by Universal-Team',
                    'project': 'https://github.com/Universal-Team/db', 'license': 'GPL-3.0',
                    'fetched': datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ'),
                    'sha256': hashlib.sha256(raw).hexdigest(), 'apps': apps})
    print(f'{len(apps)} 3DS games with a .3dsx kept')


def cmd_filter(a):
    up, ours, held = upstream(), games(), {}
    if (DB / 'source' / 'held.json').exists():      # our own notes on reviewed games, not in the repository
        held = load(DB / 'source' / 'held.json')
    known = {g['universal_db']: g for g in ours if g['universal_db']}
    for slug, app in up.items():
        g = known.get(slug)
        if g is None:
            why = held.get(slug) or ('no licence' if not app.get('license') else
                                     'several files' if len(app['downloads']) > 1 else 'needs a review')
            print(f'{"held" if slug in held else "new ":<5}{slug:<32}{app.get("license") or "-":<14}{why}')
            continue
        pin = g['pin']
        urls = [g['page'] + '/' + '/'.join(d['url'].split('/')[5:]) for d in app['downloads'].values()]
        print(f"{'ours' if pin and pin['url'] in urls else 'DIFF':<5}{slug:<32}{app.get('license') or '-':<14}"
              f"{'up to date' if pin and pin['url'] in urls else 'review ' + app.get('version', '?')}")
    for slug in known.keys() - up.keys():
        print(f'GONE {slug}: no longer in Universal-DB')


def cmd_licenses(a):
    def work(g):
        lic, repo = g['license'], g['page'].split('github.com/')[1]
        name = lic['url'].rsplit('/', 1)[1]
        ref = lic.get('ref') or g['pin']['url'].split('/releases/download/')[1].split('/')[0]
        raw = read_limited(f'https://raw.githubusercontent.com/{repo}/{ref}/{name}', IMAGES, 1 << 20)
        text, digest = raw.decode('utf-8', 'replace').lower(), hashlib.sha256(raw).hexdigest()
        missing = [t for t in LICENSE_TEXT[lic['spdx']] if t.lower() not in text]
        # The GPL texts mention their relatives further down, so only the top of the file tells which one it is.
        if missing or (lic['spdx'] not in NONCOMMERCIAL and any(w in text[:400] for w in NOT_PLAIN)) or 'commons clause' in text:
            raise Fail(f'{name} does not read as {lic["spdx"]}')
        if a.pin:
            if a.pin != ['all'] and g['id'] not in a.pin:
                return 'not asked for'
            if lic.get('sha256') and lic['sha256'] != digest and not a.replace:
                raise Fail('another text is pinned; use --replace after reading the new one')
            path = GAMES / (g['id'] + '.json')
            lic['sha256'] = digest
            dump(path, g)
        if lic.get('sha256') != digest:
            raise Fail('not the licence text that was reviewed')
        return f"{lic['spdx']} at {ref}"
    each(games(), work)


def pinned():
    out = [g for g in games() if g['pin']]
    if not out:
        raise Fail('no pinned files')
    return out


def cmd_urls(a):
    def work(g):
        with request(g['pin']['url'], SOURCES, REDIRECTS, 'HEAD') as r:
            size = int(r.headers.get('Content-Length') or -1)
        if size != g['pin']['size']:
            raise Fail(f'size is {size}, pinned {g["pin"]["size"]}')
        return f'{size} bytes'
    each(pinned(), work)


def inspect(data):
    """The .3dsx header, as far as we can judge a file without running it."""
    if len(data) < 32 or data[:4] != b'3DSX':
        raise Fail('not a .3dsx file')
    header = int.from_bytes(data[4:6], 'little')
    smdh = header >= 44 and data[int.from_bytes(data[32:36], 'little'):][:4] == b'SMDH'
    return 'SMDH' if smdh else 'no SMDH'


def cmd_checksums(a):
    CACHE.mkdir(parents=True, exist_ok=True)
    if a.pin:
        up = upstream()
        def pin(g):
            if not g['universal_db']:
                raise Fail('not in Universal-DB: pin by hand')
            app = up[g['universal_db']]
            if g['pin'] and not a.replace:
                raise Fail('already pinned; use --replace after reviewing the new release')
            if len(app['downloads']) != 1:
                raise Fail('more than one .3dsx: pin by hand')
            (url, size), = [(d['url'], d['size']) for d in app['downloads'].values()]
            data = read_limited(url, SOURCES, MAX_FILE, REDIRECTS)
            if len(data) != size:
                raise Fail(f'size is {len(data)}, Universal-DB says {size}')
            kind = inspect(data)
            path = GAMES / (g['id'] + '.json')
            g['pin'] = {'version': app['version'], 'released': app['updated'][:10], 'url': url, 'size': size,
                        'sha256': hashlib.sha256(data).hexdigest(),
                        'reviewed': datetime.date.today().isoformat()}
            validate(g, path)
            write(CACHE / (g['id'] + '.3dsx'), data)
            dump(path, g)
            return f"{g['pin']['sha256'][:16]}… {size} bytes, {kind}"
        wanted = [g for g in games() if a.pin == ['all'] or g['id'] in a.pin]
        return each(wanted, pin)
    def work(g):
        data = read_limited(g['pin']['url'], SOURCES, MAX_FILE, REDIRECTS)
        if len(data) != g['pin']['size'] or hashlib.sha256(data).hexdigest() != g['pin']['sha256']:
            raise Fail('the file changed upstream: do not ship, review it')
        write(CACHE / (g['id'] + '.3dsx'), data)
        return 'sha256 matches, ' + inspect(data)
    each(pinned(), work)


def compat():
    """One result per game: the latest of each device, then the worst of them. Other builds of a game do not count."""
    ids = {g['id']: g for g in games()}
    rank = {'playable': 0, 'untested': 1, 'partial': 2, 'broken': 3}
    latest = {}
    for path in sorted(COMPAT.glob('*.json')):
        for r in load(path)['results']:
            where = f"{path.name}: {r.get('id')}"
            def need(ok, what):
                if not ok:
                    raise Fail(f'{where}: {what}')
            need(r.get('id') in ids, 'unknown game')
            need(r.get('grade') in GRADES, 'unknown grade')
            for key in ('version', 'sha256', 'peel', 'device', 'os', 'date', 'launch', 'reached', 'controls', 'graphics', 'sound', 'issues'):
                need(key in r, f'{key} missing')
            iso_day(r['date'])
            need(r['reached'] in ('none', 'title', 'gameplay'), 'reached must be none, title or gameplay')
            need(isinstance(r['issues'], dict) and (not r['issues'] or all(r['issues'].get(k, '').strip() for k in LANGS)),
                 'issues must be empty or given in every language')
            if r['grade'] == 'playable':
                need(r['launch'] is True and r['controls'] is True and r['graphics'] is True and r['reached'] == 'gameplay' and r.get('played'),
                     'playable needs working controls and graphics in real play, and a note on what was played')
            if r['grade'] == 'partial':
                need(r['launch'] is True and r['reached'] == 'gameplay' and r['issues'], 'partial needs real play and its problems')
            pin = ids[r['id']]['pin']
            if not pin or r['sha256'] != pin['sha256']:
                continue
            key = (r['id'], r['device'])
            old = latest.get(key)
            if not old or (r['date'], rank[r['grade']]) > (old['date'], rank[old['grade']]):
                latest[key] = r
    best = {}
    for (game, _), r in sorted(latest.items()):
        if game not in best or rank[r['grade']] > rank[best[game]['grade']]:
            best[game] = r
    return best


def cmd_compat(a):
    best = compat()
    for g in games():
        r = best.get(g['id'])
        print(f"{g['id']:<22}{r['grade'] if r else 'untested':<10}{(r['device'] + ', Peel ' + r['peel']) if r else ''}")


def pin_image(im):
    """Point the address at the commit its branch is on now."""
    owner, repo, ref, rest = urllib.parse.urlsplit(im['url']).path[1:].split('/', 3)
    if not re.fullmatch(r'[0-9a-f]{40}', ref):
        seen = subprocess.run(['git', 'ls-remote', f'https://github.com/{owner}/{repo}', 'HEAD' if ref == 'HEAD' else f'refs/heads/{ref}'],
                              capture_output=True, text=True, timeout=60, check=True).stdout.split()
        if not seen:
            raise Fail(f'no branch {ref}')
        im['url'] = f'https://raw.githubusercontent.com/{owner}/{repo}/{seen[0]}/{rest}'


def cmd_images(a):
    from PIL import Image
    import io
    Image.MAX_IMAGE_PIXELS = 4096 * 4096
    dest = OUT / 'images'
    dest.mkdir(parents=True, exist_ok=True)
    def work(g):
        done = []
        for kind, box in (('icon', (48, 48)), ('screenshot', (400, 480))):
            im = (g.get('images') or {}).get(kind)
            target = dest / f"{g['id']}-{kind}.png"
            if not im:
                target.unlink(missing_ok=True)
                continue
            pinning = a.pin and 'url' in im and (a.pin == ['all'] or g['id'] in a.pin) and (not im.get('sha256') or a.replace)
            if im.get('file'):              # our own capture, kept in the repository
                data = (DB / 'source' / im['file']).read_bytes()
            else:
                if pinning:
                    pin_image(im)
                data = read_limited(im['url'], IMAGES, 8 << 20)
                digest = hashlib.sha256(data).hexdigest()
                if pinning:
                    im['sha256'] = digest
                    dump(GAMES / (g['id'] + '.json'), g)
                if not re.search(r'/[0-9a-f]{40}/', im['url']) or im.get('sha256') != digest:
                    raise Fail(f'{kind}: not the image that was reviewed')
            pic = Image.open(io.BytesIO(data)).convert('RGBA')
            if pic.width > box[0] or pic.height > box[1]:
                pic.thumbnail(box, Image.LANCZOS)
            buf = io.BytesIO()
            pic.save(buf, 'PNG', optimize=True)
            write(target, buf.getvalue())
            done.append(f'{kind} {pic.width}x{pic.height}')
        return ', '.join(done) or 'placeholder'
    each(games(), work)


def cmd_build(a):
    target = OUT / ('catalog-test.json' if a.include_untested else 'catalog.json')
    best, up, out = compat(), upstream(), []
    for g in games():
        r = best.get(g['id'])
        grade = r['grade'] if r else 'untested'
        why = ('no pinned file' if not g['pin'] else 'needs extra data' if g['extra_data'] else
               g.get('hold') or ('not tested' if grade == 'untested' else 'broken' if grade == 'broken' else None))
        if g.get('port') and not g.get('hold') and why in ('needs extra data', 'not tested'):
            why = 'broken' if grade == 'broken' else None      # offered as untested: we have no original game to play it with
        if why and not (a.include_untested and why == 'not tested'):
            print(f"skip {g['id']:<22}{why}")
            continue
        images = {k: f"{g['id']}-{k}.png" for k in ('icon', 'screenshot') if (g.get('images') or {}).get(k)}
        for name in images.values():
            if not (OUT / 'images' / name).is_file():
                raise Fail(f'{name} is missing: run images first')
        out.append({'id': g['id'], 'title': g['title'], 'developer': g['developer'], 'category': g['category'],
                    'description': g['description'], 'controls': g['controls'], 'players': g['players'],
                    'version': g['pin']['version'], 'released': g['pin']['released'], 'size': g['pin']['size'],
                    'sha256': g['pin']['sha256'], 'url': g['pin']['url'], 'file': g['install_name'], 'format': '3dsx',
                    'page': g['page'], 'license': g['license']['spdx'], 'license_url': g['license']['url'],
                    'extra_data': g['extra_data'], 'sound': g.get('sound', False), 'port': {'is': True, **g['port']} if g.get('port') else {}, 'images': images,
                    'compat': {'grade': grade, **({k: r[k] for k in ('peel', 'device', 'os', 'date', 'issues')} if r else {})}})
        print(f"add  {g['id']:<22}{grade}")
    if not out or not (a.include_untested or any(g['compat']['grade'] != 'untested' for g in out)):
        target.unlink(missing_ok=True)
        raise Fail('no tested game yet, so there is no catalogue')
    out.sort(key=lambda x: x['title'].lower())
    pictures = {}
    for name in sorted(n for g in out for n in g['images'].values()):
        data = (OUT / 'images' / name).read_bytes()
        pictures[name] = {'sha256': hashlib.sha256(data).hexdigest(), 'size': len(data)}
    last = load(ONLINE / 'catalog.json') if (ONLINE / 'catalog.json').is_file() else {}
    content = hashlib.sha256(json.dumps([out, pictures], ensure_ascii=False, sort_keys=True).encode()).hexdigest()[:12]
    if target.is_file() and load(target).get('revision', 0) > last.get('revision', 0):
        last = load(target)                # a list that was withdrawn here, or is not published yet: stores may have it
    app = a.app or last.get('app', '')
    if not re.fullmatch(r'(\d+\.\d+\.\d+(-[a-z0-9.]+)?)?', app):
        raise Fail(f'not an app version: {app}')
    if (content, app) == (last.get('content'), last.get('app')) and a.version in (None, last['version']):
        version, revision = last['version'], last['revision']      # nothing new: installed stores need not change
    else:
        now = datetime.datetime.now(datetime.timezone.utc)
        version = a.version or now.strftime('%Y.%m.%d')
        revision = max(int(now.strftime('%Y%m%d%H%M')), last.get('revision', 0) + 1)
    dump(target, {'schema': 1, 'version': version, 'revision': revision, 'content': content, 'app': app,
                  'license': 'GPL-3.0-or-later', 'credit': 'Data from Universal-DB by Universal-Team', 'pictures': pictures, 'games': out})
    print(f'{len(out)} games in {target.name}')


def cmd_publish(a):
    built = load(OUT / 'catalog.json')
    last = load(ONLINE / 'catalog.json') if (ONLINE / 'catalog.json').is_file() else {'revision': 0}
    if built['revision'] < last['revision']:
        raise Fail('the published list is newer: run build first')
    for name, p in built['pictures'].items():
        data = (OUT / 'images' / name).read_bytes()
        if hashlib.sha256(data).hexdigest() != p['sha256']:
            raise Fail(f'{name} changed since the build: run build again')
        if len(data) > 1 << 20:
            raise Fail(f'{name} is larger than the app accepts')
        if not (ONLINE / 'images' / name).is_file() or (ONLINE / 'images' / name).read_bytes() != data:
            write(ONLINE / 'images' / name, data)
    for p in (ONLINE / 'images').glob('*.png'):
        if p.name not in built['pictures']:
            p.unlink()
    write(ONLINE / 'catalog.json', (OUT / 'catalog.json').read_bytes())
    print(f"revision {built['revision']}: {len(built['games'])} games, {len(built['pictures'])} pictures. Stores see it once it is on GitHub.")


def cmd_all(a):
    for step in (cmd_licenses, cmd_urls, cmd_checksums, cmd_compat, cmd_images, cmd_build):
        print(f'== {step.__name__[4:]}')
        step(a)


def main():
    if hasattr(sys.stdout, 'reconfigure'):
        sys.stdout.reconfigure(encoding='utf-8')
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('command', choices=[n[4:] for n in globals() if n.startswith('cmd_')])
    p.add_argument('--pin', nargs='+', metavar='ID', help='checksums: record the current upstream file ("all" for every record)')
    p.add_argument('--replace', action='store_true', help='with --pin: replace an existing pin')
    p.add_argument('--include-untested', action='store_true', help='build: for test builds only')
    p.add_argument('--version', help='build: database version')
    p.add_argument('--app', help='build: the newest released version of the store, which older ones are told about')
    a = p.parse_args()
    try:
        globals()['cmd_' + a.command](a)
    except (Fail, urllib.error.URLError) as e:
        sys.exit(f'error: {e}')


if __name__ == '__main__':
    main()
