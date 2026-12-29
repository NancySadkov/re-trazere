#!/usr/bin/env python3
"""Builds the Windows program: game sources of src/ and the platform layer of port/src, one EXE without DLLs of its own.

  python port/build.py                  build/port/Trazere.exe
  python port/build.py --harness        also build/port/harness.dll: the same objects as a library for scripts/check_port.py
  python port/build.py --force          compile everything again
  python port/build.py --only NAME...   compile only sources whose name contains one of these, no link

Needs Visual Studio 2022 (vcvarsall.bat, or its path in VCVARSALL) and a static SDL3: the install directory in SDL3_DIR."""
import concurrent.futures, hashlib, json, os, re, struct, subprocess, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); PORT = ROOT + '/port'; OUT = ROOT + '/build/port'
sys.path.insert(0, PORT + '/tools')
import gen
VCVARS = os.environ.get('VCVARSALL', r'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat')
SDL = os.environ.get('SDL3_DIR') or next((p for p in (ROOT + '/port/third_party/sdl3',) if os.path.isdir(p)), None)
LIBS = 'kernel32 user32 gdi32 winmm imm32 ole32 oleaut32 version uuid advapi32 setupapi shell32 cfgmgr32'.split()

def environment():
    c = OUT + '/msvc_env.json'
    if os.path.exists(c): return json.load(open(c))
    r = subprocess.run(f'"{VCVARS}" x64 >nul && set', shell=True, capture_output=True, text=True); e = dict(l.split('=', 1) for l in r.stdout.splitlines() if '=' in l)
    if 'INCLUDE' not in e: sys.exit(f'Visual Studio not found: {VCVARS}\n{r.stdout}{r.stderr}')
    json.dump(e, open(c, 'w')); return e

def resource(env):
    """all files the game reads, as resource 1 of the program"""
    game = ROOT + '/game'; files = sorted(os.path.relpath(os.path.join(d, f), game).replace('/', '\\') for d, _, fs in os.walk(game) for f in fs if d != game and f.split('.')[-1] in ('PAC', 'BIN', 'TAP'))
    at = 4 + 32*len(files); head = struct.pack('<I', len(files)); body = b''
    for f in files: d = open(f'{game}/{f}', 'rb').read(); head += struct.pack('<24sII', f.encode(), at + len(body), len(d)); body += d
    open(OUT + '/assets.bin', 'wb').write(head + body)
    v = '1 VERSIONINFO FILEVERSION 1,0,0,0 PRODUCTVERSION 1,0,0,0 { BLOCK "StringFileInfo" { BLOCK "040904b0" { VALUE "FileDescription", "The Four Crystals of Trazere" VALUE "ProductName", "Trazere" VALUE "FileVersion", "1.0" } } BLOCK "VarFileInfo" { VALUE "Translation", 0x409, 1200 } }'
    open(OUT + '/trazere.rc', 'w').write(f'1 RCDATA "assets.bin"\n1 24 "../../port/src/trazere.manifest"\n{v}\n')
    rc = next(p for d in env['PATH' if 'PATH' in env else 'Path'].split(';') if os.path.exists(p := d + '/rc.exe')); r = subprocess.run([rc, '/nologo', f'/fo{OUT}/trazere.res', 'trazere.rc'], cwd=OUT, env=env, capture_output=True, text=True)
    if r.returncode: sys.exit(r.stdout + r.stderr)
    return OUT + '/trazere.res'

