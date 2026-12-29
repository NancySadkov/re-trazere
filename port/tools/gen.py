#!/usr/bin/env python3
"""Writes port/generated: for every program its variables as C++ references, a wrapper for every module, the initial data and the table of functions.

  python port/tools/gen.py             all of it, from src/ and port/data
  python port/tools/gen.py --data      first takes the initial data out of the DOS programs in build/ (python scripts/build.py all) into port/data

A data file: number of relocations (4 bytes), their offsets (4 bytes each), then the image from the load segment on. The code is left out (zeros),
only the variables that lie inside of the code segment are in it, at their original places."""
import json, os, re, struct, sys
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); GEN = ROOT + '/port/generated'; DATA = ROOT + '/port/data'
sys.path.insert(0, ROOT + '/scripts')
# load segment, data segment relative to 1000h, main function, polled variables ('t' a read is a tick, 'i' 16 reads are one)
PROGRAMS = {
    'leggo': dict(load=0xbc0, data=0x34bf, run='program_start', critical='int24_critical_error_handler', watch=dict(tick_countdown='t', page_flip_pending='t', last_scancode='i', pointer_button_state='i')),
    'select': dict(load=0xc16, data=0x1afd, run='select_main', watch=dict(last_scancode='i')),
    'legpic': dict(load=0xc16, data=0x10fb, run='legpic_main', watch={'0': 't', 'last_scancode': 'i'}),
    'intro': dict(load=0xc16, data=0x1024, run='intro_main', watch={}),
    'lboot': dict(load=0xb00, data=0x1024, run='lboot_main', watch={})}
DRIVERS = {'s00': 0x100, 'r42': 0x4100}               # place of the working copy in pc::storage
def read(p): return open(p, encoding='latin1').read().replace('\r\n', '\n')
def write(name, text):
    p = f'{GEN}/{name}'; WRITTEN.add(name)
    if not os.path.exists(p) or read(p) != text: open(p, 'w', encoding='latin1', newline='\n').write(text)
WRITTEN = set()

def modules(prog):
    r = []
    for l in open(f'{ROOT}/src/{prog}/modules.txt'):
        w = l.split('#')[0].split()
        if w: r.append((w[0], w[1] if len(w) > 1 else 'A'))
    return r

def take_data(prog):
    """image and relocations of the rebuilt DOS program, with the variables of the code segment moved to their original places"""
    import lockstep as L, lsprog
    lsprog.configure(L.__dict__, prog); p = L.rebuild(); abi = json.load(open(f'{ROOT}/src/{prog}/abi.json')); d0 = min(int(k, 16) for k in abi['segs'] if k != '1000')*16 - 0x10000
    size = max((int(k, 16) - 0x1000)*16 + n for k, n in abi['segs'].items()); img = bytearray(size); img[d0:size] = p.img[d0:size].ljust(size - d0, b'\0'); rel = {r for r in p.reloc if d0 <= r < size}
    # segment numbers in the data name other data segments: those are at their original places. A number of a code segment would be useless here
    segs = {int(k, 16) - 0x1000 for k in abi['segs']}
    for name, (sg, off, ty, n) in ((k, v[:4]) for k, v in abi['symbols'].items()):
        if sg != 0x1000: continue
        if name not in p.addr: print(f'{prog}: {name} is not in the DOS program'); continue
        a = p.addr[name]; img[off:off+n] = p.img[a:a+n]; rel |= {r - a + off for r in p.reloc if a <= r < a + n}
    for r in sorted(rel):
        v = img[r] | img[r+1] << 8
        if v not in segs: print(f'{prog}: relocation at {r:05x} names segment {v:04x}, which is no data segment')
    os.makedirs(DATA, exist_ok=True); open(f'{DATA}/{prog}.bin', 'wb').write(struct.pack(f'<I{len(rel)}I', len(rel), *sorted(rel)) + bytes(img)); print(f'{prog}: {size} bytes, {len(rel)} relocations')

def split_args(s):
    r = []; depth = 0; cur = ''
    for c in s:
        depth += (c == '(') - (c == ')')
        if c == ',' and not depth: r.append(cur.strip()); cur = ''
        else: cur += c
    return r + [cur.strip()]

def structs(text):
    r = {}
    for body, name in re.findall(r'typedef struct(?: \w+)? \{(.*?)\} (\w+);', re.sub(r'/\*.*?\*/', '', text, flags=re.S), re.S):
        f = []
        for d in body.split(';'):
            m = re.match(r'\s*(.*?)(\w+)\s*$', d, re.S)
            if m: f += [(m[1].strip(), m[2])]
        r[name] = f
    return r

