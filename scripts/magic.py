#!/usr/bin/env python3
"""Lists numbers without a name in the C sources (src/).   usage: magic.py [program...] [-c]      -c: only the count per program

Not looked at: the data modules (all in modules.txt that are neither A nor B), the generated headers (consts.h, types.h, globals.h, protos.h, handlers.h), #define and other
preprocessor lines, enum lists, comments, strings and character constants.
The files in DATA_ONLY are left out as well.
Not counted: 0-9 (counts, factors, bit and row numbers beside their use). Everything else needs a constant: in the Ghidra maps (it comes to
consts.h through gen_src.py), in leg.h or common.h, or in the module that uses it."""
import re, sys, os, glob
SRC = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'src')
GENERATED = re.compile(r'(consts|types|globals|protos|handlers)\.h')
def data_modules(prog):
    p = f'{SRC}/{prog}/modules.txt'
    return {l.split()[0] + '.c' for l in open(p) if l[0] != '#' and len(l.split()) == 2 and l.split()[1] not in 'AB'} if prog in ('leggo', 'select', 'legpic', 'intro', 'lboot') else set()
DATA_ONLY = {                           # files that hold nothing but a data table, and no code; every number in them is an entry of the table
    's00/notes.c',                      # frequency numbers of the 12 semitones in 16 steps, octave and semitone of each note
    's00/timbres.c',                    # the AdLib timbres of the start: 13 parameters and a waveform for each operator slot
    's00/rates.c',                      # sample rates in Hz of the notes of the effect scripts
    'r42/notes.c',                      # arpeggios in semitones, timer divisors of the notes
    'setup/pktables.c',                 # PKWARE library: bit lengths, codes, extra bits and first values of the distances, lengths and letters
    'setup/romcode.c',                  # three encrypted routines, bytes of machine code
    'r42/instrum.c',                    # instruments: volume, envelope and vibrato values
}
blank = lambda m: '\n' * m[0].count('\n')
args = [a for a in sys.argv[1:] if a != '-c']; total = 0
for prog in args or 'leggo select legpic intro lboot common s00 r42 setup'.split():
    n = 0
    for f in sorted(glob.glob(f'{SRC}/{prog}/*.[ch]')):
        if GENERATED.fullmatch(os.path.basename(f)) or os.path.basename(f) in data_modules(prog) or f'{prog}/{os.path.basename(f)}' in DATA_ONLY: continue
        t = open(f, encoding='utf-8').read()
        t = re.sub(r"/\*.*?\*/|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])+'", blank, t, flags=re.S)
        t = re.sub(r'(?m)^[ \t]*#(?:[^\n]*\\\n)*[^\n]*$', blank, t); t = re.sub(r'\benum\b[^{;]*\{[^}]*\}', blank, t)
        for i, l in enumerate(t.split('\n'), 1):
            for x in re.findall(r'(?<![\w.])(0[xX][0-9a-fA-F]+|\d+)[uUlL]*\b', l):
                if int(x, 16 if x[:2] in ('0x', '0X') else 10) > 9:
                    n += 1
                    if '-c' not in sys.argv: print(f'{prog}/{os.path.basename(f)}:{i}: {x}   {l.strip()[:120]}')
    print(f'{prog}: {n} numbers without a name'); total += n
print('TOTAL', total); sys.exit(total != 0)
