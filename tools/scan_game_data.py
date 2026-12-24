#!/usr/bin/env python3
"""scan_game_data.py FILE...: looks inside release files (.zip, .apk, .tar.gz) for 32-byte blocks of the disc's programs and data
(game/usa; plain blocks skipped).  Exit 1 when one is found.  Compressed copies are not seen."""
import os, sys, tarfile, zipfile
hay = {}
for n in sys.argv[1:]:
    b = os.path.basename(n)
    if n.endswith((".zip", ".apk")):
        z = zipfile.ZipFile(n)
        hay.update({b + ":" + i.filename: z.read(i) for i in z.infolist()})
    else:
        t = tarfile.open(n)
        hay.update({b + ":" + m.name: t.extractfile(m).read() for m in t if m.isfile()})
hs = set()
for root,_,fs in os.walk('game/usa'):
    for f in fs:
        p = os.path.join(root, f)
        if os.path.getsize(p) > 6_000_000 or not f.endswith((".EXE", ".BIN", ".54", ".DAT", ".IDX", ".TIM")):
            continue
        d = open(p, "rb").read()
        for i in range(0, len(d) - 32, 32):
            b = d[i:i + 32]
            if len(set(b)) >= 12:
                hs.add(b)
print(len(hs), 'blocks of game data')
assert hs, 'no game/usa'
bad = 0
for k, d in hay.items():
    hits = [i for i in range(0, len(d) - 32, 4) if d[i:i + 32] in hs]
    if hits:
        bad = 1
        print(k, len(hits), "blocks, the first at", hex(hits[0]))
print("FOUND game data" if bad else "OK: none of it in %d files" % len(hay))
sys.exit(bad)
