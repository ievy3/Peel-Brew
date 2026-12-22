#!/bin/bash
# PC side of the device tests. The test device is shared: `claim` first, `release` at the end.
#   dev.sh claim JOB | release | run 'shell command' | pad STEP... | shots FOLDER | install ZIP
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd) kit=/data/pt/peelbrew
[ -n "${DEVICE:-}" ] || { [ -e "$here/local.env" ] && . "$here/local.env"; }     # the address of the test device, not in the repository
: "${DEVICE:?set DEVICE=root@address, or put it in tests/device/local.env}" "${KEY:=$HOME/.ssh/id_ed25519}"
on() { ssh -o ConnectTimeout=8 -o BatchMode=yes -i "$KEY" "$DEVICE" "$@"; }
ours="grep -q '^claude .* peelbrew' /run/peel-device-owner || { echo 'not reserved for this test'; exit 3; }"
what=${1:?}; shift
case $what in
claim)
    on "(set -C; echo \"claude \$(date +%H:%M) peelbrew ${1:?job}\" > /run/peel-device-owner) 2>/dev/null; cat /run/peel-device-owner; $ours; mkdir -p $kit" < /dev/null || exit
    tar -C "$here" -cf - pad.py | on "tar -C $kit -xf -"
    on "cat > $kit/grab && chmod +x $kit/grab" < "${GRAB:?panel capture program}" ;;
release) on "$ours; rm /run/peel-device-owner; rm -rf $kit; echo released" < /dev/null ;;
update) tar -C "$here" -cf - pad.py | on "tar -C $kit -xf -" ;;
run) on "$ours; $*" < /dev/null ;;
pad) on "$ours; python3 $kit/pad.py $(printf '%q ' "$@")" < /dev/null ;;
shots)
    mkdir -p "${1:?folder}"
    on "$ours; cd $kit/shots && tar -cf - *.rgb && rm -f *.rgb" < /dev/null | tar -C "$1" -xf - && python "$here/panel.py" "$1" ;;
install)
    # The ZIP goes to the root of card 1's data partition. Nothing but our own files may be in it, and nothing foreign may be replaced.
    sum=$(sha256sum "${1:?zip}" | cut -d' ' -f1)
    on "$ours; cat > $kit/app.zip" < "$1"
    on "$ours; echo '$sum  $kit/app.zip' | sha256sum -c - || exit 1
        python3 - <<'EOF'
import os, zipfile
z = zipfile.ZipFile('$kit/app.zip')
mine = lambda n: n.startswith('store/apps/peelbrew/') or n in ('store/tiles/Peel Brew.sh', 'store/tiles/media/box/Peel Brew.png', 'store/tiles/media/label/Peel Brew.png',
        'store/tiles/Peel Brew 3DS.sh', 'store/tiles/media/box/Peel Brew 3DS.png', 'store/tiles/media/label/Peel Brew 3DS.png')
assert all(mine(n) and '..' not in n for n in z.namelist())
for i in z.infolist():
    p = '/data/' + i.filename
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p + '.new', 'wb') as f: f.write(z.read(i)); f.flush(); os.fsync(f.fileno())
    os.replace(p + '.new', p)
print(len(z.namelist()), 'files installed')
EOF
        sync" ;;
*) echo "unknown: $what" >&2; exit 2 ;;
esac
