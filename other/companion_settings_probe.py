#!/usr/bin/env python3
"""Settings through the companion port (docs/companion-port.md, Settings): subscribe, list, set CRT and a HUD
group live, set a restart-only key (pending), then print every settings event for WAIT seconds (a menu change shows
here as source "menu"). Usage: companion_settings_probe.py SOCKET [WAIT]"""
import json, socket, struct, sys, time


def send(s, obj):
    b = json.dumps(obj).encode()
    s.sendall(struct.pack('<I', len(b)) + b)


def recv(s):
    hdr = b''
    while len(hdr) < 4:
        c = s.recv(4 - len(hdr))
        if not c:
            raise EOFError
        hdr += c
    n = struct.unpack('<I', hdr)[0]
    body = b''
    while len(body) < n:
        body += s.recv(n - len(body))
    return json.loads(body)


def call(s, obj):
    send(s, obj)
    while True:
        m = recv(s)
        if m.get('type') == 'event':
            print(time.strftime('%H:%M:%S'), 'event', json.dumps(m['data']))
            continue
        return m


def main():
    s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    s.connect(sys.argv[1])
    hello = recv(s)
    print('hello caps', hello['caps'], 'settings', hello.get('settings'))
    print('subscribe', json.dumps(call(s, {'type': 'subscribe', 'id': 1, 'topic': 'settings'})))
    lst = call(s, {'type': 'settings.list', 'id': 2})['settings']
    print('list', len(lst), 'settings; first', json.dumps(lst[0]))
    for i, (k, v) in enumerate([('Enhancements.Crt', 'Scanlines'), ('Enhancements.HudHide.Score', True),
                                ('Enhancements.HudHide.Time', True), ('Enhancements.Crt', 'Sepia'),
                                ('Enhancements.CompanionPort', False)]):
        print('set', k, v, '->', json.dumps(call(s, {'type': 'settings.set', 'id': 10 + i, 'key': k, 'value': v})))
        time.sleep(0.3)
    print('get crt', json.dumps(call(s, {'type': 'settings.get', 'id': 20, 'key': 'Enhancements.Crt'})))
    s.settimeout(0.5)
    end = time.time() + float(sys.argv[2] if len(sys.argv) > 2 else 6)
    while time.time() < end:
        try:
            m = recv(s)
            print(time.strftime('%H:%M:%S'), m.get('type'), json.dumps(m.get('data', m)))
        except socket.timeout:
            pass


if __name__ == '__main__':
    main()
