#!/usr/bin/env python3
"""Signed updates end to end in the ESP32-S3 emulator (SmartThermal Pro, v0.27.0-s3; run.sh runs it).

Boots an emulator build (ST_EMULATOR, a throwaway test key in UpdateKey.h) and sends
.stu files over serial ('~' + 4-byte length + file), the same path as an upload in
Settings. Checks, in order:
  1. a file signed with another key is refused, and the unit keeps running;
  2. an older version is refused;
  3. a good newer version installs, the unit restarts into it and confirms it after 90 s;
  4. a newer version that crashes at boot is installed, crashes, and the bootloader
     goes back to the good version, which says the update was undone.
Usage: update_test.py <qemu-system-xtensa> <flash.bin (8 MB, copied)> <other.stu> <old.stu> <good.stu> <crash.stu>
"""
import os, sys, time, struct, subprocess, threading, re

qemu, flash, other, old, good, crash = sys.argv[1:7]
# The versions of build A (flashed) and B (the good update): run.sh sets them.
VA = re.escape(os.environ.get('VA', '0.27.0-s3')); VB = re.escape(os.environ.get('VB', '0.27.0-s4'))
log = []
lock = threading.Lock()
MON = os.path.join(os.path.dirname(os.path.abspath(flash)), 'qemu-monitor.sock')
if os.path.exists(MON): os.remove(MON)
p = subprocess.Popen([qemu, '-display', 'none', '-machine', 'esp32s3', '-m', '8M',
                      '-drive', 'file=%s,if=mtd,format=raw' % flash, '-serial', 'stdio',
                      '-monitor', 'unix:%s,server,nowait' % MON],
                     stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)

def reader():
    buf = b''
    for chunk in iter(lambda: p.stdout.read1(4096), b''):
        buf += chunk
        while b'\n' in buf:
            line, buf = buf.split(b'\n', 1)
            with lock:
                log.append(line.decode('latin-1').rstrip('\r'))
threading.Thread(target=reader, daemon=True).start()

cursor = 0   # each wait looks only at lines after the last match
def wait_for(pattern, timeout):
    global cursor
    t0 = time.time()
    while time.time() - t0 < timeout:
        with lock:
            lines = log[cursor:]; base = cursor
        for i, l in enumerate(lines):
            if re.search(pattern, l):
                cursor = base + i + 1
                return l
        time.sleep(0.2)
    return None

def send(path):
    data = open(path, 'rb').read()
    p.stdin.write(b'~' + struct.pack('<I', len(data))); p.stdin.flush()
    for i in range(0, len(data), 4096):
        p.stdin.write(data[i:i + 4096]); p.stdin.flush()

fails = 0
def check(ok, msg):
    global fails
    print(('PASS ' if ok else 'FAIL ') + msg, flush=True)
    if not ok: fails += 1

try:
    check(wait_for(r'Smart Thermal Pro ' + VA, 60) is not None, 'boots A')
    time.sleep(4)
    send(other)
    l = wait_for(r'\[bench\] update', 120)
    check(l is not None and 'not signed' in l, 'other key refused: %s' % l)
    send(old)
    l = wait_for(r'\[bench\] update', 120)
    check(l is not None and 'not newer' in l, 'older version refused: %s' % l)
    send(good)
    l = wait_for(r'\[bench\] update', 300)
    check(l is not None and 'installed' in l, 'good update installed: %s' % l)
    check(wait_for(r'Smart Thermal Pro ' + VB, 120) is not None, 'restarted into B')
    l = wait_for(r'running new version ' + VB, 30)
    check(l is not None, 'new version waits to be confirmed: %s' % l)
    l = wait_for(r'version ' + VB + ' confirmed', 150)
    check(l is not None, 'confirmed after 90 s: %s' % l)
    time.sleep(2)
    send(crash)
    l = wait_for(r'\[bench\] update', 300)
    check(l is not None and 'installed' in l, 'crashing update installed: %s' % l)
    l = wait_for(r"crashes at boot on purpose|Guru|Meditation|panic", 120)   # two cores may interleave the panic text
    if l is None and wait_for(r'Smart Thermal Pro', 1) is None:
        # Hung before printing anything. On a real unit the boot watchdog resets it;
        # the emulator has no such watchdog, so reset it here the same way.
        import socket
        m = socket.socket(socket.AF_UNIX); m.connect(MON); m.sendall(b'system_reset\n'); time.sleep(1); m.close()
        l = 'hung at start (no watchdog in the emulator): reset, as the watchdog would'
    check(l is not None, 'the bad version failed to start: %s' % l)
    check(wait_for(r'Smart Thermal Pro ' + VB, 120) is not None, 'bootloader went back to B')
    l = wait_for(r'did not start properly and was undone', 30)
    check(l is not None, 'the unit says the update was undone')
finally:
    p.kill()
    with open(os.path.join(os.path.dirname(os.path.abspath(flash)), 'update_test.log'), 'w') as f:
        f.write('\n'.join(log))
print('ALL PASS' if not fails else '%d FAILED' % fails)
sys.exit(1 if fails else 0)
