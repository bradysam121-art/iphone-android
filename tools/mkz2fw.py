import sys, struct, plistlib, re
import xml.etree.ElementTree as ET

MAGIC = 0x5746325a
INIT, SEND, WAIT, CONFIG, RAW_XFER, CALIBRATION = 0, 1, 3, 4, 5, 6
PROVIDERS = {'multi-touch-calibration': 0, 'orb-gap-cal': 1, 'orb-force-cal': 2,
             'shape-dynamic-accel-cal': 3, 'multitouch-to-display-offset': 4,
             'firefly-calibration': 5, 'pressure-effect-correction': 6,
             'firefly-p100-calibration': 7, 'ext-multi-touch-calibration': 8,
             'prox-calibration': 9}
HBPP_INIT = b'\x1a\xa1\x18\xe1'
REQUEST_CALIBRATION = b'\x1f\x01'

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
def register_packet(a, m, v):
    f = xe32(a) + xe32(m) + xe32(v)
    return b'\x1e\x33' + f + struct.pack('>H', sum(f))
def command(c, p): return struct.pack('<II', c, len(p)) + p + b'\0' * (-len(p) % 4)

def hbpp_config(cfg):
    valid, values = 0, [0] * 11
    z2, spi, to = cfg.get('Z2 Config', {}), cfg.get('SPI Config', {}), cfg.get('Boot Timeout', {})
    for cont, key, bit, idx in [(cfg, 'Min DMA Transfer Size', 0, 1), (z2, 'Inter Packet Delay', 1, 2),
                                (spi, 'CS Delay', 2, 3), (spi, 'Clock Phase', 3, 4), (spi, 'Clock Polarity', 4, 5),
                                (spi, 'Word Delay', 5, 6), (spi, 'Clock Period Ms', 6, 7), (to, 'Normal Boot Ms', 8, 9)]:
        if key in cont:
            values[idx] = int(cont[key]); valid |= 1 << bit
    if 'Power Off On Reset' in cfg:
        values[8] = int(bool(cfg['Power Off On Reset'])); valid |= 1 << 7
    values[0] = valid
    wait = values[9] if valid & (1 << 8) and values[9] else 1000
    return valid, (struct.pack('<11I', *values) if valid else None), wait

mtprops, profile_name, out = sys.argv[1:4]
prof = plistlib.load(open(mtprops, 'rb'))[profile_name]
if 'Firmware Config' not in prof:
    fw = prof['Constructed Firmware']
    blob = struct.pack('<II', MAGIC, 1) + command(CONFIG, struct.pack('<11I', *[0] * 11)) + command(SEND, fw)
    open(out, 'wb').write(blob)
    print(len(blob), 'single blob', len(fw))
    sys.exit(0)
cfg = parse_osxml(prof['Firmware Config'].rstrip(b'\0').decode('latin1'))
assert prof.get('PreconstructedBootloadPacketType') == 'Z2', prof.get('PreconstructedBootloadPacketType')
packets = prof['Constructed Firmware']
assert isinstance(packets, list) and all(isinstance(p, bytes) and p for p in packets)
nested = cfg.get('Config')
valid, words, wait = hbpp_config(nested if isinstance(nested, dict) else cfg)
records = [(INIT, HBPP_INIT)] + [(SEND, p) for p in packets]
if words: records.append((CONFIG, words))
for it in cfg['Calibration Sequence']:
    records.append((CALIBRATION, struct.pack('<III', it['Address'], it['Max Size'], PROVIDERS[it['Provider']])))
for it in cfg['Boot Sequence']:
    if it.get('Action') == 'RequestCalibration':
        records.append((SEND, REQUEST_CALIBRATION))
    else:
        records.append((SEND, register_packet(it['Address'], it.get('Mask', 0xffffffff), it['Value'])))
records.append((WAIT, struct.pack('<I', wait)))
blob = struct.pack('<II', MAGIC, 1) + b''.join(command(c, p) for c, p in records)
open(out, 'wb').write(blob)
print(len(blob), 'packets', len(packets), 'valid', hex(valid), 'wait', wait,
      'cal', [it['Provider'] for it in cfg['Calibration Sequence']], 'boot ops', len(cfg['Boot Sequence']))
