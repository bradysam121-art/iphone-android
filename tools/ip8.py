import base64, os, re, socket, subprocess, sys, threading, time

RD = os.environ.get('IP8RD', '172.16.42.1')
LINUX = sys.platform.startswith('linux')
NET = '/sys/class/net'
HOST_ADDR = '02:00:00:00:00:02'   # host_addr of Android's debug network (ip8dbg.sh)
RD_USB = ('05ac', '4142')         # the recovery ramdisk's USB gadget


def sysfs(*p):
    try:
        with open(os.path.join(*p)) as f:
            return f.read().strip()
    except OSError:
        return ''


def linux_iface(want):
    # the interface of Android's network (by its address) or of the
    # recovery ramdisk's (by the USB device it belongs to)
    try:
        names = sorted(os.listdir(NET))
    except OSError:
        return None
    for i in names:
        if want == 'android' and sysfs(NET, i, 'address') == HOST_ADDR:
            return i
        if want == 'ramdisk':
            d = os.path.dirname(os.path.realpath(os.path.join(NET, i, 'device')))
            if (sysfs(d, 'idVendor'), sysfs(d, 'idProduct')) == RD_USB:
                return i
    return None


def mac_iface():
    try:
        o = subprocess.run(['ifconfig'], capture_output=True, text=True).stdout
    except OSError:
        return None
    i = None
    c = []
    for l in o.splitlines():
        if l and not l[0].isspace():
            i = l.split(':')[0]
        if 'ether 02:00:00:00:00:02' in l and i:
            return i
        if 'ether 02:00:00:00:00:00' in l and i:
            c.append(i)
    for i in c:
        m = subprocess.run(['networksetup', '-getmacaddress', i], capture_output=True, text=True).stdout
        if '02:00:00:00:00:02' in m:
            return i
    return None


def android():
    i = linux_iface('android') if LINUX else mac_iface()
    return 'fe80::1%' + i if i else None


def hint():
    # Linux: what to type when the phone is on USB but its network is not up.
    # A Mac brings it up by itself; NetworkManager usually does too.
    if not LINUX:
        return ''
    t = []
    i = linux_iface('android')
    if i and sysfs(NET, i, 'operstate') == 'down':
        t.append('sudo ip link set %s up' % i)
    r = linux_iface('ramdisk')
    if r:
        try:
            a = subprocess.run(['ip', '-4', '-o', 'addr', 'show', 'dev', r], capture_output=True, text=True).stdout
        except OSError:
            a = ''
        if ' 172.16.42.' not in a:
            t.append('sudo ip link set %s up && sudo ip addr add 172.16.42.2/24 dev %s' % (r, r))
    if not t:
        return ''
    n = ' or '.join(x for x in (i, r) if x)
    return ('the phone is on USB but its network (%s) is not up; type:\n  ' % n + '\n  '.join(t) +
            '\nif NetworkManager takes it down again: nmcli device set %s managed no' % n.split(' ')[0])


def conn(h, port=23, tries=1):
    for n in range(tries):
        try:
            return socket.create_connection((h, port), timeout=3)
        except OSError:
            if n + 1 < tries:
                time.sleep(1)
    return None


def host(wait=0):
    end = time.time() + wait
    said = wait < 20
    while True:
        if not said and time.time() > end - wait + 20:
            said = True
            t = hint()
            if t:
                sys.stderr.write(t + '\n')
        h = android()
        s = conn(h, tries=3) if h else None
        if s:
            s.close()
            return h
        s = conn(RD)
        if s:
            s.close()
            return RD
        if time.time() >= end:
            return None
        time.sleep(2)


def talk(h, cmd, idle, total, out=None, stop=None):
    s = conn(h, tries=20)
    if s is None:
        return None
    time.sleep(0.5)
    s.sendall((cmd + '\nexit\n').encode())
    s.settimeout(1)
    buf = b''
    last = time.time()
    end = last + total
    while time.time() < end and time.time() - last < idle:
        try:
            d = s.recv(262144)
        except socket.timeout:
            continue
        except OSError:
            break
        if not d:
            break
        buf += d
        last = time.time()
        if out:
            out.write(re.sub(rb'\xff[\xfb-\xfe].|\xff[\xf0-\xfa]|\r', b'', d).decode('latin1'))
            out.flush()
        if stop and re.search(stop, buf[-4096:]):
            break
    s.close()
    return re.sub(rb'\xff\xfa.*?\xff\xf0|\xff[\xfb-\xfe].|\xff[\xf0-\xfa]', b'', buf, flags=re.S).replace(b'\r', b'')


def main():
    a = sys.argv[1:]
    if not a:
        sys.exit(2)
    if a[0] == 'hint':
        t = hint()
        if t:
            print(t)
        return
    if a[0] == 'host':
        h = host(float(a[1]) if len(a) > 1 else 0)
        if not h:
            sys.exit(1)
        print(h)
        return
    h = host(5)
    if not h:
        print('phone not connected')
        sys.exit(1)
    if a[0] == 'run':
        w = float(a[2]) if len(a) > 2 else 4
        if talk(h, a[1], w + 2, w + 10, sys.stdout) is None:
            print('phone not connected')
            sys.exit(1)
    elif a[0] == 'get':
        w = float(a[3]) if len(a) > 3 else 60
        b = talk(h, 'echo @@$((6*7))B; ( ' + a[1] + ' ) </dev/null 2>/dev/null | base64; echo @@$((6*7))E', w, 3600, None, rb'@@42E')
        if not b or b'@@42B' not in b:
            sys.exit(1)
        b = b.split(b'@@42B', 1)[1].split(b'@@42E', 1)[0]
        open(a[2], 'wb').write(base64.b64decode(re.sub(rb'[^A-Za-z0-9+/=]', b'', b)))
    elif a[0] == 'put':
        r = {}
        nc = 'nc -l -p 2323 < /dev/null' if h == RD else 'toybox nc -l -p 2323'
        c = 'timeout 60 ' + nc + ' > ' + a[2] + '; echo @@$((6*7))P $(wc -c < ' + a[2] + ')'
        t = threading.Thread(target=lambda: r.update(o=talk(h, c, 15, 70, None, rb'@@42P \d+\n')))
        t.start()
        s = conn(h, 2323, 40)
        if s:
            s.sendall(open(a[1], 'rb').read())
            s.shutdown(socket.SHUT_WR)
            s.settimeout(10)
            try:
                while s.recv(4096):
                    pass
            except OSError:
                pass
            s.close()
        t.join()
        m = re.search(rb'@@42P (\d+)', r.get('o') or b'')
        print('PUSHED ' + m.group(1).decode() if m else 'push failed')
        if not m:
            sys.exit(1)


main()
