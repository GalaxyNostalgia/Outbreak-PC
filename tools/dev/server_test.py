#!/usr/bin/env python3
"""outbreak-server against strangers: python3 server_test.py <the program>. It must keep running, keep its word and turn the rest away."""
import socket, subprocess, sys, time, os, random
P = 8699; ok = True
def check(what, good):
    global ok; ok &= bool(good); print('ok  ' if good else 'BAD ', what)
def con(first=b''):
    s = socket.create_connection(('127.0.0.1', P)); s.settimeout(2)
    if first: s.sendall(first)
    return s
def hear(s, t=.25):
    s.settimeout(t); b = b''
    try:
        while True:
            d = s.recv(65536)
            if not d: return b + b'<END>'
            b += d
    except socket.timeout: return b
    except OSError: return b + b'<END>'
hello = lambda n, w=b'secret': b'HELLO 2 ABC234 ' + w + b' ' + n + b'\n'
server = subprocess.Popen([sys.argv[1], '--port', str(P), '--password', 'secret'], stdout=subprocess.DEVNULL); time.sleep(1.5)
alive = lambda: server.poll() is None
try:
    check('the right password', hear(con(hello(b'Ann'))).startswith(b'HELLO 2'))
    a = hear(con(hello(b'Eve', b'guess'))); check('a wrong one: told, and out', b'SORRY The password' in a and a.endswith(b'<END>'))
    a = hear(con(hello(b'Eve', b'-'))); check('none: told, and out', b'wants a password' in a and a.endswith(b'<END>'))
    check('another version', b'SORRY' in hear(con(b'HELLO 1 ABC234 Old\n')))
    for t in (b'GET / HTTP/1.1\r\nHost: x\r\n\r\n', b'\x16\x03\x01\x02\x00' + bytes(300), b'\0' * 5000, b'VOICE \n', b'VOICE x\n', b'VOICE ' + b'0' * 24 + b'\n', b'MAKE 0 0\nREADY\n', b'HELLO 2 ' + b'%s%n' * 40 + b'\n'):
        x = hear(con(t)); check('nonsense %r' % t[:16], alive() and x.endswith(b'<END>'))
    many = [con() for _ in range(30)]; time.sleep(.3); left = sum(not hear(s, .02).endswith(b'<END>') for s in many); check('30 from one address: %d kept' % left, left <= 16)
    time.sleep(11); check('who says nothing is out after 10 s', all(hear(s, .02).endswith(b'<END>') for s in many)); [s.close() for s in many]
    r = random.Random(5); s = con(hello(b'Bob')); hear(s)
    words = [b'MAKE', b'JOIN', b'LEAVE', b'SET', b'ME', b'START', b'READY', b'PONG', b'HELLO', b'VOICE']
    pool = []
    for i in range(3000):                       # players that say anything in any order
        if len(pool) < 8 or r.random() < .02:
            pool.append(con(hello(b'P%d' % i)))
            if len(pool) > 9: pool.pop(r.randrange(len(pool) - 1)).close()
        q = r.choice(pool)
        try:
            if r.random() < .06: q.sendall(r.randbytes(r.randrange(1, 400)))
            else: q.sendall(b' '.join([r.choice(words)] + [str(r.choice([-1, 0, 1, 2, 3, 7, i % 50, 99999999999])).encode() for _ in range(r.randrange(4))]) + b'\n')
        except OSError: pool.remove(q)
        if i % 50 == 0:
            for q in pool: hear(q, .005)
    check('3000 random lines', alive()); [q.close() for q in pool]; time.sleep(.5)
    check('and it still serves', hear(con(hello(b'Ann'))).startswith(b'HELLO 2'))
    a, b = con(hello(b'A')), con(hello(b'B')); hear(a); hear(b); a.sendall(b'MAKE 0 1\n'); n = hear(b).decode().split('ROOM ')[-1].split()[0]; b.sendall(b'JOIN %s\nME 1 1\n' % n.encode()); hear(b); a.sendall(b'START\n')
    x = hear(a); check('a match begins', b'GO 2 0 0 1' in x and b'GO 2 1 0 1' in hear(b)); key = x.split(b'VOICE ')[1].split()[0]
    a.sendall(b'READY\n\x05\x01abc'); check('packets wait for the last', hear(b) == b''); b.sendall(b'READY\n'); check('and then come', hear(b, .4) == b'\x05\x01abc')
    v = con(b'VOICE ' + key + b'\n'); time.sleep(.1); check('a voice is let in without the password', alive() and not hear(v).endswith(b'<END>')); v.sendall(b'\xff\xff\xff'); check('nonsense there: out', hear(v).endswith(b'<END>'))
    q = con(hello(b'Q')); hear(q); t = time.time(); said = b''
    while time.time() - t < 65 and b'<END>' not in said: said += hear(q, 1)
    check('PING, and out after a minute without a word (%d pings, %d s)' % (said.count(b'PING'), time.time() - t), said.count(b'PING') >= 3 and said.endswith(b'<END>') and alive())
finally:
    server.kill()
sys.exit(not ok)
