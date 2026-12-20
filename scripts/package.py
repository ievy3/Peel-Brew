#!/usr/bin/env python3
"""Make the BananaOS ZIP from a device build and the built catalogue. The same input gives the same bytes.

usage: package.py DEVICE_PROGRAM [--out release]
The ZIP is unpacked at the root of card 1's data partition. Its entries may only be under store/.
"""
import argparse, hashlib, json, pathlib, re, struct, sys, zipfile, zlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
APP = 'store/apps/peelbrew'
TILE = 'store/tiles/Peel Brew 3DS.sh'
ART = 'store/tiles/media/{}/Peel Brew 3DS.png'


def png_rgba(data):
    """Pixels of our own 8-bit, non-interlaced palette or RGBA PNG, without any imaging library."""
    at, idat, plte, trns = 8, b'', b'', b''
    while at < len(data):
        n, kind = struct.unpack('>I4s', data[at:at + 8])
        body = data[at + 8:at + 8 + n]
        if kind == b'IHDR': w, h, depth, colour, _, _, lace = struct.unpack('>IIBBBBB', body)
        elif kind == b'IDAT': idat += body
        elif kind == b'PLTE': plte = body
        elif kind == b'tRNS': trns = body
        at += 12 + n
    assert depth == 8 and colour in (3, 6) and not lace
    bpp = 1 if colour == 3 else 4
    raw, prev, rows = zlib.decompress(idat), bytearray(w * bpp), []
    for y in range(h):
        start = y * (w * bpp + 1)
        f, line = raw[start], bytearray(raw[start + 1:start + 1 + w * bpp])
        for i in range(len(line)):
            a = line[i - bpp] if i >= bpp else 0
            b, c = prev[i], prev[i - bpp] if i >= bpp else 0
            if f == 1: line[i] = line[i] + a & 255
            elif f == 2: line[i] = line[i] + b & 255
            elif f == 3: line[i] = line[i] + (a + b) // 2 & 255
            elif f == 4:
                p = a + b - c
                line[i] = line[i] + min((abs(p - a), 0, a), (abs(p - b), 1, b), (abs(p - c), 2, c))[2] & 255
        prev = line
        if colour == 6: rows.append([tuple(line[i:i + 4]) for i in range(0, len(line), 4)])
        else: rows.append([(*plte[v * 3:v * 3 + 3], trns[v] if v < len(trns) else 255) for v in line])
    return rows


def tile_art(icon, zoom=4, pad=5):
    """The approved icon enlarged by whole pixels, with the same empty edge as the Peel 3DS tile (296x296)."""
    rows = png_rgba(icon)
    side = len(rows) + pad * 2
    clear = (0, 0, 0, 0)
    grid = [[clear] * side for _ in range(pad)] + [[clear] * pad + r + [clear] * pad for r in rows] + [[clear] * side for _ in range(pad)]
    raw = b''.join((b'\0' + b''.join(bytes(p) * zoom for p in r)) * zoom for r in grid)
    chunk = lambda k, d: struct.pack('>I', len(d)) + k + d + struct.pack('>I', zlib.crc32(k + d))
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', side * zoom, side * zoom, 8, 6, 0, 0, 0)) +
            chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('program', type=pathlib.Path)
    ap.add_argument('--test-build', action='store_true', help='take the catalogue with untested games; the ZIP says TEST')
    ap.add_argument('--out', type=pathlib.Path, default=ROOT / 'release')
    a = ap.parse_args()
    version = re.search(r'"(.+)"', (ROOT / 'src/version.h').read_text()).group(1)
    program = a.program.read_bytes()
    if program[:4] != b'\x7fELF' or program[18:20] != b'\xb7\0': sys.exit('not an aarch64 program')
    if version.encode() not in program: sys.exit('the program is another version')

    entries = {}                        # name: (bytes, mode)
    add = lambda name, data, mode=0o644: entries.__setitem__(name, (data, mode))
    text = lambda p: p.read_bytes().replace(b'\r\n', b'\n')
    add(f'{APP}/peel-brew', program, 0o755)
    add(TILE, text(ROOT / 'packaging/Peel Brew 3DS.sh'), 0o755)
    icon = (ROOT / 'assets/icons/Peel-Brew-3DS-64.png').read_bytes()
    for kind in ('box', 'label'): add(ART.format(kind), tile_art(icon))
    for p in sorted((ROOT / 'assets/images').glob('*.png')): add(f'{APP}/images/{p.name}', p.read_bytes())
    if entries[f'{APP}/images/icon.png'][0] != icon: sys.exit('assets/images/icon.png is not the approved icon')
    add(f'{APP}/fonts/NotoSansKR-600.ttf', (ROOT / 'assets/fonts/NotoSansKR-600.ttf').read_bytes())

    built = ROOT / 'database/generated'
    source = built / ('catalog-test.json' if a.test_build else 'catalog.json')
    catalog = json.loads(source.read_text(encoding='utf-8'))
    add(f'{APP}/database/catalog.json', source.read_bytes())
    for g in catalog['games']:
        if g['compat']['grade'] not in (('playable', 'partial', 'untested') if g['port'] else ('playable', 'partial')) and not a.test_build: sys.exit(f"{g['id']} is {g['compat']['grade']}: not for a release")
        for kind, name in g['images'].items():
            if kind not in ('icon', 'screenshot') or name != f"{g['id']}-{kind}.png": sys.exit(f'bad image name: {name}')
            data = (built / 'images' / name).read_bytes()
            if hashlib.sha256(data).hexdigest() != catalog['pictures'][name]['sha256']: sys.exit(f'{name} changed since the build: run pbdb.py build again')
            add(f'{APP}/database/images/{name}', data)

    add(f'{APP}/licenses/LICENSE.txt', text(ROOT / 'LICENSE'))
    add(f'{APP}/licenses/GAME-LIST-GPL-3.0.txt', text(ROOT / 'database/LICENSE'))
    add(f'{APP}/licenses/THIRD_PARTY.md', text(ROOT / 'THIRD_PARTY.md'))
    add(f'{APP}/licenses/BananaLinux-MIT.txt', text(ROOT / 'third_party/banana/LICENSE'))
    add(f'{APP}/licenses/NotoSansKR-OFL.txt', text(ROOT / 'assets/fonts/NotoSansKR-OFL.txt'))

    a.out.mkdir(parents=True, exist_ok=True)
    target = a.out / f"Peel-Brew-3DS-v{version}{'-TEST' if a.test_build else ''}-BananaOS-aarch64.zip"
    part = target.with_suffix('.part')
    with zipfile.ZipFile(part, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name in sorted(entries):
            data, mode = entries[name]
            if not name.startswith('store/') or '..' in name or name.lower() in {n.lower() for n in entries if n != name}: sys.exit(f'bad entry: {name}')
            info = zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0))
            info.create_system = 3
            info.external_attr = (0o100000 | mode) << 16
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, data)
    part.replace(target)
    digest = hashlib.sha256(target.read_bytes()).hexdigest()
    (a.out / 'SHA256SUMS').write_text(f'{digest}  {target.name}\n', newline='\n')
    print(f"{target.name}: {len(entries)} files, {target.stat().st_size} bytes, {len(catalog['games'])} games\n{digest}")


if __name__ == '__main__': main()
