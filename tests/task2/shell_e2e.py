"""End-to-end shell test: boots build/aegis.iso with a blank disk, types commands
through the QEMU monitor (real keyboard path), and checks the serial output."""
import os, socket, subprocess, sys, time

ISO, DISK, LOG, SOCK = 'build/aegis.iso', 'build/disk.img', 'build/e2e.log', '/tmp/aegis-e2e.sock'
for f in (LOG, SOCK):
    if os.path.exists(f):
        os.remove(f)

qemu = subprocess.Popen(['qemu-system-x86_64', '-cdrom', ISO, '-hda', DISK, '-m', '256',
                         '-display', 'none', '-no-reboot', '-serial', f'file:{LOG}',
                         '-monitor', f'unix:{SOCK},server,nowait'],
                        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
time.sleep(3)
mon = socket.socket(socket.AF_UNIX)
mon.connect(SOCK)
time.sleep(0.3)
mon.recv(65536)

SPECIAL = {' ': 'spc', '-': 'minus', '*': 'kp_multiply', '.': 'dot', '/': 'slash'}

def key(name):
    mon.sendall(f'sendkey {name}\n'.encode())
    time.sleep(0.06)
    mon.recv(65536)

def type_line(text, pause=1.2):
    for ch in text:
        key(SPECIAL.get(ch, ch))
    key('ret')
    time.sleep(pause)

steps = [
    ('format', 1.0), ('format-confirm', 4.0),
    ('write hello hello world', 1.5), ('cat hello', 1.2), ('ls', 1.2),
    ('calc 7 * 6', 1.2), ('df', 1.2), ('mem', 1.2),
    ('hexdump hello', 1.5), ('rm hello', 1.2), ('ls', 1.2),
    ('shutdown', 0),
]
time.sleep(4)
for text, pause in steps:
    type_line(text, pause)
try:
    qemu.wait(timeout=10)
    print('qemu exited, code', qemu.returncode)
except subprocess.TimeoutExpired:
    print('qemu still running; killing')
    qemu.kill(); qemu.wait()

text = open(LOG, 'rb').read().decode('latin1').replace('\r', '')
checks = {
    'boot: disk detected': 'disk ready',
    'boot: heap ready': 'heap ready',
    'shell: no filesystem at first boot': 'No filesystem found',
    'format confirmed': 'Filesystem formatted successfully.',
    'write confirmed': 'File written successfully.',
    'cat returns content': 'hello world',
    'ls lists file with size': '  hello  11 bytes',
    'calc result': '\n42\n',
    'df reports space': 'Free filesystem space:',
    'mem reports heap': 'Total memory:',
    'hexdump shows bytes': '68 65 6c 6c 6f',
    'rm confirmed': 'File deleted.',
    'shutdown message': 'Shutting down AEGIS...',
}
ok = True
for label, needle in checks.items():
    hit = needle in text
    ok &= hit
    print(('PASS ' if hit else 'FAIL ') + label)
print('ALL CHECKS PASSED' if ok else 'SOME CHECKS FAILED')
