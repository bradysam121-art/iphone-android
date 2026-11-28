# SPDX-License-Identifier: GPL-2.0-or-later
# Based on convert_hidspi_mtfw from OrchardLinux orchard src/orchard/apple/z2fw.py
import sys, struct, os
import xml.etree.ElementTree as ET

def parse_osxml(text):
    root = ET.fromstring(text)
    ids = {}
    def conv(e):
        if 'IDREF' in e.attrib:
            return ids[e.attrib['IDREF']]
        t = e.tag
        if t == 'dict':
            out, ch, i = {}, list(e), 0
            while i < len(ch):
                out[ch[i].text or ''] = conv(ch[i + 1]); i += 2
            v = out
        elif t == 'array':
            v = [conv(c) for c in e]
        elif t == 'integer':
            s = (e.text or '0').strip(); v = int(s, 16) if s.lower().startswith('0x') else int(s)
        elif t == 'string':
            v = e.text or ''
        elif t == 'data':
            import base64; v = base64.b64decode(e.text or '')
        elif t == 'true': v = True
        elif t == 'false': v = False
        else: raise ValueError(t)
        if 'ID' in e.attrib: ids[e.attrib['ID']] = v
        return v
    return conv(root)

def xe32(v): return struct.pack('>HH', v & 0xffff, v >> 16)

def swapped(d):
    r = bytearray(d)
    r[0::2], r[1::2] = d[1::2], d[0::2]
    return bytes(r)

def register_packet(a, m, v):
    f = xe32(a) + xe32(m) + xe32(v)
    return b'\x1e\x33' + f + struct.pack('>H', sum(f))

def encode_blob(a, d):
    p = d + b'\0' * (-len(d) % 4)
    h = struct.pack('>H', len(p) // 4 - 1) + xe32(a)
    return b'\x18\xe1\x30\x01' + h + struct.pack('>H', sum(h)) + swapped(p) + xe32(sum(d) & 0xffffffff)

def convert(mtfw, profile):
    items = mtfw[profile]
    cfg = [i.get('Config') for i in items if i.get('Type') == 'Config']
    if len(cfg) != 1 or cfg[0].get('Protocol') != 'HIDSPI':
        raise SystemExit('not a HIDSPI personality: ' + profile)
    errs = [i for i in items if i.get('Type') == 'Metadata' and i.get('Tag') == 'ReadOnError']
    out = bytearray(b'D221OPS2')
    def op(c, p): out.extend(c + p)
    def label(t):
        t = t.encode(); op(b'T', struct.pack('<I', len(t)) + t)
    def send(pk, ack): op(b'S', struct.pack('<HI', ack, len(pk)) + pk)
    if errs:
        op(b'R', struct.pack('<I', errs[0]['Address']))
    for n, it in enumerate(items):
        k = it.get('Type')
        if k in ('Metadata', 'Config'):
            continue
        a = it['Address']
        name = it.get('Description') or it.get('Tag') or ''
        if k == 'ReadModifyWrite':
            m = it.get('Mask', 0xffffffff)
            label(f'{n} write {a:#x} mask {m:#x} = {it["Value"]:#x} {name}'.rstrip())
            send(register_packet(a, m, it['Value']), 0 if it.get('SkipCheck', False) else 0x4ad1)
        elif k == 'Binary':
            p = it['Payload']
            label(f'{n} load {a:#x} {len(p)} bytes {name}'.rstrip())
            send(encode_blob(a, p), 0x4bc1)
        elif k == 'Property':
            prop = it['Property']
            mx = it['MaxSize']
            dt = ('apple,z2-cal-blob' if prop == 'multi-touch-calibration' else 'apple,' + prop).encode()
            label(f'{n} calibration {a:#x} up to {mx} bytes {dt.decode()}')
            d = it.get('Payload', b'')
            op(b'C', struct.pack('<III', a, mx, len(dt)) + dt + struct.pack('<I', len(d)) + d)
        elif k == 'Poll':
            label(f'{n} poll {a:#x} {name}'.rstrip())
            op(b'P', struct.pack('<IIII', a, it['Mask'], it['Value'], it['TimeoutMs']))
        else:
            raise SystemExit('unknown item ' + str(k))
    if errs:
        op(b'R', struct.pack('<I', errs[0]['Address']))
    return bytes(out)

mt = parse_osxml(open(sys.argv[1], 'rb').read().rstrip(b'\0'))
for prof in sys.argv[3:]:
    open(os.path.join(sys.argv[2], 'd221-touch-' + prof + '.bin'), 'wb').write(convert(mt, prof))
