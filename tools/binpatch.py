import hashlib
import sys


def sha(b):
    return hashlib.sha256(b).hexdigest()


def make(a, b, out):
    x = open(a, 'rb').read()
    y = open(b, 'rb').read()
    n = len(y)
    x2 = x[:n].ljust(n, b'\0')
    lines = ['from ' + sha(x), 'to ' + sha(y), 'size %d' % n]
    i = 0
    while i < n:
        if x2[i] == y[i]:
            i += 1
            continue
        j = i
        k = i
        while k < n and k - j < 4096:
            if x2[k] != y[k]:
                j = k
            elif k - j > 16:
                break
            k += 1
        lines.append('%x %s' % (i, y[i:j + 1].hex()))
        i = j + 1
    open(out, 'w').write('\n'.join(lines) + '\n')


def apply(a, p, out):
    x = open(a, 'rb').read()
    h = {}
    edits = []
    for l in open(p).read().split('\n'):
        if not l:
            continue
        k, v = l.split(' ', 1)
        if k in ('from', 'to', 'size'):
            h[k] = v
        else:
            edits.append((int(k, 16), bytes.fromhex(v)))
    if sha(x) == h['to']:
        open(out, 'wb').write(x)
        return
    if sha(x) != h['from']:
        sys.exit('wrong file ' + a)
    n = int(h['size'])
    y = bytearray(x[:n].ljust(n, b'\0'))
    for o, d in edits:
        y[o:o + len(d)] = d
    if sha(bytes(y)) != h['to']:
        sys.exit('patch failed ' + p)
    open(out, 'wb').write(y)


if sys.argv[1] == 'make':
    make(*sys.argv[2:5])
else:
    apply(*sys.argv[2:5])
