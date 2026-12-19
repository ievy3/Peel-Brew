#!/usr/bin/env python3
"""Runs on the device (RG DS Plus): real button and touch events, panel captures and memory readings.

usage: pad.py in:APP STEP...   APP is store, library (Peel's), game (in Peel) or menu. Every press first checks that this is
what is running, so a step that closed the app too early cannot press on in another one. Steps run in order:
  in:APP                                               what is expected from here on
  a b x y l r start select menu up down left right    press (NAME:SECONDS holds it)
  stickup stickdown stickleft stickright[:SECONDS]     left stick; lookup lookdown lookleft lookright: right stick
  tap:X,Y   drag:X1,Y1,X2,Y2    bottom screen, panel pixels (1024x768)
  find:TEXT   search in Peel's library and select the first result
  combo:KEY+KEY   wait:SECONDS   idle (until the download has ended)   shot:NAME (both panels, raw 1024x768x4)   mem:NAME (memory of the running store)
Refuses to press anything unless the device is reserved for this test.
"""
import fcntl, os, struct, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
PAD, TOUCH = '/dev/input/event6', '/dev/input/event1'
KEYS = dict(b=304, a=305, x=307, y=308, l=310, r=311, select=314, start=315, menu=316, up=544, down=545, left=546, right=547)
STICK = dict(stickleft=(0, 0), stickright=(0, 1), stickup=(1, 0), stickdown=(1, 1),
             lookleft=(3, 0), lookright=(3, 1), lookup=(4, 0), lookdown=(4, 1))


def guard():
    with open('/run/peel-device-owner') as f: mark = f.read().strip()
    if not (mark.startswith('claude ') and ' peelbrew' in mark): sys.exit('the device is not reserved for this test: ' + mark)


NAMES = {'store': '/data/store/apps/peelbrew/peel-brew', 'library': '/data/store/apps/peel3ds/library', 'game': '/data/store/apps/peel3ds/runtime/peel'}
expected = None


def running():
    seen = set()
    for p in os.listdir('/proc'):
        try:
            if p.isdigit(): seen.add(os.readlink(f'/proc/{p}/exe'))
        except OSError: pass
    for name in ('game', 'library', 'store'):
        if NAMES[name] in seen: return name
    return 'other' if os.path.exists('/run/banana/game.pid') else 'menu'


def check(what):
    now = running()
    if now != expected: sys.exit(f'stopped before "{what}": {now} is running, not {expected}')


def tap(x, y): return f'tap:{x},{y}'


def find(text):
    """Peel's library search: nine keys a row. The result stays selected, so the next step can be a."""
    rows = ('ABCDEFGHI', 'JKLMNOPQR', 'STUVWXYZ0', '123456789')
    keys = [tap(84 + 105 * r.index(c), 274 + 93 * i) for c in text for i, r in enumerate(rows) if c in r]
    return ['select', 'wait:0.5', 'y', *keys, 'start', 'wait:0.6']


def send(f, *events):
    for kind, code, value in (*events, (0, 0, 0)): f.write(struct.pack('llHHi', 0, 0, kind, code, value))


def axis(f, code):
    data = bytearray(24)
    fcntl.ioctl(f, 0x80184540 + code, data)     # EVIOCGABS
    value, low, high, *_ = struct.unpack('6i', data)
    return value, low, high


def store_pid():
    for p in os.listdir('/proc'):
        try:
            if p.isdigit() and os.readlink(f'/proc/{p}/exe') == '/data/store/apps/peelbrew/peel-brew': return p
        except OSError: pass


def memory(name):
    pid, out = store_pid(), {}
    for line in open('/proc/meminfo'):
        if line.startswith(('MemAvailable', 'MemFree')): out[line.split(':')[0]] = int(line.split()[1])
    if pid:
        for line in open(f'/proc/{pid}/smaps_rollup'):
            if line.startswith(('Rss', 'Pss:', 'Private_Dirty')): out[line.split(':')[0]] = int(line.split()[1])
        out['fds'] = len(os.listdir(f'/proc/{pid}/fd'))
        out['threads'] = len(os.listdir(f'/proc/{pid}/task'))
    print(f'mem {name}:', ' '.join(f'{k}={v}' for k, v in out.items()), flush=True)


for step in [s for arg in sys.argv[1:] for s in (find(arg[5:]) if arg.startswith('find:') else [arg])]:
    what, _, arg = step.partition(':')
    if what == 'in':
        for _ in range(100):        # it may be on its way
            if running() == arg: break
            time.sleep(0.1)
        expected = arg; check('start'); time.sleep(0.5)
        continue
    if what == 'idle':              # the store's download thread has ended
        time.sleep(0.2)
        for _ in range(1200):
            pid = store_pid()
            if not pid or len(os.listdir(f'/proc/{pid}/task')) == 1: break
            time.sleep(0.05)
        time.sleep(0.2); continue
    if what == 'wait': time.sleep(float(arg)); continue
    if what == 'mem': memory(arg); continue
    if what == 'shot':
        guard()
        os.makedirs(f'{HERE}/shots', exist_ok=True)
        subprocess.run([f'{HERE}/grab', f'{HERE}/shots/{arg}-'], check=True, stdout=subprocess.DEVNULL)
        continue
    guard()
    check(step)
    if what == 'combo':
        with open(PAD, 'r+b', buffering=0) as f:
            for k in arg.split('+'): send(f, (1, KEYS[k], 1)); time.sleep(0.1)
            for k in reversed(arg.split('+')): send(f, (1, KEYS[k], 0))
    elif what in KEYS:
        with open(PAD, 'r+b', buffering=0) as f:
            send(f, (1, KEYS[what], 1)); time.sleep(float(arg or 0.08)); send(f, (1, KEYS[what], 0))
    elif what in STICK:
        code, side = STICK[what]
        with open(PAD, 'r+b', buffering=0) as f:
            rest, *ends = axis(f, code)
            end = time.monotonic() + float(arg or 0.1)
            while time.monotonic() < end:       # the driver keeps writing the real position, so ours has to be repeated
                send(f, (3, code, ends[side])); time.sleep(0.004)
            send(f, (3, code, rest))
    elif what in ('tap', 'drag'):
        p = [int(v) for v in arg.split(',')]
        with open(TOUCH, 'r+b', buffering=0) as f:
            at = lambda x, y: [(3, 53, x), (3, 54, y), (3, 0, x), (3, 1, y)]
            send(f, (3, 47, 0), (3, 57, int(time.time()) & 0xffff), (3, 48, 10), *at(*p[:2]), (1, 330, 1)); time.sleep(0.06)
            if what == 'drag':
                for i in range(1, 13):
                    send(f, *at(p[0] + (p[2] - p[0]) * i // 12, p[1] + (p[3] - p[1]) * i // 12)); time.sleep(0.02)
            send(f, (3, 47, 0), (3, 57, -1), (1, 330, 0))
    else: sys.exit('unknown step: ' + step)
    time.sleep(0.3)