def functions(prog, public):
    text = read(f'{ROOT}/src/{prog}/protos.h'); st = structs(text); clean = re.sub(r'/\*.*?\*/', '', text, flags=re.S); clean = re.sub(r'typedef struct.*?\} \w+;', '', clean, flags=re.S); out = []; names = []
    for ret, name, args in re.findall(r'^([\w \t*]+?[\s*])(\w+)\(([^;]*)\);', clean, re.M):
        if name not in public or 'interrupt' in ret: continue
        call = []; code = []; k = 0; bad = False
        for i, a in enumerate([] if args.strip() in ('void', '') else split_args(args)):
            m = re.match(r'(.*?)(\w+)$', a, re.S)
            if '(' in a or not m: bad = True; break
            t = m[1].strip()
            if '*' in t:
                far = re.search(r'\bfar\b[^*]*\*$', t); base = re.sub(r'\bfar\b', '', t); code.append(f'{base} a{i} = ({base})' + (f'pc::at(s[{k+1}], s[{k}]);' if far else f'pc::near_at(DATA_SEGMENT_BASE, s[{k}]);')); k += 2 if far else 1
            else: code.append(f'{t} a{i} = pc::argument<{t}>(s + {k});'); k += 2 if t in ('uint32_t', 'int32_t') else 1
            call.append(f'a{i}')
        if bad: continue
        c = f'{name}({", ".join(call)})'; ret = ret.strip(); put = lambda t, v: f'pc::put_{"far" if re.search(r"far[^*]*[*]$", t) else "near"}(r, {v});' if '*' in t else f'pc::put_value(r, {v});'
        if ret == 'void': body = f'{c};'
        elif ret in st: body = f'{ret} v = {c}; ' + ' '.join(put(t, 'v.' + n) for t, n in st[ret])
        else: body = f'{re.sub("far", "", ret)} v = {c}; ' + put(ret, 'v')
        out.append(f'static void call_{name}(const uint16_t *s, pc::Result *r) {{ (void)s; (void)r; {" ".join(code)} {body} }}'); names.append(name)
    return out, names

