#!/usr/bin/env python3
"""Burst of settings changes through the companion port, as an overlay's slider sends them:
50 MusicVolume sets 20 ms apart, a 2 s wait, then one Crt set; the client then waits WAIT
seconds. Prints each reply's latency and the events. Usage: companion_settings_burst.py SOCKET [WAIT]"""
import json, socket, struct, sys, time

sys.path.insert(0, __file__.rsplit('/', 1)[0])
from companion_settings_probe import call, recv  # noqa: E402  (framing helpers)

s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
s.connect(sys.argv[1])
recv(s)
call(s, {'type': 'subscribe', 'id': 1, 'topic': 'settings'})
t0 = time.time()
for i in range(50):
    v = (i % 11) * 10
    r = call(s, {'type': 'settings.set', 'id': 100 + i, 'key': 'Enhancements.MusicVolume', 'value': v})
    assert r.get('ok'), r
    time.sleep(0.02)
print('burst: 50 sets in %.2f s, last value %d' % (time.time() - t0, v))
time.sleep(2)
print('crt', json.dumps(call(s, {'type': 'settings.set', 'id': 200, 'key': 'Enhancements.Crt', 'value': 'Scanlines'})))
time.sleep(float(sys.argv[2] if len(sys.argv) > 2 else 3))
