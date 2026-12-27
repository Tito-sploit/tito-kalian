import socket, time, subprocess, sys
iso = '/tmp/t2/test.iso'; sock = '/tmp/t2/mon.sock'; log = '/tmp/t2/serial.log'
for f in (sock, log):
    try: import os; os.remove(f)
    except FileNotFoundError: pass
p = subprocess.Popen(['qemu-system-x86_64','-cdrom',iso,'-m','256','-display','none',
                      '-monitor',f'unix:{sock},server,nowait','-no-reboot',
                      '-serial',f'file:{log}'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
time.sleep(3)
s = socket.socket(socket.AF_UNIX); s.connect(sock); time.sleep(0.3); s.recv(65536)
keys = ['shift-1','kp_enter','num_lock','kp_8','num_lock','q']
for k in keys:
    s.sendall(f'sendkey {k}\n'.encode()); time.sleep(0.35); s.recv(65536)
try:
    p.wait(timeout=8); print('qemu exited on its own, code', p.returncode, '(0 = ACPI power-off worked)')
except subprocess.TimeoutExpired:
    print('qemu still running; killing'); p.kill(); p.wait()
