#!/usr/bin/env python3
"""Companion port probe (docs/companion-port.md): connects, prints the hello, then a state, a read
and, with --write, an unlock and one write. Usage: companion_probe.py SOCKET [--write ADDR HEXBYTES]"""
import base64, json, socket, struct, sys


def send(s, obj):
    b = json.dumps(obj).encode()
    s.sendall(struct.pack('<I', len(b)) + b)


def recv(s):
    hdr = b''
    while len(hdr) < 4:
        hdr += s.recv(4 - len(hdr))
    n = struct.unpack('<I', hdr)[0]
    body = b''
    while len(body) < n:
        body += s.recv(n - len(body))
    return json.loads(body)


def main():
    s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    s.connect(sys.argv[1])
    print('hello', json.dumps(recv(s)))
    send(s, {'type': 'state', 'id': 1})
    print('state', json.dumps(recv(s)))
    send(s, {'type': 'read', 'id': 2, 'ranges': [[0x7e0100, 1], [0x7e1f2e, 1], [0x700000, 4]]})
    r = recv(s)
    print('read', r['frame'], [base64.b64decode(x['data']).hex() if x['ok'] else x['error'] for x in r['results']])
    send(s, {'type': 'subscribe', 'id': 7, 'topic': 'collectibles'})
    print('subscribe', json.dumps(recv(s)))
    send(s, {'type': 'write', 'id': 3, 'writes': [[0x7e0019, base64.b64encode(b'\x02').decode()]]})
    print('write before unlock', json.dumps(recv(s)))
    if '--write' in sys.argv:
        i = sys.argv.index('--write')
        addr, data = int(sys.argv[i + 1], 0), bytes.fromhex(sys.argv[i + 2])
        send(s, {'type': 'unlock_writes', 'id': 4})
        print('unlock', json.dumps(recv(s)))
        send(s, {'type': 'write', 'id': 5, 'writes': [[addr, base64.b64encode(data).decode()]]})
        print('write', json.dumps(recv(s)))
        send(s, {'type': 'read', 'id': 6, 'ranges': [[addr, len(data)]]})
        r = recv(s)
        print('read back', r['frame'], base64.b64decode(r['results'][0]['data']).hex())
    s.settimeout(3)
    try:
        while True:
            m = recv(s)
            if m.get('type') == 'event':
                print('event', m['topic'], json.dumps(m['data'])[:300])
                break
    except OSError:
        print('no event within 3 s')


main()
