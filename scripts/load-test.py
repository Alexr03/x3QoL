# load-test.py DLL: loads the DLL in this throwaway process (no game) and checks that it starts:
# its menu window exists and its log has its first line. Run at every build.
import ctypes, os, shutil, sys, tempfile, time
d = tempfile.mkdtemp(prefix='x3qol-load-')
dll = shutil.copy(sys.argv[1], d)
ctypes.WinDLL(dll)
time.sleep(1.5)
window = ctypes.windll.user32.FindWindowW('x3QoL', None)
log = open(os.path.join(d, 'x3qol.log')).read()
print('window %x, log: %s' % (window, log.strip()))
ok = bool(window) and log.startswith('x3QoL ')
print('load test', 'passed' if ok else 'FAILED')
sys.stdout.flush()
os._exit(0 if ok else 1)  # the DLL's threads are still running
