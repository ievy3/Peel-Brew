#!/usr/bin/env python3
"""Cards and a catalogue for the PC renders. usage: fixture.py FOLDER PORT"""
import hashlib, json, pathlib, shutil, sys
tmp, port = pathlib.Path(sys.argv[1]), sys.argv[2]
body = bytearray((i * 31 + i // 251) & 255 for i in range(3000000)); body[0:4] = b'3DSX'
v2 = bytearray((i * 31 + i // 251) & 255 for i in range(2000000)); v2[0:4] = b'3DSX'
sha = lambda b: hashlib.sha256(b).hexdigest()
gen = pathlib.Path('database/generated')
shutil.copytree(gen, tmp / 'assets/database')
cat = json.loads((gen / 'catalog-test.json').read_text(encoding='utf-8'))
by = {g['id']: g for g in cat['games']}
def serve(id, path, data):
    by[id].update(url=f'https://localhost:{port}{path}', size=len(data), sha256=sha(data))
serve('stackmill', '/ui-slow', body); serve('3delf', '/404', body); serve('mars3ds', '/ok', body); serve('ludo3ds', '/v2', v2)
grades = ['playable', 'partial', 'broken', 'untested']
issue = {'en': 'The score text disappears after a while.', 'ko': '시간이 지나면 점수 글자가 사라집니다.', 'zh-cn': '过一段时间后分数文字会消失。', 'zh-hant': '過一段時間後分數文字會消失。'}
for i, g in enumerate(cat['games']):
    if i % 4 != 3:
        g['compat'] = {'grade': grades[i % 4], 'peel': '0.2.10', 'device': 'RG DS Plus', 'os': '0.8.1', 'date': '2026-12-19', 'issues': issue if i % 4 else {}}
g = json.loads(json.dumps(by['mars3ds']))
g.update(id='old-port', title='An old game, ported', file='Old Port.3dsx', compat={'grade': 'untested'}, images={})
g['port'] = {'is': True, 'original': 'An Old Commercial Game (PC)', 'files': 'GAME.DAT, MUSIC.DAT', 'folder': 'peel/save/Azahar/sdmc/3ds/oldport',
             'setup': {'en': 'Convert the music with the tool from the project page first.', 'ko': '먼저 프로젝트 페이지의 도구로 음악을 변환하세요.',
                       'zh-cn': '请先用项目页面的工具转换音乐。', 'zh-hant': '請先用專案頁面的工具轉換音樂。'}}
cat['games'].append(g)
(tmp / 'assets/database/catalog.json').write_text(json.dumps(cat, ensure_ascii=False), encoding='utf-8')
home = tmp / 'cards/data/roms/3ds/Homebrew'; home.mkdir(parents=True)
(tmp / 'cards/run/sd2/roms/3ds').mkdir(parents=True); (tmp / 'cards/run/banana/sd2').mkdir(parents=True)
(tmp / 'cards/run/banana/sd2/roms').write_text('/run/sd2/roms\n')
def record(id, data, version):
    g = by[id]; (home / g['file']).write_bytes(data)
    return {'id': id, 'title': g['title'], 'version': version, 'file': g['file'], 'size': len(data), 'mtime': 0, 'sha256': sha(data), 'installed': '2026-12-19'}
files = [record('mars3ds', body, by['mars3ds']['version']), record('ludo3ds', body, 'v0.3.0')]
(home / '.peel-brew.json').write_text(json.dumps({'schema': 1, 'files': files}))
(home / 'My own homebrew with a rather long file name 한글 测试.3dsx').write_bytes(b'3DSX' + bytes(5000))

# A newer list with one more game and news of a newer store, read when a render asks for it
new = json.loads(json.dumps(by['mars3ds']))
new.update(id='brand-new', title='A brand new game', file='Brand New.3dsx', images={'icon': 'brand-new-icon.png'}, released='2027-01-01')
picture = (gen / 'images/mars3ds-icon.png').read_bytes()
(tmp / 'list/images').mkdir(parents=True)
(tmp / 'list/images/brand-new-icon.png').write_bytes(picture)
later = {**cat, 'revision': cat['revision'] + 1, 'version': '2027.01.01', 'app': '0.2.0', 'games': cat['games'] + [new],
         'pictures': {**cat['pictures'], 'brand-new-icon.png': {'sha256': sha(picture), 'size': len(picture)}}}
(tmp / 'list/catalog.json').write_text(json.dumps(later, ensure_ascii=False), encoding='utf-8')