def main():
    harness = '--harness' in sys.argv; force = '--force' in sys.argv; only = sys.argv[sys.argv.index('--only')+1:] if '--only' in sys.argv else None
    os.makedirs(OUT, exist_ok=True); env = environment(); obj = OUT + '/obj'; os.makedirs(obj, exist_ok=True); names = gen.main()
    src = [(n, f'{PORT}/generated/{n}.cpp') for n in names] + [(f[:-4], f'{PORT}/src/{f}') for f in sorted(os.listdir(PORT + '/src')) if f.endswith('.cpp')]
    src += [('nukedopl', f'{PORT}/third_party/nukedopl.cpp')]
    munt = f'{PORT}/third_party/mt32emu'
    src += [('munt_' + f[:-4], f'{d}/{f}') for d, _, fs in os.walk(munt) for f in sorted(fs) if f.endswith('.cpp')]
    if not SDL: sys.exit('no static SDL3 found: set SDL3_DIR to its install directory')
    exe = next(p for d in env['PATH' if 'PATH' in env else 'Path'].split(';') if os.path.exists(p := d + '/cl.exe'))
    flags = ['/nologo', '/c', '/TP', '/std:c++17', '/O2', '/Ob1', '/MT', '/EHsc', '/W3', '/Zi', '/FS', '/GS-', '/fp:strict', '/D_CRT_SECURE_NO_WARNINGS', '/wd4244', '/wd4267', '/wd5033', '/wd4018', '/wd4554', '/wd4309', '/wd4068', '/wd4305', '/utf-8', '/showIncludes',
             f'/I{PORT}/include', f'/I{PORT}/src', f'/I{PORT}/generated', f'/I{SDL}/include'] + ['/DHARNESS']
    key = hashlib.md5(' '.join(flags).encode()).hexdigest(); state = {}
    try: state = json.load(open(obj + '/state.json'))
    except (OSError, ValueError): pass
    def stamp(files): return hashlib.md5(b''.join(open(f, 'rb').read() if os.path.exists(f) else b'-' for f in files)).hexdigest()
    seen = {}
    def current(n):
        s = state.get(n)
        if force or not s or s['key'] != key or not os.path.exists(f'{obj}/{n}.obj'): return False
        t = tuple(s['files'])
        if t not in seen: seen[t] = stamp(t)
        return seen[t] == s['stamp']
    def compile(x):
        n, f = x; d = f'{obj}/pdb'; os.makedirs(d, exist_ok=True); r = subprocess.run([exe, *flags, *([f'/I{ROOT}/src/{n.split("_")[0]}'] if n.split('_')[0] in gen.PROGRAMS else []), f'/Fo{obj}/{n}.obj', f'/Fd{d}/{n}.pdb', f], env=env, capture_output=True, text=True, errors='replace', cwd=OUT)
        inc = {os.path.normpath(m) for m in re.findall(r'^Note: including file:\s+(.*)$', r.stdout, re.M)}; mine = sorted(p for p in inc | {os.path.normpath(f)} if os.path.normcase(p).startswith(os.path.normcase(os.path.normpath(ROOT))))
        return n, r.returncode, '\n'.join(l for l in r.stdout.splitlines() if not l.startswith('Note: including') and l.strip() != os.path.basename(f)) + r.stderr, mine
    todo = [x for x in src if (any(o in x[0] for o in only) if only else not current(x[0]))]; bad = 0
    with concurrent.futures.ThreadPoolExecutor(8) as pool:
        for n, rc, text, files in pool.map(compile, todo):
            if text.strip(): print(text.strip())
            if rc: bad += 1; state.pop(n, None)
            else: state[n] = dict(key=key, files=files, stamp=stamp(files))
    json.dump(state, open(obj + '/state.json', 'w')); print(f'{len(todo)} compiled, {bad} with errors')
    if bad or only: return 1 if bad else 0
    name = 'Trazere'; res = [resource(env)]
    r = subprocess.run([os.path.dirname(exe) + '/link.exe', '/nologo', f'/OUT:{OUT}/{name}.exe', f'/PDB:{OUT}/{name}.pdb', '/DEBUG', f'/MAP:{OUT}/{name}.map', '/MANIFEST:NO', '/OPT:REF', '/OPT:ICF', '/SUBSYSTEM:' + ('WINDOWS'), '/ENTRY:mainCRTStartup', '/STACK:8388608',
                        *(f'{obj}/{n}.obj' for n, f in src), *res, SDL + '/lib/SDL3-static.lib', *(l + '.lib' for l in LIBS)], env=env, capture_output=True, text=True, errors='replace')
    if harness and not r.returncode:                        # the same objects as a library for scripts/check_port.py
        r = subprocess.run([os.path.dirname(exe) + '/link.exe', '/nologo', '/DLL', f'/OUT:{OUT}/harness.dll', f'/PDB:{OUT}/harness_dll.pdb', '/DEBUG', f'/MAP:{OUT}/harness_dll.map', '/MANIFEST:NO', '/OPT:REF', '/OPT:ICF',
                            *(f'{obj}/{n}.obj' for n, f in src), *res, SDL + '/lib/SDL3-static.lib', *(l + '.lib' for l in LIBS)], env=env, capture_output=True, text=True, errors='replace')
    print((r.stdout + r.stderr).strip()[-6000:]); print(f'{OUT}/{name}.exe' if not r.returncode else 'link failed'); return r.returncode
if __name__ == '__main__': sys.exit(main())