def generate(prog):
    c = PROGRAMS[prog]; src = f'{ROOT}/src/{prog}'; abi = json.load(open(src + '/abi.json')); base = f'pc::base_of({c["load"]:#x})'; public = {v['name'] for v in abi['funcs'].values()}
    # ---- variables
    lines = []
    for l in read(src + '/globals.h').split('\n'):
        m = re.match(r'extern (.*?)(\w+)((?:\[\w*\])*);(.*)$', l)
        if m:
            ty = re.sub(r'\b(far|volatile)\b', '', m[1]).strip(); name = m[2]; sg, off = abi['symbols'][name][:2]
            lines.append(f'VARIABLE({name}, {(sg - 0x1000)*16 + off:#07x}, {ty}, {m[3]})' + m[4])
        elif not l.startswith('#include'): lines.append(l)
    text = '\n'.join(lines).replace('#ifndef GLOBALS_H\n#define GLOBALS_H\n', '#ifndef GLOBALS_H\n#define GLOBALS_H\n')
    system = ('system.h',) if prog == 'leggo' else ()
    write(prog + '.h', f'''/* Written by port/tools/gen.py: the variables of {prog.upper()} at their places in pc::storage. Included in front of every module, so that src/{prog}/globals.h is not read. */
namespace {prog} {{
static const uint32_t PROGRAM_BASE = {base};
static const uint32_t DATA_SEGMENT_BASE = PROGRAM_BASE + {(c["data"] - 0x1000)*16:#x};
#include "address.h"
#include "platform.h"
#include "../../src/{prog}/types.h"
#include "../../src/{prog}/consts.h"
#pragma warning(disable: 4003)          /* VARIABLE without dimensions */
#define VARIABLE(name, place, type, dimensions) typedef type name##_type dimensions; static name##_type &name = *(name##_type *)(pc::storage + PROGRAM_BASE + (place));
{text}
}}
''')
    # ---- modules
    mods = [m for m, k in modules(prog) if k in 'AB']; objs = []
    for m in mods:
        f = f'../../src/{prog}/{m}.c' if os.path.exists(f'{src}/{m}.c') else f'../../src/common/{m}.c'
        if not os.path.exists(GEN + '/' + f): continue                    # assembler
        write(f'{prog}_{m}.cpp', f'#include "pc.h"\n#pragma pack(push, 1)\n#include "{prog}.h"\nnamespace {prog} {{\n#include "{f}"\n}}\n#pragma pack(pop)\n'); objs.append(m)
    # ---- program
    d = open(f'{DATA}/{prog}.bin', 'rb').read(); segs = sorted(int(k, 16) - 0x1000 for k in abi['segs']); body, names = functions(prog, public); head = 'leg.h' if prog == 'leggo' else 'program.h'
    decl = 'void program_start(Segment psp_segment);\nvoid program_loop(int16_t place);\n' if prog == 'leggo' else ''
    end = max((int(k, 16) - 0x1000) + (n + 15)//16 for k, n in abi['segs'].items()); w = c['watch']
    data = ',\n'.join(','.join(map(str, d[i:i+48])) for i in range(0, len(d), 48))
    write(f'{prog}_image.cpp', f'/* Written by port/tools/gen.py from port/data/{prog}.bin */\n#include <cstdint>\nextern const uint8_t {prog}_image[];\nconst uint8_t {prog}_image[] = {{\n{data}\n}};\n')
    write(f'{prog}_program.cpp', f'''/* Written by port/tools/gen.py */
#include "pc.h"
#include "call.h"
extern const uint8_t {prog}_image[];
#pragma pack(push, 1)
#include "{prog}.h"
namespace {prog} {{
#include "../../src/{prog}/{head}"
{decl}uint8_t program_end;
/* START.ASM and CALLS.ASM */
''' + ('uint8_t program_stack[16];\nvoid restart_at(int16_t place) { throw pc::Restart{place}; }\n' if prog == 'leggo' else '') + f'''void call_interrupt(int16_t number, Registers *registers) {{ pc::software_interrupt(number, (pc::Registers *)registers); }}
void call_with_registers(void *routine, Registers *registers) {{ pc::call_routine(routine, (pc::Registers *)registers); }}
''' + ('uint16_t exec_program(char *program_name) { return pc::execute(program_name); }\n' if prog == 'lboot' else '') + ('''static void run(Segment psp)
{
    int place = -1;

    for (;;)
        try {
            if (place < 0) program_start(psp);
            else program_loop((int16_t)place);
        } catch (const pc::Restart &r) {
            place = r.place;
        }
}
''' if prog == 'leggo' else f'static void run(Segment psp) {{ {c["run"]}(psp); }}\n') + f'''#ifdef HARNESS
{chr(10).join(body)}
static const pc::Function functions[] = {{
{chr(10).join(f'    {{"{n}", call_{n}, (void *){n}}},' for n in names)}
    {{0, 0, 0}}}};
#endif
static const pc::Watch watches[] = {{{''.join(f'{{{chr(38) if k != "0" else str()}{k}, {chr(39)}{v}{chr(39)}}}, ' for k, v in w.items())}{{0, 0}}}};
static const uint16_t segments[] = {{{', '.join(hex(s) for s in segs)}, 0xffff}};
extern const pc::Program description;
const pc::Program description = {{"{prog}", PROGRAM_BASE, pc::storage + DATA_SEGMENT_BASE, {prog}_image, {len(d)}, segments, {end:#x}, run, {c.get('critical', '0')}, watches,
#ifdef HARNESS
    functions
#else
    0
#endif
}};
}}
#pragma pack(pop)
'''); return [f'{prog}_{m}' for m in objs] + [f'{prog}_program', f'{prog}_image']

def driver(name, base):
    """A sound driver: its variables lie in a copy of the loaded driver at a fixed place (port/src/sound.cpp); only the code is compiled"""
    src = f'{ROOT}/src/{name}'; text = read(f'{src}/{name}.h'); offs = dict((n.upper(), int(o, 16)) for n, o in (l.split() for l in open(f'{DATA}/{name}.txt')))
    def variables(m):
        t, rest = re.match(r'extern\s+((?:NEAR_PTR|FAR_PTR)\(\w+\)|\w+)\s+(.*);', re.sub(r'\s+', ' ', m[0])).groups(); out = []
        for v in rest.split(','):
            n, dim = re.match(r'\s*(\w+)((?:\[\w*\])*)', v).groups(); out.append(f'VARIABLE({n}, {offs[n.upper()]:#06x}, {t}, {dim})')
        return ' '.join(out)
    text = re.sub(r'^extern [^(]*?(?:(?:NEAR_PTR|FAR_PTR)\(\w+\)[^(]*?)?;', variables, re.sub(r'(?m)(^extern .*?;)[ \t]*/\*.*?\*/', r'\1', text), flags=re.M).replace('extern bool8 (*sound_function_table[])(void);', '')
    text = re.sub(r'typedef void interrupt \(\*FarVector\)\(\);', 'typedef uint32_t FarVector;', text)
    write(name + '.h', f'''/* Written by port/tools/gen.py from src/{name}/{name}.h: the variables lie in a copy of the driver file */
namespace {name} {{
static const uint32_t DATA_SEGMENT_BASE = {base:#x};
#include "address.h"
#include "registers.h"
#define VARIABLE(name, place, type, dimensions) typedef type name##_type dimensions; static name##_type &name = *(name##_type *)(pc::storage + DATA_SEGMENT_BASE + (place));
{text}
}}
'''); r = []
    for l in open(src + '/modules.txt'):
        w = l.split('#')[0].split()
        if len(w) != 3 or not os.path.exists(f'{src}/{w[2]}.c') or w[2] == 'unused': continue
        write(f'{name}_{w[2]}.cpp', f'#include "pc.h"\n#pragma warning(disable: 4003)\n#pragma pack(push, 1)\n#include "{name}.h"\nnamespace {name} {{\n#include "../../src/{name}/{w[2]}.c"\n}}\n#pragma pack(pop)\n'); r.append(f'{name}_{w[2]}')
    if name == 's00':
        table = re.search(r'sound_function_table\[.*?\{.*?\};', read(src + '/apidata.c'), re.S)[0]
        write('s00_entry.cpp', f'''/* Written by port/tools/gen.py: what src/s00/entry.asm does */
#include "pc.h"
#pragma warning(disable: 4003)
#pragma pack(push, 1)
#include "s00.h"
namespace s00 {{
static bool8 (*const {table}

/* AH = function; true = the carry flag: an error, or nothing to do */
bool enter(pc::Registers *r)
{{
    uint8_t function = (uint8_t)(r->ax >> 8);
    bool failed;

    if (driver_busy) {{
        if (function == 2) tick_pending = ACTIVE;
        r->ax = driver_result;
        return true;
    }}
    driver_busy = ACTIVE;
    if (function == 2) failed = driver_tick() != 0;
    else {{
        failed = (function < DRV_FUNCTION_COUNT ? sound_function_table[function]() : (bool8)FAILED) != 0;
        if (tick_pending) {{
            driver_tick();
            tick_pending = 0;
        }}
    }}
    driver_busy = 0;
    r->ax = driver_result;
    return failed;
}}

uint16_t scale_8_8(uint16_t value, uint16_t scale) {{ return (uint16_t)((uint32_t)value * scale >> 8); }}
uint32_t multiply(uint16_t a, uint16_t b) {{ return (uint32_t)a * b; }}
void sb_irq_entry(void) {{ sb_irq(); }}

uint16_t divide_long(uint32_t value, uint16_t divisor)
{{
    if (divisor == 0 || value / divisor > 0xffff) pc::stop_machine("the sound driver divides by %u", divisor);
    _DX = (uint16_t)(value % divisor);
    return (uint16_t)(value / divisor);
}}
}}
#pragma pack(pop)
'''); r.append('s00_entry')
    return r

def driver_offsets(name):
    t = open(f'{ROOT}/build/{name}/{name.upper()}.MAP').read(); t = t[t.index('Publics by Value'):]
    open(f'{DATA}/{name}.txt', 'w', newline='\n').write(''.join(f'{n} {o}\n' for o, n in re.findall(r'^ 0000:([0-9A-F]{4})\s+(?:idle\s+)?(\w+)', t, re.M)))

def main():
    os.makedirs(GEN, exist_ok=True); r = []
    if '--data' in sys.argv: [take_data(p) for p in PROGRAMS]; [driver_offsets(d) for d in DRIVERS]
    for p in PROGRAMS: r += generate(p)
    for d, base in DRIVERS.items(): r += driver(d, base)
    write('sources.txt', '\n'.join(r) + '\n')
    for f in os.listdir(GEN):
        if f not in WRITTEN and f.split('_')[0].split('.')[0] in (*PROGRAMS, *DRIVERS): os.remove(f'{GEN}/{f}')
    return r
if __name__ == '__main__': print(len(main()), 'sources')
