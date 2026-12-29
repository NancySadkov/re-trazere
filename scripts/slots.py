"""Limits for the whole machine, over all processes that use these scripts, so that it stays usable.
Named Windows mutexes: a slot is free again when its owner ends, also when it is killed. Everything runs at idle priority.

  with slot('emulator'): ...        a lockstep scenario (up to two emulators)
  with slot('python'): ...          a piece of work of the Python PC (machine.py)
More or fewer: environment variables TRAZERE_EMULATOR_SLOTS, TRAZERE_PYTHON_SLOTS (all processes should use the same values)."""
import os, ctypes, contextlib
COUNT = {'emulator': int(os.environ.get('TRAZERE_EMULATOR_SLOTS', 3)), 'python': int(os.environ.get('TRAZERE_PYTHON_SLOTS', 4))}
_h = {}; _held = set()
if os.name == 'nt':
    K = ctypes.WinDLL('kernel32'); V = ctypes.c_void_p; K.CreateMutexW.restype = V; K.CreateMutexW.argtypes = [V, ctypes.c_int, ctypes.c_wchar_p]
    K.WaitForMultipleObjects.argtypes = [ctypes.c_ulong, V, ctypes.c_int, ctypes.c_ulong]; K.WaitForMultipleObjects.restype = ctypes.c_ulong; K.ReleaseMutex.argtypes = [V]
    K.GetCurrentProcess.restype = V; K.SetPriorityClass.argtypes = [V, ctypes.c_ulong]
    K.SetPriorityClass(K.GetCurrentProcess(), 0x40)                       # idle priority; processes started from here inherit it

@contextlib.contextmanager
def slot(kind):
    if os.name != 'nt' or kind in _held: yield; return                   # a process holds one slot of a kind; inner uses share it
    if kind not in _h: _h[kind] = (V * COUNT[kind])(*[K.CreateMutexW(None, 0, f'Local\\trazere_{kind}_{i}') for i in range(COUNT[kind])])
    r = K.WaitForMultipleObjects(COUNT[kind], _h[kind], 0, 0xffffffff); i = r - 0x80 if r >= 0x80 else r      # 80h: its last owner was killed
    if not 0 <= i < COUNT[kind]: raise OSError('waiting for a slot failed')
    _held.add(kind)
    try: yield
    finally: _held.discard(kind); K.ReleaseMutex(_h[kind][i])
